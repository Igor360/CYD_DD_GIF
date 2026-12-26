#include "clock_web.h"
#include <WebServer.h>
#include "gif_check.h"
#include "web_page.h"
#include "../data/app_state.h"
#include "../data/city_data.h"
#include "../app/location.h"
#include "../ui/gif_player.h"
#include "../ui/screens.h"
#include "../ui/display_output.h"
#include <WiFi.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <esp_partition.h>
#include <esp_random.h>
#include <esp_crc.h>

extern bool weatherUnitF,weatherUnitMph,weatherUnitInHg,regionAutoMode,initialWeatherFetched;
extern String selectedCountry,selectedCity,selectedTimezone,cityName;
extern long gmtOffset_sec;
extern int daylightOffset_sec,lastSec;
extern ScreenState currentState;

namespace {
using namespace ClockFile;
WebServer web(80);
bool started=false,clipChanged=false;
String key;
const esp_partition_t *part=nullptr;
const uint8_t *flash=nullptr;
esp_partition_mmap_handle_t mapping;
struct Record {uint32_t magic,sequence,size,crc;};
static_assert(sizeof(Record)==header,"slot header");
constexpr uint32_t tag=0x47494631;
int active=-1;
uint32_t seq=0;
size_t used=0;
bool validClip(int i,Record &r) {
    auto ptr=flash+i*slot;
    memcpy(&r,ptr,header);
    ptr+=header;
    return r.magic==tag && valid(ptr,r.size) && r.crc==esp_crc32_le(0,ptr,r.size);
}
void selectClip(int i,const Record &r) {
    active=i; seq=r.sequence; used=r.size;
    setUploadedGif(flash+i*slot+header,used);
    clipChanged=true;
}
void mountClips() {
    part=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,ESP_PARTITION_SUBTYPE_ANY,"clockgif");
    const void *address=nullptr;
    if(!part || part->size!=slot*2 || esp_partition_mmap(part,0,slot*2,ESP_PARTITION_MMAP_DATA,&address,&mapping)!=ESP_OK) return;
    flash=static_cast<const uint8_t*>(address);
    for(int i=0;i<2;i++) {
        Record r;
        if(validClip(i,r) && (active<0 || int32_t(r.sequence-seq)>0)) selectClip(i,r);
    }
}
void reply(int status,const String &message) {
    web.sendHeader("Cache-Control","no-store");
    web.send(status,"text/plain; charset=utf-8",message);
}
bool authorized() {
    return key.length() && web.header("X-Clock-Code")==key;
}
bool check() {
    if(authorized())return true;
    reply(403,"Check the code in Weather Settings.");
    return false;
}
bool ready() {
    return currentState==CLOCK || currentState==WEATHERCONFIG;
}
int indexArg(const char *name,int count) {
    String s=web.arg(name);
    if(!s.length() || s.length()>4) return -1;
    int i=s.toInt();
    return i>=0 && i<count && s==String(i)?i:-1;
}
void state() {
    if(!check())return;
    JsonDocument doc;
    doc["city"]=cityName;
    doc["temp"]=int(weatherUnitF);
    doc["wind"]=int(weatherUnitMph);
    doc["press"]=int(weatherUnitInHg);
    doc["size"]=used;
    doc["limit"]=flash?limit:0;
    for(const auto &country:countries)doc["countries"].add(country.name);
    String json;
    serializeJson(doc,json);
    web.sendHeader("Cache-Control","no-store");
    web.send(200,"application/json",json);
}
void listCities() {
    if(!check())return;
    int id=indexArg("country",COUNTRIES_COUNT);
    if(id<0)return reply(400,"Choose a country.");
    const auto &country=countries[id];
    String result;
    result.reserve(country.cityCount*18);
    int region=0;
    for(int i=0;i<country.cityCount;i++){
        result+=country.cities[i].name;
        if(country.cities==ukraineCities) {
            if(region+1<UA_REGION_COUNT && i==uaRegions[region+1].first) ++region;
            result+=" | "; result+=uaRegions[region].name;
        }
        result+='\n';
    }
    reply(200,result);
}
void saveWeather() {
    if(!check())return;
    if(!ready())return reply(409,"Return to the clock or Weather Settings first.");
    int t=indexArg("temp",2),w=indexArg("wind",2),p=indexArg("press",2);
    int c=indexArg("country",COUNTRIES_COUNT);
    int i=c<0?-1:indexArg("city",countries[c].cityCount);
    if(t<0 || w<0 || p<0 || (web.arg("country").length() && i<0))return reply(400,"Check the city and units.");
    Preferences settings;
    if(!settings.begin("sys",false))return reply(500,"Settings storage unavailable.");
    bool saved=settings.putBool("weatherUnitF",t) && settings.putBool("weatherUnitMph",w)
        && settings.putBool("weatherUnitInHg",p) && (i<0 || settings.putBool("regionAuto",false));
    settings.end();
    if(!saved)return reply(500,"Unable to save all settings.");
    weatherUnitF=t;weatherUnitMph=w;weatherUnitInHg=p;
    if(i>=0) {
        const auto &entry=countries[c].cities[i];
        selectedCountry=countries[c].name;
        selectedCity=entry.name;
        selectedTimezone=entry.timezone;
        gmtOffset_sec=entry.gmtOffset;
        daylightOffset_sec=entry.dstOffset;
        initialWeatherFetched=false;
        regionAutoMode=false;
        applyLocation();
    }
    lastSec=-1;
    if(currentState==WEATHERCONFIG){drawWeatherScreen();presentDisplay();}
    reply(200,"Weather saved.");
}

size_t received=0;
int dest=-1;
bool complete=false;
const char *error=nullptr;
void uploadChunk() {
    auto &u=web.upload();
    if(u.status==UPLOAD_FILE_START) {
        received=0;dest=-1;complete=false;error=nullptr;
        if(!authorized())return;
        if(!ready()){error="Return to the clock or Weather Settings first.";return;}
        if(!flash){error="Install the new partition table over USB.";return;}
        if(u.name!="gif"){error="Choose a GIF.";return;}
        dest=active==0?1:0;
        if(esp_partition_erase_range(part,dest*slot,slot)!=ESP_OK) error="Cannot prepare storage.";
    } else if(u.status==UPLOAD_FILE_ABORTED) {
        dest=-1;complete=false;
    } else if(dest>=0 && !error && authorized()) {
        if(u.status==UPLOAD_FILE_WRITE) {
            if(u.currentSize>limit-received){error="GIF exceeds 32,752 bytes.";return;}
            if(esp_partition_write(part,dest*slot+header+received,u.buf,u.currentSize)!=ESP_OK){error="Write failed.";return;}
            received+=u.currentSize;
        } else if(u.status==UPLOAD_FILE_END) complete=(received==u.totalSize);
    }
}
void finishUpload() {
    if(!check())return;
    const int target=dest;dest=-1;
    if(error)return reply(400,error);
    if(!complete || target<0)return reply(400,"Incomplete upload.");
    complete=false;
    const uint8_t *bytes=flash+target*slot+header;
    if(!valid(bytes,received))return reply(400,"Invalid GIF or larger than 320 x 240.");
    Record r{tag,seq+1,uint32_t(received),esp_crc32_le(0,bytes,received)};
    if(esp_partition_write(part,target*slot,&r,header)!=ESP_OK || !validClip(target,r))
        return reply(500,"Could not save GIF.");
    selectClip(target,r);
    reply(200,"Saved. Return to the clock to see your GIF.");
}
}
String clockWebCode(){
    if(!key.length()) {
        char s[10];snprintf(s,sizeof(s),"%08u",unsigned(esp_random()%100000000));
        key=s;
    }
    return key;
}
bool clockWebTakeClip(){bool result=clipChanged;clipChanged=false;return result;}
void clockWebPoll(){
    if(!started) {
        mountClips();
        const char *keys[]={"X-Clock-Code"};
        web.collectHeaders(keys,1);
        web.on("/",HTTP_GET,[]{
            web.sendHeader("Cache-Control","no-store");
            web.sendHeader("X-Frame-Options","DENY");
            web.send_P(200,"text/html; charset=utf-8",clockPage);
        });
        web.on("/state",HTTP_GET,state);
        web.on("/cities",HTTP_GET,listCities);
        web.on("/weather",HTTP_POST,saveWeather);
        web.on("/gif",HTTP_POST,finishUpload,uploadChunk);
        web.begin();
        started=true;
    }
    if(WiFi.status()==WL_CONNECTED)web.handleClient();
}

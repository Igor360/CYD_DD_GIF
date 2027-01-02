#include "planner_api.h"
#include "../ui/time_tools.h"
#include "../ui/alarm_sound.h"
#include "../data/events.h"
#include "../data/notes.h"
#include "clock_web.h"
#include "notification.h"
#include "notify_token.h"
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
    return currentState==CLOCK || currentState==DATE_CLOCK || currentState==SIMPLE_CLOCK || currentState==WEATHERCONFIG;
}
int indexArg(const char *name,int count) {
    String s=web.arg(name);
    if(!s.length() || s.length()>4) return -1;
    int i=s.toInt();
    return i>=0 && i<count && s==String(i)?i:-1;
}
Notify::Token notifyToken;
void manageNotifyToken(){
    if(!check())return;
    const String action=web.arg("action");
    if(action=="status")return reply(200,notifyToken.enabled()?"enabled":"disabled");
    if(action=="revoke"){
        if(!notifyToken.revoke())return reply(500,"Could not remove token.");
        return reply(200,"Revoked");
    }
    if(action!="generate")return reply(400,"Unknown token action.");
    const char *value=notifyToken.generate();
    if(!value)return reply(500,"Could not save token.");
    reply(201,value);
}
void pushNotification(bool verify){
    const String supplied=web.header("X-Notify-Token");
    if(!authorized() && !notifyToken.matches(supplied.c_str(),supplied.length()))
        return reply(403,"Check X-Notify-Token or X-Clock-Code.");
    String type=web.header("Content-Type");
    int separator=type.indexOf(';');
    if(separator>=0)type.remove(separator);
    type.trim();
    if(!type.equalsIgnoreCase("application/json"))return reply(415,"Use application/json.");
    String body=web.arg("plain");
    char receipt[33]={};
    String host;
    if(verify){
        host=web.client().remoteIP().toString();
        unsigned char randomBytes[16];
        esp_fill_random(randomBytes,sizeof randomBytes);
        for(int i=0;i<16;++i)snprintf(receipt+i*2,3,"%02x",unsigned(randomBytes[i]));
    }
    switch(Notify::queue.push(body.c_str(),body.length(),verify?host.c_str():nullptr,receipt)){
        case Notify::Result::Full:return reply(429,"Notification queue full.");
        case Notify::Result::TooLarge:return reply(413,"Maximum body size is 1024 bytes.");
        case Notify::Result::Invalid:
            if(verify)return reply(400,"Check id, message, callback_port, callback_path, title and duration.");
            return reply(400,"Expected message (1-120 characters), optional title (1-24) and duration (1-300 seconds).");
        case Notify::Result::Accepted:
            if(!verify)return reply(202,"Queued");
            web.sendHeader("Cache-Control","no-store");
            web.send(202,"application/json",String(R"({"queued":true,"receipt":")")+receipt+R"("})");
            return;
    }
}
void plannerWrite(bool events){
    if(!check())return;
    String type=web.header("Content-Type");
    type.toLowerCase();
    if(!type.startsWith("application/json"))return reply(415,"Use application/json.");
    String body=web.arg("plain");
    if(body.length()>1024)return reply(413,"Body exceeds 1024 bytes.");
    JsonDocument doc;
    if(deserializeJson(doc,body) || !doc.is<JsonObject>())return reply(400,"Invalid JSON object.");
    int slot=-1;
    uint32_t version=esp_random()|1u;
    auto obj=doc.as<JsonObjectConst>();
    int status=events?PlannerApi::mutate<Agenda::Event,Agenda::capacity>(obj,version,slot)
                     :PlannerApi::mutate<Notes::Item,Notes::capacity>(obj,version,slot);
    if(status>=400)return reply(status,status==409?"Refresh the version.":status==507?"No free slots.":
        status==404?"Item missing.":status==500?"Storage error.":"Check operation and fields.");
    if(obj["op"]=="delete")version=0;
    char result[72];
    snprintf(result,sizeof result,"{\"slot\":%d,\"version\":\"%lu\"}",slot,(unsigned long)version);
    web.sendHeader("Cache-Control","no-store");
    web.send(status,"application/json",result);
}
void listEvents(){
    if(!check())return;
    if(!Agenda::load())return reply(500,"Calendar storage unavailable.");
    JsonDocument doc;
    auto rows=doc["events"].to<JsonArray>();
    time_t now=time(nullptr);
    struct tm ti{};
    char today[12]={};
    if(localtime_r(&now,&ti)&&ti.tm_year>=100)strftime(today,sizeof today,"%Y-%m-%d",&ti);
    doc["today"]=String(today);
    int slot=0;
    for(const auto &e:Agenda::entries){
        auto row=rows.add<JsonObject>();
        row["slot"]=slot++;
        row["version"]=String(e.version);
        row["date"]=String(e.date);
        row["time"]=String(e.time);
        row["title"]=String(e.title);
        row["showOnClock"]=!e.calendarOnly;
    }
    if(doc.overflowed())return reply(503,"Calendar memory unavailable.");
    String body;serializeJson(doc,body);
    web.sendHeader("Cache-Control","no-store");
    web.send(200,"application/json; charset=utf-8",body);
}
void saveEvent(){
    if(!check())return;
    int slot=indexArg("slot",Agenda::capacity);
    if(slot<0)return reply(400,"Invalid slot.");
    if(!Agenda::load())return reply(500,"Calendar storage unavailable.");
    auto &old=Agenda::entries[slot];
    if(web.arg("version")!=String(old.version))return reply(409,"Events changed. Refresh the list.");
    Agenda::Event e{};
    String op=web.arg("op");
    if(op=="save"){
        String date=web.arg("date"),timeText=web.arg("time"),title=web.arg("title");
        title.trim();
        if(!Agenda::validDate(date.c_str())||!Agenda::validTime(timeText.c_str())||
           !title.length()||title.length()>80)return reply(400,"Check the date, time and title (80 UTF-8 bytes maximum).");
        date.toCharArray(e.date,sizeof e.date);
        timeText.toCharArray(e.time,sizeof e.time);
        title.toCharArray(e.title,sizeof e.title);
        e.calendarOnly=old.calendarOnly;
        if(web.hasArg("showOnClock")){
            const String flag=web.arg("showOnClock");
            if(flag!="0" && flag!="1")return reply(400,"Invalid visibility.");
            e.calendarOnly=flag=="0";
        }
        e.version=esp_random()|1u;
    }else if(op!="delete"||!old.version)return reply(400,"Invalid event.");
    if(!Agenda::save(slot,e))return reply(500,"Cannot save event. Check free storage.");
    reply(200,"Saved.");
}
void listNotes(){
    if(!check())return;
    JsonDocument doc;
    auto rows=doc.to<JsonArray>();
    for(int i=0;i<Notes::capacity;i++){
        Notes::Item item{};
        if(!Notes::read(i,item))return reply(500,"Cannot read notes.");
        auto row=rows.add<JsonObject>();
        row["slot"]=i;
        row["version"]=String(item.version);
        row["text"]=String(item.text);
        row["done"]=bool(item.done);
    }
    String body;
    serializeJson(doc,body);
    web.sendHeader("Cache-Control","no-store");
    web.send(200,"application/json; charset=utf-8",body);
}
void saveNote(){
    if(!check())return;
    int slot=indexArg("slot",Notes::capacity);
    Notes::Item item{};
    if(slot<0)return reply(400,"Invalid slot.");
    if(!Notes::read(slot,item))return reply(500,"Cannot read note.");
    if(web.arg("version")!=String(item.version))
        return reply(409,"Notes changed. Refresh before saving.");
    String op=web.arg("op");
    if(op=="save"){
        String text=web.arg("text"), bits=web.arg("bits");
        text.trim();
        if(!text.length() || text.length()>120 || bits.length()!=sizeof(item.pixels)*2)
            return reply(400,"Check note length and preview.");
        text.toCharArray(item.text,sizeof item.text);
        String icons=web.arg("icons");
        if(icons.length()>sizeof(item.icons)*2 || icons.length()%(sizeof(Notes::Icon)*2))
            return reply(400,"Invalid emoji preview.");
        item.count=icons.length()/(sizeof(Notes::Icon)*2);
        for(int section=0;section<2;section++){
          const String &encoded=section?icons:bits;
          uint8_t *out=section?reinterpret_cast<uint8_t*>(item.icons):item.pixels;
          for(size_t i=0;i<encoded.length();i++){
            char c=encoded[i];
            int n=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:-1;
            if(n<0)return reply(400,"Invalid preview.");
            if(i%2)out[i/2]|=n;
            else out[i/2]=n<<4;
          }
        }
    }else if(item.version && op=="toggle")item.done=!item.done;
    else if(item.version && op=="delete")item={};
    else return reply(400,"Invalid operation.");
    if(op!="delete")item.version=esp_random()|1u;
    if(!Notes::write(slot,item))return reply(500,"Could not save note. Check free NVS space.");
    reply(200,"Saved");
}
void state() {
    if(!check())return;
    JsonDocument doc;
    doc["city"]=cityName;
    doc["alarmSound"]=TimeTools::alarmSound();
    doc["buzzer"]=AlarmSound::available;
    for(const auto &pattern:AlarmSound::patterns){
        auto item=doc["sounds"].add<JsonObject>();
        item["name"]=pattern.name;
        item["hz"]=pattern.hz;
        item["duration"]=pattern.duration;
        item["spacing"]=pattern.spacing;
        item["period"]=pattern.period;
        item["pulses"]=pattern.pulses;
    }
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
// Send the file as a binary request body. The Arduino WebServer raw callback
// delivers counted byte ranges without multipart delimiters or text conversion.
size_t expected=0;
void uploadChunk() {
    if(web.header("Content-Type")!="application/octet-stream") return;
    auto &u=web.raw();
    if(u.status==RAW_START) {
        received=0;dest=-1;complete=false;error=nullptr;
        if(!authorized())return;
        if(!ready()){error="Return to the clock or Weather Settings first.";return;}
        if(!flash){error="Install the new partition table over USB.";return;}
        expected=web.header("X-Gif-Length").toInt();
        if(expected<14 || expected>limit){error="GIF size must be 14 to 32,752 bytes.";return;}
        if(web.header("X-Gif-CRC").length()!=8){error="Missing checksum. Reload this page.";return;}
        dest=active==0?1:0;
        if(esp_partition_erase_range(part,dest*slot,slot)!=ESP_OK) error="Cannot prepare storage.";
    } else if(u.status==RAW_ABORTED) {
        dest=-1;complete=false;
    } else if(dest>=0 && !error && authorized()) {
        if(u.status==RAW_WRITE) {
            if(u.currentSize>expected-received){error="Received more bytes than expected.";return;}
            if(esp_partition_write(part,dest*slot+header+received,u.buf,u.currentSize)!=ESP_OK){error="Flash write failed.";return;}
            received+=u.currentSize;
        } else if(u.status==RAW_END) complete=(received==expected && received==u.totalSize);
    }
}
void finishUpload() {
    if(!check())return;
    if(web.header("Content-Type")!="application/octet-stream")
        return reply(415,"Reload the clock page before uploading.");
    const int target=dest;dest=-1;
    if(error)return reply(400,error);
    if(!complete || target<0)return reply(400,"Incomplete upload.");
    complete=false;
    const uint8_t *bytes=flash+target*slot+header;
    uint32_t crc=esp_crc32_le(0,bytes,received);
    char hex[9];
    snprintf(hex,sizeof(hex),"%08lx",static_cast<unsigned long>(crc));
    if(!web.header("X-Gif-CRC").equalsIgnoreCase(hex))
        return reply(422,"Transfer checksum mismatch. Retry the upload.");
    if(memcmp(bytes,"GIF89a",6) && memcmp(bytes,"GIF87a",6))
        return reply(400,"The file is not a GIF.");
    int width=bytes[6]+256*bytes[7],height=bytes[8]+256*bytes[9];
    if(width<1 || width>320 || height<1 || height>240)
        return reply(400,String("GIF is ")+width+" x "+height+". Maximum is 320 x 240.");
    if(!valid(bytes,received))return reply(400,"Malformed GIF frames or missing trailer. Re-export the file as GIF.");
    Record r{tag,seq+1,uint32_t(received),crc};
    if(esp_partition_write(part,target*slot,&r,header)!=ESP_OK || !validClip(target,r))
        return reply(500,"Could not save GIF.");
    selectClip(target,r);
    saveGifChoice();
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
        notifyToken.load();
        mountClips();
        restoreGifChoice();
        const char *keys[]={"X-Clock-Code","Content-Type","X-Gif-Length","X-Gif-CRC","X-Notify-Token"};
        web.collectHeaders(keys,sizeof(keys)/sizeof(keys[0]));
        web.on("/",HTTP_GET,[]{
            web.sendHeader("Cache-Control","no-store");
            web.sendHeader("X-Frame-Options","DENY");
            web.send_P(200,"text/html; charset=utf-8",clockPage);
        });
        web.on("/api/notify/token",HTTP_POST,manageNotifyToken);
        web.on("/api/notify",HTTP_POST,[]{pushNotification(false);});
        web.on("/api/notify/verify",HTTP_POST,[]{pushNotification(true);});
        web.on("/state",HTTP_GET,state);
        web.on("/alarm-sound",HTTP_POST,[]{
            if(!check())return;
            int id=indexArg("sound",AlarmSound::count);
            if(id<0)return reply(400,"Choose an alarm sound.");
            if(!TimeTools::setAlarmSound(id))return reply(500,"Could not save alarm sound.");
            reply(200,"Saved for all three daily alarms.");
        });
        web.on("/api/events",HTTP_GET,listEvents);
        web.on("/api/events",HTTP_POST,[]{plannerWrite(true);});
        web.on("/api/todos",HTTP_GET,listNotes);
        web.on("/api/todos",HTTP_POST,[]{plannerWrite(false);});
        web.on("/events",HTTP_GET,listEvents);
        web.on("/events",HTTP_POST,saveEvent);
        web.on("/notes",HTTP_GET,listNotes);
        web.on("/notes",HTTP_POST,saveNote);
        web.on("/cities",HTTP_GET,listCities);
        web.on("/weather",HTTP_POST,saveWeather);
        web.on("/gif",HTTP_POST,finishUpload,uploadChunk);
        web.begin();
        started=true;
    }
    if(WiFi.status()==WL_CONNECTED)web.handleClient();
}

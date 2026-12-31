#include "../src/net/week_data.h"
#include "../src/ui/note_layout.h"
#include <cassert>
#include <string>
int main(){
 JsonDocument doc;
 for(int i=0;i<7;i++){
    auto date=std::string("2026-12-")+std::to_string(20+i);
    doc["daily"]["time"][i]=date;
    doc["daily"]["temperature_2m_min"][i]=-2;
    doc["daily"]["temperature_2m_max"][i]=5.5;
    doc["daily"]["weather_code"][i]=1;
    for(int h=0;h<24;h++){
        int j=i*24+h;
        doc["hourly"]["time"][j]=date+"T"+(h<10?"0":"")+std::to_string(h)+":00";
        doc["hourly"]["temperature_2m"][j]=h/4.;
        doc["hourly"]["precipitation_probability"][j]=h;
    }
 }
 doc["daily"]["sunrise"][0]="2026-12-20T07:51";
 doc["daily"]["sunset"][0]="2026-12-20T16:04";
 doc["hourly"]["weather_code"][0]=85;
 doc["hourly"]["is_day"][0]=0;
 doc["hourly"]["relative_humidity_2m"][0]=88;
 doc["hourly"]["apparent_temperature"][0]=-8.5;
 doc["hourly"]["wind_speed_10m"][0]=18;
 doc["current"]["time"]="2026-12-20T18:45";
 doc["current"]["rain"]=0.3;
 doc["current"]["pressure_msl"]=1010;
 doc["current"]["weather_code"]=61;
 doc["current"]["apparent_temperature"]=-3.5;
 WeatherWeek week{};
 assert(week.load(doc.as<JsonVariantConst>()));
 assert(std::abs(week.rainMm-0.3f)<0.001f&&week.pressureHpa==1010);
 assert(week.nowHour==18&&week.nowMinute==45&&week.now.code==61&&week.now.feels==-3.5);
 {
    JsonDocument compact;
    WeatherWeek fallback{};
    doc["hourly"]["apparent_temperature"][24]=0;
    doc["hourly"]["apparent_temperature"][167]=12.5;
    std::string payload;
    serializeJson(doc,payload);
    compact.set(doc);
    compact["hourly"].remove("apparent_temperature");
    assert(fallback.load(compact.as<JsonVariantConst>()));
    assert(fallback.recoverFeels(compact,payload));
    assert(fallback.days[0].detail[0].feels==-8.5);
    assert(std::isnan(fallback.days[0].detail[1].feels));
    assert(fallback.days[1].detail[0].feels==0);
    assert(fallback.days[6].detail[23].feels==12.5);
    assert(fallback.now.feels==-3.5 && fallback.days[0].detail[0].humidity==88);
 }
 doc.remove("current");
 assert(week.load(doc.as<JsonVariantConst>())&&week.nowHour==-1&&week.now.code==-1);
 assert(std::isnan(week.rainMm)&&std::isnan(week.pressureHpa));
 const auto &first=week.days[0];
 assert(!strcmp(first.sunrise,"07:51")&&!strcmp(first.sunset,"16:04"));
 const auto &h=first.detail[0];
 assert(h.code==85&&h.daylight==0&&h.humidity==88&&h.feels==-8.5&&h.wind==18);
 assert(std::isnan(first.detail[1].feels)&&first.detail[1].code==-1&&first.detail[1].humidity==255&&std::isnan(first.detail[1].wind));
 assert(week.days[6].available[23]&&week.days[6].rain[23]==23);
 doc["hourly"]["temperature_2m"][5]=nullptr;
 assert(week.load(doc.as<JsonVariantConst>())&&!week.days[0].available[5]);
 doc["daily"]["time"][6]=nullptr;
 assert(!week.load(doc.as<JsonVariantConst>()));
 NoteLayout::Cell cells[120];
 assert(NoteLayout::layout("🇺🇦 Київ",cells)==6&&cells[0].cp==0x110000);
 int n=NoteLayout::layout(std::string(120,'a').c_str(),cells);
 assert(n==120&&cells[119].y==4);
 for(int i=0;i<n;i++)assert(cells[i].x+12<=300);
}

#pragma once
#include <ArduinoJson.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdint.h>
struct HourConditions {
    int8_t code;
    uint8_t humidity;
    int8_t daylight;
    float feels,wind;
};
struct WeatherDay {
    char sunrise[6],sunset[6];
    HourConditions detail[24];
    char date[11];
    int code;
    float low,high;
    float temp[24];
    uint8_t rain[24];
    bool available[24];
};
struct WeatherWeek {
    WeatherDay days[7];
    bool ready;
    HourConditions now;
    float rainMm,pressureHpa;
    int nowHour,nowMinute;
    // After the compact forecast is consumed, reuse its JSON storage.
    template<class Payload>
    bool recoverFeels(JsonDocument &doc,const Payload &payload){
        doc.clear();
        JsonDocument filter;
        filter["hourly"]["time"]=true;
        filter["hourly"]["apparent_temperature"]=true;
        if(deserializeJson(doc,payload,DeserializationOption::Filter(filter)))return false;
        JsonObjectConst hourly=doc["hourly"].as<JsonObjectConst>();
        JsonArrayConst values=hourly["apparent_temperature"].as<JsonArrayConst>();
        if(!values.size())return false;
        size_t index=0;
        for(JsonVariantConst timestamp:hourly["time"].as<JsonArrayConst>()){
            const char *s=timestamp.as<const char*>();
            float value=values[index++] | float(NAN);
            if(!s || strlen(s)<16 || s[10]!='T')continue;
            int h=(s[11]-'0')*10+s[12]-'0';
            if(h<0 || h>=24)continue;
            for(auto &day:days)if(!strncmp(day.date,s,10)){
                if(day.available[h])day.detail[h].feels=value;
                break;
            }
        }
        return true;
    }
    bool load(JsonVariantConst root){
        ready=false;
        auto current=root["current"];
        now={-1,255,-1,NAN,NAN};
        now.code=current["weather_code"] | -1;
        now.daylight=current["is_day"] | -1;
        int humidity=current["relative_humidity_2m"] | -1;
        if(humidity>=0 && humidity<=100)now.humidity=humidity;
        now.feels=current["apparent_temperature"] | float(NAN);
        now.wind=current["wind_speed_10m"] | float(NAN);
        rainMm=current["rain"] | float(NAN);
        pressureHpa=current["pressure_msl"] | float(NAN);
        auto daily=root["daily"], hourly=root["hourly"];
        for(int d=0;d<7;d++){
            WeatherDay &day=days[d];
            const char *date=daily["time"][d].as<const char*>();
            if(!date || strlen(date)!=10 || !daily["temperature_2m_min"][d].is<float>() ||
               !daily["temperature_2m_max"][d].is<float>() || !daily["weather_code"][d].is<int>())return false;
            memcpy(day.date,date,11);
            auto sunTime=[&](const char *key,char *out){
                const char *raw=daily[key][d].as<const char*>();
                if(raw && strlen(raw)>=16 && raw[10]=='T'){memcpy(out,raw+11,5);out[5]=0;}
                else strcpy(out,"--:--");
            };
            sunTime("sunrise",day.sunrise);sunTime("sunset",day.sunset);
            for(auto &v:day.detail)v={-1,255,-1,NAN,NAN};
            day.low=daily["temperature_2m_min"][d].as<float>();
            day.high=daily["temperature_2m_max"][d].as<float>();
            day.code=daily["weather_code"][d].as<int>();
            memset(day.available,0,sizeof day.available);
        }
        // The API supplies local time for the forecast city.
        nowHour=nowMinute=-1;
        const char *time=current["time"].as<const char*>();
        int h,m;
        if(time && !strncmp(time,days[0].date,10) &&
           sscanf(time+10,"T%2d:%2d",&h,&m)==2 && h>=0 && h<24 && m>=0 && m<60){
            nowHour=h;
            nowMinute=m;
        }
        int index=0;
        for(JsonVariantConst timestamp:hourly["time"].as<JsonArrayConst>()){
            const char *s=timestamp.as<const char*>();
            int i=index++;
            if(!s || strlen(s)<16 || s[10]!='T')continue;
            int h=(s[11]-'0')*10+s[12]-'0';
            if(h<0 || h>=24 || !hourly["temperature_2m"][i].is<float>())continue;
            for(auto &day:days)if(!strncmp(day.date,s,10)){
                day.temp[h]=hourly["temperature_2m"][i].as<float>();
                int p=hourly["precipitation_probability"][i] | -1;
                day.rain[h]=(p<0||p>100)?255:p;
                day.available[h]=true;
                auto &v=day.detail[h];
                int code=hourly["weather_code"][i] | -1;
                if(code>=0 && code<=99)v.code=code;
                int hum=hourly["relative_humidity_2m"][i] | -1;
                if(hum>=0 && hum<=100)v.humidity=hum;
                v.daylight=hourly["is_day"][i] | -1;
                v.feels=hourly["apparent_temperature"][i] | float(NAN);
                v.wind=hourly["wind_speed_10m"][i] | float(NAN);
                break;
            }
        }
        return ready=true;
    }
};
extern WeatherWeek weekly;

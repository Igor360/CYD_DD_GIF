#pragma once
#include <ArduinoJson.h>
#include "../data/events.h"
#include "../data/notes.h"

namespace PlannerApi {
template<size_t N>
bool field(JsonVariantConst value,char (&dest)[N],bool optional=false){
    if(!value.is<const char*>())return false;
    auto str=value.as<JsonString>();
    const char *s=str.c_str();
    size_t n=str.size();
    if(n>=N || strlen(s)!=n)return false;
    if(!optional && strspn(s," \r\n\t")==n)return false;
    memcpy(dest,s,n+1);
    return true;
}
inline bool edit(JsonObjectConst obj,Agenda::Event &e){
    if(!obj["date"].isUnbound() && !field(obj["date"],e.date))return false;
    if(!obj["time"].isUnbound() && !field(obj["time"],e.time,true))return false;
    if(!obj["title"].isUnbound() && !field(obj["title"],e.title))return false;
    if(!obj["showOnClock"].isUnbound()){
        if(!obj["showOnClock"].is<bool>())return false;
        e.calendarOnly=!obj["showOnClock"].as<bool>();
    }
    return *e.title && Agenda::validDate(e.date) && Agenda::validTime(e.time) &&
        (!obj["date"].isUnbound()||!obj["time"].isUnbound()||!obj["title"].isUnbound()||!obj["showOnClock"].isUnbound());
}
inline bool edit(JsonObjectConst obj,Notes::Item &item){
    if(!obj["text"].isUnbound()){
        char text[121];
        if(!field(obj["text"],text))return false;
        if(strcmp(text,item.text)){
            strcpy(item.text,text);
            memset(item.pixels,0,sizeof item.pixels);
            item.count=0;
        }
    }
    if(!obj["done"].isUnbound()){
        if(!obj["done"].is<bool>())return false;
        item.done=obj["done"].as<bool>();
    }
    return *item.text && (!obj["text"].isUnbound()||!obj["done"].isUnbound());
}
inline bool read(int i,Notes::Item &item){return Notes::read(i,item);}
inline bool read(int i,Agenda::Event &item){
    if(!Agenda::load())return false;
    item=Agenda::entries[i];
    return true;
}
inline bool store(int i,const Notes::Item &item){return Notes::write(i,item);}
inline bool store(int i,const Agenda::Event &item){return Agenda::save(i,item);}
template<class Record,int capacity>
int mutate(JsonObjectConst obj,uint32_t revision,int &slot){
    const char *op=obj["op"] | "";
    bool create=!strcmp(op,"create"),remove=!strcmp(op,"delete");
    Record item{};
    if(create){
        if(!obj["slot"].isUnbound()||!obj["version"].isUnbound())return 400;
        for(slot=0;slot<capacity;slot++){
            if(!PlannerApi::read(slot,item))return 500;
            if(!item.version)break;
        }
        if(slot==capacity)return 507;
    }else{
        if(!remove && strcmp(op,"update"))return 400;
        slot=obj["slot"] | -1;
        if(!obj["slot"].is<int>() || slot<0 || slot>=capacity)return 400;
        if(!PlannerApi::read(slot,item))return 500;
        if(!item.version)return 404;
        char version[12];
        snprintf(version,sizeof version,"%lu",(unsigned long)item.version);
        if(strcmp(version,obj["version"] | ""))return 409;
    }
    if(remove)item.version=0;
    else{
        if(!edit(obj,item))return 400;
        item.version=revision;
    }
    if(!store(slot,item))return 500;
    return create?201:200;
}
}

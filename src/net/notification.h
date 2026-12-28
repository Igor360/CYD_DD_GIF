#pragma once
#include <ArduinoJson.h>
#include <stdint.h>
#include <cstring>
namespace Notify {
struct Message {
    char title[97],message[481];
    uint32_t durationMs;
};
enum class Result { Accepted, Invalid, Full, TooLarge };
template<size_t N>
bool copyText(JsonVariantConst value,char (&out)[N]){
    if(!value.is<const char*>())return false;
    JsonString s=value.as<JsonString>();
    if(!s.size() || s.size()>=N || strlen(s.c_str())!=s.size())return false;
    size_t count=0;
    bool visible=false;
    for(size_t i=0;i<s.size();++i){
        uint8_t c=s.c_str()[i];
        if((c&0xc0)!=0x80)++count;
        if(c>32)visible=true;
        out[i]=c<32?' ':c;
    }
    out[s.size()]=0;
    return visible && count<=(N-1)/4;
}
class Queue {
    static constexpr int capacity=4;
    Message items[capacity]{};
    int head=0,count=0;
    uint32_t started=0;
    bool showing=false;
public:
    Result push(const char *data,size_t size){
        if(size>1024)return Result::TooLarge;
        if(count==capacity)return Result::Full;
        JsonDocument doc;
        if(deserializeJson(doc,data,size,DeserializationOption::NestingLimit(2)) ||
           !doc.is<JsonObject>())return Result::Invalid;
        Message &item=items[(head+count)%capacity];
        if(!copyText(doc["message"],item.message))return Result::Invalid;
        if(doc["title"].isNull())strcpy(item.title,"Notification");
        else if(!copyText(doc["title"],item.title))return Result::Invalid;
        if(!doc["duration"].isNull()&&!doc["duration"].is<int>())return Result::Invalid;
        int seconds=doc["duration"] | 10;
        if(seconds<1||seconds>300)return Result::Invalid;
        item.durationMs=seconds*1000u;
        ++count;
        return Result::Accepted;
    }
    bool active()const{return showing;}
    bool pending()const{return count>0;}
    const Message *advance(uint32_t now,bool dismiss){
        if(showing && (dismiss || uint32_t(now-started)>=items[head].durationMs)){
            showing=false;
            head=(head+1)%capacity;
            --count;
        }
        if(!count||showing)return nullptr;
        started=now;
        showing=true;
        return &items[head];
    }
};
extern Queue queue;
void draw(const Message &item);
}

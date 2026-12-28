#pragma once
#include <ArduinoJson.h>
#include <stdint.h>
#include <cstring>
namespace Notify {
struct Callback {
    char host[16],path[129],id[49],receipt[33];
    uint16_t port;
    bool enabled()const{return host[0]!=0;}
};
enum class Action { None,Confirm,Decline,Previous,Next,Dismiss };
inline Action button(int x,int y,bool verify=true,int total=1){
    if(total>1 && y<39){
        if(x<86)return Action::Previous;
        if(x>=234)return Action::Next;
        return Action::None;
    }
    if(!verify)return total==1 || (y>=181 && y<231) ? Action::Dismiss : Action::None;
    if(y<181 || y>=231)return Action::None;
    if(x>=10 && x<154)return Action::Decline;
    if(x>=166 && x<310)return Action::Confirm;
    return Action::None;
}
inline bool field(JsonVariantConst input,char *dest,size_t capacity,bool path){
    if(!input.is<const char*>())return false;
    JsonString s=input.as<JsonString>();
    if(!s.size() || s.size()>=capacity || (path && s.c_str()[0]!='/'))return false;
    for(size_t i=0;i<s.size();++i){
        char c=s.c_str()[i];
        if((c>='0'&&c<='9')||(c>='a'&&c<='z')||(c>='A'&&c<='Z')||
           c=='-'||c=='_'||c=='.'||(path&&c=='/'))continue;
        return false;
    }
    memcpy(dest,s.c_str(),s.size()+1);
    return !path || (!strstr(dest,"//")&&!strstr(dest,".."));
}
struct Message {
    Callback callback;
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
    bool dirty=false;
    uint32_t started=0;
    bool showing=false;
public:
    Result push(const char *data,size_t size,const char *host=nullptr,const char *receipt=nullptr){
        if(size>1024)return Result::TooLarge;
        if(count==capacity)return Result::Full;
        JsonDocument doc;
        if(deserializeJson(doc,data,size,DeserializationOption::NestingLimit(2)) ||
           !doc.is<JsonObject>())return Result::Invalid;
        Message &item=items[count];
        Callback &cb=item.callback;
        cb.host[0]=0;
        if(host){
            if(!*host || strlen(host)>=sizeof cb.host || !receipt || strlen(receipt)!=32 ||
               !field(doc["id"],cb.id,sizeof cb.id,false) ||
               !field(doc["callback_path"],cb.path,sizeof cb.path,true) ||
               !doc["callback_port"].is<uint16_t>())return Result::Invalid;
            cb.port=doc["callback_port"].as<uint16_t>();
            if(!cb.port)return Result::Invalid;
            strcpy(cb.host,host);
            strcpy(cb.receipt,receipt);
        }
        if(!copyText(doc["message"],item.message))return Result::Invalid;
        if(doc["title"].isNull())strcpy(item.title,"Notification");
        else if(!copyText(doc["title"],item.title))return Result::Invalid;
        if(!doc["duration"].isNull()&&!doc["duration"].is<int>())return Result::Invalid;
        int seconds=doc["duration"] | (host?60:10);
        if(seconds<1||seconds>300)return Result::Invalid;
        item.durationMs=seconds*1000u;
        ++count;
        dirty=true;
        return Result::Accepted;
    }
    const Message *visible(uint32_t now)const{
        return showing && uint32_t(now-started)<items[head].durationMs?&items[head]:nullptr;
    }
    bool active()const{return showing;}
    bool pending()const{return count>0;}
    int position()const{return head+1;}
    int size()const{return count;}
    const Message *advance(uint32_t now,bool dismiss,Action move=Action::None){
        if(showing){
            uint32_t elapsed=now-started;
            if(dismiss || elapsed>=items[head].durationMs){
                for(int i=head+1;i<count;++i)items[i-1]=items[i];
                --count;
                if(head>=count)head=0;
                showing=false;
            }else if((move==Action::Previous && head>0) ||
                     (move==Action::Next && head+1<count)){
                items[head].durationMs-=elapsed;
                head+=move==Action::Next?1:-1;
                showing=false;
            }
        }
        if(!count || (showing && !dirty))return nullptr;
        if(!showing)started=now;
        dirty=false;
        showing=true;
        return &items[head];
    }
};
extern Queue queue;
void draw(const Message &item);
void deliver(const Callback &cb,Action action);
}

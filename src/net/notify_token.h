#pragma once
#include <Preferences.h>
#include <esp_random.h>
#include <cstring>

namespace Notify {
class Token {
    static constexpr size_t length=64;
    char value[length+1]{};
public:
    bool enabled()const{return value[0]!=0;}
    void load(){
        Preferences p;
        value[0]=0;
        if(!p.begin("sys",true))return;
        if(p.isKey("notifyToken") && p.getBytesLength("notifyToken")==length){
            if(p.getBytes("notifyToken",value,length)!=length)value[0]=0;
        }
        p.end();
    }
    bool matches(const char *input,size_t size)const{
        if(!enabled() || size!=length)return false;
        unsigned diff=0;
        for(size_t i=0;i<length;++i)diff|=value[i]^input[i];
        return diff==0;
    }
    const char *generate(){
        unsigned char bytes[length/2];
        esp_fill_random(bytes,sizeof bytes);
        const char digits[]="0123456789abcdef";
        char next[length+1]{};
        for(size_t i=0;i<sizeof bytes;i++){
            next[i*2]=digits[bytes[i]>>4];
            next[i*2+1]=digits[bytes[i]&15];
        }
        Preferences p;
        if(!p.begin("sys",false))return nullptr;
        bool ok=p.putBytes("notifyToken",next,length)==length;
        p.end();
        if(!ok)return nullptr;
        memcpy(value,next,sizeof value);
        return value;
    }
    bool revoke(){
        Preferences p;
        if(!p.begin("sys",false))return false;
        bool ok=!p.isKey("notifyToken") || p.remove("notifyToken");
        p.end();
        if(ok)memset(value,0,sizeof value);
        return ok;
    }
};
}

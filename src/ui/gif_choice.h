#pragma once
#include <Preferences.h>
namespace GifChoice {
constexpr uint32_t custom=0xffffffffu;
inline void save(size_t index,size_t builtins){
    Preferences prefs;
    if(!prefs.begin("sys",false))return;
    const uint32_t value=index==builtins?custom:uint32_t(index);
    if(!prefs.isKey("gifChoice") || prefs.getUInt("gifChoice")!=value)
        prefs.putUInt("gifChoice",value);
    prefs.end();
}
inline size_t restore(size_t builtins,bool hasUpload){
    Preferences prefs;
    uint32_t value=hasUpload?custom:0;
    if(prefs.begin("sys",true)){
        if(prefs.isKey("gifChoice"))value=prefs.getUInt("gifChoice",value);
        prefs.end();
    }
    if(value==custom && hasUpload)return builtins;
    return value<builtins?value:0;
}
}

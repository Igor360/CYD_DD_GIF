#pragma once
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cassert>
struct Preferences {
    static int value,writes;
    static bool available;
    bool readOnly=false;
    bool begin(const char *ns,bool read){assert(!strcmp(ns,"sys"));readOnly=read;return available;}
    bool isKey(const char *key){assert(!strcmp(key,"watchFace"));return writes>0;}
    int getInt(const char *,int fallback=0){return writes?value:fallback;}
    size_t putInt(const char *,int id){assert(!readOnly);value=id;++writes;return sizeof(int32_t);}
    void end(){}
};

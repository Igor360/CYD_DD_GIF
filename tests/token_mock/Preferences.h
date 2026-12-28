#pragma once
#include <string>
static std::string storage;
struct Preferences{
    bool begin(const char*,bool){return true;}
    bool isKey(const char*){return !storage.empty();}
    size_t getBytesLength(const char*){return storage.size();}
    size_t getBytes(const char*,char *out,size_t n){return storage.copy(out,n);}
    size_t putBytes(const char*,const char *in,size_t n){storage.assign(in,n);return n;}
    bool remove(const char*){storage.clear();return true;}
    void end(){}
};

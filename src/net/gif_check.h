#pragma once
#include <stddef.h>
#include <stdint.h>
#include <string.h>
namespace ClockFile {
constexpr size_t slot=32768, header=16, limit=slot-header;
inline bool valid(const uint8_t *p,size_t size) {
    if(size<14 || size>limit || (memcmp(p,"GIF89a",6) && memcmp(p,"GIF87a",6))) return false;
    // Arduino defines word(...) as makeWord(...), which would convert offsets directly.
    auto readGifLE16=[&](size_t i){return p[i]+256*p[i+1];};
    int w=readGifLE16(6),h=readGifLE16(8);
    if(!w || !h || w>320 || h>240) return false;
    auto palette=[](uint8_t flags){return flags&128 ? (6<<(flags&7)) : 0;};
    size_t pos=13+palette(p[10]);
    int frames=0;
    while(pos<size) {
        int marker=p[pos++];
        if(marker==0x3b) return frames>0 && pos==size;
        bool image=marker==0x2c;
        if(image) {
            if(pos+9>size) return false;
            int dx=readGifLE16(pos+4),dy=readGifLE16(pos+6);
            if(!dx || !dy || readGifLE16(pos)+dx>w || readGifLE16(pos+2)+dy>h) return false;
            if(!((p[10]|p[pos+8])&128)) return false;
            pos+=9+palette(p[pos+8]);
            if(pos>=size || p[pos]<2 || p[pos]>8) return false;
            ++pos;
            ++frames;
        } else if(marker==0x21) {
            if(pos>=size) return false;
            if(p[pos++]==0xf9 && (pos+6>size || p[pos]!=4 || p[pos+5])) return false;
        } else return false;
        if(image && (pos>=size || !p[pos])) return false;
        while(pos<size && p[pos]) pos+=1+p[pos];
        if(pos>=size) return false;
        ++pos;
    }
    return false;
}
}

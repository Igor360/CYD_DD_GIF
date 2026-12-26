#pragma once
#include <stdint.h>
namespace NoteLayout {
struct Cell { uint32_t cp; int x,y,icon; };
inline int glyph(uint32_t c){
    if(c>=32 && c<=126)return c-32;
    if(c>=0x400 && c<0x460)return 95+c-0x400;
    static const uint32_t extra[]={0x490,0x491,0x2019,0x2013,0x2014,0x2026,0xab,0xbb,0x20b4,0x20ac,0xb0};
    for(int i=0;i<11;i++)if(c==extra[i])return 191+i;
    return '?' - 32;
}
inline int layout(const char *text,Cell *cells){
    const uint8_t *p=(const uint8_t*)text;
    int n=0,icons=0;
    bool join=false;
    while(*p && n<120){
        uint32_t c=*p++;
        int more=c<128?0:c<224?1:c<240?2:3;
        if(more)c&=(1u<<(6-more))-1;
        while(more--){if((*p&192)!=128){c='?';break;}c=(c<<6)|(*p++&63);}
        if(c==0xfe0f || (c>=0x1f3fb&&c<=0x1f3ff))continue;
        if(c==0x200d){join=true;continue;}
        if(join){join=false;continue;}
        if(c>=0x1f1e6&&c<=0x1f1ff && n && cells[n-1].cp>=0x1f1e6 && cells[n-1].cp<=0x1f1ff){
            cells[n-1].cp=(cells[n-1].cp==0x1f1fa && c==0x1f1e6)?0x110000:0x110001;
            continue;
        }
        bool emoji=c>=0x1f000 || (c>=0x2600&&c<=0x27ff) || c==0x2b50;
        cells[n++]={c,0,0,emoji?icons++:-1};
    }
    int x=0,line=0;
    for(int i=0;i<n;i++){
        auto &cell=cells[i];
        if(cell.cp=='\n'){cell.cp=' ';x=0;++line;}
        if(i && cells[i-1].cp==' ' && cell.cp!=' '){
            int w=0;
            for(int j=i;j<n&&cells[j].cp!=' ';j++)w+=cells[j].icon>=0?18:12;
            if(w<=300 && x+w>300){x=0;++line;}
        }
        int width=cell.icon>=0?18:12;
        if(x+width>300){x=0;++line;}
        cell.x=x;cell.y=line;
        if(x||cell.cp!=' ')x+=width;
    }
    return n;
}
}

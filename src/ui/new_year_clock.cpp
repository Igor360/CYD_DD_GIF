#include <stdlib.h>
#include "new_year_palette.h"
#include "new_year_clock.h"
#include "display_output.h"
#include <math.h>
#include <stdio.h>
extern bool is12hFormat;
namespace NewYearClock {
namespace {
namespace NY=NewYearPalette;
constexpr uint16_t sky=NY::sky.key,gold=NY::year.key,ice=NY::date.key;
void label(const char *s,int y,int size,uint16_t color){
    tft.setTextColor(color,sky);
    tft.setTextSize(size);
    tft.drawString(s,160,y,1);
}
void sparkle(int x,int y,int r,uint16_t c){
    tft.drawFastHLine(x-r,y,2*r+1,c);
    tft.drawFastVLine(x,y-r,2*r+1,c);
}
void burst(int x,int y,int age,uint16_t color){
    if(age>=17)return;
    for(int i=0;i<16;++i){
        float angle=i*0.39269908f;
        float radius=(i%2?1.5f:2.f)*age;
        int a=x+int(radius*cosf(angle)),b=y+int(radius*sinf(angle))+age*age/24;
        sparkle(a,b,age<11?1:0,age<3?NY::flash.key:color);
    }
}
void pine(int x,int base,int height){
    for(int i=0;i<height;++i){
        int r=(i+2*(i%(height/3)))/4;
        tft.drawFastHLine(x-r,base-height+i,2*r+1,i%9==0?NY::bough.key:NY::tree.key);
    }
    sparkle(x,base-height,2,gold);
}
void cottage(int x,int base,int h,unsigned long tick){
    const int roof=base-h;
    tft.fillRect(x+5,roof-8,3,9,NY::snow.key);
    for(int n=0;n<3;++n){
        int rise=(tick/2+n*4)%12;
        tft.drawFastHLine(x+5+rise/3,roof-9-rise,2,ice);
    }
    tft.fillRect(x-11,roof,23,h,NY::snow.key);
    tft.fillRect(x-2,base-7,5,7,sky);
    for(int dx=-8;dx<=8;dx+=16){
        tft.fillRect(x+dx-2,roof+2,5,6,gold);
        tft.drawFastVLine(x+dx,roof+2,6,sky);
        tft.drawFastHLine(x+dx-2,roof+5,5,sky);
    }
    for(int i=0;i<=12;++i){
        tft.drawFastHLine(x-i,roof-12+i,2*i+1,NY::tree.key);
        tft.drawFastHLine(x-i-1,roof-12+i,3,NY::flash.key);
        tft.drawFastHLine(x+i-1,roof-12+i,3,NY::flash.key);
    }
}
void winterVillage(int bottom,unsigned long tick,bool party){
    if(!party){
        tft.fillCircle(70,25,11,ice);
        tft.fillCircle(75,21,10,sky);
    }
    for(int x=0;x<320;++x){
        int drift=3+abs(x%64-32)/6;
        tft.drawFastVLine(x,bottom-drift,drift,ice);
    }
    // Keep the roofs and smoke below the countdown when an event is visible.
    if(bottom>220){
        cottage(116,bottom-5,12,tick);
        cottage(202,bottom-5,14,tick+8);
        pine(147,bottom-4,25);
        pine(169,bottom-4,19);
    }
    for(int side=0;side<2;++side){
        cottage(side?276:43,bottom-4,11,tick+side*7);
        int cx=side?298:21;
        for(int row=0;row<3;++row){
            int r=4+row*4;
            for(int dx=-r;dx<=r;dx+=4){
                int y=bottom-36+row*15-abs(dx)/4;
                int phase=(tick/5+row+side+(dx+r)/4)%3;
                tft.fillCircle(cx+dx,y,1,phase==0?gold:phase==1?NY::sparks.key:ice);
            }
        }
    }
}
}
void draw(const tm &local,bool banner,unsigned long now,bool light,bool village){
    const int bottom=banner?210:239;
    const unsigned long tick=now/100;
    const bool party=local.tm_mon==0 && local.tm_mday==1;
    clearCanvas(sky);
    useNewYearPalette(light);
    tft.setFreeFont(nullptr);
    tft.setTextDatum(MC_DATUM);
    for(int i=0;i<103;++i){
        int x=3+(i*137+i*i*3)%314;
        int y=3+(i*53+tick*(1+i%3))%(bottom-6);
        if(x>47 && x<273 && y<198)continue;
        sparkle(x,y,i%6==0?1:0,i%3?NY::snow.key:ice);
    }
    for(int side=0;side<2;side++){
        int x=side?298:21;
        pine(x,bottom,49);
        pine(side?263:56,bottom,28);
        int age=(tick+side*12)%24;
        if(party)burst(side?279:40,39,age,side?NY::sparks.key:gold);
        else sparkle(side?279:40,37,age%8<4?5:3,gold);
    }
    if(village)winterVillage(bottom,tick,party);
    tft.drawFastHLine(0,bottom-1,320,ice);
    char line[48];
    snprintf(line,sizeof line,"%d",local.tm_year+1900+(party?0:1));
    label(line,34,5,gold);
    strftime(line,sizeof line,is12hFormat?"%I:%M:%S":"%H:%M:%S",&local);
    tft.setTextSize(1);
    tft.setTextColor(NY::clockInk.key,sky);
    tft.drawString(line,160,88,6);
    if(is12hFormat)tft.drawString(local.tm_hour<12?"AM":"PM",274,88,1);
    strftime(line,sizeof line,"%a %d %b",&local);
    label(line,123,2,ice);
    if(party){
        label("HAPPY NEW YEAR!",166,2,gold);
    }else{
        tm midnight{};
        midnight.tm_year=local.tm_year+1;
        midnight.tm_mday=1;
        midnight.tm_isdst=-1;
        tm current=local;
        time_t target=mktime(&midnight),stamp=mktime(&current);
        long remaining=long(difftime(target,stamp));
        label("UNTIL NEW YEAR",151,1,gold);
        snprintf(line,sizeof line,"%ldd %02ld:%02ld:%02ld",remaining/86400,
                 remaining/3600%24,remaining/60%60,remaining%60);
        label(line,175,2,gold);
    }
    tft.setTextSize(1);
}
}

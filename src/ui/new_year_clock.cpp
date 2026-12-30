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
}
void draw(const tm &local,bool banner,unsigned long now,bool light){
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

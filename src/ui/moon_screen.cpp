#include "outline.h"
#include "moon_screen.h"
#include "display_output.h"
#include "theme.h"
#include "../util/moon.h"
#include <time.h>
#include <math.h>

namespace {
void disc(int x,int y,int r,const MoonInfo &moon){
    tft.fillCircle(x,y,r,0x2129);
    for(int dy=1-r;dy<r;++dy){
        int half=int(sqrt(r*r-dy*dy));
        int width=int(round((2*half+1)*moon.lit));
        if(width)tft.drawFastHLine(moon.waxing?x+half-width+1:x-half,y+dy,width,0xff36);
    }
    tft.drawCircle(x,y,r,0x8410);
}
}

void drawMoonScreen(){
    const uint16_t bg=SettingsUI::base(),fg=SettingsUI::ink(),accent=fg==TFT_BLACK?0x021d:Outline::focus;
    clearCanvas(bg);
    tft.setTextDatum(MC_DATUM);
    tft.setFreeFont(nullptr);
    tft.setTextSize(1);
    auto text=[&](const char *s,int x,int y,uint16_t color){
        tft.setTextColor(color,bg);
        tft.drawString(s,x,y,2);
    };
    tft.drawFastHLine(8,200,304,0x8410);
    Outline::box(6,204,308,32,8,bg,true);
    text("< Back",160,220,fg);
    tm date{};
    if(!getLocalTime(&date,10)){
        text("Waiting for clock sync",160,100,fg);
        return;
    }
    char line[44];
    strftime(line,sizeof line,"Moon   /   %a %d %b %Y",&date);
    text(line,160,15,accent);
    tft.drawFastHLine(8,30,304,0x8410);
    date.tm_hour=12;
    for(int i=0;i<7;++i){
        MoonInfo moon=moonForDate(date.tm_year+1900,date.tm_mon+1,date.tm_mday);
        if(!i){
            disc(63,84,45,moon);
            text(moonName(moon.phase),214,53,fg);
            snprintf(line,sizeof line,"%.0f%% illuminated",moon.lit*100);
            text(line,214,82,accent);
            snprintf(line,sizeof line,"Age   %.1f days",moon.age);
            text(line,214,110,fg);
        }
        int x=25+i*45;
        disc(x,155,13,moon);
        strftime(line,sizeof line,"%a",&date);
        text(i?line:"Today",x,184,i?fg:accent);
        ++date.tm_mday;
        date.tm_isdst=-1;
        mktime(&date);
    }
}

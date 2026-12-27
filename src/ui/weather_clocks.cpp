#include "weather_clocks.h"
#include "forecast_art.h"
#include "../net/week_data.h"
#include <WiFi.h>
#include <ctype.h>
#include <stdio.h>

extern bool is12hFormat,initialWeatherFetched,weatherUnitF,weatherUnitMph,weatherUnitInHg;
extern float currentTemp;
extern int weatherCode;

namespace {
constexpr uint16_t navy=0x08a5,white=0xffff,ice=0xb73f,amber=0xfd64;
void text(const char *s,int x,int y,int font,uint16_t color,int scale=1){
    tft.setTextSize(scale);
    tft.setTextColor(color,navy);
    tft.drawString(s,x,y,font);
    tft.setTextSize(1);
}
void number(char *out,float v){
    if(isfinite(v))snprintf(out,12,"%.1f",v);
    else strcpy(out,"--");
}
float displayDegrees(float c){return weatherUnitF?c*1.8f+32.f:c;}
void temperature(const char *s,int x,int y,int font,int maxWidth,uint16_t color){
    const char *unit=weatherUnitF?"F":"C";
    int suffix=tft.textWidth(unit,4)+12;
    if(tft.textWidth(s,font)+suffix>maxWidth)font=4;
    int w=tft.textWidth(s,font);
    int left=x-(w+suffix)/2;
    text(s,left+w/2,y,font,color);
    text(unit,left+w+suffix/2+6,y,4,color);
    tft.drawCircle(left+w+5,y-9,3,color);
}
}

void drawWeatherClock(int face,const tm &local,bool eventVisible){
    clearCanvas(navy);
    tft.setFreeFont(nullptr);
    tft.setTextSize(1);
    tft.setTextDatum(MC_DATUM);
    char clock[16],date[32],value[12],rh[12],line[64];
    const char *period=local.tm_hour<12?"AM":"PM";
    strftime(clock,sizeof clock,face==1?(is12hFormat?"%I:%M:%S":"%H:%M:%S"):
                                     (is12hFormat?"%I:%M":"%H:%M"),&local);
    const char *digits=clock+(is12hFormat && *clock=='0'?1:0);
    const bool ok=initialWeatherFetched;
    number(value,ok?displayDegrees(currentTemp):NAN);
    if(ok && weekly.now.humidity<=100)snprintf(rh,sizeof rh,"%u%%",unsigned(weekly.now.humidity));
    else strcpy(rh,"--");
    if(face==1){
        text(digits,is12hFormat?141:160,48,6,ice);
        if(is12hFormat)text(period,291,53,2,ice);
        strftime(date,sizeof date,"%d/%m/%Y",&local);
        text(date,160,91,4,ice);
        temperature(value,160,137,6,290,amber);
        int y=eventVisible?187:195;
        char high[12],low[12];
        number(high,ok&&weekly.ready?displayDegrees(weekly.days[0].high):NAN);
        number(low,ok&&weekly.ready?displayDegrees(weekly.days[0].low):NAN);
        temperature(high,83,y,4,144,0xff46);
        text("/",160,y,4,0xd29f);
        temperature(low,237,y,4,144,0x45bf);
    }else if(face==2){
        int center=is12hFormat?134:160;
        text(digits,center,48,8,white);
        if(is12hFormat)text(period,center+tft.textWidth(digits,8)/2+28,65,4,white);
        strftime(date,sizeof date,"%a %d %b",&local);
        for(char *p=date;*p;++p)*p=toupper((unsigned char)*p);
        text(date,160,108,4,ice);
        tft.drawFastHLine(10,130,300,0x32cb);
        tft.drawFastVLine(160,142,eventVisible?60:80,0x32cb);
        text("TEMP",80,149,2,ice);
        text("HUMIDITY",240,149,2,ice);
        int y=eventVisible?183:194;
        temperature(value,80,y,6,148,white);
        if(ok && weekly.now.humidity<=100){
            snprintf(rh,sizeof rh,"%u",unsigned(weekly.now.humidity));
            text(rh,226,y,6,white);
            text("%",226+tft.textWidth(rh,6)/2+15,y,4,white);
        }else text("--",240,y,4,white);
    }else{
        tft.setTextDatum(ML_DATUM);
        text(digits,10,29,1,white,6);
        if(is12hFormat)text(period,202,33,1,ice,2);
        strftime(date,sizeof date,"%a %d %b %Y",&local);
        text(date,10,65,1,ice,2);
        text(ok?ForecastArt::description(weatherCode):"Weather unavailable",10,89,1,white,2);
        char unit=weatherUnitF?'F':'C';
        snprintf(line,sizeof line,"Temp %s %c   RH %s",value,unit,rh);
        text(line,10,108,1,white,2);
        number(value,ok?displayDegrees(weekly.now.feels):NAN);
        snprintf(line,sizeof line,"Feels %s %c",value,unit);
        text(line,10,127,1,white,2);
        number(value,ok?weekly.now.wind*(weatherUnitMph?0.621371f:1.f):NAN);
        snprintf(line,sizeof line,"Wind %s %s",value,weatherUnitMph?"mph":"km/h");
        text(line,10,146,1,white,2);
        number(value,ok?weekly.rainMm:NAN);
        snprintf(line,sizeof line,"Rain %s mm",value);
        text(line,10,165,1,white,2);
        number(value,ok?weekly.pressureHpa*(weatherUnitInHg?0.02953f:1.f):NAN);
        snprintf(line,sizeof line,"Pressure %s %s",value,weatherUnitInHg?"inHg":"hPa");
        text(line,10,184,1,white,2);
        char stamp[20]="No weather time";
        if(ok&&weekly.ready&&weekly.nowHour>=0)
            snprintf(stamp,sizeof stamp,"Weather %02d:%02d",weekly.nowHour,weekly.nowMinute);
        String ip=WiFi.status()==WL_CONNECTED?WiFi.localIP().toString():String("Offline");
        snprintf(line,sizeof line,"%s  /  %s",stamp,ip.c_str());
        text(line,10,eventVisible?202:221,1,ice);
        tft.setTextDatum(MC_DATUM);
    }
}

#include "modern_clock.h"
#include "forecast_art.h"
#include "../net/week_data.h"
#include <stdio.h>
extern bool is12hFormat,initialWeatherFetched,weatherUnitF,weatherUnitMph;
extern int weatherCode;
extern float currentTemp;
extern String weatherCity;
namespace ModernClock {
namespace {
constexpr uint16_t bg=0x0843,card=0x1929,today=0x19ce,white=0xffff,
                   sky=0x77df,soft=0xb61e,amber=0xff29;
void text(const char *s,int x,int y,uint16_t color,uint16_t paper,int font=2){
    tft.setTextColor(color,paper);
    tft.drawString(s,x,y,font);
}
int stride(bool banner){return banner?49:57;}
int start(bool banner){return banner?114:126;}
}
int dayAt(int face,int x,int y,bool banner){
    if(!initialWeatherFetched || !weekly.ready || !active(face))return -1;
    if(face==planner){
        if(x<200 || y<62 || y>=62+3*stride(banner))return -1;
        return (y-62)/stride(banner);
    }
    if(y<start(banner)||y>=(banner?209:235))return -1;
    return x<107?0:x<213?1:2;
}
void draw(int face,const tm &local,bool banner){
    clearCanvas(bg);
    tft.setFreeFont(nullptr);
    tft.setTextDatum(MC_DATUM);
    tft.setTextSize(1);
    char buf[48];
    const bool calendar=face==planner;
    const char unit=weatherUnitF?'F':'C';
    strftime(buf,sizeof buf,is12hFormat?"%I:%M":"%H:%M",&local);
    text(buf,76,32,white,bg,6);
    strftime(buf,sizeof buf,"%S",&local);
    text(buf,162,is12hFormat?21:31,sky,bg,4);
    if(is12hFormat)text(local.tm_hour<12?"AM":"PM",162,43,soft,bg);
    strftime(buf,sizeof buf,calendar?"%b %Y":"%a %d %b",&local);
    text(buf,254,15,soft,bg);
    if(initialWeatherFetched){
        ForecastArt::icon(weatherCode,weekly.now.daylight==0,201,29,1,bg,false);
        snprintf(buf,sizeof buf,"%d %c",ForecastArt::temperature(currentTemp,weatherUnitF),unit);
        text(buf,268,41,amber,bg,4);
    }else text("No weather",254,40,sky,bg);
    if(calendar){
        const MonthGrid::Month month{local.tm_year+1900,local.tm_mon+1};
        int first=month.firstColumn(),days=month.length();
        int step=(banner?120:144)/((first+days+6)/7);
        tft.fillRoundRect(5,62,191,3*stride(banner)-4,10,card);
        const char *names[]={"Mo","Tu","We","Th","Fr","Sa","Su"};
        for(int i=0;i<7;i++)text(names[i],22+26*i,75,soft,card);
        for(int d=1;d<=days;d++){
            int n=first+d-1,x=22+n%7*26,y=86+n/7*step+step/2;
            bool mark=d==local.tm_mday;
            if(mark)tft.fillRoundRect(x-12,y-10,24,20,6,amber);
            snprintf(buf,sizeof buf,"%d",d);
            text(buf,x,y,mark?bg:(n%7>=5?sky:white),mark?amber:card);
        }
    }else{
        tft.fillRoundRect(5,61,310,start(banner)-56-10,10,card);
        int y=(61+start(banner)-5)/2;
        String city=weatherCity;
        while(city.length()&&tft.textWidth(city,2)>104)city.remove(city.length()-1);
        text(city.c_str(),63,y-10,white,card);
        text(initialWeatherFetched?ForecastArt::brief(weatherCode):"--",63,y+10,sky,card);
        text("Humidity",165,y-10,soft,card);
        text("Wind",263,y-10,soft,card);
        if(initialWeatherFetched&&weekly.now.humidity<=100)snprintf(buf,sizeof buf,"%u%%",unsigned(weekly.now.humidity));
        else strcpy(buf,"--");
        text(buf,165,y+10,white,card);
        if(initialWeatherFetched&&isfinite(weekly.now.wind))
            snprintf(buf,sizeof buf,"%d %s",int(lroundf(weekly.now.wind*(weatherUnitMph?0.621371f:1.f))),weatherUnitMph?"mph":"km/h");
        else strcpy(buf,"--");
        text(buf,263,y+10,white,card);
    }
    if(!weekly.ready || !initialWeatherFetched){
        text("No forecast",calendar?257:160,154,soft,bg);
        return;
    }
    for(int i=0;i<3;i++){
        const auto &d=weekly.days[i];
        const uint16_t paper=i?card:today;
        int x=calendar?258:55+105*i,y=calendar?62+i*stride(banner):start(banner);
        int height=calendar?stride(banner)-4:(banner?95:109);
        tft.fillRoundRect(x-(calendar?57:50),y,calendar?114:100,height,10,paper);
        const char *day=i?ForecastArt::weekday(d.date):"Today";
        int mid=y+height/2;
        text(day,x-15,calendar?mid-10:y+15,white,paper);
        ForecastArt::icon(d.code,false,x+14,(calendar?mid-10:y+15)-10,1,paper,false);
        snprintf(buf,sizeof buf,"%d / %d %c",ForecastArt::temperature(d.high,weatherUnitF),
                 ForecastArt::temperature(d.low,weatherUnitF),unit);
        text(buf,x,calendar?mid+10:mid+9,amber,paper);
        if(!calendar){
            text(ForecastArt::brief(d.code),x,mid-11,white,paper);
            int peak=-1;
            for(int h=0;h<24;h++)if(d.available[h]&&d.rain[h]<=100&&d.rain[h]>peak)peak=d.rain[h];
            if(peak>=0)snprintf(buf,sizeof buf,"Precip. %d%%",peak);
            text(peak>=0?buf:"Precip. --",x,y+height-15,sky,paper);
        }
    }
}
}

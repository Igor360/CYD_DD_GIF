#include "matrix_clock.h"
#include "display_output.h"
#include <ctype.h>
#include <stdio.h>
#include "forecast_art.h"
#include "../net/week_data.h"
extern bool initialWeatherFetched,weatherUnitF;
extern float currentTemp;
extern int weatherCode;
extern String weatherCity;

extern bool is12hFormat;
namespace MatrixClock {
namespace {
constexpr uint16_t mint=0xaff6,green=0x07ee,dim=0x02c5;
constexpr char alphabet[]="01010123456789ABCDEF<>/+=:*#$%";
uint32_t mixBits(uint32_t n){
    n^=n>>16;
    n*=0x7feb352dU;
    n^=n>>15;
    return n;
}
void label(const char *s,int x,int y,int scale,uint16_t color){
    tft.setTextSize(scale);
    tft.setTextColor(color,0);
    tft.drawString(s,x,y,1);
}
}
static void background(bool eventVisible,unsigned long now,bool forecast,bool combined=false){
    clearCanvas(0);
    tft.setFreeFont(nullptr);
    tft.setTextDatum(MC_DATUM);
    const int cy=eventVisible?105:120;
    const int bottom=eventVisible?211:240;
    const unsigned long frame=now/interval;
    constexpr uint16_t fade[]={0xcff9,0x07f1,0x06ed,0x05e9,0x0508,0x0406,0x0304,0x0243,0x0182,0x0101};
    for(int col=0;col<40;++col){
        uint32_t seed=mixBits(col+73);
        int x=4+col*8;
        int period=14+seed%10;
        int length=5+(seed>>8)%6;
        int head=(frame/(1+(seed>>16)%3)+seed%period)%period;
        for(int row=0;row<bottom/10;++row){
            int y=5+10*row;
            if(combined){
                if(x>8 && x<312 && y<210)continue;
            }else if(forecast){
                if(y>=125 && y<=205)continue;
                if(y<125 && x>28 && x<292)continue;
            }else if(x>23&&x<297&&y>cy-59&&y<cy+59)continue;
            int age=(head+period-row%period)%period;
            if(age>=length)continue;
            uint32_t symbol=mixBits(seed+row*131+frame/5);
            char glyph[]={alphabet[symbol%(sizeof alphabet-1)],0};
            label(glyph,x,y,1,fade[age*10/length]);
        }
    }
}
void draw(const tm &local,bool eventVisible,unsigned long now){
    background(eventVisible,now,false);
    const int cy=eventVisible?105:120;
    char digits[12],date[24];
    strftime(digits,sizeof digits,is12hFormat?"%I:%M:%S":"%H:%M:%S",&local);
    strftime(date,sizeof date,"%a %d %b %Y",&local);
    for(char *p=date;*p;++p)*p=toupper((unsigned char)*p);
    label(digits,160,cy-9,5,mint);
    label(date,160,cy+32,2,green);
    if(is12hFormat)label(local.tm_hour<12?"AM":"PM",160,cy-44,1,mint);
    for(int i=0;i<60;++i){
        int x=41+i*4;
        tft.drawFastHLine(x,cy+51,3,i<=local.tm_sec?green:dim);
        tft.drawFastHLine(x,cy+52,3,i<=local.tm_sec?green:dim);
    }
    tft.setTextSize(1);
}
static int peakChance(const WeatherDay &d){
    int peak=-1;
    for(int h=0;h<24;++h)
        if(d.available[h] && d.rain[h]<=100 && d.rain[h]>peak)peak=d.rain[h];
    return peak;
}
int forecastDay(int x,int y){
    if(!weekly.ready || !initialWeatherFetched || y<126 || y>=209)return -1;
    return x<108?0:x<212?1:2;
}
void drawForecast(const tm &local,bool eventVisible,unsigned long now){
    background(eventVisible,now,true);
    char line[48];
    auto caption=[](const char *s,int x,int y,uint16_t color){
        tft.setTextSize(1);
        tft.setTextColor(color,0);
        tft.drawString(s,x,y,2);
    };
    strftime(line,sizeof line,"%a %d %b",&local);
    caption(line,78,13,mint);
    String city=weatherCity;
    while(city.length() && tft.textWidth(city,2)>126)city.remove(city.length()-1);
    tft.setTextColor(green,0);
    tft.drawString(city,220,13,2);
    strftime(line,sizeof line,is12hFormat?"%I:%M":"%H:%M",&local);
    label(line,127,51,6,mint);
    strftime(line,sizeof line,":%S",&local);
    label(line,245,is12hFormat?46:54,3,green);
    if(is12hFormat)label(local.tm_hour<12?"AM":"PM",249,65,1,mint);
    tft.setTextSize(1);
    tft.drawFastHLine(36,78,248,dim);
    if(!initialWeatherFetched){
        caption("Waiting for weather",160,104,mint);
        return;
    }
    const char unit=weatherUnitF?'F':'C';
    ForecastArt::icon(weatherCode,weekly.now.daylight==0,38,91,1,0,false);
    snprintf(line,sizeof line,"%d %c",ForecastArt::temperature(currentTemp,weatherUnitF),unit);
    label(line,99,102,2,green);
    caption(ForecastArt::brief(weatherCode),174,101,mint);
    if(weekly.now.humidity<=100){
        snprintf(line,sizeof line,"RH %u%%",unsigned(weekly.now.humidity));
        caption(line,252,101,green);
    }
    if(!weekly.ready){
        caption("Forecast unavailable",160,165,mint);
        return;
    }
    for(int i=0;i<3;++i){
        const auto &d=weekly.days[i];
        int x=56+i*104;
        tft.drawRoundRect(x-49,126,98,82,8,i?dim:green);
        caption(i?ForecastArt::weekday(d.date):"Today",x-14,142,i?mint:green);
        ForecastArt::icon(d.code,false,x+14,131,1,0,false);
        snprintf(line,sizeof line,"%d / %d %c",ForecastArt::temperature(d.high,weatherUnitF),
                 ForecastArt::temperature(d.low,weatherUnitF),unit);
        caption(line,x,165,mint);
        int peak=peakChance(d);
        if(peak>=0)snprintf(line,sizeof line,"Precip. %d%%",peak);
        caption(peak>=0?line:"Precip. --",x,189,green);
    }
}
constexpr int cardTop=55,cardHeight=51,cardLeft=202;
int combinedDay(int x,int y){
    if(!initialWeatherFetched || !weekly.ready || x<cardLeft || x>=312 ||
       y<cardTop || y>=cardTop+3*cardHeight)return -1;
    return (y-cardTop)/cardHeight;
}
void drawCombined(const tm &local,bool eventVisible,unsigned long now){
    background(eventVisible,now,false,true);
    char buf[40];
    const char unit=weatherUnitF?'F':'C';
    auto text=[](const char *s,int x,int y,uint16_t color,uint16_t bg=0){
        tft.setTextSize(1);
        tft.setTextColor(color,bg);
        tft.drawString(s,x,y,2);
    };
    strftime(buf,sizeof buf,is12hFormat?"%I:%M:%S":"%H:%M:%S",&local);
    label(buf,94,24,3,mint);
    if(is12hFormat)label(local.tm_hour<12?"AM":"PM",181,28,1,green);
    tft.setTextSize(1);
    if(initialWeatherFetched){
        ForecastArt::icon(weatherCode,weekly.now.daylight==0,207,5,1,0,false);
        snprintf(buf,sizeof buf,"%d %c",ForecastArt::temperature(currentTemp,weatherUnitF),unit);
        text(buf,265,15,mint);
        text(ForecastArt::brief(weatherCode),255,36,green);
    }else text("No weather",255,25,green);
    tft.drawFastHLine(14,49,292,dim);
    strftime(buf,sizeof buf,"%B %Y",&local);
    text(buf,104,63,mint);
    const MonthGrid::Month month{local.tm_year+1900,local.tm_mon+1};
    const int first=month.firstColumn(),days=month.length();
    const int step=120/((first+days+6)/7);
    const char *names[]={"Mo","Tu","We","Th","Fr","Sa","Su"};
    for(int i=0;i<7;++i)text(names[i],26+i*26,80,green);
    for(int day=1;day<=days;++day){
        int cell=first+day-1,x=26+cell%7*26,y=89+cell/7*step+step/2;
        bool today=day==local.tm_mday;
        if(today)tft.fillRoundRect(x-12,y-9,24,18,4,green);
        snprintf(buf,sizeof buf,"%d",day);
        text(buf,x,y,today?0:(cell%7>=5?green:mint),today?green:0);
    }
    if(!weekly.ready || !initialWeatherFetched){
        text("No forecast",255,130,mint);
        return;
    }
    for(int i=0;i<3;++i){
        const auto &day=weekly.days[i];
        int y=cardTop+i*cardHeight;
        tft.drawRoundRect(cardLeft,y,106,49,6,i?dim:green);
        ForecastArt::icon(day.code,false,207,y+3,1,0,false);
        int chance=peakChance(day);
        const char *name=i?ForecastArt::weekday(day.date):"Today";
        if(chance>=0)snprintf(buf,sizeof buf,"%s %d%%",name,chance);
        text(chance>=0?buf:name,266,y+13,green);
        snprintf(buf,sizeof buf,"%d / %d %c",ForecastArt::temperature(day.high,weatherUnitF),
                 ForecastArt::temperature(day.low,weatherUnitF),unit);
        text(buf,255,y+35,mint);
    }
}
}

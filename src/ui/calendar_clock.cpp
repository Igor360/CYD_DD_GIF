#include "calendar_clock.h"
#include "weather_display.h"
#include "../net/week_data.h"
extern bool initialWeatherFetched,weatherUnitF;
extern float currentTemp;
extern int weatherCode;
#include "display_output.h"
#include <stdio.h>
extern bool is12hFormat;
namespace CalendarClock {
static void render(const tm &local,bool banner,bool weather,bool matrix,unsigned long now){
    const uint16_t navy=matrix?0:0x08a5,white=matrix?0xaff6:0xffff;
    const uint16_t blue=matrix?0x07ee:0x86ff,muted=matrix?0x5e93:0xaddb;
    clearCanvas(navy);
    tft.setFreeFont(nullptr);
    tft.setTextDatum(MC_DATUM);
    auto label=[](const char *s,int x,int y,int scale,uint16_t ink,uint16_t paper){
        tft.setTextSize(scale);
        tft.setTextColor(ink,paper);
        tft.drawString(s,x,y,1);
    };
    char line[24];
    if(matrix){
        const unsigned long frame=now/100;
        const char glyphs[]="0123456789ABCDEF";
        constexpr uint16_t fade[]={0xcff9,0x07ee,0x05ca,0x0406,0x0304,0x01a2,0x0101};
        for(int col=0;col<40;++col){
            int x=4+col*8;
            int head=(frame/(1+col%3)+col*col*7+col*5)%17;
            for(int row=0;row<(banner?21:24);++row){
                int y=row*10+5;
                if(x>16 && x<304 && (y>59 || (x>51 && x<269)))continue;
                int age=(head+34-row)%17;
                if(age>=7)continue;
                char symbol[]={glyphs[(col*11+row*7+frame/4)%16],0};
                label(symbol,x,y,1,fade[age],0);
            }
        }
        strftime(line,sizeof line,is12hFormat?"%I:%M:%S":"%H:%M:%S",&local);
        label(line,160,21,4,white,0);
        strftime(line,sizeof line,is12hFormat?"%a %d %b %Y %p":"%a %d %b %Y",&local);
        label(line,160,49,2,blue,0);
    }else if(weather){
        strftime(line,sizeof line,is12hFormat?"%I:%M":"%H:%M",&local);
        label(line,69,22,4,white,navy);
        strftime(line,sizeof line,":%S",&local);
        label(line,153,25,3,blue,navy);
        strftime(line,sizeof line,is12hFormat?"%d %b %Y %p":"%a %d %b %Y",&local);
        label(line,96,49,2,muted,navy);
        tft.drawFastVLine(191,6,50,0x324b);
        if(initialWeatherFetched){
            snprintf(line,sizeof line,"%d %c",ForecastArt::temperature(currentTemp,weatherUnitF),weatherUnitF?'F':'C');
            label(line,256,15,3,0xff47,navy);
            int degreeX=256+9*int(strlen(line))-28;
            tft.drawCircle(degreeX,9,3,0xff47);
            label(ForecastArt::brief(weatherCode),256,37,2,white,navy);
            if(weekly.now.humidity<=100){
                snprintf(line,sizeof line,"Humidity %u%%",unsigned(weekly.now.humidity));
                label(line,256,53,1,blue,navy);
            }
        }else{
            label("--",256,20,3,muted,navy);
            label("Weather unavailable",256,43,1,muted,navy);
        }
    }else{
        strftime(line,sizeof line,is12hFormat?"%I:%M":"%H:%M",&local);
        label(line,100,32,6,white,navy);
        if(is12hFormat)label(local.tm_hour<12?"AM":"PM",195,45,1,blue,navy);
        strftime(line,sizeof line,"%a %d",&local);
        label(line,259,21,2,white,navy);
        strftime(line,sizeof line,"%b %Y",&local);
        label(line,259,44,2,blue,navy);
    }
    tft.drawFastHLine(matrix?20:8,61,matrix?280:304,matrix?0x0345:0x324b);
    const int pitch=matrix?40:44;
    const int start=160-3*pitch;
    static const char *names[]={"Mo","Tu","We","Th","Fr","Sa","Su"};
    for(int col=0;col<7;++col)
        label(names[col],start+pitch*col,76,2,col>=5?blue:muted,navy);
    const MonthGrid::Month month{local.tm_year+1900,local.tm_mon+1};
    const int first=month.firstColumn(),days=month.length();
    const int rows=(first+days+6)/7;
    const int step=((banner?210:238)-89)/rows;
    for(int day=1;day<=days;++day){
        int cell=first+day-1,col=cell%7;
        int x=start+pitch*col,y=89+(cell/7)*step+step/2;
        bool today=day==local.tm_mday;
        if(today)tft.fillRoundRect(x-18,y-10,36,20,5,blue);
        snprintf(line,sizeof line,"%d",day);
        label(line,x,y,2,today?navy:(col>=5?blue:white),today?blue:navy);
    }
    tft.setTextSize(1);
}
void draw(const tm &local,bool banner,bool weather){
    render(local,banner,weather,false,0);
}
void drawMatrix(const tm &local,bool banner,unsigned long now){
    render(local,banner,false,true,now);
}
}

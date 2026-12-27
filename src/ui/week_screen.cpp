#include "week_screen.h"
#include "display_output.h"
#include "theme.h"
#include "forecast_art.h"
#include "../net/weather_api.h"
#include "../net/week_data.h"
#include "calendar_math.h"
#include <time.h>
extern bool weatherUnitMph,weatherUnitF,initialWeatherFetched;
extern String weatherCity;
extern int weatherCode;
extern float currentTemp;
namespace {
bool details=false;
int selected=-1,hour=12;
int displayTemperature(float c){return ForecastArt::temperature(c,weatherUnitF);}
void draw(){
    const uint16_t bg=getBgColor(),fg=getTextColor();
    const bool light=bg==TFT_WHITE || fg==TFT_BLACK;
    const uint16_t accent=light?0x032a:0x4f39,blue=light?0x021d:0x55bf,grid=light?0xbdf7:0x4228;
    clearCanvas(bg);
    tft.setFreeFont(nullptr);tft.setTextSize(1);tft.setTextDatum(MC_DATUM);
    auto label=[&](String text,int x,int y,uint16_t c){
        tft.setTextColor(c,bg);tft.drawString(text,x,y,2);
    };
    const char *unit=weatherUnitF?"F":"C";
    if(!weekly.ready || !initialWeatherFetched){
        label("Forecast unavailable",160,94,fg);
        label("Check WiFi and city settings",160,122,fg);
        label("Back",160,218,accent);return;
    }
    if(selected<0){
        String name=weatherCity;
        while(name.length()&&tft.textWidth(name,2)>131)name.remove(name.length()-1);
        label(name,74,13,accent);label("Low",191,13,fg);label(String("High ")+unit,237,13,fg);
        label("Precip.",292,13,blue);
        for(int i=0;i<7;i++){
            auto &d=weekly.days[i];
            int y=38+i*25;
            tft.drawFastHLine(6,y-12,308,grid);
            label(String(ForecastArt::weekday(d.date))+" "+atoi(d.date+8),33,y,i?fg:accent);
            ForecastArt::icon(d.code,false,65,y-10,1,bg,light);
            label(ForecastArt::brief(d.code),126,y,fg);
            label(String(displayTemperature(d.low)),191,y,blue);label(String(displayTemperature(d.high)),237,y,accent);
            int peak=-1;
            for(int h=0;h<24;h++)if(d.available[h]&&d.rain[h]<=100&&d.rain[h]>peak)peak=d.rain[h];
            label(peak<0?String("--"):String(peak)+"%",292,y,blue);
        }
        tft.drawFastHLine(6,201,308,grid);
        label("Back",35,220,accent);
        ForecastArt::icon(weatherCode,false,78,210,1,bg,light);
        String nowText=String("Now  ")+displayTemperature(currentTemp)+" "+unit+"  "+ForecastArt::brief(weatherCode);
        label(nowText,204,220,accent);
        return;
    }
    auto &d=weekly.days[selected];
    const auto &info=d.detail[hour];
    if(details){
        char stamp[28];
        snprintf(stamp,sizeof stamp,"%s    %02d:00",d.date,hour);
        label(stamp,160,14,fg);
        tft.drawFastHLine(9,28,302,grid);
        ForecastArt::icon(info.code,info.daylight==0,17,34,4,bg,light);
        tft.setTextColor(accent,bg);
        String value=d.available[hour]?String(displayTemperature(d.temp[hour]))+" "+unit:String("--");
        tft.drawString(value,205,52,4);
        label(ForecastArt::description(info.code),205,78,fg);
        char buf[40];
        if(isfinite(info.feels))snprintf(buf,sizeof buf,"Feels like %d %s",displayTemperature(info.feels),unit);
        else strcpy(buf,"Feels like --");
        label(buf,205,100,accent);
        tft.drawFastHLine(9,115,302,grid);
        tft.drawFastVLine(107,121,45,grid);tft.drawFastVLine(212,121,45,grid);
        label("Precip.",53,130,blue);label("Humidity",160,130,blue);label("Wind",266,130,blue);
        label(d.available[hour]&&d.rain[hour]<=100?String(int(d.rain[hour]))+"%":String("--"),53,153,fg);
        label(info.humidity<=100?String(int(info.humidity))+"%":String("--"),160,153,fg);
        if(isfinite(info.wind))snprintf(buf,sizeof buf,"%d %s",int(lroundf(info.wind*(weatherUnitMph?0.621371f:1.f))),weatherUnitMph?"mph":"km/h");
        else strcpy(buf,"--");
        label(buf,266,153,fg);
        label(String("Sunrise ")+d.sunrise,80,185,accent);
        label(String("Sunset ")+d.sunset,240,185,accent);
        tft.drawFastHLine(8,201,304,grid);
        label("Graph",52,221,fg);
        label("-1 hour",160,221,selected||hour?accent:grid);
        label("+1 hour",268,221,selected<6||hour<23?accent:grid);
        return;
    }
    label(d.date,54,14,fg);
    ForecastArt::icon(d.code,false,112,4,1,bg,light);
    label(ForecastArt::brief(d.code),170,14,accent);
    label(String(displayTemperature(d.low))+" / "+displayTemperature(d.high)+" "+unit,261,14,fg);
    int lo=displayTemperature(d.low),hi=displayTemperature(d.high);
    for(int h=0;h<24;h++)if(d.available[h]){
        int v=displayTemperature(d.temp[h]);if(v<lo)lo=v;if(v>hi)hi=v;
    }
    if(lo==hi){--lo;++hi;}
    for(int i=0;i<3;i++){
        int y=44+i*52;
        tft.drawFastHLine(38,y,272,grid);
        label(String(hi-(hi-lo)*i/2),17,y,fg);
    }
    int prev=-1;
    tft.drawFastVLine(44+hour*11,36,113,grid);
    for(int h=0;h<24;h++){
        int x=44+11*h;
        if(h%6==0 || h==23)label(String(h),x,161,fg);
        if(!d.available[h]){prev=-1;continue;}
        int y=148-(displayTemperature(d.temp[h])-lo)*104/(hi-lo);
        if(d.rain[h]>=3 && d.rain[h]<=100)tft.fillRect(x-3,148-d.rain[h]*36/100,7,d.rain[h]*36/100,blue);
        if(prev>=0)tft.drawLine(x-11,prev,x,y,accent);
        tft.fillCircle(x,y,h==hour?4:2,h==hour?fg:accent);
        prev=y;
    }
    char time[10];snprintf(time,sizeof time,"%02d:00",hour);
    label(time,31,185,fg);
    ForecastArt::icon(info.code,info.daylight==0,61,175,1,bg,light);
    label(d.available[hour]?String(displayTemperature(d.temp[hour]))+" "+unit:String("--"),114,185,accent);
    label(d.available[hour]&&d.rain[hour]<=100?String(int(d.rain[hour]))+"%":String("--"),179,185,blue);
    tft.drawRoundRect(213,172,101,27,6,accent);
    label("Details >",263,185,accent);
    tft.drawFastHLine(8,201,304,grid);
    label("Week",52,221,fg);label("Previous",160,221,selected?accent:grid);
    label("Next",268,221,selected<6?accent:grid);
}
}
void openWeek(){details=false;selected=-1;draw();}
bool touchWeek(int x,int y){
    if(!weekly.ready || !initialWeatherFetched)return true;
    if(selected<0){
        if(y>=201)return true;
        if(y<26)return false;
        selected=(y-26)/25;hour=12;
    }else if(details){
        if(y<201)return false;
        if(x<106)details=false;
        else{
            int slot=selected*24+hour+(x<213?-1:1);
            if(slot>=0&&slot<168){selected=slot/24;hour=slot%24;}
        }
    }else if(y>=201){
        if(x<106)selected=-1;
        else if(x<213){if(selected>0)--selected;}
        else if(selected<6)++selected;
    }else if(y>=172){details=true;
    }else if(y>=32){
        hour=x<44?0:(x-44+5)/11;
        if(hour>23)hour=23;
    }
    draw();return false;
}

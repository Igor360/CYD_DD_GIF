#include "outline.h"
#include "week_screen.h"
#include "display_output.h"
#include "theme.h"
#include "ui_palette.h"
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
constexpr int nowLeft=70;
bool icons=false,details=false,showingNow=false,hourlyList=false;
constexpr int listTop=57,rowHeight=24,pageHours=6;
static_assert(listTop+rowHeight*pageHours==201,"List must end at footer");
enum class Metric { Temperature, Humidity, Precipitation, Wind };
Metric metric=Metric::Temperature;
bool showPrecip=true;
constexpr int chartStart=44, hourStep=10;
int hourX(int h){return chartStart+h*hourStep;}
int selected=-1,hour=12;
int displayWind(float speed){return int(lroundf(speed*(weatherUnitMph?0.621371f:1.f)));}
int displayTemperature(float c){return ForecastArt::temperature(c,weatherUnitF);}
// Match the displayed category, including snow showers and steady snow.
int matchingHour(int day){
    const auto &d=weekly.days[day];
    const int start=day==0 && weekly.nowHour>=0?weekly.nowHour:0;
    for(int i=0;i<24;i++){
        int h=(start+i)%24;
        if(d.available[h] && d.detail[h].code>=0 &&
           !strcmp(ForecastArt::brief(d.code),ForecastArt::brief(d.detail[h].code)))return h;
    }
    return -1;
}
int focusHour(int day){
    int match=matchingHour(day);
    if(match>=0)return match;
    return day==0 && weekly.nowHour>=0?weekly.nowHour:12;
}
void draw(){
    const uint16_t bg=SettingsUI::base(),fg=SettingsUI::ink(),card=SettingsUI::panelColor();
    const bool light=SettingsUI::light();
    const uint16_t accent=SettingsUI::accent(),blue=light?0x021d:0x55bf,grid=light?0xbdf7:Outline::line;
    clearCanvas(bg);
    tft.setFreeFont(nullptr);tft.setTextSize(1);tft.setTextDatum(MC_DATUM);
    uint16_t paper=bg;
    auto label=[&](String text,int x,int y,uint16_t c){
        tft.setTextColor(c,paper);tft.drawString(text,x,y,2);
    };
    auto footerButton=[&](int center,int width,const char *title,bool enabled){
        const uint16_t color=enabled?fg:(light?0x736e:0x8410);
        Outline::box(center-width/2,205,width,31,8,card);
        tft.setTextColor(color,card);
        tft.drawString(title,center,221,2);
    };
    const char *unit=weatherUnitF?"F":"C";
    if(!weekly.ready || !initialWeatherFetched){
        label("Forecast unavailable",160,94,fg);
        label("Check WiFi and city settings",160,122,fg);
        footerButton(160,140,"Back",true);return;
    }
    if(selected<0){
        String name=weatherCity;
        while(name.length() && tft.textWidth(name,2)>86)name.remove(name.length()-1);
        label(name,46,13,accent);label("Daily",126,13,fg);label("Low",191,13,fg);label(String("High ")+unit,237,13,fg);
        label("Precip.",292,13,blue);
        paper=card;
        for(int i=0;i<7;i++){
            auto &d=weekly.days[i];
            int y=38+i*25;
            Outline::box(3,y-11,314,23,6,card);
            label(String(ForecastArt::weekday(d.date))+" "+atoi(d.date+8),33,y,i?fg:accent);
            ForecastArt::icon(d.code,false,65,y-10,1,card,light);
            label(ForecastArt::brief(d.code),126,y,fg);
            label(String(displayTemperature(d.low)),191,y,blue);label(String(displayTemperature(d.high)),237,y,accent);
            int peak=-1;
            for(int h=0;h<24;h++)if(d.available[h]&&d.rain[h]<=100&&d.rain[h]>peak)peak=d.rain[h];
            label(peak<0?String("--"):String(peak)+"%",292,y,blue);
        }
        tft.drawFastHLine(6,201,308,grid);
        footerButton(35,62,"Back",true);
        Outline::box(nowLeft,202,246,37,8,card);
        ForecastArt::icon(weatherCode,weekly.now.daylight==0,78,210,1,card,light);
        String nowText=String("Now  ")+displayTemperature(currentTemp)+" "+unit+"  "+ForecastArt::brief(weatherCode);
        label(nowText,197,212,accent);
        String feelsNow="Feels like --";
        if(isfinite(weekly.now.feels))
            feelsNow=String("Feels like ")+displayTemperature(weekly.now.feels)+" "+unit;
        label(feelsNow,197,228,fg);
        label(">",303,220,accent);
        return;
    }
    auto &d=weekly.days[selected];
    const auto &info=showingNow?weekly.now:d.detail[hour];
    if(details){
        char stamp[28];
        if(showingNow && weekly.nowHour>=0)
            snprintf(stamp,sizeof stamp,"Now   %s   %02d:%02d",d.date,hour,weekly.nowMinute);
        else if(showingNow)strcpy(stamp,"Now");
        else snprintf(stamp,sizeof stamp,"%s    %02d:00",d.date,hour);
        label(stamp,160,14,fg);
        tft.drawFastHLine(9,28,302,grid);
        ForecastArt::icon(info.code,info.daylight==0,17,34,4,bg,light);
        tft.setTextColor(accent,bg);
        String value=(showingNow||d.available[hour])?String(displayTemperature(showingNow?currentTemp:d.temp[hour]))+" "+unit:String("--");
        tft.drawString(value,205,52,4);
        label(ForecastArt::description(info.code),205,78,fg);
        char buf[40];
        if(isfinite(info.feels))snprintf(buf,sizeof buf,"Feels like %d %s",displayTemperature(info.feels),unit);
        else strcpy(buf,"Feels like --");
        label(buf,205,100,accent);
        tft.drawFastHLine(9,115,302,grid);
        tft.drawFastVLine(107,121,45,grid);tft.drawFastVLine(212,121,45,grid);
        label(showingNow?"Hour precip.":"Precip.",53,130,blue);label("Humidity",160,130,blue);label("Wind",266,130,blue);
        label((!showingNow||weekly.nowHour>=0)&&d.available[hour]&&d.rain[hour]<=100?String(int(d.rain[hour]))+"%":String("--"),53,153,fg);
        label(info.humidity<=100?String(int(info.humidity))+"%":String("--"),160,153,fg);
        if(isfinite(info.wind))snprintf(buf,sizeof buf,"%d %s",displayWind(info.wind),weatherUnitMph?"mph":"km/h");
        else strcpy(buf,"--");
        label(buf,266,153,fg);
        label(String("Sunrise ")+d.sunrise,80,185,accent);
        label(String("Sunset ")+d.sunset,240,185,accent);
        tft.drawFastHLine(8,201,304,grid);
        if(showingNow){
            footerButton(52,100,"Week",true);
            footerButton(160,100,"Graph",true);
            footerButton(268,100,"List",true);
            return;
        }
        footerButton(52,100,hourlyList?"List":icons?"Icons":"Graph",true);
        footerButton(160,100,"-1 hour",selected||hour);
        footerButton(268,100,"+1 hour",selected<6||hour<23);
        return;
    }
    const uint16_t colors[]={accent,blue,uint16_t(light?0x780e:0xfcbf),uint16_t(light?0x9200:0xff46)};
    const char *names[]={"Temp","Humidity","Precip.","Wind"};
    const int active=static_cast<int>(metric);
    const uint16_t ink=colors[active];
    auto reading=[&](int h,Metric kind)->int{
        if(!d.available[h])return -1000;
        if(kind==Metric::Temperature)return displayTemperature(d.temp[h]);
        if(kind==Metric::Wind){
            float speed=d.detail[h].wind;
            return isfinite(speed)&&speed>=0?displayWind(speed):-1000;
        }
        int value=kind==Metric::Humidity?d.detail[h].humidity:d.rain[h];
        return value<=100?value:-1000;
    };
    const int match=matchingHour(selected);
    char condition[32],when[12]="Day only";
    if(match>=0)snprintf(when,sizeof when,"%02d:00",match);
    snprintf(condition,sizeof condition,"%s  %s",ForecastArt::brief(d.code),when);
    if(hourlyList){
        const int first=hour/pageHours*pageHours;
        char line[48];
        paper=card;
        for(int i=0;i<2;i++){
            uint16_t color=(i?selected<6:selected>0)?accent:grid;
            Outline::box(i?242:2,2,76,32,8,card);
            label(i?"Next day":"Prev day",i?280:40,18,color);
        }
        paper=bg;
        label(d.date,160,10,fg);
        label(condition,160,27,blue);
        const int centers[]={97,191,241,293};
        constexpr int feelsX=143;
        const uint16_t feelsColor=light?0x036e:0x67ff;
        label("Time",26,46,fg);
        label(String("T ")+unit,centers[0],46,colors[0]);
        label("Feels",feelsX,46,feelsColor);
        label("Hum.",centers[1],46,colors[1]);
        label("Precip.",centers[2],46,colors[2]);
        label(weatherUnitMph?"mph":"km/h",centers[3],46,colors[3]);
        paper=card;
        for(int row=0;row<pageHours;++row){
            int h=first+row,y=listTop+row*rowHeight+rowHeight/2;
            Outline::box(2,y-11,316,22,6,card);
            snprintf(line,sizeof line,"%02d:00",h);
            label(line,26,y,h==hour?accent:fg);
            if(h==hour)tft.drawRoundRect(2,y-11,48,23,4,accent);
            if(d.available[h])ForecastArt::icon(d.detail[h].code,d.detail[h].daylight==0,52,y-10,1,card,light);
            float feels=d.detail[h].feels;
            if(d.available[h] && isfinite(feels))label(String(displayTemperature(feels)),feelsX,y,feelsColor);
            else label("--",feelsX,y,fg);
            for(int i=0;i<4;++i){
                int value=reading(h,static_cast<Metric>(i));
                String text="--";
                if(value!=-1000)text=String(value)+((i==1||i==2)?"%":"");
                label(text,centers[i],y,value==-1000?fg:colors[i]);
            }
        }
        tft.drawFastHLine(6,201,308,grid);
        footerButton(40,76,"Week",true);
        footerButton(120,76,"Graph",true);
        footerButton(200,76,"Earlier",first);
        footerButton(280,76,"Later",first+pageHours<24);
        return;
    }
    if(icons){
        label(d.date,54,14,fg);
        label(condition,212,14,accent);
        paper=card;
        const char *tabs[]={"Temp","Hum.","Precip.","Wind","Icons"};
        for(int i=0;i<5;i++){
            Outline::box(i*64+2,28,60,34,7,card);
            if(i==4)tft.drawRoundRect(i*64+2,28,60,34,7,accent);
            label(tabs[i],i*64+32,45,i==4?accent:fg);
        }
        for(int h=0;h<24;h++){
            int x=1+53*(h%6),y=65+34*(h/6);
            Outline::box(x,y,51,32,6,card);
            if(h==hour)tft.drawRoundRect(x,y,51,32,7,accent);
            char stamp[4];snprintf(stamp,sizeof stamp,"%02d",h);
            label(stamp,x+13,y+16,h==hour?accent:fg);
            ForecastArt::icon(d.detail[h].code,d.detail[h].daylight==0,x+25,y+6,1,card,light);
        }
        footerButton(40,76,"Week",true);
        footerButton(120,76,"List",true);
        footerButton(200,76,"Prev day",selected);
        footerButton(280,76,"Next day",selected<6);
        return;
    }
    label(d.date,54,14,fg);
    ForecastArt::icon(d.code,false,112,4,1,bg,light);
    const bool wind=metric==Metric::Wind;
    const char *speedUnit=weatherUnitMph?"mph":"km/h";
    float peak=-1;
    int peakHour=-1;
    if(wind){
        for(int h=0;h<24;++h){
            float speed=d.detail[h].wind;
            if(d.available[h] && isfinite(speed) && speed>=0 && speed>peak){
                peak=speed;
                peakHour=h;
            }
        }
        char summary[40]="Peak wind unavailable";
        if(peakHour>=0)snprintf(summary,sizeof summary,"Peak %d %s at %02d:00",displayWind(peak),speedUnit,peakHour);
        label(summary,226,14,fg);
    }else{
        tft.setTextColor(accent,bg);
        tft.drawString(ForecastArt::brief(d.code),172,9,2);
        tft.drawString(when,172,22,1);
        label(String(displayTemperature(d.low))+" / "+displayTemperature(d.high)+" "+unit,261,14,fg);
    }
    const bool temperature=metric==Metric::Temperature;
    paper=card;
    const bool overlay=showPrecip && metric!=Metric::Precipitation;
    for(int i=0;i<4;++i){
        int left=i*64+2,center=left+30;
        Outline::box(left,27,60,43,7,card,i==active);
        label(i==1?"Hum.":names[i],center,38,i==active?ink:fg);
        int value=reading(hour,static_cast<Metric>(i));
        String valueText="--";
        if(value!=-1000){
            valueText=String(value);
            if(i==0)valueText+=String(" ")+unit;
            else if(i==static_cast<int>(Metric::Wind))valueText+=String(" ")+speedUnit;
            else valueText+="%";
        }
        tft.setTextColor(colors[i],card);tft.drawString(valueText,center,56,tft.textWidth(valueText,2)>56?1:2);
        if(i==active)tft.fillRect(left+8,67,44,3,ink);
    }
    Outline::box(258,27,60,43,7,card);
    label("Icons",288,38,fg);
    ForecastArt::icon(info.code,info.daylight==0,278,45,1,card,light);
    paper=bg;
    int lo=0,hi=100;
    if(wind){
        // Round up to a multiple of ten, including for a calm day.
        hi=peak>0?((displayWind(peak)+9)/10)*10:10;
        if(hi<10)hi=10;
    }else if(temperature){
        lo=displayTemperature(d.low);hi=displayTemperature(d.high);
        for(int h=0;h<24;h++)if(d.available[h]){
            int v=displayTemperature(d.temp[h]);if(v<lo)lo=v;if(v>hi)hi=v;
        }
        if(lo==hi){--lo;++hi;}
        if((hi-lo)%2)++hi;
    }
    for(int i=0;i<3;i++){
        int y=82+i*31;
        tft.drawFastHLine(40,y,240,grid);
        if(overlay)label(String(100-i*50)+"%",300,y,colors[2]);
        label(String(hi-(hi-lo)*i/2)+((temperature||wind)?"":"%"),19,y,fg);
    }
    int prev=-1;
    bool any=false;
    // Draw probability first so the selected line stays visible.
    if(overlay){
        for(int h=0;h<24;++h){
            int probability=reading(h,Metric::Precipitation);
            if(probability<=0)continue;
            int height=(probability*62+50)/100;
            tft.fillRect(hourX(h)-2,145-height,5,height,colors[2]);
        }
    }
    tft.drawFastVLine(hourX(hour),76,75,fg);
    for(int h=0;h<24;h++){
        int x=hourX(h);
        if(h%6==0 || h==23)label(String(h),x,160,fg);
        int v=reading(h,metric);
        if(v==-1000){prev=-1;continue;}
        any=true;
        int y=144-(v-lo)*62/(hi-lo);
        if(metric==Metric::Precipitation){
            tft.fillRect(x-3,y,7,145-y,ink);
        }else{
            if(prev>=0)tft.drawLine(x-hourStep,prev,x,y,ink);
            tft.fillCircle(x,y,2,ink);
        }
        if(h==hour)tft.fillCircle(x,y,4,fg);
        prev=y;
    }
    if(!any)label("Hourly data unavailable",170,113,fg);
    char time[10];snprintf(time,sizeof time,"%02d:00",hour);
    label(time,31,185,fg);
    ForecastArt::icon(info.code,info.daylight==0,61,175,1,bg,light);
    if(metric==Metric::Precipitation){
        label(ForecastArt::brief(info.code),143,185,fg);
    }else{
        paper=card;
        Outline::box(87,172,121,27,7,card);
        label(overlay?"Precip. bars: on":"Precip. bars: off",147,185,overlay?colors[2]:fg);
    }
    paper=card;
    Outline::box(213,172,101,27,7,card,true);
    label("Details >",263,185,accent);
    tft.drawFastHLine(8,201,304,grid);
    footerButton(40,76,"Week",true);
    footerButton(120,76,"List",true);
    footerButton(200,76,"Prev day",selected);
    footerButton(280,76,"Next day",selected<6);
}
}
void openWeek(int day){metric=Metric::Temperature;icons=hourlyList=showingNow=details=false;selected=(day>=0&&day<7)?day:-1;hour=selected<0?12:focusHour(selected);draw();}
bool touchWeek(int x,int y){
    if(!weekly.ready || !initialWeatherFetched)return true;
    if(selected<0){
        if(y>=201){
            if(x<nowLeft)return true;
            selected=0;
            hour=weekly.nowHour>=0?weekly.nowHour:12;
            showingNow=details=true;
        }else{
            if(y<26)return false;
            selected=(y-26)/25;hour=focusHour(selected);icons=false;
        }
    }else if(showingNow){
        if(y<201)return false;
        showingNow=details=false;
        if(x<106)selected=-1;
        else if(x>=213)hourlyList=true;
    }else if(details){
        if(y<201)return false;
        if(x<106)details=false;
        else{
            int slot=selected*24+hour+(x<213?-1:1);
            if(slot>=0&&slot<168){selected=slot/24;hour=slot%24;}
        }
    }else if(hourlyList){
        if(y>=201){
            if(x<80){hourlyList=false;selected=-1;}
            else if(x<160)icons=hourlyList=false;
            else if(x<240){if(hour>=pageHours)hour-=pageHours;}
            else if(hour+pageHours<24)hour+=pageHours;
        }else if(y<36){
            if(x<80 && selected>0)--selected;
            else if(x>=240 && selected<6)++selected;
        }else if(y>=listTop){
            hour=hour/pageHours*pageHours+(y-listTop)/rowHeight;
            details=true;
        }
    }else if(y>=201){
        if(x<80){selected=-1;icons=false;}
        else if(x<160)hourlyList=true;
        else if(x<240){if(selected>0)--selected;}
        else if(selected<6)++selected;
    }else if(y>=25 && y<(icons?65:73)){
        icons=x>=256;
        if(!icons)metric=static_cast<Metric>(x/64);
    }else if(icons){
        if(y>=65 && x>=1 && x<319){
            hour=(y-65)/34*6+(x-1)/53;
            details=true;
        }
    }else if(y>=172){
        if(metric!=Metric::Precipitation && x>=85 && x<211)showPrecip=!showPrecip;
        else details=true;

    }else if(y>=73){
        hour=x<chartStart?0:(x-chartStart+hourStep/2)/hourStep;
        if(hour>23)hour=23;
    }
    draw();return false;
}

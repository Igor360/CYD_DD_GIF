#include "tap_guide.h"
#include "display_output.h"
#include <stdio.h>
extern bool isDigitalClock;
namespace TapGuide {
namespace {
constexpr uint16_t bg=0x0863, tile=0x1166, accent=0x57B9, text=0xFFFF,
                   hint=0xADFC, blue=0x65FF, selected=0x0249;
struct Zone {int x,y,w,h; const char *name,*tip;};
const Zone mapKeys[]={
    {6,32,145,36,"Temperature","Open the seven-day forecast."},
    {6,72,145,35,"Wind / humidity","Switch between forecast and animation."},
    {6,111,145,48,"Animation","Tap the animation to play the next one."},
    {156,32,158,35,"Time","Switch between 12-hour and 24-hour time."},
    {156,71,158,28,"Seconds","Tap below the digital time to toggle seconds."},
    {156,103,158,28,"Date / week","Open the calendar, events and notes."},
    {156,135,82,24,"City","Open the clock and animation view."},
    {242,135,72,24,"Gear","Open Settings, including touch calibration."}
};
struct Page {const char *title; const char *rows[4][2];};
const Page pages[]={
    {"Clock views",{
        {"City name","Open the animation clock"},
        {"Animation","Cycle through clips"},
        {"Date below time","Show just time and date"},
        {"Date clock","Top cycles all faces"}}},
    {"Matrix shortcuts",{
        {"Date clock","Top right opens Matrix"},
        {"Matrix","Top right opens Matrix Cal"},
        {"Matrix Cal","Tap time for forecast"},
        {"Matrix Forecast","Tap time for planner"}}},
    {"Forecast shortcuts",{
        {"Wind / humidity","Show forecast or animation"},
        {"Forecast date","Open hourly graph"},
        {"Moon phase","View today and next 6 days"},
        {"Back","Leave the Moon page"}}},
    {"Weather",{
        {"Temperature","Open the weekly forecast"},
        {"List","View six hours per page"},
        {"Now","Open current conditions"},
        {"Details","See wind, humidity and more"}}},
    {"Calendar",{
        {"Date / week","Open the month"},
        {"Arrows","Browse months or years"},
        {"Year","Pick a month from the grid"},
        {"Dotted date","Read events for that day"}}},
    {"To-dos",{
        {"Notes","Open from the calendar"},
        {"Swipe up/down","Scroll through the list"},
        {"Checkbox","Complete or reopen a task"},
        {"Note text","Read the full note"}}},
    {"Events",{
        {"Web UI","Add a date, time and title"},
        {"Show on clock","Enable a banner for that day"},
        {"Banner","Hide today's banners"},
        {"Today's date","Tap Show on clock to restore"}}},
    {"Web controls",{
        {"Settings","Weather shows IP and code"},
        {"Same WiFi","Open the IP in a browser"},
        {"Access code","Enter the code from the clock"},
        {"Web UI","Edit notes, events and GIFs"}}}
};
constexpr int total=1+sizeof(pages)/sizeof(pages[0]);
int page=0,choice=-1;
void label(const char *s,int x,int y,uint16_t fg,uint16_t back){
    tft.setTextColor(fg,back);
    tft.drawString(s,x,y,2);
}
void draw(){
    clearCanvas(bg);
    tft.setFreeFont(nullptr);tft.setTextSize(1);tft.setTextDatum(MC_DATUM);
    char counter[12];snprintf(counter,sizeof counter,"%d / %d",page+1,total);
    label(counter,280,15,hint,bg);
    label(page?pages[page-1].title:"Tap guide",75,15,accent,bg);
    if(!page){
        for(int i=0;i<8;i++){
            const auto &z=mapKeys[i];
            uint16_t fill=i==choice?selected:tile;
            tft.fillRoundRect(z.x,z.y,z.w,z.h,5,fill);
            if(i==choice)tft.drawRoundRect(z.x,z.y,z.w,z.h,5,accent);
            const char *name=!isDigitalClock&&i==4?"Clock style":z.name;
            label(name,z.x+z.w/2,z.y+z.h/2,i==choice?accent:text,fill);
        }
        const char *tip=choice<0?"Tap a box to learn what it does.":mapKeys[choice].tip;
        if(!isDigitalClock&&(choice==3||choice==4))tip="Change clock style in Settings > Graphics.";
        label(tip,160,179,accent,bg);
    }else{
        const auto &p=pages[page-1];
        for(int i=0;i<4;i++){
            int y=33+41*i;
            tft.fillRoundRect(6,y,308,37,5,tile);
            label(p.rows[i][0],62,y+18,blue,tile);
            label(p.rows[i][1],212,y+18,text,tile);
        }
    }
    for(int i=0;i<3;i++){
        int x=6+104*i;
        uint16_t fill=i==0?accent:tile;
        tft.fillRoundRect(x,202,100,34,6,fill);
        label(i==0?"Close":i==1?"Previous":"Next",x+50,219,i==0?bg:text,fill);
    }
}
}
void drawButton(){
    tft.setFreeFont(nullptr);tft.setTextSize(1);tft.setTextDatum(MC_DATUM);
    tft.fillCircle(255,30,16,tile);
    tft.drawRoundRect(239,14,33,33,16,accent);
    label("?",255,30,accent,tile);
}
void open(){page=0;choice=-1;draw();}
bool touch(int x,int y){
    if(y>=199){
        if(x<108)return true;
        page=(page+(x<212?total-1:1))%total;
        draw();
    }else if(!page){
        for(int i=0;i<8;i++){
            const auto &z=mapKeys[i];
            if(x>=z.x&&x<z.x+z.w&&y>=z.y&&y<z.y+z.h){
                choice=i;draw();break;
            }
        }
    }
    return false;
}
}

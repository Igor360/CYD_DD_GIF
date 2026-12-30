#include "outline.h"
#include "tap_guide.h"
#include "display_output.h"
#include <stdio.h>
extern bool isDigitalClock;
namespace TapGuide {
namespace {
constexpr uint16_t bg=Outline::base, tile=Outline::card, accent=Outline::focus, text=0xFFFF,
                   hint=0xADFC, blue=0xdefb, selected=Outline::raised;
struct Zone {int x,y,w,h; const char *name,*tip;};
const Zone mapKeys[]={
    {6,32,145,36,"Temperature","Open the seven-day forecast."},
    {6,72,145,35,"Wind / humidity","Switch between forecast and animation."},
    {6,111,145,48,"Animation","Tap the animation to play the next one."},
    {156,32,158,35,"Time","Tap for 12/24 h. Double-tap for World Time."},
    {156,71,158,28,"Seconds","Tap below the digital time to toggle seconds."},
    {156,103,158,28,"Date / week","Open the calendar, events and notes."},
    {156,135,82,24,"City","Open Regional settings."},
    {242,135,72,24,"Gear","Open Settings and Watch Faces."}
};
struct Page {const char *title; const char *rows[4][2];};
const Page pages[]={
    {"Watch Faces",{
        {"Settings","Open Watch Faces"},
        {"Page arrow","Browse all 20 faces"},
        {"Tap a face","Save as your main clock"},
        {"Other faces","Tap the time for Settings"}}},
    {"Regional",{
        {"City name","Open Regional settings"},
        {"Automatic","Tap Sync location"},
        {"Manual","Tap Choose location"},
        {"Save location","Keep this city on restart"}}},
    {"Clock actions",{
        {"Double-tap time","Open World Time"},
        {"Animation","Cycle through clips"},
        {"Forecast card","Open the hourly graph"},
        {"Top icons","Alarm, timer, stopwatch"}}},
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
        {"Date or grid","Open the month"},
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
constexpr int menu=-1;
static_assert(total==10,"Update the topic grid when adding guide pages");
int page=menu,choice=-1;
constexpr SettingsLayout::Box topic(int i){return {6+157*(i%2),42+39*(i/2),151,35};}
constexpr SettingsLayout::Box closeGuide{246,4,68,34};
void label(const char *s,int x,int y,uint16_t fg,uint16_t back){
    tft.setTextColor(fg,back);
    tft.drawString(s,x,y,2);
}
void draw(){
    clearCanvas(bg);
    tft.setFreeFont(nullptr);tft.setTextSize(1);tft.setTextDatum(MC_DATUM);
    if(page==menu){
        label("Tap guide",58,21,accent,bg);
        Outline::box(closeGuide.x,closeGuide.y,closeGuide.w,closeGuide.h,8,tile);
        label("Close",280,21,text,tile);
        for(int i=0;i<total;i++){
            const auto b=topic(i);
            Outline::box(b.x,b.y,b.w,b.h,8,tile);
            label(i?pages[i-1].title:"Dashboard map",b.x+b.w/2,b.y+b.h/2,i<2?accent:text,tile);
        }
        return;
    }
    char counter[16];snprintf(counter,sizeof counter,"%d / %d",page+1,total);
    label(counter,280,15,hint,bg);
    label(page?pages[page-1].title:"Dashboard map",75,15,accent,bg);
    if(!page){
        for(int i=0;i<8;i++){
            const auto &z=mapKeys[i];
            uint16_t fill=i==choice?selected:tile;
            Outline::box(z.x,z.y,z.w,z.h,5,fill);
            if(i==choice)tft.drawRoundRect(z.x,z.y,z.w,z.h,7,accent);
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
            Outline::box(6,y,308,37,5,tile);
            label(p.rows[i][0],62,y+18,blue,tile);
            label(p.rows[i][1],212,y+18,text,tile);
        }
    }
    for(int i=0;i<3;i++){
        int x=6+104*i;
        uint16_t fill=i==0?Outline::focus:tile;
        Outline::box(x,202,100,34,6,fill,i==0);
        label(i==0?"Topics":i==1?"Previous":"Next",x+50,219,i==0&&SettingsUI::darkLabel()?TFT_BLACK:text,fill);
    }
}
}
void open(){page=menu;choice=-1;draw();}
bool touch(int x,int y){
    if(page==menu){
        if(closeGuide.hit(x,y))return true;
        for(int i=0;i<total;i++)if(topic(i).hit(x,y)){
            page=i;
            choice=-1;
            draw();
            break;
        }
    }else if(y>=199){
        if(x<108){open();return false;}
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

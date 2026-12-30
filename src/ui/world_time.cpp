#include "outline.h"
#include "world_time.h"
#include "world_zones.h"
#include "display_output.h"
#include <cstring>
#include <Preferences.h>
#include <time.h>
extern bool is12hFormat;
extern String cityName;
namespace WorldTime {
namespace {
uint8_t saved[]={0,1,2}, draft[3];
bool loaded=false,editing=false;
time_t lastMinute=-1;
constexpr uint16_t navy=Outline::base,card=Outline::card,mint=Outline::text,sky=0xdefb;
void load(){
    if(loaded)return;
    Preferences p;
    if(!p.begin("sys",true))return;
    uint8_t ids[3];
    if(p.getBytesLength("worldCities")==sizeof ids && p.getBytes("worldCities",ids,sizeof ids)==sizeof ids)
        for(int i=0;i<3;i++)if(ids[i]<count)saved[i]=ids[i];
    p.end();
    loaded=true;
}
void start(){
    clearCanvas(navy);
    tft.setFreeFont(nullptr);
    tft.setTextSize(1);
    tft.setTextDatum(MC_DATUM);
}
void label(String s,int x,int y,uint16_t fg,uint16_t bg,int font=2){
    tft.setTextColor(fg,bg);
    tft.drawString(s,x,y,font);
}
void button(SettingsLayout::Box b,const char *s,bool primary=false){
    uint16_t bg=primary?Outline::focus:card;
    Outline::box(b.x,b.y,b.w,b.h,8,bg,primary);
    label(s,b.x+b.w/2,b.y+b.h/2,primary&&SettingsUI::darkLabel()?TFT_BLACK:TFT_WHITE,bg);
}
void setupPage(bool error=false){
    start();
    button(SettingsLayout::back,"< Back");
    label(error?"Save failed":"World Time",160,22,error?0xfb8e:TFT_WHITE,navy,4);
    for(int i=0;i<3;i++){
        button(arrow(i,0),"<");
        button(arrow(i,1),">");
        label(cities[draft[i]].name,160,69+i*47,mint,navy);
    }
    button(save,"Save");
    button(apply,"Save & use",true);
}
}
static void overview(){
    start();
    button(SettingsLayout::back,"< Back");
    label("World Time",160,22,TFT_WHITE,navy,4);
    button(SettingsLayout::help,"Edit",true);
    time_t epoch=time(nullptr);
    lastMinute=epoch/60;
    for(int i=0;i<3;i++){
        const int id=saved[i],y=76+64*i;
        time_t shifted=epoch+offset(id,epoch)*60;
        tm remote{};
        gmtime_r(&shifted,&remote);
        char buf[32];
        Outline::box(6,y-29,308,58,9,card);
        label(cities[id].name,78,y-9,mint,card);
        strftime(buf,sizeof buf,"%a %d %b",&remote);
        label(buf,78,y+10,TFT_WHITE,card);
        strftime(buf,sizeof buf,is12hFormat?"%I:%M %p":"%H:%M",&remote);
        label(buf,231,y,TFT_WHITE,card,4);
    }
}
bool refresh(){
    if(editing || time(nullptr)/60==lastMinute)return false;
    overview();return true;
}
void open(){
    load();
    editing=false;
    overview();
}
Result touch(int x,int y){
    if(SettingsLayout::back.hit(x,y)){
        if(!editing)return Cancel;
        open();return Stay;
    }
    if(!editing){
        if(SettingsLayout::help.hit(x,y)){
            editing=true;
            memcpy(draft,saved,sizeof draft);
            setupPage();
        }
        return Stay;
    }
    for(int i=0;i<3;i++)for(int j=0;j<2;j++)if(arrow(i,j).hit(x,y)){
        draft[i]=(draft[i]+count+(j?1:-1))%count;
        setupPage();
        return Stay;
    }
    bool activate=apply.hit(x,y);
    if(!activate && !save.hit(x,y))return Stay;
    Preferences p;
    bool ok=p.begin("sys",false);
    if(ok){
        ok=p.putBytes("worldCities",draft,sizeof draft)==sizeof draft;
        p.end();
    }
    if(!ok){setupPage(true);return Stay;}
    memcpy(saved,draft,sizeof saved);
    loaded=true;
    if(activate)return Activate;
    open();return Stay;
}
static void dayIcon(int x,int y,bool day,uint16_t paper){
    constexpr uint16_t sky=0x77df;
    if(day){
        tft.fillCircle(x,y,5,0xff48);
        for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++){
            if(!i&&!j)continue;
            int r=i&&j?6:8;
            tft.drawLine(x+i*r,y+j*r,x+i*(r+2),y+j*(r+2),0xff48);
        }
    }else{
        tft.fillCircle(x,y,8,sky);
        tft.fillCircle(x+4,y-3,7,paper);
        tft.drawFastHLine(x+5,y-6,5,TFT_WHITE);
        tft.drawFastVLine(x+7,y-8,5,TFT_WHITE);
    }
}
void draw(bool banner){
    constexpr uint16_t navy=0x0843,card=0x1929,mint=0x5756,sky=0x77df;
    load();
    clearCanvas(navy);
    tft.setFreeFont(nullptr);tft.setTextSize(1);tft.setTextDatum(MC_DATUM);
    time_t epoch=time(nullptr);
    tm local{};
    localtime_r(&epoch,&local);
    String home=cityName.length()?cityName:String("Local");
    while(home.length() && tft.textWidth(home,2)>112)home.remove(home.length()-1);
    // Center four equal rows in the space above the optional event banner.
    const int stride=banner?50:54;
    const int top=((banner?212:240)-4*stride)/2;
    for(int i=0;i<4;i++){
        tm city=local;
        String name=home;
        if(i){
            int id=saved[i-1];
            time_t shifted=epoch+offset(id,epoch)*60;
            gmtime_r(&shifted,&city);
            name=cities[id].name;
        }
        const int y=top+i*stride+stride/2;
        const uint16_t paper=i?card:0x11ab,ink=i?sky:mint;
        tft.fillRoundRect(6,y-23,308,46,10,paper);
        dayIcon(25,y,city.tm_hour>=6 && city.tm_hour<18,paper);
        label(name,100,y-9,ink,paper);
        char buf[32];
        strftime(buf,sizeof buf,"%a %d %b",&city);
        label(buf,100,y+9,TFT_WHITE,paper);
        strftime(buf,sizeof buf,is12hFormat?"%I:%M %p":"%H:%M",&city);
        label(buf,236,y-2,TFT_WHITE,paper,4);
        // Each thin track represents one local day, midnight to midnight.
        int progress=(city.tm_hour*60+city.tm_min)*114/1440;
        tft.drawFastHLine(179,y+15,115,navy);
        if(progress)tft.drawFastHLine(179,y+15,progress,ink);
        tft.fillCircle(179+progress,y+15,2,ink);
    }
}
}

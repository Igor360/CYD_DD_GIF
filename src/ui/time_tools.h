#pragma once
#include <stdint.h>
#include <time.h>
#include "settings_layout.h"
namespace TimeTools {
constexpr int firstFace=15;
enum Tool { Alarm, Timer, Stopwatch };
inline bool isFace(int id){return id>=firstFace && id<firstFace+3;}
constexpr SettingsLayout::Box shortcut(int i){return {156+i*42,0,42,31};}
constexpr SettingsLayout::Box control(int i){return {6+104*i,164,100,39};}
constexpr SettingsLayout::Box adjust(int i,int plus){return {7+i*102+plus*49,111,46,38};}
unsigned frameInterval(int tool);
struct Run {
    uint64_t carried=0,started=0;
    bool running=false;
    uint64_t elapsed(uint64_t now)const{return carried+(running?now-started:0);}
    void toggle(uint64_t now){
        if(running)carried=elapsed(now);
        else started=now;
        running=!running;
    }
    void reset(){carried=0;running=false;}
};
struct State {
    Run timer,watch;
    int duration=300;
    int minutes[3]={420,480,540};
    int lastDay[3]={-1,-1,-1};
    bool enabled[3]={};
    bool armed()const{return enabled[0]||enabled[1]||enabled[2];}
    unsigned alerts=0;
    void tick(uint64_t now,const tm &local){
        if(timer.running && timer.elapsed(now)>=uint64_t(duration)*1000){
            timer.reset();
            alerts|=8;
        }
        int day=local.tm_year*400+local.tm_yday;
        for(int i=0;i<3;++i){
            if(enabled[i] && local.tm_year>=125 && day!=lastDay[i] &&
               local.tm_hour*60+local.tm_min==minutes[i]){
                lastDay[i]=day;
                alerts|=1u<<i;
            }
        }
    }
};
void icon(int tool,int x,int y,uint16_t color);
void shortcuts();
int alarmSound();
bool setAlarmSound(int id);
void open(int tool);
bool listOpen(int tool);
constexpr SettingsLayout::Box entry(int i,bool right,bool timer){
    return {right?218:6,46+i*(timer?41:54),right?96:206,timer?37:48};
}
void draw(int tool,bool face);
bool touch(int tool,int x,int y,bool face);
bool refresh();
bool alert(bool pressed,int x,int y);
}

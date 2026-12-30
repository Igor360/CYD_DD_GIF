#include "outline.h"
#include "alarm_sound.h"
#include "time_tools.h"
#include "display_output.h"
#include "theme.h"
#include <Preferences.h>
#include <esp_timer.h>
#include <cstdio>
#include <cmath>
#include <initializer_list>
extern bool is12hFormat,isDigitalClock;
namespace TimeTools {
namespace {
State state;
int soundId=0;
AlarmSound::Player player;
bool classic=false;
uint16_t bg=Outline::base,card=Outline::card,mint=Outline::text,gold=Outline::focus;
const char *names[]={"ALARM","TIMER","STOPWATCH"};
int current=0;
uint64_t lastDraw=0,split=0;
bool failed=false;
int alarmSlot=-1,confirmSlot=-1;
bool templates=false;
const char *alarmKeys[]={"dailyAlarm","dailyAlarm2","dailyAlarm3"};
const char *presetKeys[]={"timer1","timer2","timer3","timer4"};
int presets[]={300,600,900,1800};
bool saveSetting(const char *key,int value){
    Preferences p;
    if(!p.begin("sys",false))return false;
    bool ok=p.putInt(key,value)==sizeof(int32_t);
    p.end();
    return ok;
}
constexpr SettingsLayout::Box historyButton{214,109,100,40};
struct SplitLog {
    uint64_t values[20]={};
    uint32_t count=0;
    void add(uint64_t elapsed){
        for(int i=19;i>0;--i)values[i]=values[i-1];
        values[0]=elapsed;
        if(count<20)++count;
    }
};
SplitLog history;
int page=-1;
bool clearing=false,writeError=false;
bool store(const SplitLog &next){
    Preferences p;
    if(!p.begin("sys",false))return false;
    bool ok=p.putBytes("splitLog", &next,sizeof next)==sizeof next;
    p.end();
    if(ok)history=next;
    return ok;
}
uint64_t ms(){return esp_timer_get_time()/1000;}
void load(){
    static bool loaded=false;
    if(loaded)return;
    Preferences p;
    if(!p.begin("sys",true))return;
    int choice=p.getInt("alarmSound",0);
    if(choice>=0 && choice<AlarmSound::count)soundId=choice;
    if(p.getBytesLength("splitLog")==sizeof history){
        if(p.getBytes("splitLog",&history,sizeof history)!=sizeof history || history.count>20)
            history=SplitLog{};
    }
    for(int i=0;i<3;i++){
        int value=p.getInt(alarmKeys[i],state.minutes[i]);
        if(value>=0 && value<2880){
            state.minutes[i]=value%1440;
            state.enabled[i]=value>=1440;
        }
    }
    for(int i=0;i<4;i++){
        int seconds=p.getInt(presetKeys[i],presets[i]);
        if(seconds>0 && seconds<86400)presets[i]=seconds;
    }
    p.end();
    loaded=true;
}
void text(const char *s,int x,int y,int font,uint16_t color,uint16_t paper=bg){
    tft.setTextColor(color,paper);
    tft.drawString(s,x,y,font);
}
bool warmControls(){return !classic && SettingsUI::warm();}
void button(SettingsLayout::Box b,const char *s,bool active=false){
    if(classic){
        uint16_t fill=active?mint:card;
        tft.fillRoundRect(b.x,b.y,b.w,b.h,8,fill);
        text(s,b.x+b.w/2,b.y+b.h/2,2,active?bg:TFT_WHITE,fill);
        return;
    }
    if(warmControls()){
        const int cx=b.x+b.w/2;
        const uint16_t fill=active?SettingsUI::berry:(b.y>=105 && b.y<150?SettingsUI::chestnut:card);
        Outline::box(b.x,b.y,b.w,b.h,13,fill);
        text(s,cx,b.y+b.h/2,2,TFT_WHITE,fill);
        return;
    }
    uint16_t fill=active?Outline::focus:card;
    Outline::box(b.x,b.y,b.w,b.h,8,fill,active);
    text(s,b.x+b.w/2,b.y+b.h/2,2,active&&SettingsUI::darkLabel()?TFT_BLACK:TFT_WHITE,fill);
}
void formatTime(char *out,size_t size,uint64_t value){
    unsigned seconds=value/1000;
    snprintf(out,size,"%02u:%02u:%02u",seconds/3600,seconds/60%60,seconds%60);
}
}
int alarmSound(){load();return soundId;}
bool setAlarmSound(int id){
    if(id<0 || id>=AlarmSound::count)return false;
    load();
    if(!saveSetting("alarmSound",id))return false;
    soundId=id;
    return true;
}
void icon(int tool,int x,int y,uint16_t c){
    if(tool==Timer){
        tft.drawFastHLine(x-6,y-7,13,c);
        tft.drawFastHLine(x-6,y+7,13,c);
        tft.drawLine(x-5,y-6,x+5,y+6,c);
        tft.drawLine(x+5,y-6,x-5,y+6,c);
        tft.drawFastHLine(x-2,y+5,5,c);
        return;
    }
    tft.drawCircle(x,y+1,6,c);
    tft.drawFastVLine(x,y-3,5,c);
    if(tool==Alarm){
        tft.drawLine(x,y+1,x+3,y+3,c);
        for(int d=-1;d<=1;d+=2){
            tft.drawLine(x+4*d,y-7,x+7*d,y-4,c);
            tft.drawLine(x+4*d,y+6,x+5*d,y+7,c);
        }
    }else{
        tft.drawFastHLine(x-2,y-8,5,c);
        tft.drawFastVLine(x,y-8,3,c);
        tft.drawLine(x+4,y-4,x+6,y-6,c);
    }
}
void shortcuts(){
    const bool active[]={state.armed(),state.timer.running,state.watch.running};
    bool light=getTextColor()==TFT_BLACK || getTextColor()==0xffe0;
    for(int i=0;i<3;i++)icon(i,shortcut(i).x+21,isDigitalClock?17:8,active[i]?(light?0x0249:0x5756):(light?TFT_BLACK:TFT_WHITE));
}
bool listOpen(int tool){
    return (tool==Alarm && alarmSlot<0) || (tool==Timer && templates) || (tool==Stopwatch && page>=0);
}
unsigned frameInterval(int tool){
    if(tool==Alarm)return alarmSlot<0 && state.armed()?200:1000;
    if(listOpen(tool))return 1000;
    return (tool==Timer?state.timer:state.watch).running?100:1000;
}

namespace {
constexpr uint16_t slate=0x534f,ice=0x65ff;
void bell(int x,int y,bool on){
    const int phase=on?(lastDraw/200)%12:0;
    const int swing=phase==1?2:phase==3?-2:0;
    const uint16_t ink=on?gold:slate;
    tft.fillCircle(x,y-7,1,ink);
    tft.fillCircle(x,y-1,6,ink);
    for(int i=0;i<6;i++)tft.drawFastHLine(x-6-i/3,y+i,13+2*(i/3),ink);
    tft.drawFastHLine(x-9,y+5,19,ink);
    tft.fillCircle(x+swing,y+8,1,ink);
    if(phase>0 && phase<=4){
        for(int d:{-1,1}){
            int edge=x+d*(8+phase);
            tft.drawLine(edge,y-6,edge+2*d,y-2,gold);
            tft.drawLine(edge+2*d,y-2,edge,y+2,gold);
        }
    }
}

void instrument(bool timer,uint64_t elapsed,uint64_t limit){
    const int x=31,y=73;
    const uint16_t ink=timer?gold:ice;
    const uint64_t remaining=elapsed<limit?limit-elapsed:0;
    const unsigned scale=timer?unsigned(remaining*1000/limit):unsigned(elapsed%60000/60);
    if(timer){
        for(int d:{-1,1}){
            tft.drawFastHLine(x-13,y+16*d,27,ink);
            for(int side:{-1,1})tft.drawLine(x+side*12,y+d*14,x,y,side<0?ice:mint);
        }
        for(int i=4;i<=14;i++){
            int w=i*4/5-2;
            if(i*1000<=14*int(scale))tft.drawFastHLine(x-w,y-i,2*w+1,gold);
            if(i*1000>14*int(scale))tft.drawFastHLine(x-w,y+i,2*w+1,gold);
        }
        if(elapsed && remaining)tft.fillCircle(x,y+1+(elapsed/100)%12,1,gold);
        char pct[8];
        snprintf(pct,sizeof pct,"%u%%",unsigned((remaining*100+limit-1)/limit));
        text(pct,289,y,2,ink);
    }else{
        tft.drawCircle(x,y,19,slate);
        for(int i=0;i<12;i++){
            float a=i*0.52359878f;
            tft.fillCircle(x+lroundf(16*sinf(a)),y-lroundf(16*cosf(a)),1,i%3?slate:ice);
        }
        float a=(elapsed%10000)*0.00062831853f;
        tft.drawLine(x,y,x+lroundf(13*sinf(a)),y-lroundf(13*cosf(a)),ice);
        tft.fillCircle(x,y,2,mint);
        char fraction[8];
        snprintf(fraction,sizeof fraction,".%02u",unsigned(elapsed/10%100));
        text(fraction,289,y,4,ice);
    }
    // Countdown remaining or seconds through the current minute.
    int width=scale*296/1000;
    tft.drawFastHLine(12,156,297,slate);
    if(width)tft.drawFastHLine(12,156,width,ink);
    for(int i=0;i<=8;i++)tft.drawFastVLine(12+i*37,154,5,i*37<=width?ink:slate);
    tft.fillCircle(12+width,156,3,ink);
}
}
void open(int tool){
    current=tool;
    alarmSlot=confirmSlot=page=-1;
    templates=failed=clearing=false;
    draw(tool,false);
}
void draw(int tool,bool face){
    classic=face;
    bg=face?0x0843:Outline::base;
    card=face?0x1929:Outline::card;
    mint=face?0x5756:Outline::text;
    gold=face?0xff49:Outline::focus;
    load();
    lastDraw=ms();
    clearCanvas(bg);
    tft.setFreeFont(nullptr);tft.setTextDatum(MC_DATUM);tft.setTextSize(1);
    const bool viewing=tool==Stopwatch && page>=0;
    const bool editing=tool==Alarm && alarmSlot>=0;
    const bool choosing=tool==Timer && templates;
    button(SettingsLayout::back,face&&!viewing&&!editing&&!choosing?"Settings":"< Back");
    char title[20];
    snprintf(title,sizeof title,"%s",viewing?"SPLITS":choosing?"TEMPLATES":names[tool]);
    if(editing)snprintf(title,sizeof title,"ALARM %d",alarmSlot+1);
    button({87,5,146,34},failed?"SAVE FAILED":title);
    if(!failed)icon(tool,102,22,warmControls()?SettingsUI::amber:mint);
    time_t epoch=time(nullptr);
    tm local{};
    localtime_r(&epoch,&local);
    char buf[48];
    strftime(buf,sizeof buf,is12hFormat?"%I:%M":"%H:%M",&local);
    // Keep the time centered in its own card, including the AM/PM line.
    constexpr SettingsLayout::Box clockBox{240,5,76,34};
    const int cx=clockBox.x+clockBox.w/2,cy=clockBox.y+clockBox.h/2;
    const uint16_t clockPaper=warmControls()?bg:card;
    const uint16_t clockInk=warmControls()?SettingsUI::wheat:(face?TFT_GREEN:SettingsUI::accent());
    tft.fillRoundRect(clockBox.x,clockBox.y,clockBox.w,clockBox.h,8,clockPaper);
    text(buf,cx,cy+(is12hFormat?-4:1),4,clockInk,clockPaper);
    if(is12hFormat)text(local.tm_hour<12?"AM":"PM",cx,cy+12,1,clockInk,clockPaper);
    if(tool==Alarm && !editing){
        for(int i=0;i<3;i++){
            local.tm_hour=state.minutes[i]/60;
            local.tm_min=state.minutes[i]%60;
            strftime(buf,sizeof buf,is12hFormat?"%I:%M %p":"%H:%M",&local);
            auto b=entry(i,false,false);
            Outline::box(b.x,b.y,b.w,b.h,8,card);
            char index[4];snprintf(index,sizeof index,"#%d",i+1);
            bell(29,b.y+16,state.enabled[i]);
            text(index,29,b.y+36,1,mint,card);
            text(buf,121,b.y+24,4,TFT_WHITE,card);
            button(entry(i,true,false),state.enabled[i]?"ON":"OFF",state.enabled[i]);
        }
        if(!face)text("Tap a time to edit a daily alarm",160,222,2,mint);
        return;
    }
    if(choosing){
        for(int i=0;i<4;i++){
            formatTime(buf,sizeof buf,uint64_t(presets[i])*1000);
            button(entry(i,false,true),buf);
            button(entry(i,true,true),confirmSlot==i?"Confirm?":"Replace",confirmSlot==i);
        }
        if(!face){
            char duration[20];formatTime(duration,sizeof duration,uint64_t(state.duration)*1000);
            snprintf(buf,sizeof buf,"Tap time to load  /  Save %s",duration);
            text(buf,160,222,2,mint);
        }
        return;
    }
    if(viewing){
        if(!history.count)text("No saved splits",160,99,2,TFT_WHITE);
        for(int row=0;row<4;row++){
            unsigned i=page*4+row;
            if(i>=history.count)break;
            int y=58+29*row;
            snprintf(buf,sizeof buf,"Split %02u",history.count-i);
            text(buf,55,y,2,mint);
            char t[24];formatTime(t,sizeof t,history.values[i]);
            snprintf(buf,sizeof buf,"%s.%02u",t,unsigned(history.values[i]/10%100));
            text(buf,210,y,2,TFT_WHITE);
            tft.drawFastHLine(8,y+13,304,card);
        }
        button(control(0),"Newer",page>0);
        button(control(1),writeError?"Retry":clearing?"Confirm?":"Clear all",clearing);
        button(control(2),"Older",unsigned(page+1)*4<history.count);
        return;
    }
    if(tool==Alarm){
        local.tm_hour=state.minutes[alarmSlot]/60;local.tm_min=state.minutes[alarmSlot]%60;
        strftime(buf,sizeof buf,is12hFormat?"%I:%M":"%H:%M",&local);
        text(buf,160,74,7,state.enabled[alarmSlot]?mint:TFT_WHITE);
        if(is12hFormat)text(local.tm_hour<12?"AM":"PM",251,85,2,mint);
        button({11,110,70,39},"- hour");
        button({87,110,70,39},"+ hour");
        button({163,110,70,39},"- min");
        button({239,110,70,39},"+ min");
        button({6,164,308,39},state.enabled[alarmSlot]?"Daily alarm on":"Daily alarm off",state.enabled[alarmSlot]);
    }else{
        bool timer=tool==Timer;
        Run &run=timer?state.timer:state.watch;
        uint64_t value=run.elapsed(lastDraw);
        instrument(timer,value,uint64_t(state.duration)*1000);
        if(timer){
            uint64_t limit=uint64_t(state.duration)*1000;
            value=value<limit?limit-value+999:0;
        }
        formatTime(buf,sizeof buf,value);
        text(buf,160,73,6,run.running?mint:TFT_WHITE);
        if(timer && !run.running && !run.carried){
            const char *labels[]={"- h","+ h","- m","+ m","- s","+ s"};
            for(int i=0;i<6;i++)button(adjust(i/2,i%2),labels[i]);
        }else{
            if(timer)text(run.running?"Counting down":"Paused",160,128,4,gold);
            else{
                if(writeError)snprintf(buf,sizeof buf,"Save failed");
                else if(split){
                    char t[24];formatTime(t,sizeof t,split);
                    snprintf(buf,sizeof buf,"Saved  %s.%02u",t,unsigned(split/10%100));
                }else snprintf(buf,sizeof buf,"%s   /   %u splits",run.running?"Running":"Stopped",unsigned(history.count));
                text(buf,108,129,2,gold);
                button(historyButton,"History");
            }
        }
        button(control(0),run.running?"Pause":run.carried?"Resume":"Start",true);
        button(control(1),timer?(run.running||run.carried?"+1 min":"Templates"):"Split");
        button(control(2),"Reset");
    }
    if(!face)text(tool==Alarm?"Changes save automatically":"Keeps running when you leave",160,222,2,warmControls()?SettingsUI::wheat:mint);
}
bool touch(int tool,int x,int y,bool face){
    if(tool<0)tool=current;
    if(tool==Stopwatch && page>=0){
        if(SettingsLayout::back.hit(x,y)){page=-1;clearing=false;writeError=false;}
        else if(control(1).hit(x,y) && history.count){
            if(clearing){
                writeError=!store(SplitLog{});
                if(!writeError){split=0;page=0;clearing=false;}
            }else clearing=true;
        }else{
            if(control(0).hit(x,y) && page>0)--page;
            if(control(2).hit(x,y) && unsigned(page+1)*4<history.count)++page;
            clearing=false;writeError=false;
        }
        draw(tool,face);
        return false;
    }
    if(tool==Alarm && alarmSlot>=0 && SettingsLayout::back.hit(x,y)){
        alarmSlot=-1;failed=false;draw(tool,face);return false;
    }
    if(tool==Timer && templates){
        if(SettingsLayout::back.hit(x,y)){
            templates=false;confirmSlot=-1;failed=false;
        }else for(int i=0;i<4;i++){
            if(entry(i,false,true).hit(x,y)){
                state.duration=presets[i];
                templates=false;confirmSlot=-1;failed=false;
                break;
            }
            if(entry(i,true,true).hit(x,y)){
                if(confirmSlot!=i){confirmSlot=i;failed=false;}
                else {
                    failed=!saveSetting(presetKeys[i],state.duration);
                    if(!failed){presets[i]=state.duration;confirmSlot=-1;}
                }
                break;
            }
        }
        draw(tool,face);return false;
    }
    if(SettingsLayout::back.hit(x,y))return true;
    if(tool==Stopwatch && historyButton.hit(x,y)){
        page=0;clearing=false;writeError=false;
        draw(tool,face);
        return false;
    }
    if(tool==Alarm){
        if(alarmSlot<0){
            for(int i=0;i<3;i++){
                if(entry(i,false,false).hit(x,y)){
                    alarmSlot=i;failed=false;
                    break;
                }
                if(entry(i,true,false).hit(x,y)){
                    bool on=!state.enabled[i];
                    failed=!saveSetting(alarmKeys[i],state.minutes[i]+(on?1440:0));
                    if(!failed)state.enabled[i]=on;
                    break;
                }
            }
            draw(tool,face);return false;
        }
        int next=state.minutes[alarmSlot];
        bool on=state.enabled[alarmSlot];
        if(y>=110&&y<149&&x>=11&&x<309){
            int k=(x-11)/76;
            if((x-11)%76>=70)return false;
            if(k<2)next=(next+(k?60:1380))%1440;
            else next=next/60*60+(next%60+(k==3?1:59))%60;
        }else if(y>=164&&y<203&&x>=6&&x<314)on=!on;
        else return false;
        failed=!saveSetting(alarmKeys[alarmSlot],next+(on?1440:0));
        if(!failed){state.minutes[alarmSlot]=next;state.enabled[alarmSlot]=on;}
    }else{
        bool timer=tool==Timer;
        Run &run=timer?state.timer:state.watch;
        if(control(0).hit(x,y))run.toggle(ms());
        else if(control(2).hit(x,y)){run.reset();if(!timer){split=0;writeError=false;}}
        else if(control(1).hit(x,y)){
            if(timer){
                if(run.running||run.carried)state.duration=constrain(state.duration+60,1,86399);
                else {templates=true;confirmSlot=-1;failed=false;}
            }
            else if(run.elapsed(ms())){
                SplitLog next=history;
                next.add(run.elapsed(ms()));
                writeError=!store(next);
                if(!writeError)split=next.values[0];
            }
        }else if(timer && !run.running && !run.carried){
            const int step[]={3600,60,1};
            for(int i=0;i<3;i++)for(int j=0;j<2;j++)if(adjust(i,j).hit(x,y))
                state.duration=constrain(state.duration+(j?1:-1)*step[i],1,86399);
        }
    }
    draw(tool,face);
    return false;
}
bool refresh(){
    if(ms()-lastDraw<frameInterval(current))return false;
    draw(current,false);return true;
}
bool alert(bool pressed,int x,int y){
    load();
    time_t epoch=time(nullptr);tm local{};localtime_r(&epoch,&local);
    state.tick(ms(),local);
    static unsigned shown=0;
    if(!state.alerts)return false;
    if(shown!=state.alerts){
        shown=state.alerts;
        panel.fillScreen(SettingsUI::base());panel.setFreeFont(nullptr);panel.setTextSize(1);panel.setTextDatum(MC_DATUM);
        panel.setTextColor(SettingsUI::accent(),SettingsUI::base());
        String message;
        if(shown & 7){
            message="Alarm";
            for(int i=0;i<3;i++)if(shown&(1u<<i)){message+=" ";message+=String(i+1);}
        }
        if(shown & 8)message+=(shown&7)?" + timer":"Timer finished";
        panel.drawString(message,160,90,4);
        panel.fillRoundRect(40,152,240,56,12,SettingsUI::accent());
        
        panel.setTextColor(SettingsUI::darkLabel()?TFT_BLACK:TFT_WHITE,SettingsUI::accent());panel.drawString("Dismiss",160,180,4);
    }else if(pressed && x>=40&&x<280&&y>=152&&y<208){
        shown=state.alerts=0;
        player.reset();
#ifdef CLOCK_BUZZER_PIN
        noTone(CLOCK_BUZZER_PIN);
#endif
        presentDisplay();
        return true;
    }
#ifdef CLOCK_BUZZER_PIN
    // A timer still sounds if a silent alarm expires at the same time.
    int id=(shown&7)?soundId:0;
    if((shown&8) && !AlarmSound::patterns[id].pulses)id=0;
    if(player.current!=id && player.current>=0)noTone(CLOCK_BUZZER_PIN);
    if(player.tick(id,millis())){
        const auto &pattern=AlarmSound::patterns[id];
        tone(CLOCK_BUZZER_PIN,pattern.hz,pattern.duration);
    }
#endif
    return true;
}
}

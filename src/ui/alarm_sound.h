#pragma once
#include <stdint.h>
namespace AlarmSound {
struct Pattern {
    const char *name;
    uint16_t hz, duration, spacing, period;
    uint8_t pulses;
};
constexpr Pattern patterns[]={
    {"Classic",1100,160,0,1000,1},
    {"Double beep",1350,110,200,1200,2},
    {"Triple beep",1600,90,180,1400,3},
    {"Low pulse",550,370,0,1500,1},
    {"Silent",0,0,0,1000,0}
};
constexpr int count=sizeof(patterns)/sizeof(patterns[0]);
#ifdef CLOCK_BUZZER_PIN
constexpr bool available=true;
#else
constexpr bool available=false;
#endif
struct Player {
    int current=-1;
    uint32_t start=0;
    unsigned next=0;
    void reset(){current=-1;}
    bool tick(int id,uint32_t now){
        if(id<0 || id>=count)return false;
        const Pattern &p=patterns[id];
        if(current!=id || uint32_t(now-start)>=p.period){
            current=id;
            start=now;
            next=0;
        }
        if(next>=p.pulses || uint32_t(now-start)<next*p.spacing)return false;
        ++next;
        return true;
    }
};
}

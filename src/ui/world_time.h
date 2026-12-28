#pragma once
#include "settings_layout.h"
#include <stdint.h>
namespace WorldTime {
constexpr int face=14;
constexpr SettingsLayout::Box arrow(int slot,int right){return {6+255*right,48+47*slot,53,42};}
constexpr SettingsLayout::Box save{6,194,151,40},apply{163,194,151,40};
enum Result { Stay, Cancel, Saved, Activate };
void open();
bool refresh();
Result touch(int x,int y);
void draw(bool banner=false);
struct Taps {
    bool pending=false;
    int x=0,y=0;
    uint32_t at=0;
    bool expired(uint32_t now) const {return pending && uint32_t(now-at)>360;}
    bool press(int a,int b,uint32_t now){
        if(pending && !expired(now) && a-x<=35 && x-a<=35 && b-y<=35 && y-b<=35){
            pending=false;
            return true;
        }
        pending=true;x=a;y=b;at=now;
        return false;
    }
};
}

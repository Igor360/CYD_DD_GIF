#pragma once
#include <stdint.h>
namespace TouchInput {
enum Kind { Idle, Press, Move, Release };
struct Event { Kind kind; int x,y; uint32_t at; };
class Filter {
    bool held=false,candidate=false;
    int lastX=0,lastY=0,px=0,py=0;
    uint32_t lastContact=0;
    static int distance(int a,int b){return a>b?a-b:b-a;}
public:
    Event sample(int x,int y,bool down,uint32_t now){
        Event none{Idle,0,0,now};
        if(!down){
            candidate=false;
            // Ignore brief loss of pressure without repeating a held key.
            if(held && uint32_t(now-lastContact)>=20){
                held=false;
                return {Release,lastX,lastY,now};
            }
            return none;
        }
        if(candidate && uint32_t(now-lastContact)>20)candidate=false;
        lastContact=now;
        // The XPT2046 driver already averages each axis. Require two
        // nearby readings to reject a noisy first contact or release spike.
        bool stable=candidate && distance(x,px)<=240 && distance(y,py)<=240;
        int sx=(x+px)/2,sy=(y+py)/2;
        px=x;py=y;candidate=true;
        if(!stable)return none;
        if(held && distance(lastX,sx)<45 && distance(lastY,sy)<45)return none;
        Kind kind=held?Move:Press;
        lastX=sx;lastY=sy;held=true;
        return {kind,sx,sy,now};
    }
};
}

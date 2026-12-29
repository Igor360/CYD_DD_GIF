#include "../src/ui/settings_layout.h"
#include <cassert>
#include <initializer_list>
using namespace SettingsLayout;
void check(std::initializer_list<Box> controls){
    for(auto b:controls){
        assert(b.x>=0 && b.y>=0 && b.x+b.w<=320 && b.y+b.h<=240);
        assert(b.hit(b.x+b.w/2,b.y+b.h/2));
        assert(!b.hit(b.x+b.w,b.y));
    }
    for(int y=0;y<240;y++)for(int x=0;x<320;x++){
        int count=0;
        for(auto b:controls)count+=b.hit(x,y);
        assert(count<=1);
    }
}
int main(){
    check({back,help,faceTile(0),faceTile(1),faceTile(2),faceTile(3),faceTile(4),faceTile(5),faceTile(6),faceTile(7)});
    assert(forecast.hit(160,163) && tile(1).hit(55,163) && tile(2).hit(265,163));
    check({back,help,forecast,faces,world,tool(0),tool(1),tool(2),tile(0),tile(1),tile(2),tile(3),tile(4),tile(5)});
    check({back,unit(0),unit(1),unit(2),unit(3),unit(4),unit(5),coords});
    check({back,mode(0),mode(1),zone(0),zone(1),dst,action});
    check({back,installMode(0),installMode(1),action});
    check({back,theme(0),theme(1),theme(2),theme(3),theme(4),slider,toggle(0),toggle(1),toggle(2),
        adjust(0,0),adjust(0,1),adjust(1,0),adjust(1,1),adjust(2,0),adjust(2,1)});
}

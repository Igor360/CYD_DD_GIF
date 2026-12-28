#include "../src/ui/time_tools.h"
#include <cassert>
int main(){
    using namespace TimeTools;
    State s;
    tm local{};
    local.tm_year=126;local.tm_yday=5;local.tm_hour=7;
    s.enabled[0]=true;s.duration=3;
    s.timer.toggle(100);s.watch.toggle(100);
    s.timer.toggle(1100);
    assert(s.timer.elapsed(6100)==1000 && s.watch.elapsed(6100)==6000);
    s.timer.toggle(6100);
    s.tick(8100,local);
    assert(s.alerts==9 && !s.timer.running && s.watch.running);
    s.alerts=0;
    s.tick(8200,local);
    assert(s.alerts==0);
    local.tm_yday++;
    s.tick(8300,local);
    assert(s.alerts==1);
    s.enabled[1]=s.enabled[2]=true;
    s.minutes[1]=s.minutes[2]=421;
    local.tm_min=1;
    s.alerts=0;
    s.tick(8400,local);
    assert(s.alerts==6);
    s.alerts=0;
    s.tick(8500,local);
    assert(!s.alerts);
    s.watch.reset();assert(s.watch.elapsed(9100)==0);
    for(int y=0;y<240;y++)for(int x=0;x<320;x++){
        int hits=SettingsLayout::back.hit(x,y);
        for(int i=0;i<3;i++)hits+=control(i).hit(x,y)+adjust(i,0).hit(x,y)+adjust(i,1).hit(x,y);
        assert(hits<=1);
    }
}

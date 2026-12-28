#include "../src/ui/world_time.h"
#include "../src/ui/world_zones.h"
#include <cassert>
#include <time.h>
using namespace WorldTime;
int main(){
    Taps taps;
    assert(!taps.press(200,80,100) && !taps.expired(460) && taps.expired(461));
    assert(!taps.press(200,80,462));
    assert(taps.press(208,85,680) && !taps.pending);
    assert(!taps.press(170,80,800) && !taps.press(280,80,900));
    assert(!taps.press(180,80,UINT32_MAX-100) && taps.press(180,80,110));
    for(int y=0;y<240;y++)for(int x=0;x<320;x++){
        int hits=save.hit(x,y)+apply.hit(x,y)+SettingsLayout::back.hit(x,y);
        for(int i=0;i<3;i++)hits+=arrow(i,0).hit(x,y)+arrow(i,1).hit(x,y);
        assert(hits<=1);
    }
    for(int i=0;i<count;i++){
        auto c=cities[i];
        assert(c.first+c.count<=sizeof(changes)/sizeof(changes[0]));
        for(int j=1;j<c.count;j++){
            auto t=changes[c.first+j];
            assert(offset(i,t.minute*60LL-1)==changes[c.first+j-1].offset);
            assert(offset(i,t.minute*60LL)==t.offset);
        }
    }
    time_t utc=1767225600; // 2026-01-01 00:00 UTC
    assert(offset(0,utc)==0 && offset(1,utc)==-300 && offset(2,utc)==540);
    assert(offset(3,utc)==120 && offset(15,utc)==345);
    time_t local=utc+60*offset(1,utc);
    tm t{};
    gmtime_r(&local,&t);
    assert(t.tm_year==125 && t.tm_mon==11 && t.tm_mday==31 && t.tm_hour==19);
}

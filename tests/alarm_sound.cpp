#include "../src/ui/alarm_sound.h"
#include <cassert>
int main(){
    AlarmSound::Player p;
    for(int id=0;id<AlarmSound::count;id++){
        auto pattern=AlarmSound::patterns[id];
        unsigned count=0;
        for(unsigned t=0;t<3u*pattern.period;t++)count+=p.tick(id,UINT32_MAX-100+t);
        assert(count==3u*pattern.pulses);
    }
    assert(!p.tick(-1,0));
    p.reset();
    assert(p.tick(0,1));
}

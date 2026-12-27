#include "../src/util/moon.h"
#include <cassert>
int main(){
    assert(moonForDate(2000,1,6).phase==0);
    assert(moonForDate(2000,1,21).phase==4);
    for(int day=1;day<=31;++day){
        auto m=moonForDate(2026,12,day);
        assert(m.phase>=0 && m.phase<8 && m.age>=0 && m.age<29.531);
        assert(m.lit>=0 && m.lit<=1 && m.phase==getMoonPhase(2026,12,day));
    }
}

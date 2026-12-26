#include "../src/hal/touch_filter.h"
#include <cassert>
using namespace TouchInput;
int main(){
    Filter f;
    // Noise followed by a short contact and a second tap within 60 ms.
    assert(f.sample(3800,3800,true,0).kind==Idle);
    assert(f.sample(2020,2000,true,5).kind==Idle);
    Event t=f.sample(2000,2010,true,10);
    assert(t.kind==Press && t.x==2010 && t.y==2005);
    assert(f.sample(0,0,false,15).kind==Idle);
    assert(f.sample(0,0,false,30).kind==Release);
    assert(f.sample(2000,2000,true,40).kind==Idle);
    assert(f.sample(2000,2000,true,45).kind==Press);
    // Short pressure drops and jitter do not retrigger.
    for(int ms=50;ms<1050;ms+=5)
        assert(f.sample(2000+ms%23,2000,ms%50!=0,ms).kind==Idle);
    assert(f.sample(2000,100,true,1050).kind==Idle);
    assert(f.sample(2000,2000,true,1055).kind==Idle);
    int moves=0;
    for(int i=1;i<20;i++){
        auto e=f.sample(2000,2000+80*i,true,1055+5*i);
        assert(e.kind==Idle||e.kind==Move);
        moves+=e.kind==Move;
    }
    assert(moves>10);
    assert(f.sample(0,0,false,1170).kind==Release);
    assert(f.sample(0,0,false,1175).kind==Idle);
    // Lone pressure spike is ignored.
    assert(f.sample(1200,1400,true,1220).kind==Idle);
    assert(f.sample(0,0,false,1225).kind==Idle);
    assert(f.sample(1200,1400,true,0xfffffff5u).kind==Idle);
    assert(f.sample(1200,1400,true,0xfffffffau).kind==Press);
    assert(f.sample(0,0,false,15).kind==Release);
}

#include "../src/ui/week_screen.h"
#include <cassert>
int main(){
    assert(forecastNeedsFetch(false,false,0,10,600));
    assert(forecastNeedsFetch(true,false,5,10,600));
    assert(forecastNeedsFetch(false,true,5,10,600));
    assert(forecastNeedsFetch(true,true,0,10,600));
    assert(!forecastNeedsFetch(true,true,5,604,600));
    assert(forecastNeedsFetch(true,true,5,605,600));
    assert(!forecastNeedsFetch(true,true,~0UL-10,20,600));
}

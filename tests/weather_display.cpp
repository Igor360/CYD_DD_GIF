#include "../src/ui/weather_display.h"
#include <cassert>
using namespace ForecastArt;
int main(){
    assert(temperature(-0.8f,false)==-1 && temperature(7.8f,false)==8);
    assert(temperature(1.f,true)==34 && temperature(-40.f,true)==-40);
    assert(!strcmp(weekday("2026-12-27"),"Sun"));
    assert(!strcmp(weekday("2027-01-01"),"Fri"));
    assert(!strcmp(weekday("2028-02-29"),"Tue"));
    assert(!strcmp(weekday("2026-02-29"),"--"));
    assert(!strcmp(brief(1),"Fair") && !strcmp(brief(85),"Snow"));
    assert(!strcmp(brief(51),"Drizzle") && !strcmp(brief(67),"Freezing"));
    assert(!strcmp(brief(95),"Storm") && !strcmp(brief(-1),"--"));
}

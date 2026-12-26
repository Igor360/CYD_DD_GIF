#include "../src/ui/calendar_math.h"
#include <cassert>
#include <ctime>
int main(){
    for(int y=2000;y<2400;y++)for(int m=1;m<=12;m++){
        MonthGrid::Month month{y,m};
        std::tm t{};
        t.tm_year=y-1900;
        t.tm_mon=m-1;
        t.tm_mday=1;
        timegm(&t);
        assert(month.firstColumn()==(t.tm_wday+6)%7);
        t.tm_mon++;
        t.tm_mday=0;
        timegm(&t);
        assert(month.length()==t.tm_mday);
        auto next=month.adjacent(1);
        assert(next.month==m%12+1 && next.year==y+(m==12));
        assert(next.adjacent(-1).same(month));
    }
}

#pragma once
namespace MonthGrid {
struct Month {
    int year, month;
    bool same(Month b) const { return year==b.year && month==b.month; }
    int length() const {
        static const int lengths[]={31,28,31,30,31,30,31,31,30,31,30,31};
        const bool leap=year%4==0 && (year%100!=0 || year%400==0);
        return lengths[month-1]+(month==2 && leap);
    }
    int firstColumn() const {
        // Days since Monday, 1 January 1, in the Gregorian calendar.
        int y=year-1;
        int days=365*y+y/4-y/100+y/400;
        for(int m=1;m<month;++m) days+=Month{year,m}.length();
        return days%7;
    }
    Month adjacent(int step) const {
        int m=month+step;
        if(m==0)return {year-1,12};
        if(m==13)return {year+1,1};
        return {year,m};
    }
};
}

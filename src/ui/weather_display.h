#pragma once
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "calendar_math.h"
namespace ForecastArt {
inline int temperature(float c,bool fahrenheit){
    return int(lroundf(fahrenheit?c*1.8f+32.f:c));
}
inline const char *weekday(const char *date){
    static const char *names[]={"Mon","Tue","Wed","Thu","Fri","Sat","Sun"};
    if(!date || strlen(date)!=10)return "--";
    const MonthGrid::Month month{atoi(date),atoi(date+5)};
    const int day=atoi(date+8);
    if(month.year<1||month.month<1||month.month>12||day<1||day>month.length())return "--";
    return names[(month.firstColumn()+day-1)%7];
}
inline const char *brief(int c){
    if(c==0)return "Clear";
    if(c==1)return "Fair";
    if(c==2||c==3)return "Cloudy";
    if(c==45||c==48)return "Fog";
    if(c==56||c==57||c==66||c==67)return "Freezing";
    if(c>=51&&c<=55)return "Drizzle";
    if(c>=61&&c<=65)return "Rain";
    if((c>=71&&c<=77)||c==85||c==86)return "Snow";
    if(c>=80&&c<=82)return "Showers";
    if(c==95||c==96||c==99)return "Storm";
    return "--";
}
}

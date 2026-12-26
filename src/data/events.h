#pragma once
#include <cstdlib>
#include <stdint.h>
#include <time.h>
#include <cstring>
#include "../ui/calendar_math.h"
namespace Agenda {
constexpr int capacity=12;
struct Event {uint32_t version; char date[11],time[6],title[81]; uint32_t calendarOnly;};
inline bool digits(const char *s,int n){
    for(int i=0;i<n;i++)if(s[i]<'0'||s[i]>'9')return false;
    return true;
}
inline bool validDate(const char *s){
    if(strlen(s)!=10||s[4]!='-'||s[7]!='-'||!digits(s,4)||!digits(s+5,2)||!digits(s+8,2))return false;
    int y=atoi(s),m=atoi(s+5),d=atoi(s+8);
    return y>0&&m>=1&&m<=12&&d>0&&d<=MonthGrid::Month{y,m}.length();
}
inline bool validTime(const char *s){
    return !*s || (strlen(s)==5&&s[2]==':'&&digits(s,2)&&digits(s+3,2)&&atoi(s)<24&&atoi(s+3)<60);
}
extern Event entries[capacity];
extern bool changed;
bool load();
bool save(int slot,const Event &item);
int indices(const char *date,int *slots,bool clockOnly=false);
}

#pragma once
#include "calendar_clock.h"
#include "christmas_clock.h"
#include "matrix_clock.h"
#include "modern_clock.h"
#include "new_year_clock.h"

namespace FaceNavigation {
constexpr int dashboard=-2, animation=-1;
struct Face { int id; const char *name; };
constexpr Face faces[]={
    {dashboard,"Dashboard"}, {animation,"Animation"},
    {0,"Clock & date"}, {ModernClock::planner,"Modern Planner"},
    {ModernClock::outlook,"Modern Outlook"}, {1,"Temp range"},
    {2,"Climate"}, {3,"Weather console"},
    {MatrixClock::face,"Matrix"}, {CalendarClock::matrixFace,"Matrix Calendar"},
    {MatrixClock::forecastFace,"Matrix Forecast"}, {MatrixClock::combinedFace,"Matrix Planner"},
    {CalendarClock::face,"Calendar"}, {CalendarClock::weatherFace,"Weather Calendar"},
    {NewYearClock::face,"New Year"}, {ChristmasClock::face,"Christmas"}
};
constexpr int count=sizeof(faces)/sizeof(faces[0]), perPage=8;
constexpr int pages=(count+perPage-1)/perPage;
inline int indexOf(int id){
    for(int i=0;i<count;i++)if(faces[i].id==id)return i;
    return 0;
}
inline int validated(int id){return faces[indexOf(id)].id;}
inline bool cityHit(int id,int x,int y,bool banner){
    if(id==dashboard)return x>=155 && x<270 && y>=200;
    if(id==ModernClock::outlook)return x>=5 && x<119 && y>=61 && y<(banner?109:121);
    return id==MatrixClock::forecastFace && x>=150 && x<295 && y<28;
}
}

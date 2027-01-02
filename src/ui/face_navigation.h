#pragma once
#include "agenda_face.h"
#include "calendar_clock.h"
#include "world_time.h"
#include "time_tools.h"
#include "christmas_clock.h"
#include "matrix_clock.h"
#include "modern_clock.h"
#include "new_year_clock.h"

namespace FaceNavigation {
constexpr int lightDashboard=-3, dashboard=-2, animation=-1;
constexpr bool isDashboard(int id){return id==dashboard || id==lightDashboard;}
struct Face { int id; const char *name; };
constexpr Face faces[]={
    {dashboard,"Dashboard"}, {lightDashboard,"Light Dashboard"}, {animation,"Animation"},
    {WorldTime::face,"World Time"},
    {TimeTools::firstFace,"Alarm"},{TimeTools::firstFace+1,"Timer"},{TimeTools::firstFace+2,"Stopwatch"}, {0,"Clock & date"}, {ModernClock::planner,"Modern Planner"},
    {ModernClock::outlook,"Modern Outlook"}, {1,"Temp range"},
    {2,"Climate"}, {3,"Weather console"},
    {MatrixClock::face,"Matrix"}, {CalendarClock::matrixFace,"Matrix Calendar"},
    {MatrixClock::forecastFace,"Matrix Forecast"}, {MatrixClock::combinedFace,"Matrix Planner"},
    {CalendarClock::face,"Calendar"}, {CalendarClock::weatherFace,"Weather Calendar"},
    {NewYearClock::face,"New Year"}, {ChristmasClock::face,"Christmas"}, {NewYearClock::lightFace,"New Year Light"},
    {NewYearClock::villageFace,"New Year Village"}, {AgendaFace::face,"Agenda"}
};
constexpr int count=sizeof(faces)/sizeof(faces[0]), perPage=8;
constexpr int pages=(count+perPage-1)/perPage;
inline int indexOf(int id){
    for(int i=0;i<count;i++)if(faces[i].id==id)return i;
    return 0;
}
inline int validated(int id){return faces[indexOf(id)].id;}
// Keep the forecast column and any event banner outside the month target.
inline bool calendarHit(int id,int x,int y,bool banner){
    if(x<0 || x>=320 || y<0 || y>=240)return false;
    if(id==ModernClock::planner)
        return (x>=196 && y<28) || (x<200 && y>=62 && y<(banner?209:233));
    if(id==MatrixClock::combinedFace)return x<202 && y>=50 && y<210;
    if(id==CalendarClock::weatherFace && x<191 && y>=39 && y<61)return true;
    if((id==CalendarClock::face || id==CalendarClock::matrixFace) && x>=210 && y<61)return true;
    return (id==CalendarClock::face || id==CalendarClock::weatherFace ||
            id==CalendarClock::matrixFace) && y>=61 && y<(banner?210:240);
}
inline bool cityHit(int id,int x,int y,bool banner){
    if(isDashboard(id))return x>=155 && x<270 && y>=200;
    if(id==ModernClock::outlook)return x>=5 && x<119 && y>=61 && y<(banner?109:121);
    return id==MatrixClock::forecastFace && x>=150 && x<295 && y<28;
}
}

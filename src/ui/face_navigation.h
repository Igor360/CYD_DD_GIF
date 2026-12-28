#pragma once
#include "calendar_clock.h"
#include "christmas_clock.h"
#include "matrix_clock.h"
#include "modern_clock.h"
#include "new_year_clock.h"

namespace FaceNavigation {
constexpr int order[]={0,ModernClock::planner,ModernClock::outlook,1,2,3,
        MatrixClock::face,NewYearClock::face,ChristmasClock::face,
        CalendarClock::face,CalendarClock::weatherFace,CalendarClock::matrixFace,
        MatrixClock::forecastFace,MatrixClock::combinedFace,-1};
// Store stable face IDs independently of the order used for tapping.
constexpr int dashboard=-2, animation=-1;
inline int validated(int id){
    if(id==animation)return animation;
    for(int i=0;order[i]!=-1;++i)if(id==order[i])return id;
    return dashboard;
}
// Event and forecast card taps are handled before this function.
inline int next(int face,int x,int y){
    if(y>=120 || (ModernClock::active(face) && y>=60))return -1;
    if(x>=220){
        if(face==0)return MatrixClock::face;
        if(face==MatrixClock::face)return CalendarClock::matrixFace;
    }
    for(int i=0;order[i]!=-1;++i)
        if(order[i]==face)return order[i+1];
    return -1;
}
}

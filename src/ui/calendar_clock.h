#pragma once
#include <time.h>
namespace CalendarClock {
constexpr int face=7;
constexpr int weatherFace=face+1, matrixFace=13;
void drawMatrix(const tm &local,bool banner,unsigned long now);
void draw(const tm &local,bool banner,bool weather=false);
}

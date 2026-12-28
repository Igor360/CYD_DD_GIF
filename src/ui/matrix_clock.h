#pragma once
#include <time.h>
namespace MatrixClock {
constexpr int face=4,forecastFace=9,combinedFace=10;
int combinedDay(int x,int y);
void drawCombined(const tm &local,bool eventVisible,unsigned long now);
int forecastDay(int x,int y);
void drawForecast(const tm &local,bool eventVisible,unsigned long now);
constexpr unsigned long interval=100;
void draw(const tm &local,bool eventVisible,unsigned long now);
}

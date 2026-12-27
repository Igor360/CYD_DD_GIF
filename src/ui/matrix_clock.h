#pragma once
#include <time.h>
namespace MatrixClock {
constexpr int face=4;
constexpr unsigned long interval=100;
void draw(const tm &local,bool eventVisible,unsigned long now);
}

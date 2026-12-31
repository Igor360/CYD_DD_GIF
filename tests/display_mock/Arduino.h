#pragma once
#include <stdint.h>
static struct { void printf(const char*,...){} } Serial;
inline unsigned long millis(){return 0;}
inline void delay(int){}
static struct { int getFreeHeap(){return 0;} } ESP;

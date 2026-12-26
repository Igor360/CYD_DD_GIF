#pragma once
#include "touch_filter.h"
#include <XPT2046_Touchscreen.h>
namespace TouchInput {
void begin();
Event poll();
TS_Point rawPoint();
void flush();
}

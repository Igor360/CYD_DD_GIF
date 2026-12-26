// Simulate Arduino.h being included before gif_check.h in clock_web.cpp.
// Compile this translation unit separately from gif_check.cpp.
#include <stdint.h>
static inline uint16_t makeWord(uint16_t value){return value;}
#define word(...) makeWord(__VA_ARGS__)
#include "gif_check.cpp"

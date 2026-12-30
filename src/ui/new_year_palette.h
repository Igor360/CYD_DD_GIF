#pragma once
#include <stdint.h>

namespace NewYearPalette {
// Each sprite key occupies its own RGB332 slot. Expand it only on this face.
struct Color { uint16_t key, night, day; };
constexpr Color sky   {0x2004,0x0844,0xffff};
constexpr Color year  {0xfe89,0xfea6,0xb1c0};
constexpr Color date  {0xbfff,0xbfff,0x01ee};
constexpr Color tree  {0x04b2,0x04d1,0x03cb};
constexpr Color bough {0x76db,0x4698,0x05d1};
constexpr Color snow  {0x6437,0x6457,0x5cb8};
constexpr Color clockInk{0xe01f,0xf7fe,0x0888};
constexpr Color flash {0x6094,0xffff,0x6094};
constexpr Color sparks{0xfb58,0xfb58,0xd030};
constexpr Color colors[]={sky,year,date,tree,bough,snow,clockInk,flash,sparks};
}

#pragma once
#include <stdint.h>

namespace NewYearPalette {
// Each sprite key occupies its own RGB332 slot. Expand it only on this face.
struct Color { uint16_t key, night, day; };
constexpr Color sky   {0x2004,0x0025,0xffff};
constexpr Color year  {0xfe89,0xfe40,0xc980};
constexpr Color date  {0xbfff,0x37ff,0x0212};
constexpr Color tree  {0x04b2,0x0669,0x0446};
constexpr Color bough {0x76db,0x07ef,0x05ab};
constexpr Color snow  {0x6437,0x2d9f,0x14d8};
constexpr Color clockInk{0xe01f,0xf7fe,0x0888};
constexpr Color flash {0x6094,0xffff,0x700f};
constexpr Color sparks{0xfb58,0xf817,0xd00e};
constexpr Color colors[]={sky,year,date,tree,bough,snow,clockInk,flash,sparks};
}

#ifndef WW_COLOR_H
#define WW_COLOR_H

#include "d6types.h"

u16 Color__24to16(u32 color);
u32 Color__Midpoint24(u32 first, u32 last, float fraction);
void Color__Gradient16(u32 first, u32 last, u16 *colors, int count);

#endif

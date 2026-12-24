#ifndef WW_BMP16_H
#define WW_BMP16_H

#include "d6types.h"
#include "bitmap.h"

Bmp16 *Bmp16_LoadFromBMP(const char *name);
Bmp16 *Bmp16_MaskLoadFromBMP(const char *name, u32 key);

#endif

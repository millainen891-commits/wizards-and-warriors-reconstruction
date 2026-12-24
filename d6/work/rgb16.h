#ifndef WW_RGB16_H
#define WW_RGB16_H

#include "d6types.h"

#define RGB_555 (555)
#define RGB_565 (565)

#define RED555_MASK (0x7c00)
#define GREEN555_MASK (0x03e0)
#define BLUE555_MASK (0x001f)
#define HALF555_MASK (0x7bde)
#define HALFWHITE555 (0x4210)

#define RED565_MASK (0xf800)
#define GREEN565_MASK (0x07e0)
#define BLUE565_MASK (0x001f)
#define HALF565_MASK (0xf79e)
#define HALFWHITE565 (0x8410)

#define RED555(color) ((((color) >> 10) << 3) & 255)
#define GREEN555(color) ((((color) >> 5) << 3) & 255)
#define BLUE555(color) (((color) << 3) & 255)

#define RED565(color) ((((color) >> 11) << 3) & 255)
#define GREEN565(color) ((((color) >> 5) << 2) & 255)
#define BLUE565(color) (((color) << 3) & 255)

#define MAKE555(red, green, blue) ((((red) >> 3) << 10) + (((green) >> 3) << 5) + ((blue) >> 3))
#define MAKE565(red, green, blue) ((((red) >> 3) << 11) + (((green) >> 2) << 5) + ((blue) >> 3))

#define FIXEDTO555(red, green, blue) (((((red) >> 11) & 31) << 10) \
	+ ((((green) >> 11) & 31) << 5) \
	+ (((blue) >> 11) & 31))

#define FIXEDTO565(red, green, blue) (((((red) >> 11) & 31) << 11) \
	+ ((((green) >> 10) & 63) << 5) \
	+ (((blue) >> 11) & 31))

#define RGB565TO555(color) ((((color) & RED565_MASK) >> 11 << 10) \
	+ (((color) & GREEN565_MASK) >> 6 << 5) \
	+ ((color) & BLUE565_MASK))

u16 *MakeRGB16FromBMP(const char *name);

#endif

#ifndef WW_BITMAP_H
#define WW_BITMAP_H

#include "d6types.h"
#include "rect.h"
#include "pal16.h"

#define BMP_COLORKEY (0xff00)

typedef struct {
	Size size;
	u8 *surface;
	Pal16 *palette;
	struct CacheItem *cache;
} Bitmap;

typedef struct {
	Size size;
	u8 *surface;
} Bmp16;

typedef struct {
	Size size;
	int nColors;
	u16 *surface;
	u16 *palette;
} Bmp2K;

extern Pal16 *gPal16;

Bitmap *Bitmap_Create(Size size);
Bitmap *Bitmap_LoadFromBMP(const char *name);
void Bitmap_Free(void *image);

#endif

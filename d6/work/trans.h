#ifndef WW_TRANS_H
#define WW_TRANS_H

#include "d6types.h"
#include "pal16.h"
#include "bitmap.h"
#include "canvas.h"

struct Trans {
	u16 width;
	u16 height;
	u32 *offsets;
	u8 *surface;
	u32 size;
	Pal16 *palette;
};

void Trans_Decode(Trans *f, Bitmap *bitmap);
Trans *Trans_Encode(Bitmap *bitmap);
void Trans_Draw(const Trans *f, Canvas *canvas, int x, int y);
void Trans_DrawScaled(const Trans *f, Canvas *canvas, Canvas *zbuf, int x, int y, int width, int height, u8
	light, u16 depth);
void Trans_DrawScaledZ(const Trans *f, Canvas *canvas, Canvas *zbuf, int x, int y, int width, int height, u8
	light, u16 depth);

#endif

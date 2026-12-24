#include <stdlib.h>
#include <stdio.h>
#include "fixed.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "winmain.h"
#include "bitmap.h"

extern void asm_AffineLineLight16ZBufTrans(int, int, int, int, int, int, unsigned short *, unsigned short *,
	unsigned char *, int, int, unsigned char);
extern void asm_AffineLineLight16ZBuf(int, int, int, int, int, int, unsigned short *, unsigned short *, unsigned char *,
	int, int, unsigned char);
extern void asm_AffineLineLight16(int, int, int, int, int, int, unsigned short *, unsigned char *, int);
extern void asm_AffineLineTrans(int, int, int, int, int, int, unsigned char *, unsigned char *);
extern void asm_AffineLine(int, int, int, int, int, int, unsigned char *, unsigned char *);

#define RECIPROCAL_EIGHT(n) 65536 / (n), 65536 / ((n) + 1), 65536 / ((n) + 2), 65536 / ((n) + 3), \
	65536 / ((n) + 4), 65536 / ((n) + 5), 65536 / ((n) + 6), 65536 / ((n) + 7)
static int divTable[128] = {
	RECIPROCAL_EIGHT(1), RECIPROCAL_EIGHT(9), RECIPROCAL_EIGHT(17), RECIPROCAL_EIGHT(25),
	RECIPROCAL_EIGHT(33), RECIPROCAL_EIGHT(41), RECIPROCAL_EIGHT(49), RECIPROCAL_EIGHT(57),
	RECIPROCAL_EIGHT(65), RECIPROCAL_EIGHT(73), RECIPROCAL_EIGHT(81), RECIPROCAL_EIGHT(89),
	RECIPROCAL_EIGHT(97), RECIPROCAL_EIGHT(105), RECIPROCAL_EIGHT(113), RECIPROCAL_EIGHT(121)
};

unsigned char gRightSide[12000], gLeftSide[12000];
Pal16 *gPal16;

Bitmap *Bitmap_Create(Size size)
{
	Bitmap *bmp = D6malloc(sizeof(*bmp));
	unsigned char *pixels;

	bmp->size = size;
	pixels = D6malloc(size.width * size.height);
	bmp->cache = NULL;
	bmp->surface = pixels;
	bmp->palette = gDefaultPal16;
	return bmp;
}

Bitmap *Bitmap_LoadFromBMP(const char *name)
{
	FILE *fp;
	Bitmap *bmp;
	int offset;
	unsigned char pad[4];
	int height;
	int width;
	int pitch, row;

	fp = fopen(name, "rb");
	if (!fp) {
		sprintf(zStr, "DEEP6: Bitmap_Load Error On %s", name);
		D6Err(zStr);
		return NULL;
	}
	fseek(fp, 10, SEEK_SET);
	fread(&offset, 4, 1, fp);
	fseek(fp, 18, SEEK_SET);
	fread(&width, 4, 1, fp);
	fread(&height, 4, 1, fp);
	pitch = width & 3 ? (width & ~3) + 4 : width;
	bmp = D6malloc(sizeof(*bmp));
	bmp->surface = D6malloc(width * height);
	bmp->size.width = width;
	bmp->size.height = height;
	fseek(fp, offset, SEEK_SET);
	for (row = bmp->size.height - 1; row >= 0; row--) {
		fread(bmp->surface + row * bmp->size.width, bmp->size.width, 1, fp);
		fread(pad, pitch - bmp->size.width, 1, fp);
	}
	bmp->palette = gDefaultPal16;
	bmp->cache = NULL;
	fclose(fp);
	return bmp;
}

void Bitmap_Free(void *image)
{
	Bitmap *bmp = image;

	free(bmp->surface);
	free(bmp);
}

void footest(int u, int v, int du, int dv, int n, int width,
	unsigned short *dst, unsigned short *depth, const unsigned char *texture,
	int z, int dz, unsigned char light)
{
	unsigned short i;
	unsigned char color;

	for (i = 0; i < n; i++) {
		if (*depth < z) {
			*depth = z;
			color = *(texture + ((v >> 16) * width) + (u >> 16));
			*dst = gPal16->shade[light][color];
		}
		u += du;
		depth++;
		v += dv;
		z += dz;
		dst++;
	}
}

void Bitmap_AffineLineFlat(Bitmap *bitmap, unsigned short *dest, unsigned short *depth, int count, int width,
	int clipped, int u, int v, int endU, int endV, unsigned char light, int z, int endZ, unsigned char transparent)
{
	int x, y, du, dv, reciprocal, dz;

	if (!light)
		return;
	if (width <= 128)
		reciprocal = divTable[width - 1];
	else
		reciprocal = fixedDivide(65536, width << 16);
	du = fixedMultiply(endU - u, reciprocal);
	dv = fixedMultiply(endV - v, reciprocal);
	x = u;
	y = v;
	dz = fixedMultiply(endZ - z, reciprocal);
	if (clipped) {
		x = u + du * clipped;
		y = v + dv * clipped;
		z += dz * clipped;
	}
	if (transparent)
		asm_AffineLineLight16ZBufTrans(y, x, dv, du, count, bitmap->size.width, dest, depth,
		    bitmap->surface + (y >> 16) * bitmap->size.width + (x >> 16), z, dz, light);
	else
		asm_AffineLineLight16ZBuf(y, x, dv, du, count, bitmap->size.width, dest, depth,
		    bitmap->surface + (y >> 16) * bitmap->size.width + (x >> 16), z, dz, light);
}

static void fillZBuf(unsigned short *depth, int z, int dz, int count)
{
	int i;

	for (i = 0; i < count; i++) {
		*depth++ = z;
		z += dz;
	}
}

void Bitmap_AffineLineGouraud(Bitmap *bitmap, unsigned short *dest, unsigned short *depth, int count, int width,
	int clipped, int u, int v, int endU, int endV, unsigned char firstLight, unsigned char lastLight, int z, int endZ)
{
	int x, y, du, dv, reciprocal, dz;

	if (!((firstLight + lastLight) >> 1))
		return;
	if (width <= 128)
		reciprocal = divTable[width - 1];
	else
		reciprocal = fixedDivide(65536, width << 16);
	du = fixedMultiply(endU - u, reciprocal);
	dv = fixedMultiply(endV - v, reciprocal);
	x = u;
	y = v;
	dz = fixedMultiply(endZ - z, reciprocal);
	if (clipped) {
		x = u + du * clipped;
		y = v + dv * clipped;
	}
	asm_AffineLineLight16(y, x, dv, du, count, bitmap->size.width, dest,
	    bitmap->surface + (y >> 16) * bitmap->size.width + (x >> 16), (firstLight + lastLight) >> 1);
	fillZBuf(depth, z, dz, count);
}

void Bitmap_AffineLinePlain8(Bitmap *bitmap, unsigned char *dest, int count, int width,
	int clipped, int u, int v, int endU, int endV, unsigned char transparent)
{
	int x, y, du, dv, reciprocal;

	if (width <= 128)
		reciprocal = divTable[width - 1];
	else
		reciprocal = fixedDivide(65536, width << 16);
	du = fixedMultiply(endU - u, reciprocal);
	dv = fixedMultiply(endV - v, reciprocal);
	x = u;
	y = v;
	if (clipped) {
		x = u + du * clipped;
		y = v + dv * clipped;
	}
	if (transparent)
		asm_AffineLineTrans(y, x, dv, du, count, bitmap->size.width, dest,
		    bitmap->surface + (y >> 16) * bitmap->size.width + (x >> 16));
	else
		asm_AffineLine(y, x, dv, du, count, bitmap->size.width, dest,
		    bitmap->surface + (y >> 16) * bitmap->size.width + (x >> 16));
}

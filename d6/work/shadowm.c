#include <stdlib.h>
#include <stdio.h>
#include "d6glob.h"
#include "globals.h"
#include "winmain.h"
#include "rgb16.h"

typedef struct {
	u16 width;
	u16 height;
	u16 used;
	u16 *data;
} ShadowMask;

ShadowMask *ShadowMask_Create(void)
{
	ShadowMask *mask = malloc(sizeof(*mask));

	if (!mask) {
		sprintf(zStr, "Couldn't alloc space for shadowmask!");
		D6Err(zStr);
		return 0;
	}
	mask->width = 0;
	mask->height = 0;
	mask->used = 0;
	mask->data = 0;
	return mask;
}

void ShadowMask_Free(ShadowMask *mask)
{
	if (mask) {
		if (mask->data) {
			free(mask->data);
			mask->data = 0;
		}
		free(mask);
	}
}

void ShadowMask_EncodeLine(ShadowMask *mask, Bitmap *bmp, int y)
{
	unsigned i, x;
	int row;
	u16 skipStart, runStart;

	i = mask->used;
	x = 0;
	row = bmp->size.width * y;
	while (x < mask->width) {
		skipStart = x;
		while (bmp->surface[row + x] == 0)
			x++;
		if (x >= mask->width)
			x = mask->width;
		mask->data[i++] = x - skipStart;
		if (x == mask->width)
			break;
		runStart = x;
		while (bmp->surface[row + x] != 0)
			x++;
		if (x >= mask->width)
			x = mask->width;
		mask->data[i++] = x - runStart;
	}
	mask->data[i++] = 0;
	mask->used += i - mask->used;
}

ShadowMask *ShadowMask_CreateFromBitmap(Bitmap *bmp)
{
	ShadowMask *mask = ShadowMask_Create();
	int y;

	if (!mask) {
		sprintf(zStr, "Error creating ShadowMask from Bitmap!");
		D6Err(zStr);
		return 0;
	}
	mask->width = bmp->size.width;
	mask->height = bmp->size.height;
	mask->data = malloc(mask->width * mask->height * sizeof(u16));
	if (!mask->data) {
		sprintf(zStr, "Error allocating ShadowMask surface!");
		D6Err(zStr);
		return 0;
	}
	for (y = 0; y < mask->height; y++)
		ShadowMask_EncodeLine(mask, bmp, y);
	mask->data = realloc(mask->data, sizeof(u16) * mask->used);
	if (!mask->data) {
		sprintf(zStr, "Error allocating ShadowMask surface!");
		D6Err(zStr);
		return 0;
	}
	return mask;
}

ShadowMask *ShadowMask_LoadFromBMP(char *name)
{
	Bitmap *bmp = Bitmap_LoadFromBMP(name);
	ShadowMask *mask;

	if (!bmp) {
		sprintf(zStr, "Error loading bitmap: %s", name);
		D6Err(zStr);
		return 0;
	}
	mask = ShadowMask_CreateFromBitmap(bmp);
	if (!mask) {
		sprintf(zStr, "Error creating shadowmask from bitmap struct");
		D6Err(zStr);
		return 0;
	}
	Bitmap_Free(bmp);
	return mask;
}

void ShadowMask_Draw565(int x, int y, Canvas *canvas, ShadowMask *mask)
{
	int i, row, count;
	u16 height, column, color;
	u16 *run, *pixel;

	if (!mask)
		return;
	run = mask->data;
	height = mask->height;
	if (y > canvas->size.height || x > canvas->size.width || x + canvas->size.width < 0 || y + canvas->size.height < 0)
		return;
	if (y + height > canvas->size.height)
		height = canvas->size.height - y;
	if (y < 0) {
		row = -y;
		for (i = 0; i < row;)
			if (*run++ == 0)
				i++;
	} else
		row = 0;
	for (; row < height; row++) {
		pixel = &((u16 *)canvas->surface)[(y + row) * canvas->size.width + x];
		column = 0;
		count = *run++;
		if (column + count > canvas->size.width)
			count = canvas->size.width - column;
		column += count;
		pixel += count;
		while (*run) {
			count = *run++;
			if (column + count > canvas->size.width)
				count = canvas->size.width - column;
			for (i = 0; i < count; i++) {
				color = *pixel;
				color = color & HALF565_MASK;
				color = color >> 1;
				*pixel = color;
				column++;
				pixel++;
			}
			if (*run) {
				count = *run++;
				if (column + count > canvas->size.width)
					count = canvas->size.width - column;
				pixel += count;
			}
		}
		run++;
	}
}

void ShadowMask_Draw555(int x, int y, Canvas *canvas, ShadowMask *mask)
{
	int i, row, count;
	u16 height, column, color;
	u16 *run, *pixel;

	if (!mask)
		return;
	run = mask->data;
	height = mask->height;
	if (y > canvas->size.height || x > canvas->size.width || x + canvas->size.width < 0 || y + canvas->size.height < 0)
		return;
	if (y + height > canvas->size.height)
		height = canvas->size.height - y;
	if (y < 0) {
		row = -y;
		for (i = 0; i < row;)
			if (*run++ == 0)
				i++;
	} else
		row = 0;
	for (; row < height; row++) {
		pixel = &((u16 *)canvas->surface)[(y + row) * canvas->size.width + x];
		column = 0;
		count = *run++;
		if (column + count > canvas->size.width)
			count = canvas->size.width - column;
		column += count;
		pixel += count;
		while (*run) {
			count = *run++;
			if (column + count > canvas->size.width)
				count = canvas->size.width - column;
			for (i = 0; i < count; i++) {
				color = *pixel;
				color = color & HALF555_MASK;
				color = color >> 1;
				*pixel = color;
				column++;
				pixel++;
			}
			if (*run) {
				count = *run++;
				if (column + count > canvas->size.width)
					count = canvas->size.width - column;
				pixel += count;
			}
		}
		run++;
	}
}

void ShadowMask_Draw(int x, int y, Canvas *canvas, ShadowMask *mask)
{
	if (gRGBBitsType == RGB_555)
		ShadowMask_Draw555(x, y, canvas, mask);
	else
		ShadowMask_Draw565(x, y, canvas, mask);
}

#include <stdio.h>
#include <stdlib.h>
#include "d6alloc.h"
#include "d6glob.h"
#include "globals.h"
#include "winmain.h"
#include "rgb16.h"
#include "pal2k.h"

Bmp2K *Bmp2K_LoadFromM2K(char *name)
{
	Bmp2K *bmp;
	int i, r, g, b;
	u16 color;
	FILE *file = fopen(name, "rb");

	if (!file) {
		sprintf(zStr, "DEEP6: Bmp2K_Load Error On %s", name);
		D6Err(zStr);
		return NULL;
	}
	bmp = D6malloc(sizeof(*bmp));
	fread(&bmp->size.width, sizeof(int), 1, file);
	fread(&bmp->size.height, sizeof(int), 1, file);
	fread(&bmp->nColors, sizeof(int), 1, file);
	bmp->palette = D6malloc(2048 * sizeof(u16));
	fread(bmp->palette, 2048 * sizeof(u16), 1, file);
	bmp->surface = D6malloc(bmp->size.width * 2 * bmp->size.height);
	fread(bmp->surface, bmp->size.width * 2, bmp->size.height, file);
	fclose(file);
	if (gRGBBitsType == RGB_555) {
		for (i = 0; i < bmp->nColors; i++) {
			color = bmp->palette[i];
			r = ((color >> 11) << 3) & 255;
			g = ((color >> 5) << 2) & 255;
			b = (color << 3) & 255;
			bmp->palette[i] = ((r >> 3) << 10) + ((g >> 3) << 5) + (b >> 3);
		}
	}
	return bmp;
}

void Bmp2K_Free(Bmp2K *bmp)
{
	if (bmp) {
		if (bmp->palette)
			free(bmp->palette);
		if (bmp->surface)
			free(bmp->surface);
		free(bmp);
	}
}

#include <stdlib.h>
#include <stdio.h>
#include "d6alloc.h"
#include "palette.h"

Palette *Palette_Load(const char *name)
{
	FILE *fp = fopen(name, "rb");
	Palette *pal;

	if (!fp)
		return NULL;
	pal = D6malloc(sizeof(*pal));
	fread(pal, sizeof(*pal), 1, fp);
	fclose(fp);
	return pal;
}

void Palette_Free(Palette *pal)
{
	if (pal)
		free(pal);
}

Palette *Palette_LoadFromBMP(const char *name)
{
	u8 colors[256][4];
	Palette *pal = D6malloc(sizeof(*pal));
	FILE *fp;
	int i;

	if (!pal)
		return NULL;
	fp = fopen(name, "rb");
	if (!fp)
		return NULL;
	fseek(fp, 54, SEEK_SET);
	fread(colors, 256, 4, fp);
	for (i = 0; i < NUM_COLORS; i++) {
		pal->colors[i].r = colors[i][2];
		pal->colors[i].g = colors[i][1];
		pal->colors[i].b = colors[i][0];
	}
	fclose(fp);
	return pal;
}

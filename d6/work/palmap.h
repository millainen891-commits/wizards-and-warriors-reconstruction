#ifndef WW_PALMAP_H
#define WW_PALMAP_H

#include "d6types.h"
#include "rgb.h"

extern int *cubeArray;
extern RGB *colArray;

void HSV_to_RGB(HSV *in, RGB *out);
void RGB_to_HSV(RGB *in, HSV *out);
int CubeMin(int cube, int count, int channel);
int CubeMax(int cube, int count, int channel);
void Palmap_Reduce(RGB *colors, int palettes, Model *model);
void Palmap_RemapTexture(RGB *palette, int width, int height, u8 *pixels);

#endif

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "camera.h"
#include "gamestat.h"
#include "breakpoint.h"
#include "bmp16.h"
#include "cardctrl.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "d6win95.h"
#include "globals.h"
#include "menu.h"
#include "msgreq.h"
#include "pal2k.h"
#include "palmap.h"
#include "screen.h"
#include "winmain.h"

#define PAL2048_MAXLISTSIZE (65536)
#define PAL2048_NUMCOLORS (2048)

int colorListIDX = 0, actualPAL2048Colors = 0;
u16 *colorList;
Bmp16 *gSkyPal, *gSkyBack;
RGB *pal2048Pal;
u16 *pal2048;

void InitPal2048(void)
{
	actualPAL2048Colors = 0;
	colorListIDX = 0;
	pal2048 = malloc(PAL2048_NUMCOLORS * sizeof(*pal2048));
	pal2048Pal = malloc(PAL2048_NUMCOLORS * sizeof(*pal2048Pal));
	colArray = NULL;
}

void DonePal2048(void)
{
	free(pal2048Pal);
	free(pal2048);
	if (colArray) {
		free(colArray);
		colArray = NULL;
	}
}

void AddRGBToColorList(u16 color)
{
	int i;

	for (i = 0; i < colorListIDX; i++)
		if (colorList[i] == color)
			return;
	colorList[colorListIDX++] = color;
	if (colorListIDX > PAL2048_MAXLISTSIZE)
		D6Err("PAL2048_MAXLISTSIZE EXCEEDED!");
}

void CreateColorList(Bmp16 *bmp)
{
	int x, y;
	u16 *pixel, color;

	colorListIDX = 0;
	colorList = malloc(PAL2048_MAXLISTSIZE * sizeof(*colorList));
	pixel = (u16 *)bmp->surface;
	for (y = 0; y < bmp->size.height; y++)
		for (x = 0; x < bmp->size.width; x++) {
			color = *pixel;
			AddRGBToColorList(color);
			pixel++;
		}
	sprintf(zStr, "Number Of 16Bit Colors in Image = %d", colorListIDX);
	D6Debug(zStr, 1);
	if (colArray) {
		free(colArray);
		colArray = NULL;
	}
	colArray = malloc(colorListIDX * 3);
	for (x = 0; x < colorListIDX; x++) {
		color = colorList[x];
		colArray[x].r = ((color >> 11) << 3) & 255;
		colArray[x].g = ((color >> 5) << 2) & 255;
		colArray[x].b = (color << 3) & 255;
	}
	free(colorList);
}

int Pal2048_find_closest_match(RGB *palette, RGB color)
{
	int i, index = 0, best = 1000000;
	int r, g, b, difference;

	for (i = 0; i < actualPAL2048Colors; i++) {
		r = abs(palette[i].r - color.r);
		b = abs(palette[i].b - color.b);
		g = abs(palette[i].g - color.g);
		difference = r + b + g;
		if (difference < best) {
			index = i;
			best = difference;
		} else if (difference == best) {
			if (color.r > color.g && color.r > color.b) {
				if (r < abs(palette[index].r - color.r))
					index = i;
			} else if (color.g > color.r && color.g > color.b) {
				if (b < abs(palette[index].g - color.g))
					index = i;
			} else if (color.b > color.r && color.b > color.g) {
				if (g < abs(palette[index].b - color.b))
					index = i;
			}
		}
	}
	return index;
}

void Pal2048_map_Reduce(Bmp16 *bmp)
{
	int maximum, minimum, middle;
	int i, j, k;
	int split, axis;
	int *rMax, *gMax, *bMax, *rMin, *gMin, *bMin;
	int active;

	active = 1;
	split = 0;
	axis = 0;
	CreateColorList(bmp);
	cubeArray = calloc(colorListIDX, sizeof(*cubeArray));
	rMax = malloc(colorListIDX * sizeof(int));
	gMax = malloc(colorListIDX * sizeof(int));
	bMax = malloc(colorListIDX * sizeof(int));
	rMin = malloc(colorListIDX * sizeof(int));
	gMin = malloc(colorListIDX * sizeof(int));
	bMin = malloc(colorListIDX * sizeof(int));
	do {
		maximum = -1;
		minimum = 267;
		for (i = 0; i < colorListIDX; i++) {
			rMax[i] = -1;
			gMax[i] = -1;
			bMax[i] = -1;
			rMin[i] = 257;
			gMin[i] = 257;
			bMin[i] = 257;
		}
		for (j = 0; j < colorListIDX; j++) {
			if (colArray[j].r > rMax[cubeArray[j]])
				rMax[cubeArray[j]] = colArray[j].r;
			if (colArray[j].r < rMin[cubeArray[j]])
				rMin[cubeArray[j]] = colArray[j].r;
			if (colArray[j].g > gMax[cubeArray[j]])
				gMax[cubeArray[j]] = colArray[j].g;
			if (colArray[j].g < gMin[cubeArray[j]])
				gMin[cubeArray[j]] = colArray[j].g;
			if (colArray[j].b > bMax[cubeArray[j]])
				bMax[cubeArray[j]] = colArray[j].b;
			if (colArray[j].b < bMin[cubeArray[j]])
				bMin[cubeArray[j]] = colArray[j].b;
		}
		maximum = -1;
		minimum = 257;
		for (k = 0; k < active; k++) {
			if (rMax[k] - rMin[k] > maximum - minimum) {
				axis = 0;
				split = k;
				maximum = rMax[k];
				minimum = rMin[k];
			}
			if (gMax[k] - gMin[k] > maximum - minimum) {
				axis = 1;
				split = k;
				maximum = gMax[k];
				minimum = gMin[k];
			}
			if (bMax[k] - bMin[k] > maximum - minimum) {
				axis = 2;
				split = k;
				maximum = bMax[k];
				minimum = bMin[k];
			}
		}
		middle = minimum + (maximum - minimum) / 2;
		for (i = 0; i < colorListIDX; i++) {
			if (cubeArray[i] == split) {
				if (axis == 0) {
					if (colArray[i].r > middle)
						cubeArray[i] = active;
				} else if (axis == 1) {
					if (colArray[i].g > middle)
						cubeArray[i] = active;
				} else if (colArray[i].b > middle)
					cubeArray[i] = active;
			}
		}
		active++;
	} while (active < PAL2048_NUMCOLORS && active < colorListIDX);
	actualPAL2048Colors = active;
	for (i = 0; i < actualPAL2048Colors; i++) {
		maximum = CubeMax(i, colorListIDX, 0);
		minimum = CubeMin(i, colorListIDX, 0);
		pal2048Pal[i].r = minimum + (maximum - minimum) / 2;
		maximum = CubeMax(i, colorListIDX, 1);
		minimum = CubeMin(i, colorListIDX, 1);
		pal2048Pal[i].g = minimum + (maximum - minimum) / 2;
		maximum = CubeMax(i, colorListIDX, 2);
		minimum = CubeMin(i, colorListIDX, 2);
		pal2048Pal[i].b = minimum + (maximum - minimum) / 2;
		pal2048[i] = ((pal2048Pal[i].r >> 3) << 11) +
		    ((pal2048Pal[i].g >> 2) << 5) +
		    (pal2048Pal[i].b >> 3);
	}
	for (i = actualPAL2048Colors; i < PAL2048_NUMCOLORS; i++)
		pal2048[i] = 0;
	free(rMax);
	free(gMax);
	free(bMax);
	free(rMin);
	free(gMin);
	free(bMin);
	free(cubeArray);
}

void Pal2048_Palmap_RemapTexture(Bmp16 *bmp)
{
	int x, y, *map;
	RGB rgb;
	u16 *pixel, color;

	map = malloc(65536 * sizeof(*map));
	memset(map, -1, 65536 * sizeof(*map));
	pixel = (u16 *)bmp->surface;
	for (y = 0; y < bmp->size.height; y++) {
		for (x = 0; x < bmp->size.width; x++) {
			color = *pixel;
			if (map[color] != -1)
				*pixel = map[color];
			else {
				rgb.r = ((color >> 11) << 3) & 255;
				rgb.g = ((color >> 5) << 2) & 255;
				rgb.b = (color << 3) & 255;
				*pixel = map[color] = Pal2048_find_closest_match(pal2048Pal, rgb);
			}
			pixel++;
		}
	}
	free(map);
}

void SaveM2K(char *filename, Bmp16 *bmp)
{
	FILE *file = fopen(filename, "wb");

	fwrite(&bmp->size.width, sizeof(int), 1, file);
	fwrite(&bmp->size.height, sizeof(int), 1, file);
	fwrite(&actualPAL2048Colors, sizeof(int), 1, file);
	fwrite(pal2048, 2048 * sizeof(*pal2048), 1, file);
	fwrite(bmp->surface, bmp->size.width * 2, bmp->size.height, file);
	fclose(file);
	sprintf(zStr, "Saved BitMap2K = %s", filename);
	D6Debug(zStr, 1);
	if (gSkyDrop)
		Bmp2K_Free(gSkyDrop);
	gSkyDrop = Bmp2K_LoadFromM2K(filename);
}

void SavePAL2K(char *filename)
{
	FILE *file = fopen(filename, "wb");

	fwrite(&actualPAL2048Colors, sizeof(int), 1, file);
	fwrite(pal2048, 2048 * sizeof(*pal2048), 1, file);
	fclose(file);
	sprintf(zStr, "Saved Pal2K = %s", filename);
	D6Debug(zStr, 1);
}

void MakePal2048(Bmp16 *bmp)
{
	int x, y, i;
	u16 *row;

	for (y = 0, i = 0; y < 16; y++) {
		for (x = 0; x < 128; x++) {
			row = (u16 *)(bmp->surface + bmp->size.width * 2 * (y * 4));
			pal2048[i] = row[x * 4];
			i++;
		}
	}
	actualPAL2048Colors = 2048;
}

void Pal2048Convert(void)
{
	long offset, showPalette, mapped, left, rest, index, x, width, y, i;
	u16 *dest;

	ClearKeyStates();
	gEndDeep6 = 0;
	gGameState = GS_MAIN;
	offset = 0;
	mapped = 0;
	showPalette = 0;
	InitPal2048();
	gSkyBack = Bmp16_LoadFromBMP("SKYMTN00.BMP");
	gSkyPal = NULL;
	while (!gEndDeep6) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		Canvas_Clear(gCamera->canvas);
		Canvas_Clear(gCamera->depth);
		if (GetAsyncKeyState(VK_ESCAPE))
			gEndDeep6 = 1;
		if (GetAsyncKeyState(VK_F12))
			debugBreak();
		if (GetAsyncKeyState(VK_LEFT))
			offset = (offset + 1023) % 1024;
		if (GetAsyncKeyState(VK_RIGHT))
			offset = (offset + 1) % 1024;
		if (GetAsyncKeyState(VK_F1) & 1) {
			if (gSkyPal)
				Bitmap_Free(gSkyPal);
			gSkyPal = Bmp16_LoadFromBMP("SKYPAL01.BMP");
			MakePal2048(gSkyPal);
			mapped = 1;
			SavePAL2K("SKYDROP1.P2K");
			showPalette = 1;
			gSkyDrop->palette = pal2048;
		}
		if (GetAsyncKeyState(VK_F2) & 1) {
			if (gSkyPal)
				Bitmap_Free(gSkyPal);
			gSkyPal = Bmp16_LoadFromBMP("SKYPAL02.BMP");
			MakePal2048(gSkyPal);
			mapped = 1;
			SavePAL2K("SKYDROP2.P2K");
			showPalette = 1;
			gSkyDrop->palette = pal2048;
		}
		if (GetAsyncKeyState(VK_F3) & 1) {
			if (gSkyPal)
				Bitmap_Free(gSkyPal);
			gSkyPal = Bmp16_LoadFromBMP("SKYPAL03.BMP");
			MakePal2048(gSkyPal);
			mapped = 1;
			SavePAL2K("SKYDROP3.P2K");
			showPalette = 1;
			gSkyDrop->palette = pal2048;
		}
		if (GetAsyncKeyState(VK_F4) & 1) {
			if (gSkyPal)
				Bitmap_Free(gSkyPal);
			gSkyPal = Bmp16_LoadFromBMP("SKYPAL04.BMP");
			MakePal2048(gSkyPal);
			mapped = 1;
			SavePAL2K("SKYDROP4.P2K");
			showPalette = 1;
			gSkyDrop->palette = pal2048;
		}
		if (GetAsyncKeyState('F') & 1)
			mapped ^= 1;
		if (GetAsyncKeyState('P') & 1)
			showPalette ^= 1;
		if (GetAsyncKeyState('R') & 1) {
			Pal2048_map_Reduce(gSkyBack);
			Pal2048_Palmap_RemapTexture(gSkyBack);
			SaveM2K("SKYDROP.M2K", gSkyBack);
			sprintf(zStr, "ActualColors In Pal2048 = %d", actualPAL2048Colors);
			D6Debug(zStr, 1);
			mapped = 1;
			showPalette = 1;
		}
		if (showPalette) {
			index = 0;
			for (y = 0; y < 16; y++) {
				for (x = 0; x < 128; x++) {
					if (index < actualPAL2048Colors) {
						dest = (u16 *)(gCanvas->surface + (300 + y * 4) * gCanvas->pitch) + (64 + x * 4);
						for (i = 0; i < 4; i++) {
							dest[0] = pal2048[index];
							dest[1] = pal2048[index];
							dest[2] = pal2048[index];
							dest[3] = pal2048[index];
							dest = (u16 *)((u8 *)dest + gCanvas->pitch);
						}
						index++;
					}
				}
			}
		}
		width = gSkyBack->size.width - offset;
		if (width > WORLDVIEW_WIDTH)
			width = WORLDVIEW_WIDTH;
		left = WORLDVIEW_X + width;
		rest = WORLDVIEW_WIDTH - width;
		if (mapped) {
			D6_Bitmap_DrawAreaM2K(gSkyDrop, offset, 0, width, gSkyDrop->size.height, gCanvas, WORLDVIEW_X, 100);
			if (width < WORLDVIEW_WIDTH)
				D6_Bitmap_DrawAreaM2K(gSkyDrop, 0, 0, rest, gSkyDrop->size.height, gCanvas, left, 100);
			sprintf(zStr, "BITMAP2K .M2K X = %d", offset);
		} else {
			D6_Bitmap_DrawArea16(gSkyBack, offset, 0, width, gSkyBack->size.height, gCanvas, WORLDVIEW_X, 100);
			if (width < WORLDVIEW_WIDTH)
				D6_Bitmap_DrawArea16(gSkyBack, 0, 0, rest, gSkyBack->size.height, gCanvas, left, 100);
			sprintf(zStr, "BITMAP16 .BMP16 X = %d", offset);
		}
		D6Debug(zStr, 0);
		Screen_Update();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	if (gSkyPal)
		Bitmap_Free(gSkyPal);
	DonePal2048();
}

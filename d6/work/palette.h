#ifndef WW_PALETTE_H
#define WW_PALETTE_H

#include "d6types.h"
#include "rgb.h"

#define NUM_COLORS (256)
#define NUM_SHADES (32)
#define MAX_SHADE (31)

#define COLOR_WHITE (15)
#define COLOR_OFFWHITE (16)
#define COLOR_LIGHTGRAY (18)
#define COLOR_GRAY (21)
#define COLOR_MIDGRAY (23)
#define COLOR_DARKGRAY (29)
#define COLOR_RED (37)
#define COLOR_DARKRED (45)
#define COLOR_YELLOW (58)
#define COLOR_GREEN (76)
#define COLOR_DARKGREEN (78)
#define COLOR_BLUE (95)
#define COLOR_KEY (116)
#define COLOR_DARKPURPLE (127)
#define COLOR_BROWN (163)
#define COLOR_BLACK (191)
#define COLOR_DARKBROWN (221)
#define COLOR_UMBER (223)
#define COLOR_NEARBLACK (224)
#define COLOR_GOLD (235)
#define COLOR_BRIGHTGOLD (239)
#define COLOR_PALEYELLOW (240)

typedef struct {
	RGB colors[NUM_COLORS];
	u8 shade[NUM_SHADES][NUM_COLORS];
} Palette;

Palette *Palette_Load(const char *name);
void Palette_Free(Palette *pal);
Palette *Palette_LoadFromBMP(const char *name);

#endif

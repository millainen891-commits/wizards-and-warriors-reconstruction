#include <windows.h>
#include <string.h>
#include <stdio.h>
#include "bspfile.h"
#include "camera.h"
#include "gamestat.h"
#include "palette.h"
#include "rgb16.h"
#include "breakpoint.h"
#include "cardctrl.h"
#include "d6glob.h"
#include "d6win95.h"
#include "globals.h"
#include "menu.h"
#include "msgreq.h"
#include "palmap.h"
#include "rpal.h"
#include "screen.h"

#define DOMINANT_NONE (0)
#define DOMINANT_RED (1)
#define DOMINANT_GREEN (2)
#define DOMINANT_BLUE (3)

#define MIPREMAP_NONE (0)
#define MIPREMAP_HSV (1)
#define MIPREMAP_DOM (2)

TexWad *gMIPTEST_WAD = NULL;

void *GetTexBmpPtr(int tex, int mip)
{
	if (tex < 0 || tex >= gMIPTEST_WAD->texture_count)
		tex = 0;
	if (mip < 0 || mip > 3)
		mip = 0;
	return gMIPTEST_WAD->textures[tex]->mips[mip];
}

Pal16 *GetTexPalPtr(int tex)
{
	if (tex < 0 || tex >= gMIPTEST_WAD->texture_count)
		tex = 0;
	return gMIPTEST_WAD->palettes[gMIPTEST_WAD->textures[tex]->palette];
}

void InitMipTest(char *path)
{
	RPal__Init();
	gMIPTEST_WAD = LoadTexWad(path);
	if (!gMIPTEST_WAD) {
		sprintf(zStr, "ERROR: Can't Load %s", path);
		D6Debug(zStr, 1);
	}
}

void DoneMipTest(void)
{
	FreeTexWad(gMIPTEST_WAD);
	gMIPTEST_WAD = 0;
}

u16 MIPPAL16FadeHSV565(u16 pixel, float level)
{
	int r, g, b;
	RGB rgb;
	HSV hsv;

	r = (pixel >> 11) & 31;
	g = (pixel >> 5) & 63;
	b = pixel & 31;
	rgb.r = (r << 3) & 255;
	rgb.g = (g << 2) & 255;
	rgb.b = (b << 3) & 255;

	RGB_to_HSV(&rgb, &hsv);
	hsv.v *= (level + 1.0) / 32.0 + 0.015625;
	HSV_to_RGB(&hsv, &rgb);

	r = (rgb.r >> 3) & 31;
	g = (rgb.g >> 2) & 63;
	b = (rgb.b >> 3) & 31;
	return (r << 11) + (g << 5) + b;
}

u16 MIPPAL16FadeHSV555(u16 pixel, float level)
{
	int r, g, b;
	RGB rgb;
	HSV hsv;

	r = (pixel >> 10) & 31;
	g = (pixel >> 5) & 31;
	b = pixel & 31;
	rgb.r = (r << 3) & 255;
	rgb.g = (g << 3) & 255;
	rgb.b = (b << 3) & 255;

	RGB_to_HSV(&rgb, &hsv);
	hsv.v *= (level + 1.0) / 32.0 + 0.015625;
	HSV_to_RGB(&hsv, &rgb);

	r = (rgb.r >> 3) & 31;
	g = (rgb.g >> 3) & 31;
	b = (rgb.b >> 3) & 31;
	return (r << 10) + (g << 5) + b;
}

int GetDominantColor(int r, int g, int b, int *second)
{
	*second = DOMINANT_NONE;
	if (r > g && r > b) {
		if (g > b)
			*second = DOMINANT_GREEN;
		else if (b > g)
			*second = DOMINANT_BLUE;
		return DOMINANT_RED;
	}
	if (g > r && g > b) {
		if (r > b)
			*second = DOMINANT_RED;
		else if (b > r)
			*second = DOMINANT_BLUE;
		return DOMINANT_GREEN;
	}
	if (b > r && b > g) {
		if (r > g)
			*second = DOMINANT_RED;
		else if (g > r)
			*second = DOMINANT_GREEN;
		return DOMINANT_BLUE;
	}
	if (r < g && r < b)
		*second = DOMINANT_RED;
	else if (g < r && g < b)
		*second = DOMINANT_GREEN;
	else if (b < r && b < g)
		*second = DOMINANT_BLUE;
	return DOMINANT_NONE;
}

u16 MIPPAL16FadeColor555(u16 pixel, float level)
{
	int r, g, b;
	int red6, green6, blue6;
	int first, second;

	r = (pixel >> 10) & 31;
	g = (pixel >> 5) & 31;
	b = pixel & 31;
	r = (r << 3) & 255;
	g = (g << 3) & 255;
	b = (b << 3) & 255;
	first = GetDominantColor(r, g, b, &second);

	r = (int)(r * (1.0f + level) / 32.0f);
	g = (int)(g * (1.0f + level) / 32.0f);
	b = (int)(b * (1.0f + level) / 32.0f);
	r = (r >> 3) & 31;
	g = (g >> 3) & 31;
	b = (b >> 3) & 31;

	red6 = r * 2;
	green6 = g * 2;
	blue6 = b * 2;

	switch (first) {
	case DOMINANT_RED:
		if (second == DOMINANT_GREEN) {
			if (green6 < blue6)
				g++;
		} else if (second == DOMINANT_BLUE) {
			if (blue6 < green6)
				b++;
		}
		green6 = g * 2;
		blue6 = b * 2;
		if (red6 || green6 || blue6) {
			if (red6 <= green6 || red6 <= blue6)
				r++;
		}
		break;

	case DOMINANT_GREEN:
		if (second == DOMINANT_RED) {
			if (red6 < blue6)
				r++;
		} else if (second == DOMINANT_BLUE) {
			if (blue6 < red6)
				b++;
		}
		red6 = r * 2;
		blue6 = b * 2;
		if (red6 || green6 || blue6) {
			if (green6 <= red6 || green6 <= blue6)
				g++;
		}
		break;

	case DOMINANT_BLUE:
		if (second == DOMINANT_RED) {
			if (red6 < green6)
				r++;
		} else if (second == DOMINANT_GREEN) {
			if (green6 < red6)
				g++;
		}
		red6 = r * 2;
		green6 = g * 2;
		if (red6 || green6 || blue6) {
			if (blue6 <= red6 || blue6 <= green6)
				b++;
		}
		break;

	case DOMINANT_NONE:
		if (second == DOMINANT_RED) {
			if (red6 || green6 || blue6) {
				if (red6 >= green6 || red6 >= blue6)
					r--;
			}
		} else if (second == DOMINANT_GREEN) {
			if (red6 || green6 || blue6) {
				if (green6 >= red6 || green6 >= blue6)
					g--;
			}
		} else if (second == DOMINANT_BLUE) {
			if (red6 || green6 || blue6) {
				if (blue6 >= red6 || blue6 >= green6)
					b--;
			}
		}
		break;
	}

	if (r > 31)
		r = 31;
	else if (r < 0)
		r = 0;
	if (g > 31)
		g = 31;
	else if (g < 0)
		g = 0;
	if (b > 31)
		b = 31;
	else if (b < 0)
		b = 0;
	return (r << 10) + (g << 5) + b;
}

u16 MIPPAL16FadeColor565(u16 pixel, float level)
{
	int r, g, b;
	int red6, green6, blue6;
	int first, second;

	r = (pixel >> 11) & 31;
	g = (pixel >> 5) & 63;
	b = pixel & 31;
	r = (r << 3) & 255;
	g = (g << 2) & 255;
	b = (b << 3) & 255;
	first = GetDominantColor(r, g, b, &second);

	r = (int)(r * (1.0f + level) / 32.0f);
	g = (int)(g * (1.0f + level) / 32.0f);
	b = (int)(b * (1.0f + level) / 32.0f);
	r = (r >> 3) & 31;
	g = (g >> 2) & 63;
	b = (b >> 3) & 31;

	red6 = r * 2;
	green6 = g;
	blue6 = b * 2;

	switch (first) {
	case DOMINANT_RED:
		if (second == DOMINANT_GREEN) {
			if (green6 < blue6)
				g++;
		} else if (second == DOMINANT_BLUE) {
			if (blue6 < green6)
				b++;
		}
		green6 = g;
		blue6 = b * 2;
		if (red6 || green6 || blue6) {
			if (red6 <= green6 || red6 <= blue6)
				r++;
		}
		break;

	case DOMINANT_GREEN:
		if (second == DOMINANT_RED) {
			if (red6 < blue6)
				r++;
		} else if (second == DOMINANT_BLUE) {
			if (blue6 < red6)
				b++;
		}
		red6 = r * 2;
		blue6 = b * 2;
		if (red6 || green6 || blue6) {
			if (green6 <= red6 || green6 <= blue6)
				g++;
		}
		break;

	case DOMINANT_BLUE:
		if (second == DOMINANT_RED) {
			if (red6 < green6)
				r++;
		} else if (second == DOMINANT_GREEN) {
			if (green6 < red6)
				g++;
		}
		red6 = r * 2;
		green6 = g;
		if (red6 || green6 || blue6) {
			if (blue6 <= red6 || blue6 <= green6)
				b++;
		}
		break;

	case DOMINANT_NONE:
		if (second == DOMINANT_RED) {
			if (red6 || green6 || blue6) {
				if (red6 >= green6 || red6 >= blue6)
					r--;
			}
		} else if (second == DOMINANT_GREEN) {
			if (red6 || green6 || blue6) {
				if (green6 >= red6 || green6 >= blue6)
					g--;
			}
		} else if (second == DOMINANT_BLUE) {
			if (red6 || green6 || blue6) {
				if (blue6 >= red6 || blue6 >= green6)
					b--;
			}
		}
		break;
	}

	if (r > 31)
		r = 31;
	else if (r < 0)
		r = 0;
	if (g > 63)
		g = 63;
	else if (g < 0)
		g = 0;
	if (b > 31)
		b = 31;
	else if (b < 0)
		b = 0;
	return (r << 11) + (g << 5) + b;
}

void DrawMIPScale(Bitmap *bmp, Canvas *canvas, Point pos, int width, int height, u16 *palette)
{
	int i;
	float dx, dy, sx, sy;
	u8 *src, *row;

	row = canvas->surface + pos.y * canvas->pitch + pos.x * 2;
	dx = (float)bmp->size.width / width;
	dy = (float)bmp->size.height / height;
	sy = 0;
	for (; height; height--) {
		src = bmp->surface + (int)sy * bmp->size.width;
		for (i = 0, sx = 0; i < width; i++, sx += dx)
			((u16 *)row)[i] = palette[src[(int)sx]];
		row += canvas->pitch;
		sy += dy;
	}
}

void MIPTest(void)
{
	Point pos;
	u16 *dst;
	long i, light, mode, dirty, x, tex, y, mip, j;
	Bitmap bmp;
	Pal16 *saved, active, work;

	ClearKeyStates();
	gEndDeep6 = 0;
	gGameState = GS_MAIN;
	InitMipTest("CRYPTA.TWD");
	tex = 0;
	bmp.palette = GetTexPalPtr(tex);
	memcpy(&work, bmp.palette, sizeof(work));
	dirty = 1;
	mode = MIPREMAP_NONE;
	light = MAX_SHADE;
	while (!gEndDeep6) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		if (GetAsyncKeyState(VK_ESCAPE))
			gEndDeep6 = 1;
		if (GetAsyncKeyState(VK_F12))
			debugBreak();
		if ((GetAsyncKeyState(VK_LEFT) & 1) && tex > 0) {
			bmp.palette = GetTexPalPtr(--tex);
			memcpy(&work, bmp.palette, sizeof(work));
			mode = MIPREMAP_NONE;
			dirty = 1;
		}
		if ((GetAsyncKeyState(VK_RIGHT) & 1) && tex < gMIPTEST_WAD->texture_count - 1) {
			bmp.palette = GetTexPalPtr(++tex);
			memcpy(&work, bmp.palette, sizeof(work));
			mode = MIPREMAP_NONE;
			dirty = 1;
		}
		if ((GetAsyncKeyState(VK_UP) & 1) && light < MAX_SHADE) {
			++light;
			dirty = 1;
		}
		if ((GetAsyncKeyState(VK_DOWN) & 1) && light > 0) {
			--light;
			dirty = 1;
		}
		if (GetAsyncKeyState('H') & 1) {
			memcpy(work.shade[MAX_SHADE], bmp.palette->shade[MAX_SHADE], sizeof(work.shade[MAX_SHADE]));
			for (j = 0; j < MAX_SHADE; ++j) {
				for (i = 0; i < NUM_COLORS; ++i) {
					if (gRGBBitsType == RGB_555)
						work.shade[j][i] = MIPPAL16FadeHSV555(work.shade[MAX_SHADE][i], j);
					else
						work.shade[j][i] = MIPPAL16FadeHSV565(work.shade[MAX_SHADE][i], j);
				}
			}
			mode = MIPREMAP_HSV;
			dirty = 1;
		}
		if (GetAsyncKeyState('R') & 1) {
			memcpy(work.shade[MAX_SHADE], bmp.palette->shade[MAX_SHADE], sizeof(work.shade[MAX_SHADE]));
			for (j = 0; j < MAX_SHADE; ++j) {
				for (i = 0; i < NUM_COLORS; ++i) {
					if (gRGBBitsType == RGB_555)
						work.shade[j][i] = MIPPAL16FadeColor555(work.shade[MAX_SHADE][i], j);
					else
						work.shade[j][i] = MIPPAL16FadeColor565(work.shade[MAX_SHADE][i], j);
				}
			}
			mode = MIPREMAP_DOM;
			dirty = 1;
		}
		if (dirty) {
			Canvas_Clear(gCamera->canvas);
			Canvas_Clear(gCamera->depth);
			saved = gDefaultPal16;
			memcpy(&active, &work, sizeof(active));
			memcpy(active.shade[MAX_SHADE], work.shade[light], sizeof(active.shade[MAX_SHADE]));
			dirty = 0;
			gDefaultPal16 = &active;
			bmp.size.width = 128;
			bmp.size.height = 128;
			pos.x = 20;
			pos.y = 40;
			for (mip = 0; mip < MIPLEVELS; ++mip) {
				bmp.surface = GetTexBmpPtr(tex, mip);
				DrawMIPScale(&bmp, gCanvas, pos, 128, 128, active.shade[MAX_SHADE]);
				bmp.size.width /= 2;
				bmp.size.height /= 2;
				pos.x += 148;
			}
			i = 0;
			for (y = 0; y < 16; ++y) {
				for (x = 0; x < 16; ++x) {
					dst = (u16 *)(gCanvas->surface + (200 + y * 4) * gCanvas->pitch) + (100 + x * 4);
					for (j = 0; j < 4; ++j) {
						dst[0] = work.shade[light][i];
						dst[1] = work.shade[light][i];
						dst[2] = work.shade[light][i];
						dst[3] = work.shade[light][i];
						dst = (u16 *)((u8 *)dst + gCanvas->pitch);
					}
					++i;
				}
			}
			gDefaultPal16 = saved;
			sprintf(zStr, "Light: %d  REMAP=%s", light, mode == MIPREMAP_HSV
			    ? "HSV" : mode == MIPREMAP_DOM ? "DOM" : "DEFAULT");
			D6Debug(zStr, 0);
			Screen_Update();
		}
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	DoneMipTest();
}

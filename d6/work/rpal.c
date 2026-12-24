#include <string.h>
#include "cardctrl.h"
#include "color.h"
#include "globals.h"
#include "pixcolor.h"
#include "rgb16.h"
#include "rpal.h"
#include "msgreq.h"
#include "textmsg.h"
#include "dialog.h"

int RPal__FadePerc;
unsigned int RPal__FadePixel;

#define MAX_RPALS (1024)

Pal16 *RPal__List[MAX_RPALS];
int menubar_remap = 0;
extern void asm_PalRemap555(Pal16 *palette, u32 color, int percent);
u32 RPal__QColor;
int RPal__QPerc;
u32 RPal__working;
extern void asm_PalRemap565(Pal16 *palette, u32 color, int percent);

void RPal__Init(void)
{
	memset(RPal__List, 0, sizeof(RPal__List));
	RPal__QColor = 0;
	RPal__QPerc = 0;
	RPal__working = 0;
	menubar_remap = 0;
	if (g_CardFlag || g_PixColor_ACTIVE)
		Card_RPal_Init();
}

void RPal__Fini(void)
{
	memset(RPal__List, 0, sizeof(RPal__List));
	if (g_CardFlag || g_PixColor_ACTIVE)
		Card_RPal_Init();
}

int RPal__Find(Pal16 *palette)
{
	int i;

	for (i = 0; i < MAX_RPALS; i++)
		if (RPal__List[i] == palette)
			return i;
	return -1;
}

void RPal__Add(Pal16 *palette)
{
	int slot;

	if (RPal__Find(palette) >= 0)
		return;
	slot = RPal__Find(0);
	if (slot != -1)
		RPal__List[slot] = palette;
}

void RPal__Del(Pal16 *palette)
{
	int slot = RPal__Find(palette);

	if (slot != -1)
		RPal__List[slot] = 0;
}

u32 RPal__GetFadePixel(void)
{
	return RPal__FadePixel;
}

int RPal__GetFadePerc(void)
{
	return RPal__FadePerc;
}

void RPal__SetColor(u32 color, int amount)
{
	RPal__QColor = color;
	RPal__working = 0;
	amount %= 256;
	RPal__QPerc = amount;
	RPal__FadePixel = Color__24to16(color);
	RPal__FadePerc = amount;
}

void RPal__RemapTo(Pal16 *palette, u32 color, int percent)
{
	if (gRGBBitsType == RGB_565)
		asm_PalRemap565(palette, color, percent);
	else
		asm_PalRemap555(palette, color, percent);
}

void RPal__Update(unsigned int budget)
{
	if (RPal__working >= MAX_RPALS)
		return;
	menubar_remap = 1;
	if (!g_CardFlag && !g_PixColor_ACTIVE) {
		while (RPal__working < MAX_RPALS && budget > 0) {
			if (RPal__List[RPal__working]) {
				(*RPal__RemapTo)(RPal__List[RPal__working],
				                 RPal__QColor, RPal__QPerc);
				budget--;
			}
			RPal__working++;
		}
	} else
		Card_RPal_Update(RPal__QColor, RPal__QPerc);
}

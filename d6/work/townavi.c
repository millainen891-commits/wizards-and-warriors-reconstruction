#include <windows.h>
#include "townavi.h"
#include <string.h>
#include "gamestat.h"
#include "rgb16.h"
#include "screen.h"
#include "town.h"
#include "avi.h"
#include "d6glob.h"
#include "globals.h"
#include "mousetim.h"
#include "townhub.h"

int TownAVI_fieldTyp;
int TownAVI_fieldVal;

u16 TownAVI_mouseMaskVal;
extern int Avi__FileInit(const char *name, BITMAPINFO *format);

Point TownAVI_mouseViewPos;
int TownAVI_fieldRegion;

int TownAVI_pointerType = 0;
u16 TownAVI_oldMaskVal = TOWNMASK_END;
ScreenBMI TownAVI_bmi, TownAVI_maskbmi;
u16 TownAVI_maskShop0[MAX_TOWNSHOPS] = {0,0,0,0x5000,0xfd40,0,0,0xfa80,0,0,0xffc0,0,0x15,0x1f,0,0,0,0xffff};
u16 TownAVI_maskShop1[MAX_TOWNSHOPS] = {0,0,0,0x30c6,0x330c,0,0,0x618c,0,0,0x3183,0,0x9b13,0x64d3,0x1986,0x9e59,0,0xffff};
u16 TownAVI_maskShop2[MAX_TOWNSHOPS] = {0,0,0,0x780f,0xffc0,0x7980,0,0x7fdf,0,0,0x1f,0,0xfbcf,0x781f,0x7c0,0xf81f,0,0xffff};
u16 TownAVI_maskGate0[MAX_TOWNGATES] = {0x07df,0xf81a,0xffff};
u16 TownAVI_maskGate1[MAX_TOWNGATES] = {0x649f,0xfc8c,0xffff};
u16 TownAVI_maskGate2[MAX_TOWNGATES] = {0xf800,0xfbc0,0xffff};
ScreenBMI *TownAVI_pbmi = &TownAVI_bmi, *TownAVI_maskpbmi = &TownAVI_maskbmi;
int HubRegionType = TOWNREGION_NONE;
int TownAVI_PrevFrame = -1, TownAVI_CurrFrame = 18;
extern void TownAVI_MakeLut(void);

u16 TownAVI_lut[65536];
extern int Avi__FrameDraw(HDC, int, int, RECT, int, int, int, int);

extern int TownAVI_FileInit(const char *, const char *);

int TownAVI_Init(const char *main, const char *mask)
{
	TownAVI_MakeLut();
	ScreenMakeBMI(&TownAVI_bmi);
	TownAVI_bmi.header.biWidth = WORLDVIEW_WIDTH;
	TownAVI_bmi.header.biHeight = -WORLDVIEW_HEIGHT;
	ScreenMakeBMI(&TownAVI_maskbmi);
	TownAVI_maskbmi.masks[2] = BLUE565_MASK;
	TownAVI_maskbmi.masks[1] = GREEN565_MASK;
	TownAVI_maskbmi.masks[0] = RED565_MASK;
	TownAVI_maskbmi.header.biWidth = WORLDVIEW_WIDTH;
	TownAVI_maskbmi.header.biHeight = -WORLDVIEW_HEIGHT;
	return TownAVI_FileInit(main, mask);
}

int TownAVI_Fini(int slot)
{
	Avi__FileFini(slot);
	return 0;
}

int TownAVI_FileInit(const char *main, const char *mask)
{
	int id = Avi__FileInit(main, (BITMAPINFO *)TownAVI_pbmi);

	Avi__FileInit(mask, (BITMAPINFO *)TownAVI_maskpbmi);
	return id;
}

void TownAVI_ScreenPoint2ViewPoint(Point *p)
{
	p->x -= WORLDVIEW_X;
}

int TownAVI_PointInView(Point p)
{
	return p.x >= WORLDVIEW_X && p.x < WORLDVIEW_X + WORLDVIEW_WIDTH &&
	    p.y >= WORLDVIEW_Y && p.y < WORLDVIEW_Y + WORLDVIEW_HEIGHT;
}

int TownAVI_ViewPointInBounds(Point p)
{
	return p.x >= 0 && p.x < WORLDVIEW_WIDTH && p.y >= 0 && p.y < WORLDVIEW_HEIGHT;
}

int TownAVI_Point2Region(Point pos)
{
	TownAVI_ScreenPoint2ViewPoint(&pos);
	if (!TownAVI_ViewPointInBounds(pos)) {
		if (HubRegionType != TOWNREGION_NONE) {
			HubRegionType = TOWNREGION_NONE;
			TownAVI_pointerType = 0;
		}
		return TOWNREGION_NONE;
	}
	if (gTownScrollCommand == TOWNSCROLL_LEFT)
		return HubRegionType = TOWNREGION_LEFT;
	if (gTownScrollCommand == TOWNSCROLL_RIGHT)
		return HubRegionType = TOWNREGION_RIGHT;
	if (HubRegionType != TOWNREGION_MIDDLE) {
		HubRegionType = TOWNREGION_MIDDLE;
		TownAVI_pointerType = 0;
	}
	return TOWNREGION_MIDDLE;
}

int TownAVI_mask2shop(u16 pixel)
{
	u16 *table = 0;
	int i;

	switch (gTownNumber) {
	case TOWN_VALEIA: table = TownAVI_maskShop0; break;
	case TOWN_ISHADNHA: table = TownAVI_maskShop1; break;
	case TOWN_BRIMLOCH: table = TownAVI_maskShop2; break;
	}
	if (table)
		for (i = 0; table[i] != TOWNMASK_END; i++)
			if (pixel == table[i])
				return i;
	return -1;
}

int TownAVI_mask2gate(u16 pixel)
{
	u16 *table = 0;
	int i;

	switch (gTownNumber) {
	case TOWN_VALEIA: table = TownAVI_maskGate0; break;
	case TOWN_ISHADNHA: table = TownAVI_maskGate1; break;
	case TOWN_BRIMLOCH: table = TownAVI_maskGate2; break;
	}
	if (table)
		for (i = 0; table[i] != TOWNMASK_END; i++)
			if (pixel == table[i])
				return i;
	return -1;
}

void TownAVI_FieldTypUpdate(u16 pixel)
{
	if ((TownAVI_fieldVal = TownAVI_mask2shop(pixel)) != -1)
		TownAVI_fieldTyp = TOWNFIELD_SHOP;
	else if ((TownAVI_fieldVal = TownAVI_mask2gate(pixel)) != -1)
		TownAVI_fieldTyp = TOWNFIELD_GATE;
	else
		TownAVI_fieldTyp = TOWNFIELD_NONE;
}

void TownAVI_SetMask(u16 pixel)
{
	TownAVI_FieldTypUpdate(pixel);
	if (TownAVI_fieldVal != -1)
		TownAVI_mouseMaskVal = pixel;
	else
		TownAVI_mouseMaskVal = 0;
}

int TownAVI_ViewPoint2MaskVal(int slot, Point p)
{
	u16 *pixels = Avi__GetBits(slot + 1, 0);

	if (!pixels)
		return 0;
	if (!TownAVI_ViewPointInBounds(p))
		return 0;
	return pixels[p.y * WORLDVIEW_WIDTH + p.x];
}

int TownAVI_MaskUpdate(int slot)
{
	int changed;

	TownAVI_SetMask(TownAVI_ViewPoint2MaskVal(slot, TownAVI_mouseViewPos));
	changed = TownAVI_mouseMaskVal != TownAVI_oldMaskVal;
	TownAVI_oldMaskVal = TownAVI_mouseMaskVal;
	return changed;
}

void TownAVI_SetInnCenter(void)
{
	TownAVI_oldMaskVal = TOWNMASK_END;
	TownAVI_PrevFrame = -1;
}

void TownAVI_MouseUpdate(Point p)
{
	Point view;

	view.x = p.x;
	view.y = p.y;
	TownAVI_ScreenPoint2ViewPoint(&view);
	TownAVI_mouseViewPos.x = view.x;
	TownAVI_mouseViewPos.y = view.y;
	TownAVI_fieldRegion = TownAVI_Point2Region(p);
}

int TownAVI_FrameUpdate(void)
{
	Point mouse = gMousepos;

	TownAVI_MouseUpdate(mouse);
	if (TownAVI_fieldRegion == TOWNREGION_LEFT && TownAVI_CurrFrame != 0)
		return 1;
	if (TownAVI_fieldRegion == TOWNREGION_RIGHT && TownAVI_CurrFrame != NUM_TOWNFRAMES - 1)
		return 1;
	return 0;
}

int TownAVI_Update(int slot)
{
	int move = TownAVI_FrameUpdate();
	int changed = TownAVI_MaskUpdate(slot);

	if (move || changed)
		return 1;
	if (TownAVI_fieldRegion == TOWNREGION_NONE)
		return 0;
	if (TownAVI_CurrFrame != TownAVI_PrevFrame)
		return 1;
	return 0;
}

void TownAVI_MakeLut(void)
{
	u16 b, color, g, r;
	u32 i;

	for (i = 0; i < 65536; i++) {
		color = i;
		if (gRGBBitsType == RGB_555) {
			b = color & 31;
			g = (color >> 5) & 31;
			r = (color >> 10) & 31;
			b *= 1.5;
			g *= 1.5;
			r *= 1.5;
			if (b > 31)
				b = 31;
			if (g > 31)
				g = 31;
			if (r > 31)
				r = 31;
			color = (r << 10) | (g << 5) | b;
		} else {
			b = color & 31;
			g = (color >> 5) & 63;
			r = (color >> 11) & 31;
			b *= 1.5;
			g *= 1.5;
			r *= 1.5;
			if (b > 31)
				b = 31;
			if (g > 63)
				g = 63;
			if (r > 31)
				r = 31;
			color = (r << 11) | (g << 5) | b;
		}
		TownAVI_lut[i] = color;
	}
}

void TownAVI_FieldHighlight(u16 *pixels, const u16 *mask, u16 value)
{
	u16 color;
	int i;

	for (i = 0; i < WORLDVIEW_WIDTH * (WORLDVIEW_HEIGHT - 1); i++) {
		color = mask[i];
		if (color == value) {
			color = pixels[i];
			pixels[i] = TownAVI_lut[color];
		}
	}
}

void TownAVI_Highlight(int slot)
{
	u16 *mask, *pixels = Avi__GetBits(slot, 0);

	if (pixels) {
		mask = Avi__GetBits(slot + 1, 0);
		if (mask && TownAVI_mouseMaskVal)
			TownAVI_FieldHighlight(pixels, mask, TownAVI_mouseMaskVal);
	}
}

void TownAVI_FrameCopy16(const u16 *src, unsigned width, int height, u16 *dst,
	int x, int y, int pitch)
{
	int i;

	dst += y * pitch + x;
	for (i = 0; i < height; i++) {
		memcpy(dst, src, width * sizeof(*src));
		src += width;
		dst += pitch;
	}
}

int TownAVI_Draw(HDC dc, HWND window, int slot, u16 *dest, int pitch)
{
	static int drawState = 0;
	RECT rect;
	int mask;
	u16 *pixels;

	if (slot < 0)
		return -1;
	TownAVI_PrevFrame = TownAVI_CurrFrame;
	if (TownAVI_fieldRegion == TOWNREGION_LEFT)
		TownAVI_CurrFrame--;
	if (TownAVI_fieldRegion == TOWNREGION_RIGHT)
		TownAVI_CurrFrame++;
	if (TownAVI_CurrFrame < 0)
		TownAVI_CurrFrame = 0;
	if (TownAVI_CurrFrame > NUM_TOWNFRAMES - 1)
		TownAVI_CurrFrame = NUM_TOWNFRAMES - 1;
	rect.left = WORLDVIEW_X;
	rect.top = WORLDVIEW_Y;
	rect.right = WORLDVIEW_X + WORLDVIEW_WIDTH;
	rect.bottom = WORLDVIEW_Y + WORLDVIEW_HEIGHT;
	mask = slot + 1;
	if (dest) {
		if (TownAVI_PrevFrame == TownAVI_CurrFrame) {
			pixels = Avi__GetBits(slot, 0);
			Avi__FrameGet(slot, 0, TownAVI_CurrFrame);
			Avi__FrameGet(mask, 0, TownAVI_CurrFrame);
			TownAVI_Highlight(slot);
			TownAVI_FrameCopy16(pixels, WORLDVIEW_WIDTH, WORLDVIEW_HEIGHT, dest, WORLDVIEW_X, WORLDVIEW_Y, pitch);
		} else {
			pixels = Avi__GetBits(slot, 0);
			Avi__FrameGet(slot, 0, TownAVI_CurrFrame);
			TownAVI_FrameCopy16(pixels, WORLDVIEW_WIDTH, WORLDVIEW_HEIGHT, dest, WORLDVIEW_X, WORLDVIEW_Y, pitch);
		}
	} else if (TownAVI_PrevFrame == TownAVI_CurrFrame) {
		drawState = 0;
		Avi__FrameDraw(dc, slot, 0, rect, TownAVI_CurrFrame, 'DECO', 0, 0);
		Avi__FrameDraw(dc, mask, 0, rect, TownAVI_CurrFrame, 'DECO', 0, 0);
		TownAVI_Highlight(slot);
		Avi__FrameDraw(dc, slot, 0, rect, TownAVI_CurrFrame, 'DRAW', 0, 0);
	} else {
		Avi__FrameDraw(dc, slot, 0, rect, TownAVI_CurrFrame, 'BOTH', 0, 0);
	}
	return 0;
}

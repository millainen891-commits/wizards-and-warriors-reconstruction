#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "cardctrl.h"
#include "d6glob.h"
#include "frate.h"
#include "guild.h"
#include "menu.h"
#include "msgreq.h"
#include "screen.h"
#include "pccreate.h"
#include "shopball.h"
#include "winmain.h"
#include "soundefx.h"

#define MAX_REFLIST (32)

int gTagFlag;
int gJumpModule, gJumpTime;
Bmp16 *gShopBall[SHOPBALL_NUMOF][NUM_BALLSTATES];

int gShopOpButtI;
i16 gShopOpGlow[SHOPBALL_NUMOF], gShopOpGlowON[SHOPBALL_NUMOF];
int gShopButtI, gShopButtN;
i16 gShopOpPress[SHOPBALL_NUMOF], gShopOpVal[SHOPBALL_NUMOF];

int gShopOpButtN;
i16 gShopOpRefresh[SHOPBALL_NUMOF];
char gShopOpStr[SHOPBALL_NUMOF][32];

extern Bmp16 *gArrowButt[ARROWBUTT_NUMOF][NUM_BUTTSTATES];
extern int Random(int);
extern int gProcButtons;
extern int gPCNextButtI, gPCNextButtN;

int refListN = 0;
SBTag SB_Tag;

Area refList[MAX_REFLIST];

void UpdateRefList(void)
{
	while (refListN > 0) {
		refListN--;
		Screen_UpdateArea(refList[refListN].pos, refList[refListN].size);
	}
	refListN = 0;
}

void SB_EraseTag(int refresh)
{
	if (SB_Tag.field) {
		D6_Bitmap_Draw16((Bmp16 *)&SB_Tag.saved, gCanvas, SB_Tag.position);
		if (refresh)
			Screen_UpdateArea(SB_Tag.position, SB_Tag.saved.size);
	}
}

void SB_FreeTag(void)
{
	SB_EraseTag(1);
	if (SB_Tag.saved.surface) {
		free(SB_Tag.saved.surface);
		SB_Tag.saved.surface = NULL;
	}
	SB_Tag.field = 0;
}

void SB_XFreeTag(void)
{
	if (SB_Tag.saved.surface) {
		free(SB_Tag.saved.surface);
		SB_Tag.saved.surface = NULL;
	}
	SB_Tag.field = 0;
}

void SB_SetTag(int field, int x, int y, const char *text)
{
	int width;

	if (SB_Tag.field)
		SB_FreeTag();
	SB_Tag.field = field;
	SB_Tag.text = text;
	width = Font_StrWidth(3, text) + 3;
	SB_Tag.saved.size.width = width;
	SB_Tag.saved.size.height = 10;
	SB_Tag.saved.surface = malloc(width * 2 * SB_Tag.saved.size.height);
	if (!SB_Tag.saved.surface)
		D6Err("DEEP6: ERROR - Malloc On SaveArea DB_SetTag()");
	SB_Tag.position.x = x;
	SB_Tag.position.y = y;
	if (SB_Tag.position.y < 0)
		SB_Tag.position.y = 0;
	D6_Canvas_SaveArea(gCanvas, SB_Tag.position.x, SB_Tag.position.y,
		SB_Tag.saved.size.width, SB_Tag.saved.size.height, SB_Tag.saved.surface);
}

void SB_DrawTag(int refresh)
{
	if (SB_Tag.field > 0) {
		D6_Canvas_SaveArea(gCanvas, SB_Tag.position.x, SB_Tag.position.y,
			SB_Tag.saved.size.width, SB_Tag.saved.size.height, SB_Tag.saved.surface);
		D6_Canvas_FillArea(gCanvas, SB_Tag.position.x, SB_Tag.position.y,
			SB_Tag.saved.size.width, SB_Tag.saved.size.height, COLOR_LIGHTGRAY);
		if (SB_Tag.text)
			Text_FGSTR(3, SB_Tag.text, SB_Tag.position.x + 2, SB_Tag.position.y + 1, COLOR_BLACK);
		if (refresh) {
			if (!g_CardFlag) {
				refList[refListN].pos = SB_Tag.position;
				refList[refListN].size = SB_Tag.saved.size;
				refListN++;
				if (refListN >= MAX_REFLIST)
					refListN = MAX_REFLIST - 1;
			} else {
				scr_bWorldOverlay = 1;
				Screen_UpdateArea(SB_Tag.position, SB_Tag.saved.size);
				scr_bWorldOverlay = 0;
			}
		}
	}
}

void ShopTag(int field, int icon)
{
	SB_SetTag(field + 1, buttX[field] + gShopBall[icon][BALL_UP]->size.width / 2,
		buttY[field] - 5, gShopOpStr[buttVal[field]]);
}

void ButtonTag(int field, int xOffset, int yOffset, const char *text)
{
	SB_SetTag(field + 1, buttX[field] + xOffset, buttY[field] - yOffset, text);
}

void SB_MakeTagArea(int field, int x, int y, int width, int height)
{
	if (SB_Tag.field)
		SB_FreeTag();
	SB_Tag.field = -1;
	SB_Tag.text = NULL;
	SB_Tag.saved.size.width = width;
	SB_Tag.saved.size.height = height;
	SB_Tag.saved.surface = malloc(2 * width * height);
	if (!SB_Tag.saved.surface)
		D6Err("DEEP6: ERROR - Malloc On SaveArea DB_SetTagArea()");
	SB_Tag.position.x = x;
	SB_Tag.position.y = y;
	if (SB_Tag.position.y < 0)
		SB_Tag.position.y = 0;
	if (SB_Tag.position.x < 0 || SB_Tag.position.x + SB_Tag.saved.size.width > SCREEN_WIDTH ||
	    SB_Tag.position.y < 0 || SB_Tag.position.y + SB_Tag.saved.size.height > SCREEN_HEIGHT) {
		sprintf(zStr, "ROSTER SB_TAG BOUNDS ERROR %d,%d TO %d,%d",
			SB_Tag.position.x, SB_Tag.position.y, SB_Tag.position.x + SB_Tag.saved.size.width - 1,
			SB_Tag.position.y + SB_Tag.saved.size.height - 1);
		D6Debug(zStr, 1);
	}
	D6_Canvas_SaveArea(gCanvas, SB_Tag.position.x, SB_Tag.position.y,
		SB_Tag.saved.size.width, SB_Tag.saved.size.height, SB_Tag.saved.surface);
}

void SB_DoneTagArea(int refresh)
{
	if (SB_Tag.field && refresh) {
		if (!g_CardFlag) {
			refList[refListN].pos = SB_Tag.position;
			refList[refListN].size = SB_Tag.saved.size;
			refListN++;
			if (refListN >= MAX_REFLIST)
				refListN = MAX_REFLIST - 1;
		} else {
			scr_bWorldOverlay = 1;
			Screen_UpdateArea(SB_Tag.position, SB_Tag.saved.size);
			scr_bWorldOverlay = 0;
		}
	}
}

void RefreshShopBalls(void)
{
	Point at;
	Size size;

	at.x = 0;
	at.y = 208;
	size.width = 100;
	size.height = 108;
	Screen_UpdateArea(at, size);
}

void EraseShopBalls(int refresh)
{
	Point at;
	Size size;

	at.x = 0;
	at.y = 208;
	size.width = 100;
	size.height = 108;
	D6_Bitmap_DrawArea16(gMainLeft, at.x, at.y, size.width, size.height, gCanvas, at.x, at.y);
	if (refresh)
		Screen_UpdateArea(at, size);
}

void InitShopOp(void)
{
	int i;

	refListN = 0;
	EraseShopBalls(0);
	for (i = 0; i < SHOPBALL_NUMOF; i++) {
		gShopOpGlow[i] = 0;
		gShopOpGlowON[i] = 0;
		gShopOpPress[i] = 0;
		gShopOpRefresh[i] = 0;
	}
}

void ClearShopOpGlow(void)
{
	long i;

	for (i = 0; i < SHOPBALL_NUMOF; i++)
		gShopOpGlow[i] = 0;
}

void UpdateShopBallButton(int field, int refresh)
{
	Point at;
	Size size;
	int icon, state;

	at.x = buttX[field];
	icon = buttVal[field];
	at.y = buttY[field];
	size.width = gShopBall[icon][BALL_UP]->size.width;
	size.height = gShopBall[icon][BALL_UP]->size.height;
	if (gShopOpGlow[icon]) {
		if (!gShopOpGlowON[icon]) {
			gShopOpGlowON[icon] = 1;
			refresh = 1;
		}
	} else if (gShopOpGlowON[icon]) {
		gShopOpGlowON[icon] = 0;
		refresh = 1;
	}
	state = gShopOpGlowON[icon];
	if (gShopOpPress[icon]) {
		if (gShopOpPress[icon] > g_frameMS)
			gShopOpPress[icon] -= g_frameMS;
		else
			gShopOpPress[icon] = 0;
		state = 2;
		gShopOpRefresh[icon] = 1;
		refresh = 1;
	} else if (gShopOpRefresh[icon]) {
		gShopOpRefresh[icon] = 0;
		refresh = 1;
	}
	D6_Bitmap_XDraw16(gShopBall[icon][state], gCanvas, at);
	if (refresh) {
		refList[refListN].pos = at;
		refList[refListN].size = size;
		refListN++;
		if (refListN >= MAX_REFLIST)
			refListN = MAX_REFLIST - 1;
	}
}

void UpdateShopBalls(int first, int count, int refresh)
{
	int i;

	for (i = 0; i < count; i++)
		UpdateShopBallButton(first + i, refresh);
}

int SetSHOPOPField(int icon, int value, const char *text, int x, int y, int field)
{
	Size size;

	gShopOpVal[icon] = value;
	strcpy(gShopOpStr[icon], text);
	size.width = gShopBall[icon][BALL_UP]->size.width;
	size.height = gShopBall[icon][BALL_UP]->size.height;
	buttX[field] = x;
	buttY[field] = y;
	buttVal[field] = icon;
	SetMField(buttX[field], buttY[field], buttX[field] + size.width, buttY[field] + size.height);
	UpdateShopBallButton(field, 0);
	return ++field;
}

#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "segwrite.h"
#include "window.h"
#include "soundfx.h"
#include "wbutton.h"
#include "audioc.h"
#include "bmp16.h"
#include "cardctrl.h"
#include "compass.h"
#include "config.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "d6string.h"
#include "d6win95.h"
#include "deep6.h"
#include "dialog.h"
#include "frate.h"
#include "globals.h"
#include "lmouse.h"
#include "menu.h"
#include "mousetim.h"
#include "msgreq.h"
#include "pccreate.h"
#include "screen.h"
#include "soundefx.h"
#include "sr_game.h"

#define SAVESLOT_NUMOF (7)

#define SRBUTT_SAVE (0)
#define SRBUTT_RESTORE (1)
#define SRBUTT_QUIT (2)
#define SRBUTT_DELETE (3)
#define SRBUTT_SLOT (4)
#define SRBUTT_NUMOF (SRBUTT_SLOT + SAVESLOT_NUMOF)

#define SRMODE_SAVE (0)
#define SRMODE_RESTORE (1)

#define SRINPUT_REDRAW (1)
#define SRINPUT_REPEAT (4)

static Button *s_SRFButt[SRBUTT_NUMOF];

static int s_SRFButtN;
static SaveSlot s_gameData[SAVESLOT_NUMOF];

static int s_SRFButtI;
static int SROpPress[SRBUTT_NUMOF];

static Bmp16 *s_SR_Backdrop[2] = {NULL, NULL};
static int s_exitFlag = 0, s_mode = 0;
static Point s_slotxy[SAVESLOT_NUMOF] = {
	{108, 32}, {108, 75}, {108, 118}, {108, 161},
	{108, 204}, {108, 247}, {108, 291}
};

static Point s_playerxy[MAX_PC] = {
	{382, 172}, {382, 200}, {382, 229}, {382, 257}, {382, 286}, {382, 314}
};

static int s_curSlot = 0, s_retval = 0;
extern int gStatusPCIdx;

int SR_GetDescription(void *context, char *prompt, char *description)
{
	char text[256];
	int result, width = gMsgReqBack->size.width, height = gMsgReqBack->size.height;
	int title_x, title_y;
	int half_width = width / 2;
	int x = SCREEN_WIDTH / 2 - half_width, y = WORLDVIEW_BOTTOM - height - 28;
	Window *window = MsgReqWindow(x, y, 1);

	DrawMsgReq(x, y, 0);
	title_x = half_width - Font_StrWidth(6, prompt) / 2;
	title_y = y + 22;
	title_x += x;
	Text_FGSTR(6, prompt, title_x, title_y, COLOR_WHITE);
	Audio__WavePlay(sfxHandle[SFX_RQREADY], 0);
	MsgReqWindow_Update(window);
	strcpy(text, description);
	result = MsgReqSpokeInputStrVerify(context, text, x, y, 58, 28, 2, 3, 3);
	if (result == 1) {
		if (text[0])
			strcpy(description, text);
		else
			result = 0;
	}
	FreeMsgReqWindow(window);
	return result;
}

static void SR_CreateThumbnail(SaveSlot *slot)
{
	int x, y, sx, sy;
	double step_x = (double)SAVEPIC_W / THUMB_W, step_y = (double)SAVEPIC_H / THUMB_H;
	double px, py;
	u16 *dst, *row;

	dst = &slot->thumbnail[0][0];
	for (py = 0, y = 0; y < THUMB_H; y++) {
		sy = (int)floor(py + 0.5);
		if (sy >= SAVEPIC_H)
			sy = SAVEPIC_H - 1;
		row = slot->picture[sy];
		for (px = 0, x = 0; x < THUMB_W; x++) {
			sx = (int)floor(px + 0.5);
			if (sx >= SAVEPIC_W)
				sx = SAVEPIC_W - 1;
			*dst++ = row[sx];
			px += step_x;
		}
		py += step_y;
	}
}

void Load_GameData(void)
{
	char name[32];
	SaveSlot *game = s_gameData;
	int i;

	for (i = 0; i < SAVESLOT_NUMOF; i++, game++) {
		sprintf(name, "save\\game%02d.sav", i);
		game->occupied = 0;
		if (SegWrite_ReadSaveGameIHDI(name, game)) {
			game->occupied = 1;
			SR_CreateThumbnail(game);
		}
	}
}

void Init_SRGraphics(void)
{
	if (!s_mode) {
		s_SR_Backdrop[0] = Bmp16_LoadFromBMP("savegfx/s_screen.bmp");
		s_SR_Backdrop[1] = NULL;
	} else {
		s_SR_Backdrop[1] = Bmp16_LoadFromBMP("savegfx/r_screen.bmp");
		s_SR_Backdrop[0] = NULL;
	}
	s_SRFButt[SRBUTT_QUIT] = Button_Mask_Create("icquitu.bmp", "icquitd.bmp", BMP_COLORKEY);
	s_SRFButt[SRBUTT_SAVE] = Button_Mask_Create("icsaveu.bmp", "icsaved.bmp", BMP_COLORKEY);
	s_SRFButt[SRBUTT_RESTORE] = Button_Mask_Create("icsaveu.bmp", "icsaved.bmp", BMP_COLORKEY);
	s_SRFButt[SRBUTT_DELETE] = Button_Create("savegfx/del_up.bmp", "savegfx/del_dn.bmp");
}

void Release_SRGraphics(void)
{
	int i;

	for (i = 0; i < 2; i++) {
		if (s_SR_Backdrop[i])
			Bitmap_Free(s_SR_Backdrop[i]);
		s_SR_Backdrop[i] = NULL;
	}
	Button_Destroy(s_SRFButt[SRBUTT_QUIT]);
	Button_Destroy(s_SRFButt[SRBUTT_SAVE]);
	Button_Destroy(s_SRFButt[SRBUTT_RESTORE]);
	Button_Destroy(s_SRFButt[SRBUTT_DELETE]);
}

int SR_SetMFields_Save(int field)
{
	int i, action;

	s_SRFButtI = field;
	buttX[field] = 105;
	buttY[field] = 338;
	buttVal[field] = SRBUTT_QUIT;
	SetMField(buttX[field], buttY[field], buttX[field] + 29, buttY[field] + 29);
	field++;
	buttX[field] = 330;
	buttY[field] = 338;
	buttVal[field] = SRBUTT_SAVE;
	SetMField(buttX[field], buttY[field], buttX[field] + 29, buttY[field] + 29);
	field++;
	for (i = 0, action = SRBUTT_SLOT; i < SAVESLOT_NUMOF; i++, action++) {
		buttX[field] = s_slotxy[i].x;
		buttY[field] = s_slotxy[i].y;
		buttVal[field] = action;
		SetMField(buttX[field], buttY[field], buttX[field] + 245, buttY[field] + 36);
		field++;
	}
	s_SRFButtN = field - s_SRFButtI;
	return field;
}

int SR_SetMFields_Restore(int field)
{
	int i, action;

	s_SRFButtI = field;
	buttX[field] = 105;
	buttY[field] = 338;
	buttVal[field] = SRBUTT_QUIT;
	SetMField(buttX[field], buttY[field], buttX[field] + 29, buttY[field] + 29);
	field++;
	buttX[field] = 330;
	buttY[field] = 338;
	buttVal[field] = SRBUTT_RESTORE;
	SetMField(buttX[field], buttY[field], buttX[field] + 29, buttY[field] + 29);
	field++;
	for (i = 0, action = SRBUTT_SLOT; i < SAVESLOT_NUMOF; i++, action++) {
		buttX[field] = s_slotxy[i].x;
		buttY[field] = s_slotxy[i].y;
		buttVal[field] = action;
		SetMField(buttX[field], buttY[field], buttX[field] + 245, buttY[field] + 36);
		field++;
	}
	s_SRFButtN = field - s_SRFButtI;
	return field;
}

static void SR_MakeDateString(char *text)
{
	SYSTEMTIME t;

	GetLocalTime(&t);
	if (t.wHour == 24 || t.wHour == 0)
		sprintf(text, spokestr[74], s_monthref[t.wMonth - 1],
		    t.wDay, t.wYear, t.wMinute);
	else if (t.wHour == 12)
		sprintf(text, spokestr[75], s_monthref[t.wMonth - 1],
		    t.wDay, t.wYear, t.wHour, t.wMinute);
	else if (t.wHour > 12)
		sprintf(text, spokestr[76], s_monthref[t.wMonth - 1],
		    t.wDay, t.wYear, t.wHour - 12, t.wMinute);
	else
		sprintf(text, spokestr[77], s_monthref[t.wMonth - 1],
		    t.wDay, t.wYear, t.wHour, t.wMinute);
}

void SR_Draw_GameText(int slot)
{
	int i, x, y;
	SaveSlot *game = &s_gameData[slot];

	if (!game->occupied)
		return;
	x = s_slotxy[slot].x + 64;
	y = s_slotxy[slot].y + 6;
	Text_FGSTR(3, game->description, x, y, COLOR_LIGHTGRAY);
	x = s_slotxy[slot].x + 64;
	y = s_slotxy[slot].y + 22;
	Text_FGSTR(3, game->date, x, y, COLOR_GRAY);
	if (slot == s_curSlot) {
		for (i = 0; i < MAX_PC; i++) {
			if (game->party[i].occupied) {
				x = s_playerxy[i].x;
				y = s_playerxy[i].y;
				Text_FGSTR(3, game->party[i].name, x, y, COLOR_LIGHTGRAY);
				x = s_playerxy[i].x + 100;
				y = s_playerxy[i].y;
				Text_FGSTR(3, game->party[i].role, x, y, COLOR_LIGHTGRAY);
			}
		}
	}
}

static void SR_Draw_GameThumbNail(int slot)
{
	SaveSlot *game = &s_gameData[slot];
	u16 *src;
	u8 *dst;
	int y, top;

	if (!game->occupied)
		return;
	top = s_slotxy[slot].y + 1;
	dst = gCanvas->surface + top * gCanvas->pitch + (s_slotxy[slot].x + 1) * 2;
	src = &game->thumbnail[0][0];
	for (y = 0; y < THUMB_H; y++) {
		memcpy(dst, src, THUMB_W * sizeof(*src));
		dst += gCanvas->pitch;
		src += THUMB_W;
	}
}

static void SR_Draw_GameBigPic(int slot)
{
	SaveSlot *game = &s_gameData[slot];
	u16 *src;
	u8 *dst;
	int y;

	if (!game->occupied)
		return;
	src = &game->picture[0][0];
	dst = gCanvas->surface + SMALLVIEW_Y * gCanvas->pitch + SMALLVIEW_X * 2;
	for (y = 0; y < SAVEPIC_H; y++) {
		memcpy(dst, src, SAVEPIC_W * sizeof(*src));
		dst += gCanvas->pitch;
		src += SAVEPIC_W;
	}
}

void SR_Draw_Save(int redraw)
{
	Point pos, start, end;
	int i;

	gMyClipL = 0;
	gMyClipR = SCREEN_WIDTH;
	gMyClipT = 0;
	gMyClipB = SCREEN_HEIGHT;
	if (redraw) {
		D6_Bitmap_DrawArea16(s_SR_Backdrop[0], 0, 0, 291, 121, gCanvas, WORLDVIEW_X, WORLDVIEW_Y);
		D6_Bitmap_DrawArea16(s_SR_Backdrop[0], 0, 121, WORLDVIEW_WIDTH, 253, gCanvas, WORLDVIEW_X, 121);
	}
	pos.x = 105;
	pos.y = 338;
	Button_SetPosition(s_SRFButt[SRBUTT_QUIT], pos);
	Button_XDraw(s_SRFButt[SRBUTT_QUIT]);
	pos.x = 330;
	pos.y = 338;
	Button_SetPosition(s_SRFButt[SRBUTT_SAVE], pos);
	Button_XDraw(s_SRFButt[SRBUTT_SAVE]);

	start.x = s_slotxy[s_curSlot].x;
	start.y = s_slotxy[s_curSlot].y;
	end.x = start.x + 245;
	end.y = start.y;
	D6_Canvas_Line(gCanvas, start, end, COLOR_WHITE);
	start.x = s_slotxy[s_curSlot].x;
	start.y = s_slotxy[s_curSlot].y + 35;
	end.x = start.x + 245;
	end.y = start.y;
	D6_Canvas_Line(gCanvas, start, end, COLOR_WHITE);
	start.x = s_slotxy[s_curSlot].x;
	start.y = s_slotxy[s_curSlot].y;
	end.x = start.x;
	end.y = start.y + 36;
	D6_Canvas_Line(gCanvas, start, end, COLOR_WHITE);
	start.x = s_slotxy[s_curSlot].x + 244;
	start.y = s_slotxy[s_curSlot].y;
	end.x = start.x;
	end.y = start.y + 36;
	D6_Canvas_Line(gCanvas, start, end, COLOR_WHITE);
	for (i = 0; i < SAVESLOT_NUMOF; i++) {
		SR_Draw_GameText(i);
		SR_Draw_GameThumbNail(i);
	}
}

void SR_Draw_Restore(int redraw)
{
	Point end, pos, start;
	int i;

	gMyClipL = 0;
	gMyClipR = SCREEN_WIDTH;
	gMyClipT = 0;
	gMyClipB = SCREEN_HEIGHT;
	if (redraw) {
		pos.x = WORLDVIEW_X;
		pos.y = WORLDVIEW_Y;
		D6_Bitmap_Draw16(s_SR_Backdrop[1], gCanvas, pos);
	}
	pos.x = 105;
	pos.y = 338;
	Button_SetPosition(s_SRFButt[SRBUTT_QUIT], pos);
	pos.x = 330;
	Button_XDraw(s_SRFButt[SRBUTT_QUIT]);
	pos.y = 338;
	Button_SetPosition(s_SRFButt[SRBUTT_RESTORE], pos);
	Button_XDraw(s_SRFButt[SRBUTT_RESTORE]);

	start.x = s_slotxy[s_curSlot].x;
	start.y = s_slotxy[s_curSlot].y;
	end.x = start.x + 245;
	end.y = start.y;
	D6_Canvas_Line(gCanvas, start, end, COLOR_WHITE);
	start.x = s_slotxy[s_curSlot].x;
	start.y = s_slotxy[s_curSlot].y + 35;
	end.x = start.x + 245;
	end.y = start.y;
	D6_Canvas_Line(gCanvas, start, end, COLOR_WHITE);
	start.x = s_slotxy[s_curSlot].x;
	start.y = s_slotxy[s_curSlot].y;
	end.x = start.x;
	end.y = start.y + 36;
	D6_Canvas_Line(gCanvas, start, end, COLOR_WHITE);
	start.x = s_slotxy[s_curSlot].x + 244;
	start.y = s_slotxy[s_curSlot].y;
	end.x = start.x;
	end.y = start.y + 36;
	D6_Canvas_Line(gCanvas, start, end, COLOR_WHITE);
	for (i = 0; i < SAVESLOT_NUMOF; i++) {
		SR_Draw_GameText(i);
		SR_Draw_GameThumbNail(i);
		if (i == s_curSlot)
			SR_Draw_GameBigPic(s_curSlot);
	}
}

void SR_HandleSave(void *context)
{
	char name[32];

	sprintf(name, "save\\game%02d.sav", s_curSlot);
	if (s_gameData[s_curSlot].occupied && !YNReqSpoke(spokestr[78], gStatusPCIdx, MSGREQ_STATUS))
		return;
	if (!s_gameData[s_curSlot].occupied)
		s_gameData[s_curSlot].description[0] = 0;
	if (SR_GetDescription(context, spokestr[79], s_gameData[s_curSlot].description) == 1) {
		SR_MakeDateString(s_gameData[s_curSlot].date);
		s_retval = SaveCurrentGame(name, s_gameData[s_curSlot].description, s_gameData[s_curSlot].date);
		s_gameData[s_curSlot].occupied = 0;
		if (SegWrite_ReadSaveGameIHDI(name, &s_gameData[s_curSlot])) {
			s_gameData[s_curSlot].occupied = 1;
			SR_CreateThumbnail(&s_gameData[s_curSlot]);
		}
	}
}

void SR_HandleDelete(void)
{
	char name[32];

	sprintf(name, "save\\game%02d.sav", s_curSlot);
	if (s_gameData[s_curSlot].occupied && YNReqSpoke(spokestr[80], gStatusPCIdx, MSGREQ_STATUS)) {
		remove(name);
		s_gameData[s_curSlot].occupied = 0;
	}
}

int SR_HandleResume(void)
{
	char name[32];

	sprintf(name, "save\\game%02d.sav", s_curSlot);
	if (!s_gameData[s_curSlot].occupied)
		return 0;
	strcpy(gSaveName, name);
	s_retval = 0;
	return 1;
}

void SR_HandleButton(int index, int time)
{
	Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
	Button_SetState(s_SRFButt[index], BUTTON_DOWN);
	Button_Draw(s_SRFButt[index]);
	SROpPress[index] = time;
}

int SR_HandleKeys(void)
{
	return 0;
}

int SR_DoMouseFieldInput(void *context, int field)
{
	int action, result = 0;

	if (abs(field) <= s_SRFButtI || abs(field) > s_SRFButtI + s_SRFButtN || field <= 0)
		return result;
	action = buttVal[abs(field) - 1];
	switch (action) {
	case SRBUTT_QUIT:
		SR_HandleButton(action, 200);
		s_exitFlag = 1;
		result = SRINPUT_REDRAW;
		break;
	case SRBUTT_DELETE:
		SR_HandleButton(action, 200);
		SR_HandleDelete();
		result = SRINPUT_REDRAW;
		break;
	case SRBUTT_SAVE:
		SR_HandleButton(action, 200);
		SR_HandleSave(context);
		result = SRINPUT_REDRAW;
		break;
	case SRBUTT_RESTORE:
		SR_HandleButton(action, 200);
		s_exitFlag = SR_HandleResume();
		result = SRINPUT_REDRAW;
		break;
	case SRBUTT_SLOT:
		SR_HandleButton(action, 0);
		s_curSlot = 0;
		result = SRINPUT_REDRAW;
		break;
	case SRBUTT_SLOT + 1:
		SR_HandleButton(action, 0);
		s_curSlot = 1;
		result = SRINPUT_REDRAW;
		break;
	case SRBUTT_SLOT + 2:
		SR_HandleButton(action, 0);
		s_curSlot = 2;
		result = SRINPUT_REDRAW;
		break;
	case SRBUTT_SLOT + 3:
		SR_HandleButton(action, 0);
		s_curSlot = 3;
		result = SRINPUT_REDRAW;
		break;
	case SRBUTT_SLOT + 4:
		SR_HandleButton(action, 0);
		s_curSlot = 4;
		result = SRINPUT_REDRAW;
		break;
	case SRBUTT_SLOT + 5:
		SR_HandleButton(action, 0);
		s_curSlot = 5;
		result = SRINPUT_REDRAW;
		break;
	case SRBUTT_SLOT + 6:
		SR_HandleButton(action, 0);
		s_curSlot = 6;
		result = SRINPUT_REDRAW;
		break;
	default:
		break;
	}
	return result;
}

int SRButtons_Update(void)
{
	int i, refresh = 0;

	for (i = 0; i < SRBUTT_NUMOF; i++) {
		if (SROpPress[i]) {
			if (SROpPress[i] > g_frameMS)
				SROpPress[i] -= g_frameMS;
			else {
				SROpPress[i] = 0;
				Button_SetState(s_SRFButt[i], BUTTON_UP);
				refresh = 1;
			}
		}
	}
	return refresh;
}

extern int gStatusPCCameraIdx, gWVFlag;

int SaveRestore_Display(void *context, int pc, int camera, int mode)
{
	int first, refresh, field, action;
	Point pos;

	s_mode = mode;
	s_retval = 1;
	g_CardDupBackBuffer = 1;
	Card_SetTimerThread(CARDTIMER_START);
	gCMDOpsDisable = 1;
	SetDialogWindow(DIALOGSIZE_SMALL);
	UseMousePointer(mousePtr[MPTR_HOURGLASS]);
	gStatusPCIdx = pc;
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	gWVFlag = 0;
	if (gPCStatusFlag == 1) {
		gWVFlag = 1;
		gStatusPCCameraIdx = camera;
		InitWVCamera(camera);
		EFX_Camera = &WVCamera;
	}
	gSpecialPointer = -1;
	gNewInfoReady = 1;
	Init_SRGraphics();
	memset(SROpPress, 0, sizeof(SROpPress));
	if (s_mode == SRMODE_SAVE) {
		pos.x = WORLDVIEW_X;
		pos.y = WORLDVIEW_Y;
		D6_Bitmap_Draw16(s_SR_Backdrop[0], gCanvas, pos);
	}
	Card_SetTimerThread(CARDTIMER_STOP);
	s_exitFlag = 0;
	first = 1;
	do {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		if (!s_mode && (gMultiPlayer || first)) {
			if (gWVFlag) {
				if (!gMultiPlayer && first) {
					g_CardFreezeFix = 1;
					g_CardFreezeCount = 1;
				}
				ShowWorldView(0);
			}
			first = 0;
		}
		refresh = gNewInfoReady;
		ClearTarget();
		nMouseFields = 0;
		if (gPCStatusFlag == 0)
			PCTownUpdate(gStatusPCIdx, 0);
		else if (gPCStatusFlag == 1)
			PCUpdateCheck(gStatusPCIdx, 0);
		if (gPCStatusFlag == 1)
			DrawCompass(gMonster[gStatusPCIdx].rotation[1]);
		gMoveArrowButtI = 0;
		gMoveArrowButtN = 0;
		DrawTextLip();
		do {
			nMouseFields = 0;
			switch (s_mode) {
			case SRMODE_SAVE: SR_SetMFields_Save(0); break;
			case SRMODE_RESTORE: SR_SetMFields_Restore(0); break;
			}
			field = ProcessMouseIO(IOMODE_MENU);
			ProcessKeyboardIO(IOMODE_MENU);
			UpdateNPCCursor();
			refresh |= SRButtons_Update();
			action = SR_DoMouseFieldInput(context, field);
			refresh |= action;
		} while (action & SRINPUT_REPEAT);
		switch (s_mode) {
		case SRMODE_SAVE: SR_Draw_Save(refresh); break;
		case SRMODE_RESTORE: SR_Draw_Restore(refresh); break;
		}
		if (gSpecialPointer == -1) {
			UseMousePointer(mousePtr[MPTR_POINT]);
			gSpecialPointer = 1;
		}
		if (refresh)
			D6StatusUpdateWorldView();
		else if (gWVFlag)
			UpdateWVWindow();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!s_exitFlag);
	g_CardFreezeFix = 0;
	Card_SetTimerThread(CARDTIMER_START);
	Release_SRGraphics();
	if (gPCStatusFlag == 1)
		EFX_Camera = gCamera;
	DoneOvlydrop();
	Card_SetTimerThread(CARDTIMER_STOP);
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	hotkeyMODE = -1;
	gCMDOpsDisable = 0;
	return s_retval;
}

#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "window.h"
#include "soundfx.h"
#include "audioc.h"
#include "cardctrl.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "d6win95.h"
#include "deep6.h"
#include "frate.h"
#include "globals.h"
#include "langutil.h"
#include "lmouse.h"
#include "menu.h"
#include "mousetim.h"
#include "pccreate.h"
#include "screen.h"
#include "soundefx.h"
#include "winmain.h"
#include "msgreq.h"

#define MSGINPUT_X (43)
#define MSGINPUT_Y (53)
#define MSGINPUT_WIDTH (220)
#define MSGINPUT_HEIGHT (17)

int msgButtX[3] = { 25, 135, 244 };
extern struct CardRect *Card_OverlayArea(Point, Size);
extern int gWVFlag, gStatusPCIdx;
extern int SetMsgButtFields(int, int, int, int, int);

void DrawMsgButt(int group, int column, int x, int y, int variant, int update)
{
	Point pos;
	Size size;

	pos.x = x + msgButtX[column];
	pos.y = y + 94;
	size.width = gMsgButt[MSGBUTT_YES][BUTT_UP]->size.width;
	size.height = gMsgButt[MSGBUTT_YES][BUTT_UP]->size.height;
	D6_Bitmap_Draw16(gMsgButt[group][variant], gCanvas, pos);
	if (update)
		Screen_UpdateArea(pos, size);
}

void MsgReqInputStr(char *text, int x, int y, int maximum)
{
	Point pos;
	Size size;
	int timer;
	int cursor;
	int length, width;
	int textX, textY, center;
	int dirty, done;
	u8 key;

	cursor = 0;
	timer = 200;
	pos.x = x + MSGINPUT_X;
	pos.y = y + MSGINPUT_Y;
	size.width = MSGINPUT_WIDTH;
	size.height = MSGINPUT_HEIGHT;
	ClearKeyStates();
	MyKBClear(1);
	done = 0;
	dirty = 1;
	textY = y + 55;
	center = x + 152;
	do {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		if (timer > g_frameMS)
			timer -= g_frameMS;
		else {
			cursor ^= 1;
			timer = 200;
			dirty = 1;
		}
		while (MyKBHit()) {
			dirty = 1;
			key = MyKBGet();
			length = strlen(text);
			if (done)
				continue;
			switch (key) {
			case VK_RETURN:
				cursor = 0;
				done = 1;
				break;
			case VK_BACK:
				if (length > 0)
					text[length - 1] = 0;
				break;
			case VK_CLEAR:
				text[0] = 0;
				break;
			case VK_ESCAPE:
				cursor = 0;
				done = 1;
				break;
			default:
				if (key && length < maximum) {
					text[length] = key;
					text[length + 1] = 0;
				}
			}
		}
		if (dirty) {
			D6_Canvas_FillArea(gCanvas, pos.x, pos.y, size.width, size.height, COLOR_NEARBLACK);
			width = Font_StrWidth(6, text);
			textX = center - width / 2;
			Text_FGSTR(6, text, textX, textY, COLOR_GOLD);
			Text_CHXY(6, cursor ? '_' : ' ', textX + width, textY);
			Screen_UpdateArea(pos, size);
			dirty = 0;
		}
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!done);
	MyKBClear(0);
	ClearKeyStates();
	nMouseFields = 0;
	ClearMouseButtons();
}

int MsgReqInputStrVerify(char *text, int x, int y, int maximum, int left, int right)
{
	int textX, cursor, textY, dirty, field, pressed, length, done, timer;
	int result, hold, center, width;
	Point windowPos, pos;
	Size windowSize, size;
	u8 key;

	cursor = 0;
	timer = 200;
	pos.x = x + MSGINPUT_X;
	pos.y = y + MSGINPUT_Y;
	size.width = MSGINPUT_WIDTH;
	size.height = MSGINPUT_HEIGHT;
	windowPos.x = x;
	windowPos.y = y;
	windowSize.width = gMsgReqBack->size.width;
	windowSize.height = gMsgReqBack->size.height;
	pressed = -1;
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	MyKBClear(1);
	hold = 0;
	dirty = 1;
	result = 0;
	done = 0;
	textY = y + 55;
	center = x + 152;
	do {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		if (timer > g_frameMS)
			timer -= g_frameMS;
		else {
			cursor ^= 1;
			timer = 200;
			dirty = 1;
		}
		nMouseFields = 0;
		SetMsgButtFields(0, x, y, left, right);
		while (MyKBHit()) {
			dirty = 1;
			key = MyKBGet();
			length = strlen(text);
			if (hold || done)
				continue;
			switch (key) {
			case VK_RETURN:
				done = 1;
				cursor = 0;
				result = -1;
				break;
			case VK_BACK:
				if (length > 0)
					text[length - 1] = 0;
				break;
			case VK_CLEAR:
				text[0] = 0;
				break;
			case VK_ESCAPE:
				cursor = 0;
				done = 1;
				result = -1;
				break;
			default:
				if (key && length < maximum) {
					text[length] = key;
					text[length + 1] = 0;
				}
			}
		}
		field = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (hold) {
			if (hold > g_frameMS)
				hold -= g_frameMS;
			else {
				hold = 0;
				done = 1;
			}
		} else if (field) {
			switch (field) {
			case 1:
				hold = 500;
				Audio__WavePlay(sfxHandle[SFX_RQDONE], 0);
				result = 1;
				pressed = 1;
				dirty = 1;
				break;
			case 2:
				hold = 500;
				Audio__WavePlay(sfxHandle[SFX_RQDONE], 0);
				result = 0;
				pressed = 0;
				dirty = 1;
				break;
			}
		}
		if (dirty || g_CardFlag) {
			DrawMsgButt(left, 0, x, y, pressed == 1, 1);
			DrawMsgButt(right, 2, x, y, pressed == 0, 1);
		}
		if (dirty) {
			D6_Canvas_FillArea(gCanvas, pos.x, pos.y, size.width, size.height, COLOR_NEARBLACK);
			width = Font_StrWidth(6, text);
			textX = center - width / 2;
			Text_FGSTR(6, text, textX, textY, COLOR_GOLD);
			Text_CHXY(6, cursor ? '_' : ' ', textX + width, textY);
			Screen_UpdateArea(windowPos, windowSize);
			dirty = 0;
		}
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!done);
	MyKBClear(0);
	ClearKeyStates();
	nMouseFields = 0;
	ClearMouseButtons();
	return result;
}

int MsgReqSpokeInputStrVerify(void *context, char *text, int x, int y,
	int baseline, int maximum, int left, int right, int font)
{
	Point pos, windowPos;
	Size windowSize, size;
	u8 key;
	int cursor, field, center, width, result, done, dirty, refresh, textY;
	int textX, length, pressed, timer, hold;

	cursor = 0;
	timer = 200;
	pressed = -1;
	pos.x = x + MSGINPUT_X;
	pos.y = y + MSGINPUT_Y;
	size.width = MSGINPUT_WIDTH;
	size.height = MSGINPUT_HEIGHT;
	windowPos.x = x;
	windowPos.y = y;
	windowSize.width = gMsgReqBack->size.width;
	windowSize.height = gMsgReqBack->size.height;
	hold = 0;
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	MyKBClear(1);
	dirty = 1;
	result = 0;
	done = 0;
	textY = y + baseline;
	center = x + 152;
	do {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		if (timer > g_frameMS)
			timer -= g_frameMS;
		else {
			cursor ^= 1;
			timer = 200;
			dirty = 1;
		}
		if (gMultiPlayer && gWVFlag)
			ShowWorldView(0);
		refresh = gNewInfoReady;
		ClearTarget();
		nMouseFields = 0;
		if (!gPCStatusFlag)
			LPCStatusUpdate(gStatusPCIdx, 0);
		else if (gPCStatusFlag == 1)
			PCUpdateCheck(gStatusPCIdx, 0);
		gMoveArrowButtI = 0;
		gMoveArrowButtN = 0;
		DrawMainLip();
		nMouseFields = 0;
		SetMsgButtFields(0, x, y, left, right);
		while (MyKBHit()) {
			key = MyKBGet();
			length = strlen(text);
			dirty = 1;
			if (hold || done)
				continue;
			switch (key) {
			case VK_RETURN:
				done = 1;
				cursor = 0;
				result = 1;
				break;
			case VK_BACK:
				if (length > 0)
					text[length - 1] = 0;
				break;
			case VK_CLEAR:
				text[0] = 0;
				break;
			case VK_ESCAPE:
				cursor = 0;
				done = 1;
				result = -1;
				text[0] = 0;
				break;
			default:
				if (key && length < maximum) {
					text[length] = key;
					text[length + 1] = 0;
				}
			}
		}
		field = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (hold) {
			if (hold > g_frameMS)
				hold -= g_frameMS;
			else {
				hold = 0;
				done = 1;
			}
		} else if (field) {
			switch (field) {
			case 1:
				hold = 500;
				Audio__WavePlay(sfxHandle[SFX_RQDONE], 0);
				result = 1;
				pressed = 1;
				dirty = 1;
				break;
			case 2:
				hold = 500;
				Audio__WavePlay(sfxHandle[SFX_RQDONE], 0);
				result = 0;
				pressed = 0;
				dirty = 1;
				break;
			}
		}
		if (dirty || g_CardFlag) {
			DrawMsgButt(left, 0, x, y, pressed == 1, 1);
			DrawMsgButt(right, 2, x, y, pressed == 0, 1);
		}
		if (dirty) {
			D6_Canvas_FillArea(gCanvas, pos.x, pos.y, size.width, size.height, COLOR_NEARBLACK);
			width = Font_StrWidth(font, text);
			textX = center - width / 2;
			Text_FGSTR(font, text, textX, textY, COLOR_GOLD);
			Text_CHXY(font, cursor ? 127 : ' ', textX + width, textY);
			Screen_UpdateArea(windowPos, windowSize);
			dirty = 0;
		}
		if (refresh)
			D6StatusUpdateWorldView();
		else if (gWVFlag)
			UpdateWVWindow();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!done);
	MyKBClear(0);
	ClearKeyStates();
	nMouseFields = 0;
	ClearMouseButtons();
	hotkeyMODE = -1;
	return result;
}

Window *MsgReqWindow(int x, int y, int capture)
{
	Window *window = malloc(sizeof(*window));
	int aligned, width, height;
	int shift;

	if (!window)
		D6Err("ERROR: MsgReqWindow Alloc Error");
	aligned = x / 4 * 4;
	shift = x - aligned;
	x = aligned;
	window->pos.x = x;
	window->pos.y = y;
	width = shift + gMsgReqBack->size.width;
	height = gMsgReqBack->size.height;
	window->savearea.size.width = width;
	window->savearea.size.height = height;
	if (capture) {
		window->savearea.surface = malloc(width * 2 * height);
		if (!window->savearea.surface)
			D6Err("ERROR: MsgReqWindow SaveArea Malloc Error");
		D6_Canvas_SaveArea(gCanvas, x, y, width, height, window->savearea.surface);
	} else
		window->savearea.surface = NULL;
	return window;
}

void FreeMsgReqWindow(Window *window)
{
	Point pos;

	pos.x = window->pos.x;
	pos.y = window->pos.y;
	if (window->savearea.surface) {
		D6_Bitmap_Draw16(&window->savearea, gCanvas, pos);
		Screen_UpdateArea(pos, window->savearea.size);
		free(window->savearea.surface);
	}
	free(window);
}

void MsgReqWindow_Update(Window *window)
{
	Point pos;

	pos.x = window->pos.x;
	pos.y = window->pos.y;
	Screen_UpdateArea(pos, window->savearea.size);
	if (g_CardFlag) {
		if (g_CardFlag && g_CardForceOverlay) {
			Card_OverlayArea(pos, window->savearea.size);
		}
		Card_CompleteScene(SCENE_NOVIEW);
	}
}

void DrawMsgReq(int x, int y, int insert)
{
	Point pos;

	pos.x = x;
	pos.y = y;
	D6_Bitmap_Draw16(gMsgReqBack, gCanvas, pos);
	if (insert) {
		pos.x = x + 16;
		pos.y = y + 15;
		D6_Bitmap_Draw16(gMsgReqIns, gCanvas, pos);
	}
}

int SetMsgButtFields(int first, int x, int y, int left, int right)
{
	buttX[first] = x + msgButtX[0];
	buttY[first] = y + 94;
	SetMField(buttX[first], buttY[first],
		buttX[first] + gMsgButt[MSGBUTT_YES][BUTT_UP]->size.width, buttY[first] + gMsgButt[MSGBUTT_YES][BUTT_UP]->size.height);
	DrawMsgButt(left, 0, x, y, 0, 0);
	first++;
	buttX[first] = x + msgButtX[2];
	buttY[first] = y + 94;
	SetMField(buttX[first], buttY[first],
		buttX[first] + gMsgButt[MSGBUTT_YES][BUTT_UP]->size.width, buttY[first] + gMsgButt[MSGBUTT_YES][BUTT_UP]->size.height);
	DrawMsgButt(right, 2, x, y, 0, 0);
	return ++first;
}

void D6WarnSpoke(const char *message, int pc, int mode)
{
	char first[256];
	int font, width;
	char third[256];
	int height;
	char second[256];
	int x, y, center, baseline, i, start;
	int hold, pressed = -1, dirty, buttons, sound;
	int field, lower;
	Window *window;

	UseMousePointer(mousePtr[MPTR_POINT]);
	gSpecialPointer = 1;
	if (!mode)
		pc = -1;
	if (gPCStatusFlag != 1)
		pc = -1;
	hold = 0;
	sound = 1;
	width = gMsgReqBack->size.width;
	height = gMsgReqBack->size.height;
	x = SCREEN_WIDTH / 2 - width / 2;
	font = 13;
	y = WORLDVIEW_BOTTOM - height - 28;
	center = x + width / 2;
	strcpy(zStr, message);
	UpperCaseName(zStr);
	for (i = 0; zStr[i]; i++)
		if (zStr[i] == '~')
			break;
	if (zStr[i] == '~') {
		strncpy(first, zStr, i);
		first[i++] = 0;
		start = i;
		while (zStr[i] && zStr[i] != '~')
			i++;
		if (zStr[i] == '~') {
			strncpy(second, zStr + start, i - start);
			second[i - start] = 0;
			strcpy(third, &zStr[i + 1]);
		} else {
			strcpy(second, zStr + start);
			third[0] = 0;
		}
	} else {
		strcpy(first, zStr);
		second[0] = 0;
		third[0] = 0;
	}
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	window = MsgReqWindow(x, y, mode == MSGREQ_STATUS);
	buttons = 1;
	dirty = 1;
	for (;;) {
		Point windowPos, playerPos;

		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		if (gMultiPlayer && pc != -1) {
			if (mode == MSGREQ_SPOKE)
				ProcessLoopCycle(pc, 0);
			else if (mode == MSGREQ_STATUS)
				ProcessPCStatusLoopCycle(pc, 0);
			dirty = 1;
		}
		if (dirty) {
			DrawMsgReq(x, y, 1);
			baseline = y + 24;
			if (!third[0]) {
				if (!second[0])
					baseline += 15;
				else
					baseline += 5;
			}
			Text_DSTR(font, first, center - Font_StrWidth(font, first) / 2,
				baseline, 235, 191, 191, 0);
			if (second[0]) {
				lower = y + 54;
				if (third[0]) {
					Text_DSTR(font, second, center - Font_StrWidth(font, second) / 2,
						lower - 15, 235, 191, 191, 0);
					Text_DSTR(font, third, center - Font_StrWidth(font, third) / 2,
						lower, 235, 191, 191, 0);
				} else
					Text_DSTR(font, second, center - Font_StrWidth(font, second) / 2,
						lower - 5, 235, 191, 191, 0);
			}
		}
		nMouseFields = 0;
		SetMsgButtFields(0, x, y, 2, 2);
		field = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (hold) {
			if (hold > g_frameMS)
				hold -= g_frameMS;
			else {
				if (g_CardFlag) {
					DrawMsgButt(2, 0, x, y, pressed == 1, 0);
					DrawMsgButt(2, 2, x, y, pressed == 0, 0);
				}
				FreeMsgReqWindow(window);
				return;
			}
		} else if (field) {
			switch (field) {
			case 1:
				hold = 500;
				Audio__WavePlay(sfxHandle[SFX_RQDONE], 0);
				pressed = 1;
				buttons = 1;
				break;
			case 2:
				hold = 500;
				Audio__WavePlay(sfxHandle[SFX_RQDONE], 0);
				pressed = 0;
				buttons = 1;
				break;
			}
		}
		if (buttons || dirty || g_CardFlag) {
			DrawMsgButt(2, 0, x, y, pressed == 1, 0);
			DrawMsgButt(2, 2, x, y, pressed == 0, 0);
			buttons = 0;
			dirty = 1;
		}
		if (dirty) {
			if (pc != -1) {
				if (g_CardFlag) {
					playerPos.x = window->pos.x;
					playerPos.y = window->pos.y;
					Screen_UpdateArea(playerPos, window->savearea.size);
					if (g_CardFlag) {
						if (g_CardFlag && g_CardForceOverlay) {
							Card_OverlayArea(playerPos, window->savearea.size);
						}
						Card_CompleteScene(SCENE_NOVIEW);
					}
				}
				D6StatusUpdateWorldView();
			} else {
				windowPos.x = window->pos.x;
				windowPos.y = window->pos.y;
				Screen_UpdateArea(windowPos, window->savearea.size);
				if (g_CardFlag) {
					if (g_CardFlag && g_CardForceOverlay) {
						Card_OverlayArea(windowPos, window->savearea.size);
					}
					Card_CompleteScene(SCENE_NOVIEW);
				}
			}
			dirty = 0;
		} else if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
		if (sound) {
			Audio__WavePlay(sfxHandle[SFX_RQREADY], 0);
			sound = 0;
		}
	}
}

void D6Warn(const char *msg)
{
	D6WarnSpoke(msg, -1, MSGREQ_PLAIN);
}

Window *MessageWindow(const char *msg)
{
	Window *window;
	int x, y;
	int width, height;
	int center, n, font;
	char *second;
	Point draw;
	Point pos;

	if (g_CardFlag)
		Card_InitScene();
	font = 13;
	width = gMsgReqBack->size.width;
	height = gMsgReqBack->size.height;
	x = SCREEN_WIDTH / 2 - width / 2;
	y = WORLDVIEW_BOTTOM - height - 28;
	window = MsgReqWindow(x, y, 1);

	draw.x = x;
	draw.y = y;
	D6_Bitmap_Draw16(gMsgReqBack, gCanvas, draw);
	draw.x = x + 16;
	draw.y = y + 15;
	D6_Bitmap_Draw16(gMsgReqIns, gCanvas, draw);

	strcpy(zStr, msg);
	UpperCaseName(zStr);
	for (n = 0; zStr[n]; n++)
		if (zStr[n] == '~')
			break;
	center = x + width / 2;
	if (zStr[n] == '~') {
		zStr[n++] = 0;
		second = zStr + n;
		Text_DSTR(font, zStr, center - Font_StrWidth(font, zStr) / 2,
			y + 29, 235, 191, 191, 0);
		Text_DSTR(font, second, center - Font_StrWidth(font, second) / 2,
			y + 49, 235, 191, 191, 0);
	} else {
		Text_DSTR(font, zStr, center - Font_StrWidth(font, zStr) / 2,
			y + 39, 235, 191, 191, 0);
	}

	pos.x = window->pos.x;
	pos.y = window->pos.y;
	Screen_UpdateArea(pos, window->savearea.size);
	if (g_CardFlag) {
		if (g_CardFlag && g_CardForceOverlay)
			Card_OverlayArea(pos, window->savearea.size);
		Card_CompleteScene(SCENE_NOVIEW);
	}
	return window;
}

int YNReqSpoke(const char *message, int pc, int mode)
{
	int buttons, y, sound;
	int pressed = -1;
	int hold, result, i, field, width, font, baseline, x, height, dirty;
	int center;
	char second[256], first[256];
	Window *window;

	if (!mode)
		pc = -1;
	if (gPCStatusFlag != 1)
		pc = -1;
	hold = 0;
	sound = 1;
	width = gMsgReqBack->size.width;
	height = gMsgReqBack->size.height;
	x = SCREEN_WIDTH / 2 - width / 2;
	font = 13;
	y = WORLDVIEW_BOTTOM - height - 28;
	center = x + width / 2;
	strcpy(zStr, message);
	UpperCaseName(zStr);
	for (i = 0; zStr[i]; i++)
		if (zStr[i] == '~')
			break;
	if (zStr[i] == '~') {
		strncpy(first, zStr, i);
		first[i++] = 0;
		strcpy(second, zStr + i);
	} else {
		strcpy(first, zStr);
		second[0] = 0;
	}
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	window = MsgReqWindow(x, y, mode == MSGREQ_STATUS);
	buttons = 1;
	dirty = 1;
	result = 0;
	for (;;) {
		Point windowPos;

		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		if (gMultiPlayer && pc != -1) {
			if (mode == MSGREQ_SPOKE)
				ProcessLoopCycle(pc, 0);
			else if (mode == MSGREQ_STATUS)
				ProcessPCStatusLoopCycle(pc, 0);
			dirty = 1;
		}
		if (dirty) {
			DrawMsgReq(x, y, 1);
			baseline = y + 24;
			if (!second[0])
				baseline += 15;
			else
				baseline += 5;
			Text_DSTR(font, first, center - Font_StrWidth(font, first) / 2,
				baseline, 235, 191, 191, 0);
			if (second[0]) {
				Text_DSTR(font, second, center - Font_StrWidth(font, second) / 2,
					y + 49, 235, 191, 191, 0);
			}
		}
		nMouseFields = 0;
		SetMsgButtFields(0, x, y, 0, 1);
		field = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (hold) {
			if (hold > g_frameMS) {
				hold -= g_frameMS;
			} else {
				FreeMsgReqWindow(window);
				if (g_CardFlag) {
					DrawMsgButt(0, 0, x, y, pressed == 1, 0);
					DrawMsgButt(1, 2, x, y, pressed == 0, 0);
					return result;
				}
				break;
			}
		} else if (field) {
			switch (field) {
			case 1:
				Audio__WavePlay(sfxHandle[SFX_RQDONE], 0);
				hold = 500;
				result = 1;
				pressed = 1;
				buttons = 1;
				break;
			case 2:
				Audio__WavePlay(sfxHandle[SFX_RQDONE], 0);
				hold = 500;
				result = 0;
				pressed = 0;
				buttons = 1;
				break;
			}
		}
		if (buttons || dirty || g_CardFlag) {
			DrawMsgButt(0, 0, x, y, pressed == 1, 0);
			DrawMsgButt(1, 2, x, y, pressed == 0, 0);
			buttons = 0;
			dirty = 1;
		}
		if (dirty) {
			if (pc != -1) {
				D6StatusUpdateWorldView();
			} else {
				windowPos.x = window->pos.x;
				windowPos.y = window->pos.y;
				Screen_UpdateArea(windowPos, window->savearea.size);
				if (g_CardFlag) {
					if (g_CardFlag && g_CardForceOverlay) {
						Card_OverlayArea(windowPos, window->savearea.size);
					}
					Card_CompleteScene(SCENE_NOVIEW);
				}
			}
			dirty = 0;
		} else if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
		if (sound) {
			Audio__WavePlay(sfxHandle[SFX_RQREADY], 0);
			sound = 0;
		}
	}
	return result;
}

int YNReq(const char *msg)
{
	return YNReqSpoke(msg, -1, MSGREQ_PLAIN);
}

void D6DebugMessage(const char *msg, int wait, int color)
{
	char line[256];
	Size size;
	Point pos;
	int row, offset, fit, end;

	pos.x = 105;
	pos.y = 450;
	size.width = 430;
	size.height = 27;
	D6_Canvas_FillArea(gCanvas, pos.x, pos.y, size.width, size.height, color);
	row = 0;
	offset = 0;
	while (msg[offset] && row < 3) {
		while (msg[offset] == ' ')
			offset++;
		if (!msg[offset])
			continue;
		fit = Font_StrMax(3, msg + offset, size.width - 6);
		if (fit < strlen(msg + offset)) {
			while (fit > 0 && msg[offset + fit - 1] != ' ')
				fit--;
			end = fit;
			while (end > 0 && msg[offset + end - 1] == ' ')
				end--;
			strncpy(line, msg + offset, end);
			line[end] = 0;
		} else
			strcpy(line, msg + offset);
		Text_DSTR(3, line, pos.x + 3, pos.y + 1 + row * 8, 15, color, 191, 1);
		row++;
		offset += fit;
	}
	D6_Canvas_OutLArea(gCanvas, pos.x, pos.y, size.width, size.height, COLOR_WHITE);
	Screen_UpdateArea(pos, size);
	if (wait)
		WaitForReturn();
}

void D6Debug(const char *msg, int wait)
{
	D6DebugMessage(msg, wait, 37);
}

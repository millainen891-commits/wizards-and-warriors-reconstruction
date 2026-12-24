#include <stdlib.h>
#include <string.h>
#include "cardctrl.h"
#include "d6glob.h"
#include "frate.h"
#include "globals.h"
#include "guild.h"
#include "menu.h"
#include "msgreq.h"
#include "screen.h"
#include "soundefx.h"
#include "textmsg.h"
#include "winmain.h"
#include "dialog.h"

int gDialogLineZero = 0;
int gDialogStartLine = 0;
int gDialogYSizeIndex = 0;
int gDialogX = 0;
int gDialogY = 0;
int gDialogStartX = 10;
int gDialogStartY[DIALOGSIZE_NUMOF] = { 9, -75, 9 };
int gDialogLineW[DIALOGSIZE_NUMOF] = { 408, 408, 188 };
int gDialogNumLines[DIALOGSIZE_NUMOF] = { 4, 10, 6 };
int gDialogW[DIALOGSIZE_NUMOF] = { 420, 420, 199 };
int gDialogH[DIALOGSIZE_NUMOF] = { 60, 144, 88 };
int gDialogSkullX[DIALOGSIZE_NUMOF] = { 515, 515, 295 };
int gDialogSkullY[DIALOGSIZE_NUMOF] = { 424, 424, 452 };

int gDialogQueueN = 0;
int gDialogQueueTimer = 0;
int gDialogQueuePage = 0;
int gDialogMsgCurr = 0;
int gDialogMsgNext = 0;
int redrawDialogFlag = 0;

char gDialogColorBuffer[DIALOGLINE_NUMOF * DIALOGCOLOR_LEN];
char *gDialogColor[DIALOGLINE_NUMOF];
char *gDialogMsg[DIALOGLINE_NUMOF];
char gDialogMsgBuffer[DIALOGLINE_NUMOF * DIALOGLINE_LEN];
extern struct CardRect *Card_OverlayArea(Point, Size);

int GetMaxDialogScroll(void)
{
	return DIALOGLINE_NUMOF - gDialogNumLines[gDialogYSizeIndex];
}

void SetDialogScroll(int line)
{
	int maximum = GetMaxDialogScroll();

	gDialogStartLine = line;
	if (line < 0)
		gDialogStartLine = 0;
	else if (line > maximum)
		gDialogStartLine = maximum;
}

void SetDialogStringColor(char *text, char color)
{
	int len = strlen(text);

	text[len] = color;
	text[len + 1] = 0;
}

void SetDialogWindow(int size)
{
	if (size < 0)
		size = 0;
	else if (size > DIALOGSIZE_NUMOF - 1)
		size = DIALOGSIZE_NUMOF - 1;
	gNewInfoReady = 1;
	redrawDialogFlag = 1;
	gDialogYSizeIndex = size;
	gDialogX = gDialogStartX + WORLDVIEW_X;
	gDialogY = gDialogStartY[size] + WORLDVIEW_BOTTOM;
	SetDialogScroll(0);
}

int gDialogQueueNum[MAX_DIALOGQUEUE];
char *gDialogQueueMsg[MAX_DIALOGQUEUE];
int gDialogQueueType[MAX_DIALOGQUEUE];

void UpdateDialogWindow(void)
{
	Point p;
	Size s;

	if (gDialogYSizeIndex == DIALOGSIZE_TRAP)
		return;
	switch (gDialogYSizeIndex) {
	case DIALOGSIZE_SMALL:
		if (redrawDialogFlag) {
			p.x = WORLDVIEW_X;
			p.y = WORLDVIEW_BOTTOM;
			s.width = gMainBott->size.width;
			s.height = SCREEN_HEIGHT - WORLDVIEW_BOTTOM;
		} else {
			p.x = gDialogX;
			p.y = gDialogY;
			s.width = gDialogW[gDialogYSizeIndex];
			s.height = gDialogH[gDialogYSizeIndex];
		}
		break;
	case DIALOGSIZE_LARGE:
		p.x = WORLDVIEW_X;
		p.y = LARGEDIALOG_Y;
		s.width = gMainBott->size.width;
		s.height = SCREEN_HEIGHT - LARGEDIALOG_Y;
		break;
	}
	redrawDialogFlag = 0;
	if (!g_CardFlag)
		Screen_UpdateArea(p, s);
	else if (gDialogYSizeIndex == DIALOGSIZE_LARGE)
		Card_OverlayArea(p, s);
	else
		Screen_UpdateArea(p, s);
}

void ClearDialogWindow(int update)
{
	Point pos;

	if (redrawDialogFlag) {
		switch (gDialogYSizeIndex) {
		case DIALOGSIZE_SMALL:
		case DIALOGSIZE_LARGE:
			pos.x = WORLDVIEW_X;
			pos.y = WORLDVIEW_BOTTOM;
			D6_Bitmap_Draw16(gMainBott, gCanvas, pos);
		}
	} else {
		switch (gDialogYSizeIndex) {
		case DIALOGSIZE_SMALL:
		case DIALOGSIZE_LARGE:
			D6_Bitmap_DrawArea16(gMainBott, gDialogStartX, gDialogStartY[DIALOGSIZE_SMALL],
				gDialogW[DIALOGSIZE_SMALL], gDialogH[DIALOGSIZE_SMALL], gCanvas, gDialogX, gDialogStartY[DIALOGSIZE_SMALL] + WORLDVIEW_BOTTOM);
		}
	}
	if (gDialogYSizeIndex == DIALOGSIZE_LARGE) {
		pos.x = WORLDVIEW_X;
		pos.y = LARGEDIALOG_Y;
		D6_Bitmap_Draw16(gMainTTop, gCanvas, pos);
	}
	pos.x = gDialogSkullX[gDialogYSizeIndex];
	pos.y = gDialogSkullY[gDialogYSizeIndex] - PCLexicon[gPCaop].scroll;
	D6_Bitmap_XDraw16(gLexiSkull, gCanvas, pos);
	if (update)
		UpdateDialogWindow();
}

void DisplayDialogAlign3(char *first, char *second, char *third, int update)
{
	int x, y;

	ClearDialogWindow(0);
	y = gDialogY + 7;
	if (*first) {
		x = SCREEN_WIDTH / 2 - Font_StrWidth(FONT_DIALOG, first) / 2;
		Text_FGSTR(FONT_DIALOG, first, x, y, COLOR_WHITE);
	}
	y += 18;
	if (*second) {
		x = SCREEN_WIDTH / 2 - Font_StrWidth(FONT_DIALOG, second) / 2;
		Text_FGSTR(FONT_DIALOG, second, x, y, COLOR_WHITE);
	}
	y += 14;
	if (*third) {
		x = SCREEN_WIDTH / 2 - Font_StrWidth(FONT_DIALOG, third) / 2;
		Text_FGSTR(FONT_DIALOG, third, x, y, COLOR_WHITE);
	}
	if (update)
		UpdateDialogWindow();
}

void ReformDialogStrings(char *first, char *second)
{
	int fit, end;

	fit = Font_StrMax(FONT_DIALOG, first, gDialogLineW[DIALOGSIZE_SMALL]);
	if (fit < strlen(first)) {
		while (fit > 0 && first[fit - 1] != ' ')
			fit--;
		end = fit;
		while (end > 0 && first[end - 1] == ' ')
			end--;
		strcpy(zStr, first + fit);
		if (first[fit])
			strcat(zStr, " ");
		strcat(zStr, second);
		strcpy(second, zStr);
		first[end] = 0;
	}
}

void FixFormatDialogWindow(char *a, char *b, char *c, char *d, int update)
{
	ReformDialogStrings(a, b);
	ReformDialogStrings(b, c);
	ReformDialogStrings(c, d);
	DisplayDialogAlign3(a, b, c, update);
}

void DisplayDialogText(int redraw)
{
	char run[256];
	int n, x, y, row, index, c, cursor, color, length, k, j;

	if (!redraw && gDialogYSizeIndex == DIALOGSIZE_SMALL)
		return;
	ClearDialogWindow(0);
	n = gDialogNumLines[gDialogYSizeIndex];
	x = gDialogX + 6;
	y = (n - 1) * 14 + gDialogY + 3;
	for (row = 0; row < n; row++) {
		index = gDialogStartLine + row;
		Text_XY(x, y);
		if (*gDialogMsg[index]) {
			c = cursor = 0;
			while (gDialogColor[index][c]) {
				color = (u8)gDialogColor[index][c++];
				length = (u8)gDialogColor[index][c++];
				SetDialogFontColor(FONT_DIALOG, color);
				for (k = j = 0; j < length; j++) {
					run[k] = gDialogMsg[index][cursor + j];
					if (run[k] != '~')
						k++;
				}
				run[k] = 0;
				Text_STRXY(12, run, -1, -1);
				cursor += length;
			}
		}
		y -= 14;
	}
	UpdateDialogWindow();
	SetDialogFontColor(FONT_DIALOG, DIALOGCOLOR_WHITE);
}

void DisplayDialogTrapReqText(int unused)
{
	int font = 12;
	int lineHeight = 14;
	int x, y, visible, row, index, lines, width, widthLeft, colorIndex;
	int color, run, i, j, c, length, breaks[16];
	char temp[256], *suffix;

	ClearDialogWindow(0);
	visible = gDialogNumLines[gDialogYSizeIndex];
	x = gDialogX + 6;
	y = (visible - 1) * lineHeight + gDialogY + 3;
	for (row = 0; row < visible; ++row) {
		index = gDialogStartLine + row;
		lines = 0;
		if (*gDialogMsg[index]) {
			strcpy(zStr, gDialogMsg[index]);
			do {
				width = Font_StrMax(font, zStr, gDialogLineW[gDialogYSizeIndex]);
				if (width < strlen(zStr)) {
					while (width > 0 && zStr[width] != ' ')
						--width;
					if (width <= 0)
						width = Font_StrMax(font, zStr, gDialogLineW[gDialogYSizeIndex]);
					y -= 14;
					--visible;
				}
				breaks[lines++] = width;
				suffix = zStr + width;
				strcpy(temp, suffix);
				strcpy(zStr, temp);
			} while (*zStr);
			Text_XY(x, y);
			colorIndex = 0;
			lines = 0;
			strcpy(zStr, gDialogMsg[index]);
			while (gDialogColor[index][colorIndex]) {
				color = gDialogColor[index][colorIndex++] & 0xff;
				run = (u8)gDialogColor[index][colorIndex++];
				SetDialogFontColor(font, color);
				widthLeft = breaks[lines];
				while (widthLeft < run) {
					if (widthLeft > 0) {
						if (row < visible + lines) {
							for (c = i = 0; i < widthLeft; ++i) {
								temp[c] = zStr[i];
								if (temp[c] != '~')
									++c;
							}
							temp[c] = 0;
							Text_STRXY(font, temp, -1, -1);
						}
						while (zStr[widthLeft] == ' ')
							++widthLeft;
						suffix = zStr + widthLeft;
						strcpy(temp, suffix);
						strcpy(zStr, temp);
						run -= widthLeft;
					}
					++lines;
					y += lineHeight;
					widthLeft = breaks[lines];
					Text_XY(x, y);
				}
				if (row < visible + lines && run > 0) {
					for (length = j = 0; j < run; ++j) {
						temp[length] = zStr[j];
						if (temp[length] != '~')
							++length;
					}
					temp[length] = 0;
					Text_STRXY(font, temp, -1, -1);
				}
				breaks[lines] -= run;
				strcpy(temp, zStr + run);
				strcpy(zStr, temp);
			}
			++lines;
		}
		y -= lineHeight * lines;
	}
	SetDialogFontColor(FONT_DIALOG, DIALOGCOLOR_WHITE);
}

void InitDialogBuffer(void)
{
	int i, m, c;

	gDialogLineZero = 0;
	memset(gDialogMsgBuffer, 0, sizeof(gDialogMsgBuffer));
	memset(gDialogColorBuffer, 0, sizeof(gDialogColorBuffer));
	for (i = 0, m = gDialogLineZero * DIALOGLINE_LEN, c = gDialogLineZero * DIALOGCOLOR_LEN; i < DIALOGLINE_NUMOF; i++) {
		gDialogMsg[i] = &gDialogMsgBuffer[m];
		gDialogColor[i] = &gDialogColorBuffer[c];
		m -= DIALOGLINE_LEN;
		if (m < 0)
			m += sizeof(gDialogMsgBuffer);
		c -= DIALOGCOLOR_LEN;
		if (c < 0)
			c += sizeof(gDialogColorBuffer);
	}
}

void CopyDialogToBuffer(char *msg, char *color)
{
	int i, m, c;

	gDialogLineZero = (gDialogLineZero + 1) % DIALOGLINE_NUMOF;
	for (i = 0, m = gDialogLineZero * DIALOGLINE_LEN, c = gDialogLineZero * DIALOGCOLOR_LEN; i < DIALOGLINE_NUMOF; i++) {
		gDialogMsg[i] = &gDialogMsgBuffer[m];
		gDialogColor[i] = &gDialogColorBuffer[c];
		m -= DIALOGLINE_LEN;
		if (m < 0)
			m += sizeof(gDialogMsgBuffer);
		c -= DIALOGCOLOR_LEN;
		if (c < 0)
			c += sizeof(gDialogColorBuffer);
	}
	if (strlen(msg) >= DIALOGLINE_LEN) {
		D6Debug("DIALOG MSG$ TOO LONG FOR BUFFER!", 1);
		msg[DIALOGLINE_LEN - 1] = 0;
	}
	if (strlen(color) >= DIALOGCOLOR_LEN) {
		D6Debug("DIALOG COLOR$ TOO LONG FOR BUFFER!", 1);
		color[DIALOGCOLOR_LEN - 1] = 0;
	}
	strcpy(gDialogMsg[0], msg);
	strcpy(gDialogColor[0], color);
}

int DialogFormatMsg(const char *text, int start)
{
	int n, i, blanks, run, out, j;

	if (!text[start])
		return 0;
	do {
		char line[DIALOGLINE_LEN];
		char colors[DIALOGCOLOR_LEN];

		while (text[start] == ' ')
			start++;
		n = Font_StrMax(FONT_DIALOG, text + start, gDialogLineW[DIALOGSIZE_SMALL]);
		if (n < strlen(text + start)) {
			while (n > 0 && text[start + n - 1] != ' ')
				n--;
			if (n <= 0)
				n = Font_StrMax(FONT_DIALOG, text + start, gDialogLineW[DIALOGSIZE_SMALL]);
		}
		for (i = 0; i < n; i++)
			if (text[start + i] == '@' || text[start + i] == ']')
				n = i;
		blanks = 0;
		while (n > 0 && text[start + n - 1] == ' ') {
			blanks++;
			n--;
		}
		run = -1;
		out = 0;
		if (n > 0) {
			colors[0] = 1;
			colors[1] = 0;
			for (j = 0; j < n; j++) {
				if (text[start + j] > 0 && text[start + j] < 14) {
					run++;
					colors[run * 2] = text[start + j];
					colors[run * 2 + 1] = 0;
				} else {
					if (run < 0)
						run = 0;
					colors[run * 2 + 1]++;
					line[out++] = text[start + j];
				}
			}
		}
		colors[run * 2 + 2] = 0;
		line[out] = 0;
		colors[run * 2 + 3] = 0;
		CopyDialogToBuffer(line, colors);
		start += n + blanks;
		if (text[start] == ']')
			start++;
		if (text[start] == '@') {
			start++;
			if (text[start])
				return start;
		}
	} while (text[start]);
	return 0;
}

void PopDialogQueueMsg(void)
{
	int i;

	if (gDialogQueueN <= 0)
		D6Err("DEEP6: POP DIALOGQUEUE ON EMPTY QUEUE!");
	if (gDialogQueueMsg[0]) {
		free(gDialogQueueMsg[0]);
		gDialogQueueMsg[0] = NULL;
		gDialogQueueNum[0] = 0;
		gDialogQueueType[0] = 0;
	}
	gDialogQueueN--;
	for (i = 0; i < gDialogQueueN; i++) {
		gDialogQueueMsg[i] = gDialogQueueMsg[i + 1];
		gDialogQueueNum[i] = gDialogQueueNum[i + 1];
		gDialogQueueType[i] = gDialogQueueType[i + 1];
	}
	gDialogQueueTimer = 0;
	gDialogQueuePage = 0;
	gDialogMsgCurr = 0;
	gDialogMsgNext = 0;
}

void QueueDialogMsgString(const char *msg)
{
	if (gDialogQueueN >= MAX_DIALOGQUEUE - 1 || !msg || !*msg)
		return;
	gDialogQueueMsg[gDialogQueueN] = malloc(strlen(msg) + 1);
	strcpy(gDialogQueueMsg[gDialogQueueN], msg);
	gDialogQueueNum[gDialogQueueN] = 0;
	gDialogQueueType[gDialogQueueN] = DIALOG_STRING;
	gDialogQueueN++;
}

void QueueDialogMsgText(int id)
{
	if (gDialogQueueN >= MAX_DIALOGQUEUE - 1 || id == -1)
		return;
	gDialogQueueMsg[gDialogQueueN] = GetTextMsg(id);
	gDialogQueueNum[gDialogQueueN] = id;
	gDialogQueueType[gDialogQueueN] = DIALOG_TEXT;
	gDialogQueueN++;
}

void QueueDialogMsgNPC(const char *msg, int num)
{
	if (gDialogQueueN >= MAX_DIALOGQUEUE - 1 || !msg || !*msg)
		return;
	gDialogQueueMsg[gDialogQueueN] = malloc(strlen(msg) + 1);
	strcpy(gDialogQueueMsg[gDialogQueueN], msg);
	gDialogQueueNum[gDialogQueueN] = num;
	gDialogQueueType[gDialogQueueN] = DIALOG_NPC;
	gDialogQueueN++;
}

void QueueDialogMsgSHOP(const char *msg, int num)
{
	if (gDialogQueueN >= MAX_DIALOGQUEUE - 1 || !msg || !*msg)
		return;
	gDialogQueueMsg[gDialogQueueN] = malloc(strlen(msg) + 1);
	strcpy(gDialogQueueMsg[gDialogQueueN], msg);
	gDialogQueueNum[gDialogQueueN] = num;
	gDialogQueueType[gDialogQueueN] = DIALOG_SHOP;
	gDialogQueueN++;
}

int GetDialogTextTime(const char *text, int from, int to)
{
	int length;

	if (to)
		length = to - from;
	else
		length = strlen(text + from);
	return 2000 + length * 50;
}

void CheckDialogQueue(void)
{
	int talker;

	if (gDialogQueueN <= 0)
		return;
	if (!gDialogQueueMsg[0]) {
		D6Debug("DIALOG QUEUE EMPTY MESSAGE ERROR!", 1);
		PopDialogQueueMsg();
		return;
	}
	if (gDialogQueueTimer > 0) {
		switch (gDialogQueueType[0]) {
		case 0:
		case 1:
		case DIALOG_STRING:
			gDialogQueueTimer = -1;
			break;
		case DIALOG_NPC:
			talker = NpcMsgTalker(gDialogQueueNum[0]);
			if (gDialogQueueTimer == DIALOGTIME_REPLY) {
				if (talker > MAX_PC && !gTalkBit[talker] && gMonster[talker].npcId &&
				    (gMonster[talker].flags & MONF_TALKANIM))
					NpcTalkAnimEnd(talker);
				return;
			}
			if (talker < 0 || gTalkBit[talker] == TALK_NOSOUND) {
				if (gDialogQueueTimer > g_frameMS) {
					gDialogQueueTimer -= g_frameMS;
					if (gDialogQueueTimer < 1)
						gDialogQueueTimer = -1;
				} else
					gDialogQueueTimer = -1;
				return;
			}
			if (!gTalkBit[talker])
				gDialogQueueTimer = -1;
			else if (gDialogQueueTimer > 0 && talker > MAX_PC && gMonster[talker].npcId)
				NpcTalkAnim(talker, 0);
			return;
		case DIALOG_SHOP:
			if (gDialogQueueTimer == DIALOGTIME_REPLY)
				return;
			talker = ShopMsgTalker(gDialogQueueNum[0]);
			if (talker < 0 || gTalkBit[talker] == TALK_NOSOUND) {
				if (gDialogQueueTimer > g_frameMS) {
					gDialogQueueTimer -= g_frameMS;
					if (gDialogQueueTimer < 1)
						gDialogQueueTimer = -1;
				} else
					gDialogQueueTimer = -1;
			} else if (!gTalkBit[talker])
				gDialogQueueTimer = -1;
			return;
		case DIALOG_TEXT:
			if (gTalkBit[TALKER_NARRATOR] == TALK_NOSOUND) {
				if (gDialogQueueTimer > g_frameMS) {
					gDialogQueueTimer -= g_frameMS;
					if (gDialogQueueTimer < 1)
						gDialogQueueTimer = -1;
				} else
					gDialogQueueTimer = -1;
				return;
			}
			if (!gTalkBit[TALKER_NARRATOR]) {
				gDialogQueueTimer = -1;
				return;
			}
			if (gNarratorPageSeg <= gDialogQueuePage)
				return;
			gDialogQueuePage = gNarratorPageSeg;
			gDialogQueueTimer = -1;
			break;
		}
	}
	if (gDialogQueueTimer) {
		gDialogQueueTimer = 0;
		switch (gDialogQueueType[0]) {
		case 0:
		case 1:
		case DIALOG_STRING:
			PopDialogQueueMsg();
			break;
		case DIALOG_NPC:
			NpcMsgTerminate(gDialogQueueNum[0]);
			PopDialogQueueMsg();
			break;
		case DIALOG_SHOP:
			ShopMsgTerminate(gDialogQueueNum[0]);
			PopDialogQueueMsg();
			break;
		case DIALOG_TEXT:
			if (gDialogMsgNext > 0) {
				gDialogMsgCurr = gDialogMsgNext;
				gDialogMsgNext = 0;
			} else
				PopDialogQueueMsg();
			break;
		}
		if (gDialogQueueN <= 0)
			return;
	}
	gDialogMsgNext = DialogFormatMsg(gDialogQueueMsg[0], gDialogMsgCurr);
	switch (gDialogQueueType[0]) {
	case 0:
	case 1:
	case DIALOG_STRING:
		gDialogQueueTimer = -1;
		break;
	case DIALOG_NPC:
		gDialogQueueTimer = NpcMsgStartDialog(gDialogQueueNum[0]);
		break;
	case DIALOG_SHOP:
		gDialogQueueTimer = ShopMsgStartDialog(gDialogQueueNum[0]);
		break;
	case DIALOG_TEXT:
		if (!gDialogQueuePage)
			PlayPCTalk(TALKER_NARRATOR, gDialogQueueNum[0], 'N');
		gDialogQueueTimer = GetDialogTextTime(gDialogQueueMsg[0], gDialogMsgCurr, gDialogMsgNext);
		break;
	}
	gNewInfoReady = 1;
}

void InitDialogWindow(void)
{
	int i;

	gDialogQueueN = 0;
	gDialogQueuePage = 0;
	gDialogMsgCurr = 0;
	gDialogMsgNext = 0;
	gDialogQueueTimer = 0;
	for (i = 0; i < MAX_DIALOGQUEUE; i++) {
		gDialogQueueMsg[i] = NULL;
		gDialogQueueNum[i] = 0;
		gDialogQueueType[i] = 0;
	}
	SetDialogWindow(DIALOGSIZE_SMALL);
	InitDialogBuffer();
}

void DoneDialogWindow(void)
{
	int i;

	for (i = 0; i < gDialogQueueN; i++) {
		if (gDialogQueueMsg[i])
			free(gDialogQueueMsg[i]);
		gDialogQueueMsg[i] = NULL;
		gDialogQueueNum[i] = 0;
		gDialogQueueType[i] = 0;
	}
	gDialogQueueN = 0;
	gDialogQueuePage = 0;
	gDialogMsgCurr = 0;
	gDialogMsgNext = 0;
	gDialogQueueTimer = 0;
}

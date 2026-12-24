#include <stdio.h>
#include <string.h>
#include "msghdr.h"
#include "screen.h"
#include "d6glob.h"
#include "dialog.h"
#include "frate.h"
#include "globals.h"
#include "langutil.h"
#include "menu.h"
#include "soundefx.h"
#include "winmain.h"
#include "textmsg.h"

#define LINE_BREAK ('@')
#define PAGE_BREAK (']')
#define QUEUEMSG_TIME (200)
#define QUEUEMSG_BUSY (4)
#define SCRIBE_TIME (5000)

char iMsg0[256], iMsg1[256], iMsg2[128], iMsg3[128];
FILE *gText_FP;
int gMsgN;

char *gQueueMsg[MAX_QUEUEMSG];
u8 gQueueMsgColor[MAX_QUEUEMSG];
int gQueueMsgDelay[MAX_QUEUEMSG];
int gQueueMsgTime[MAX_QUEUEMSG];
int gQueueMsgN;
MsgHeader *gMsgHead;

int gTextMsgOpenFlag = 0;
int gQueueMsgStatus = 0;
int gQueueMsgCurrLine = 0;
int gClearMsgFlag = 0;
int gScribeFlag = 0;
int gScribeFont = FONT_SCRIBE;
int scribe_numlines = 1, scribe_linespace = 8;
int scribe_y = 378, scribe_x = 157, scribe_w = 326, scribe_h = 15;
int gGenMsgFont[4] = { FONT_DIALOG, FONT_SCRIBE, FONT_SCRIBE, FONT_SCRIBE };
int genmsg_numlines = 4, genmsg_linespace = 16;
int genmsg_y = 404, genmsg_x = 187, genmsg_w = 266, genmsg_h = 70;
int lastQuTxtTime = 0, gQuTxtPage = 0, gSCTextNext = 0, gSCTextCurr = 0;
int gInfoBarFont = FONT_SCRIBE;
int infobar_y = 455, infobar_x = 144, infobar_w = 352, infobar_h = 17;
static int lastQueueTime = 0;

char *gQuTextMsg[MAX_QUEUEMSG];
int gQuTextNum[MAX_QUEUEMSG];
int gQuTxtMsgN;

void SetScribeFont(int font)
{
	gScribeFont = font;
	scribe_numlines = 1;
	scribe_linespace = 8;
	scribe_y = 378;
	scribe_x = 157;
	scribe_w = 326;
	scribe_h = 15;
}

void UpdateTextWindow(void)
{
	UpdateDialogWindow();
}

void ClearTextWindow(int present)
{
	ClearDialogWindow(present);
}

void DisplayTextAlign3(const char *a, const char *b, const char *c, int present)
{
	DisplayDialogAlign3(a, b, c, present);
}

void FixFormatTextWindow(char *a, char *b, char *c, char *d, int present)
{
	FixFormatDialogWindow(a, b, c, d, present);
}

void ClearInfoBarLine(int present)
{
	Point pos;
	Size size;

	D6_Bitmap_DrawArea16(gMainBott, infobar_x - WORLDVIEW_X, infobar_y - WORLDVIEW_HEIGHT,
	                     infobar_w, infobar_h, gCanvas, infobar_x, infobar_y);
	if (present) {
		pos.x = infobar_x;
		pos.y = infobar_y;
		size.width = infobar_w;
		size.height = infobar_h;
		Screen_UpdateArea(pos, size);
	}
}

void WriteInfoBarLine(const char *text)
{
	int start, x, y, digits, n, i, cursor_y;
	char part[256];

	i = 0;
	start = 0;
	y = infobar_y - 1;
	x = SCREEN_WIDTH / 2 - Font_StrWidth(gInfoBarFont, text) / 2;
	do {
		digits = 0;
		while (text[i] && !digits) {
			if (text[i] >= '0' && text[i] <= '9')
				digits = 1;
			else
				i++;
		}
		n = i - start;
		if (n > 0) {
			strncpy(part, text + start, n);
			part[n] = 0;
			Text_FGSTR(gInfoBarFont, part, x, y, COLOR_LIGHTGRAY);
			Text_GetXY(&x, &cursor_y);
		}
		start = i;
		digits = 1;
		while (text[i] && digits) {
			if (text[i] < '0' || text[i] > '9')
				digits = 0;
			else
				i++;
		}
		n = i - start;
		if (n > 0) {
			strncpy(part, text + start, n);
			part[n] = 0;
			Text_FGSTR(gInfoBarFont, part, x, y, COLOR_OFFWHITE);
			Text_GetXY(&x, &cursor_y);
		}
		start = i;
	} while (text[i]);
}

void DisplayInfoBarLine(const char *text, int present)
{
	Point pos;
	Size size;

	ClearInfoBarLine(0);
	if (text[0]) {
		WriteInfoBarLine(text);
	}
	if (present) {
		pos.x = infobar_x;
		pos.y = infobar_y;
		size.width = infobar_w;
		size.height = infobar_h;
		Screen_UpdateArea(pos, size);
	}
}

void GMDisplayInfoBarLine(const char *text, int refresh)
{
	if (!PCReply[gConPC].active)
		DisplayInfoBarLine(text, refresh);
}

void ClearScribe(void)
{
	int i;

	scribeidx = 0;
	scribexdx = 0;
	for (i = 0; i < NUM_SCRIBELINES; i++) {
		scribeMsg[i][0] = 0;
		scribeColor[i] = COLOR_WHITE;
	}
	if (!gQueueMsgN)
		gScribeFlag = 0;
	if (!gScribeFlag)
		ClearInfoBarLine(1);
	gNewInfoReady = 1;
}

void DisplayScribe(int force)
{
	Point pos;
	Size size;
	int clear, index;

	if (!gScribeFlag)
		return;
	clear = 1;
	if (gClearMsgFlag) {
		gClearMsgFlag = 0;
		clear = 0;
		ClearInfoBarLine(1);
	}
	if (scribexdx != scribeidx)
		scribexdx = (scribexdx + 1) % NUM_SCRIBELINES;
	else if (!force)
		return;
	if (clear)
		ClearInfoBarLine(0);
	index = scribexdx;
	if (scribeMsg[index][0])
		WriteInfoBarLine(scribeMsg[index]);
	pos.x = scribe_x;
	pos.y = scribe_y;
	size.width = scribe_w;
	size.height = scribe_h;
	Screen_UpdateArea(pos, size);
}

void ScribeMessage(const char *text, int color)
{
	scribeidx = (scribeidx + 1) % NUM_SCRIBELINES;
	strcpy(scribeMsg[(scribeidx + scribeheight - 1) % NUM_SCRIBELINES], text);
	scribeColor[(scribeidx + scribeheight - 1) % NUM_SCRIBELINES] = COLOR_WHITE;
	gScribeFlag = 1;
}

int ScribeFormatMsg(const char *text, int start, u8 color, int height)
{
	char row[256];
	int stop, spaces, offset, n, lines, more, i;

	more = scribeheight = height;
	stop = lines = offset = 0;
	while (text[offset] && lines < start + scribeheight && !stop) {
		while (text[offset] == ' ')
			offset++;
		n = Font_StrMax(gScribeFont, &text[offset], scribe_w - 3);
		if (n < strlen(&text[offset]))
			while (n > 0 && text[offset + n - 1] != ' ')
				n--;
		for (i = 0; i < n; i++)
			if (text[offset + i] == LINE_BREAK || text[offset + i] == PAGE_BREAK)
				n = i;
		spaces = 0;
		while (n > 0 && text[offset + n - 1] == ' ') {
			n--;
			spaces++;
		}
		if (n > 0)
			strncpy(row, &text[offset], n);
		row[n] = 0;
		UpperCaseName(row);
		ScribeMessage(row, color);
		offset += n + spaces;
		lines++;
		if (text[offset] == LINE_BREAK)
			offset++;
		if (text[offset] == PAGE_BREAK) {
			offset++;
			if (lines > start) {
				stop = 1;
				more = lines - start;
			}
		}
	}
	if (!text[offset])
		more = 0;
	while (lines < scribeheight) {
		ScribeMessage("", 0);
		lines++;
	}
	return more;
}

void OpenTextMessages(const char *name)
{
	u32 bytes;

	gMsgN = 0;
	gText_FP = fopen(name, "rb");
	if (!gText_FP) {
		sprintf(zStr, "DEEP6: Open Error On %s", name);
		D6Err(zStr);
	}
	fread(&gMsgN, sizeof(gMsgN), 1, gText_FP);
	bytes = sizeof(*gMsgHead) * gMsgN;
	gMsgHead = malloc(bytes);
	if (!gMsgHead) {
		sprintf(zStr, "DEEP6: MsgHead MALLOC ERROR (size:%d)", bytes);
		D6Err(zStr);
	}
	fread(gMsgHead, bytes, 1, gText_FP);
}

int CloseTextMessages(void)
{
	return fclose(gText_FP);
}

int GetTextMsgIndex(int id)
{
	int lo = 0, hi = gMsgN - 1, mid, offset, found;

	for (;;) {
		mid = (lo + hi) / 2;
		offset = mid * sizeof(MsgHeader);
		found = ((MsgHeader *)((char *)gMsgHead + offset))->id;
		if (found == id)
			return offset;
		if (lo >= hi)
			return -1;
		if (found < id)
			lo = mid + 1;
		else
			hi = mid - 1;
	}
}

char *GetTextMsg(int id)
{
	int idx = GetTextMsgIndex(id);
	MsgHeader *entry;
	char *message;
	u32 bytes;
	long offset;

	if (idx == -1) {
		sprintf(zStr, "DEEP6: TextMsg# %d NOT FOUND", id);
		D6Err(zStr);
		return NULL;
	}
	entry = (MsgHeader *)((char *)gMsgHead + idx);
	offset = entry->offset;
	bytes = entry->bytes;
	message = malloc(bytes);
	fseek(gText_FP, offset, SEEK_SET);
	fread(message, bytes, 1, gText_FP);
	return message;
}

void CopyTextMsg(char *to, int id)
{
	char *message = GetTextMsg(id);

	strcpy(to, message);
	free(message);
}

void PopQueueMsg(void)
{
	int i;

	if (gQueueMsgN <= 0)
		D6Err("DEEP6: POP QUEUEMSG ON EMPTY QUEUE!");
	gQueueMsgN--;
	if (gQueueMsg[0]) {
		free(gQueueMsg[0]);
		gQueueMsg[0] = NULL;
	}
	for (i = 0; i < gQueueMsgN; i++) {
		gQueueMsg[i] = gQueueMsg[i + 1];
		gQueueMsgColor[i] = gQueueMsgColor[i + 1];
		gQueueMsgDelay[i] = gQueueMsgDelay[i + 1];
	}
	gQueueMsgCurrLine = 0;
	gQueueMsgStatus = -1;
}

void QueueCombatMsg(const char *message, int duration, int color)
{
	QueueDialogMsgString(message);
}

void CheckTextQueue(void)
{
	int delay, started;

	if (gQueueMsgN > 0) {
		if (!gQueueMsg[0]) {
			ClearScribe();
			PopQueueMsg();
		} else {
			started = 0;
			if (gQueueMsgStatus == -1) {
				started = 1;
				lastQueueTime = SCRIBE_TIME;
				delay = QUEUEMSG_TIME;
				if (gQueueMsgN > QUEUEMSG_BUSY)
					delay = 1;
				gQueueMsgTime[0] = delay;
				gNewInfoReady = 1;
				gClearMsgFlag = 1;
				gQueueMsgStatus = ScribeFormatMsg(gQueueMsg[0], gQueueMsgCurrLine,
				                                  gQueueMsgColor[0], scribe_numlines);
			} else {
				delay = QUEUEMSG_TIME;
				if (gQueueMsgN > QUEUEMSG_BUSY)
					delay = 1;
				if (delay < gQueueMsgTime[0])
					gQueueMsgTime[0] = delay;
			}
			if (!started) {
				if (gQueueMsgTime[0] > g_frameMS)
					gQueueMsgTime[0] -= g_frameMS;
				else if (gQueueMsgStatus) {
					gQueueMsgCurrLine += gQueueMsgStatus;
					gQueueMsgStatus = -1;
				} else
					PopQueueMsg();
			}
		}
	}
	if (!gQueueMsgN && gScribeFlag) {
		if (lastQueueTime > g_frameMS)
			lastQueueTime -= g_frameMS;
		else {
			ClearScribe();
			gScribeFlag = 0;
			lastQueueTime = 0;
		}
	}
}

void InitMessageQueue(void)
{
	SetScribeFont(FONT_SCRIBE);
	gQueueMsgN = 0;
	gQueueMsgCurrLine = 0;
	gQueueMsgStatus = -1;
	gQuTxtMsgN = 0;
	sctextidx = 0;
	lastQuTxtTime = 0;
	gSCTextCurr = 0;
	gSCTextNext = 0;
}

void InitTextMessages(void)
{
	OpenTextMessages("TEXTPAK.000");
	gTextMsgOpenFlag = 1;
	InitMessageQueue();
}

void DoneTextMessages(void)
{
	CloseTextMessages();
	gTextMsgOpenFlag = 0;
}

u32 GetQuTextTime(const char *message, u32 start, u32 end)
{
	u32 length;

	if (end)
		length = end - start;
	else
		length = strlen(message + start);
	return 2000 + 50 * length;
}

void DisplayScText(int present)
{
	int i, y;

	if (present && !npcMsgTimer) {
		ClearDialogWindow(0);
		y = 403;
		for (i = 0; i < sctextidx; i++) {
			if (sctextMsg[i][0])
				Text_FGSTR(FONT_DIALOG, sctextMsg[i], 189, y, COLOR_GOLD);
			y += 13;
		}
		UpdateDialogWindow();
	}
}

void ScTextMessage(const char *text)
{
	strcpy(sctextMsg[sctextidx], text);
	sctextidx++;
}

int ScTextFormatMsg(const char *text, int start)
{
	char row[256];
	int n, i, spaces;

	sctextidx = 0;
	if (!*text)
		return 0;
	do {
		while (text[start] == ' ')
			start++;
		n = Font_StrMax(FONT_DIALOG, text + start, 262);
		if (n < strlen(text + start)) {
			while (n > 0 && text[start + n - 1] != ' ')
				n--;
			if (n <= 0)
				n = Font_StrMax(FONT_DIALOG, text + start, 262);
		}
		for (i = 0; i < n; i++)
			if (text[start + i] == LINE_BREAK || text[start + i] == PAGE_BREAK)
				n = i;
		spaces = 0;
		while (n > 0 && text[start + n - 1] == ' ') {
			n--;
			spaces++;
		}
		if (n > 0)
			strncpy(row, text + start, n);
		row[n] = 0;
		ScTextMessage(row);
		start += n + spaces;
		if (sctextidx >= NUM_SCTEXTLINES && text[start])
			return start;
		if (text[start] == PAGE_BREAK)
			start++;
		if (text[start] == LINE_BREAK) {
			start++;
			if (text[start])
				return start;
		}
	} while (text[start]);
	return 0;
}

void PopQuTextMsg(void)
{
	int i;

	if (gQuTxtMsgN <= 0)
		D6Err("DEEP6: POP QUEUEMSG ON EMPTY QUEUE!");
	if (gQuTextMsg[0]) {
		free(gQuTextMsg[0]);
		gQuTextMsg[0] = NULL;
		gQuTextNum[0] = 0;
	}
	gQuTxtMsgN--;
	for (i = 0; i < gQuTxtMsgN; i++) {
		gQuTextMsg[i] = gQuTextMsg[i + 1];
		gQuTextNum[i] = gQuTextNum[i + 1];
	}
	sctextidx = 0;
	gSCTextCurr = 0;
	gSCTextNext = 0;
	lastQuTxtTime = 0;
	gQuTxtPage = 0;
	gNewInfoReady = 1;
}

void QueueTextMsg(int id, int value, int color)
{
	QueueDialogMsgText(id);
}

void CheckTextQuTxt(void)
{
	int elapsed;

	if (gQuTxtMsgN <= 0)
		return;
	if (!gQuTextMsg[0]) {
		PopQuTextMsg();
		return;
	}
	elapsed = g_frameMS;
	if (lastQuTxtTime > 0) {
		if (gTalkBit[TALKER_NARRATOR] == TALK_NOSOUND) {
			if (elapsed < lastQuTxtTime) {
				lastQuTxtTime -= elapsed;
				if (lastQuTxtTime < 1)
					lastQuTxtTime = -1;
			} else
				lastQuTxtTime = -1;
			return;
		}
		if (!gTalkBit[TALKER_NARRATOR]) {
			lastQuTxtTime = -1;
			return;
		}
		if (gNarratorPageSeg <= gQuTxtPage)
			return;
		gQuTxtPage = gNarratorPageSeg;
		lastQuTxtTime = -1;
	}
	if (lastQuTxtTime) {
		lastQuTxtTime = 0;
		if (gSCTextNext)
			gSCTextCurr = gSCTextNext;
		else {
			PopQuTextMsg();
			if (gQuTxtMsgN <= 0)
				return;
		}
	}
	if (!npcMsgTimer) {
		if (!gQuTxtPage)
			PlayPCTalk(TALKER_NARRATOR, gQuTextNum[0], 'N');
		gSCTextNext = ScTextFormatMsg(gQuTextMsg[0], gSCTextCurr);
		gNewInfoReady = 1;
		lastQuTxtTime = GetQuTextTime(gQuTextMsg[0], gSCTextCurr, gSCTextNext);
	}
}

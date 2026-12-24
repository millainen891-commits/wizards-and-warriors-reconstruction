#include <string.h>
#include <stdlib.h>
#include "font.h"
#include "frate.h"
#include "textmsg.h"
#include "pcsttext.h"

#define MAX_STATTEXT (32)
#define STATTEXT_ROWS (12)

int gParchButtI = 0;
int gParchButtN = 0;
int gParchPress = 0;
int gQuStatTxtMsgStatus = 0;
int gQuStatTxtMsgTime;
int stattextidx;
int stattextFlag;
char *gQuStatTxtMsg;
int gQuStatTxtMsgN;

char stattextMsg[MAX_STATTEXT][128];
u8 stattextColor[MAX_STATTEXT];
u8 gQuStatTxtMsgColor;

void ClearStatText(void)
{
	int i;

	stattextidx = 0;
	for (i = 0; i < MAX_STATTEXT; i++) {
		stattextMsg[i][0] = 0;
		stattextColor[i] = 15;
	}
	if (!gQuStatTxtMsgN)
		stattextFlag = 0;
	gParchPress = 0;
}

void DisplayStatText(void)
{
	int i, y;

	if (stattextFlag)
		for (y = 168, i = 0; i < STATTEXT_ROWS; y += 18, i++)
			if (stattextMsg[i][0])
				Text_FGSTR(8, stattextMsg[i], 136, y, stattextColor[i]);
}

void StatTextMessage(const char *text, int color)
{
	stattextFlag = 1;
	strcpy(stattextMsg[stattextidx], text);
	stattextColor[stattextidx++] = 15;
	if (stattextidx > MAX_STATTEXT)
		stattextidx--;
}

int StatTextFormatMsg(const char *message, int start, int color)
{
	char line[256];
	int count, i, spaces;

	if (!message[start])
		return 0;
	while (message[start]) {
		while (message[start] == ' ')
			start++;
		count = Font_StrMax(8, message + start, 376);
		if (count < strlen(message + start)) {
			while (count > 0 && message[start + count - 1] != ' ')
				count--;
		}
		for (i = 0; i < count; i++)
			if (message[start + i] == '@' || message[start + i] == ']')
				count = i;
		spaces = 0;
		while (count > 0 && message[start + count - 1] == ' ') {
			count--;
			spaces++;
		}
		if (count > 0)
			strncpy(line, message + start, count);
		line[count] = 0;
		StatTextMessage(line, color);
		start += count + spaces;
		if (message[start] == '@')
			start++;
		if (message[start] == ']')
			start++;
	}
	return 0;
}

void PopQuStatTxtMsg(void)
{
	free(gQuStatTxtMsg);
	gQuStatTxtMsgN = 0;
	gQuStatTxtMsgStatus = -1;
}

void QueueStatTextMsg(int id, u8 color)
{
	if (gQuStatTxtMsgN) {
		PopQuStatTxtMsg();
		ClearStatText();
	}
	gQuStatTxtMsg = GetTextMsg(id);
	gQuStatTxtMsgColor = color;
	gQuStatTxtMsgN = 1;
	gQuStatTxtMsgStatus = -1;
}

int CheckTextQuStatTxt(void)
{
	if (gQuStatTxtMsgN > 0) {
		if (gQuStatTxtMsgStatus == -1) {
			StatTextFormatMsg(gQuStatTxtMsg, 0, gQuStatTxtMsgColor);
			gQuStatTxtMsgStatus = 0;
			return 1;
		}
		if (gParchPress) {
			if (gParchPress > g_frameMS)
				gParchPress -= g_frameMS;
			else {
				PopQuStatTxtMsg();
				ClearStatText();
				stattextFlag = 0;
				gParchPress = 0;
				return 1;
			}
		}
	}
	return 0;
}

void InitStatText(void)
{
	stattextFlag = 0;
	gParchPress = 0;
	gQuStatTxtMsgN = 0;
	gQuStatTxtMsgStatus = -1;
	ClearStatText();
}

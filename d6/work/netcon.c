#include <string.h>
#include "screen.h"
#include "font.h"
#include "menu.h"
#include "msgreq.h"
#include "netcon.h"

int netconEnable = 0;
int netconInhibit = 0;
int netconFlag = 0;
int netconIdx = 0;
int netconW = SCREEN_WIDTH;
int netconH = 200;
int netconX = 0;
int netconY = 0;

char netconText[NUM_NETCONLINES][MAX_NETCONTEXT];

void DisplayNetCon(int update)
{
	int lines, y, i, index;
	Point at;
	Size area;

	netconFlag = 0;
	D6_Canvas_FillArea(gCanvas, netconX, netconY, netconW, netconH, COLOR_BLACK);
	lines = (netconH - 4) / 9;
	y = netconY + netconH - 11;
	for (i = 0; i < lines; i++) {
		index = (netconIdx - i + NUM_NETCONLINES) % NUM_NETCONLINES;
		if (netconText[index][0])
			Text_FGSTR(1, netconText[index], netconX + 2, y, COLOR_YELLOW);
		y -= 9;
	}
	if (update) {
		at.x = netconX;
		at.y = netconY;
		area.width = netconW;
		area.height = netconH;
		netconInhibit = 1;
		Screen_UpdateArea(at, area);
		netconInhibit = 0;
	}
}

void NetConMessage(char *text)
{
	if (strlen(text) > MAX_NETCONTEXT) {
		D6Debug("DEEP6: NETCON LINE>128 LENGTH (TRUNCATING...)", 0);
		text[MAX_NETCONTEXT - 1] = 0;
	}
	netconIdx = (netconIdx + 1) % NUM_NETCONLINES;
	strcpy(netconText[netconIdx], text);
	netconFlag = 1;
}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "msghdr.h"
#include "d6glob.h"
#include "winmain.h"
#include "pctalk.h"

typedef struct TalkPak {
	int count;
	char *data;
} TalkPak;

TalkPak gPCTalk[MAX_PC];

void InitPCTalk(int n)
{
	gPCTalk[n].count = 0;
	gPCTalk[n].data = 0;
}

void FreePCTalk(int n)
{
	if (gPCTalk[n].data) {
		free(gPCTalk[n].data);
		gPCTalk[n].data = 0;
	}
	gPCTalk[n].count = 0;
}

void LoadPCTalkMessages(int n)
{
	char filename[80];
	FILE *file;
	long size;

	FreePCTalk(n);
	sprintf(filename, "pctalk/TALKPAK.%03d", pc[n].clan);
	file = fopen(filename, "rb");
	if (!file) {
		sprintf(zStr, "DEEP6: Open Error On %s", filename);
		D6Err(zStr);
	}
	fseek(file, 0, SEEK_END);
	size = ftell(file);
	gPCTalk[n].data = malloc(size);
	if (!gPCTalk[n].data) {
		sprintf(zStr, "DEEP6: PCTALKgMsgHead MALLOC ERROR (size:%d)", (int)size);
		D6Err(zStr);
	}
	fseek(file, 0, SEEK_SET);
	fread(&gPCTalk[n].count, sizeof(gPCTalk[n].count), 1, file);
	fread(gPCTalk[n].data, size - sizeof(gPCTalk[n].count), 1, file);
	fclose(file);
}

int GetPCTalkMsgIndex(int n, int id)
{
	int lo = 0, hi = gPCTalk[n].count - 1, mid, offset, found;

	for (;;) {
		mid = (lo + hi) / 2;
		offset = mid * sizeof(MsgHeader);
		found = ((MsgHeader *)(gPCTalk[n].data + offset))->id;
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

char *GetPCTalkMsg(int n, int key)
{
	int offset = GetPCTalkMsgIndex(n, key);

	if (offset == -1) {
		sprintf(zStr, "DEEP6: PCTalkMsg# %d NOT FOUND", key);
		D6Err(zStr);
		return 0;
	}
	offset = ((MsgHeader *)(gPCTalk[n].data + offset))->offset;
	offset -= 4;
	return gPCTalk[n].data + offset;
}

void PCTalk(int n, int key)
{
	char text[256];

	strcpy(text, GetPCTalkMsg(n, key));
	PCLocalMsg(n, -1, -1, text);
}

void PCTalkX(int n, int key, char *replacement)
{
	int i;
	char text[256];

	strcpy(zStr, GetPCTalkMsg(n, key));
	for (i = 0; zStr[i] && zStr[i] != '$'; i++)
		;
	if (zStr[i] == '$') {
		zStr[i] = 0;
		strcpy(text, zStr);
		strcat(text, replacement);
		if (zStr[i + 1])
			strcat(text, &zStr[i + 1]);
	} else {
		strcpy(text, zStr);
		strcat(text, replacement);
	}
	PCLocalMsg(n, -1, -1, text);
}

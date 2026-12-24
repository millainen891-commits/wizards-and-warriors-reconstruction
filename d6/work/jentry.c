#include <stdio.h>
#include <io.h>
#include <stdlib.h>
#include <string.h>
#include "d6glob.h"
#include "globals.h"
#include "guild.h"
#include "msgreq.h"
#include "pakfile.h"
#include "winmain.h"
#include "jentry.h"

#define JOURNAL_BLOCK (1024)
#define MAX_JOURNALTEXT (256)

typedef struct JournalNpcKey {
	u8 pc;
	u8 npc;
	char *text;
	struct JournalNpcKey *next;
} JournalNpcKey;

typedef struct JournalEntry {
	int first;
	int last;
} JournalEntry;

typedef struct JournalHeader {
	int position;
	JournalEntry entries[NPCREG_NUMOF];
} JournalHeader;

int gJournalNPCListIDX = 0;
int gJourNPCTextIDX = 0;
u8 gJournalBuffer[MAX_PC][JOURNAL_BLOCK];
u8 gJournalScratch[JOURNAL_BLOCK];
JournalHeader gJournalHeader[MAX_PC];
int gJournalPCSlot[MAX_PC];
u8 gJournalNPCList[NPCREG_NUMOF];
char *gJournalNPCStrBuff;
JournalNpcKey *gJournalNpcKey;
char JournalNPCName[NPCREG_NUMOF + 1][22];

void LoadNPCNames(void)
{
	FILE *file = fopen("D6NPC.DAT", "rb");
	int i, count;
	char record[36];

	if (!file)
		D6Err("DEEP6: Error! Can't Open D6NPC.DAT");
	fseek(file, 0, SEEK_SET);
	fread(&count, sizeof(count), 1, file);
	memset(JournalNPCName, 0, sizeof(JournalNPCName));
	JournalNPCName[0][0] = 0;
	for (i = 0; i < count; i++) {
		fseek(file, 36 * (i + 1), SEEK_SET);
		fread(record, sizeof(record), 1, file);
		strcpy(JournalNPCName[i + 1], record);
	}
	fclose(file);
	for (i = 1; i < GM_NUMOF; i++)
		strcpy(JournalNPCName[i + NPC_NUMOF], gGMaster[i]);
}

void InitJournal(void)
{
	long i;

	gJournalNpcKey = 0;
	for (i = 0; i < MAX_PC; i++)
		gJournalPCSlot[i] = -1;
	LoadNPCNames();
	CleanJournalPage();
}

void DoneJournal(void)
{
	JournalNpcKey *node, *next;

	for (node = gJournalNpcKey; node; node = next) {
		if (node->text)
			free(node->text);
		next = node->next;
		free(node);
	}
	gJournalNpcKey = 0;
	CleanJournalPage();
}

char *JournalFileName(int player, char *name)
{
	if (gJournalPCSlot[player] == -1) {
		sprintf(zStr, "DEEP6: Journal for PCSlot %d NOT OPENED!", player);
		D6Err(zStr);
	}
	sprintf(name, "JOURNAL.%03d", gJournalPCSlot[player]);
	return name;
}

void EraseJournal(PC *player)
{
	char name[80];

	sprintf(name, "JOURNAL.%03d", player->rosterSlot);
	if (access(name, 0) == 0)
		unlink(name);
}

char *gJourNPCText[MAX_JOURNALTEXT];

int LoadJournalBufferBlock(int player, int position)
{
	char name[256];
	FILE *file;
	int block, index;

	JournalFileName(player, name);
	file = fopen(name, "r+b");
	if (!file) {
		sprintf(zStr, "DEEP6: Unable To Open Journal File: %s", name);
		D6Err(zStr);
	}
	block = position / JOURNAL_BLOCK;
	index = position % JOURNAL_BLOCK;
	fseek(file, sizeof(JournalHeader) + JOURNAL_BLOCK * block, SEEK_SET);
	fread(gJournalScratch, JOURNAL_BLOCK, 1, file);
	fclose(file);
	return index;
}

void OpenPCJournal(int player)
{
	char name[256];
	long i;
	FILE *file;

	JournalFileName(player, name);
	file = fopen(name, "r+b");
	if (!file) {
		file = fopen(name, "w+b");
		if (!file) {
			sprintf(zStr, "DEEP6: Unable To Create Journal File: %s", name);
			D6Err(zStr);
		}
		for (i = 0; i < NPCREG_NUMOF; i++) {
			gJournalHeader[player].entries[i].first = -1;
			gJournalHeader[player].entries[i].last = -1;
		}
		gJournalHeader[player].position = 0;
		fseek(file, 0, SEEK_SET);
		fwrite(&gJournalHeader[player], sizeof(JournalHeader), 1, file);
		memset(gJournalBuffer[player], 0, JOURNAL_BLOCK);
		fclose(file);
		return;
	} else {
		fseek(file, 0, SEEK_SET);
		fread(&gJournalHeader[player], sizeof(JournalHeader), 1, file);
		fseek(file, sizeof(JournalHeader) + JOURNAL_BLOCK * (gJournalHeader[player].position / JOURNAL_BLOCK), SEEK_SET);
		fread(gJournalBuffer[player], JOURNAL_BLOCK, 1, file);
	}
	fclose(file);
}

void UpdatePCJournalLastEntry(int player, int key, int link)
{
	char name[256];
	FILE *file;
	int pos = gJournalHeader[player].entries[key].last;
	int within, block, current, file_offset;

	if (pos == -1)
		return;
	block = pos / JOURNAL_BLOCK;
	within = pos % JOURNAL_BLOCK;
	current = gJournalHeader[player].position / JOURNAL_BLOCK;
	if (block == current) {
		*(int *)(gJournalBuffer[player] + within) = link;
		return;
	}
	JournalFileName(player, name);
	file = fopen(name, "r+b");
	if (!file) {
		sprintf(zStr, "DEEP6: Unable To Open Journal File: %s", name);
		D6Err(zStr);
		return;
	}
	file_offset = sizeof(JournalHeader) + JOURNAL_BLOCK * block;
	fseek(file, file_offset, SEEK_SET);
	fread(gJournalScratch, JOURNAL_BLOCK, 1, file);
	*(int *)(gJournalScratch + within) = link;
	fseek(file, file_offset, SEEK_SET);
	fwrite(gJournalScratch, JOURNAL_BLOCK, 1, file);
	fclose(file);
}

void WritePCJournalBuffer(FILE *file, int player)
{
	fseek(file, sizeof(JournalHeader) + JOURNAL_BLOCK * (gJournalHeader[player].position / JOURNAL_BLOCK), SEEK_SET);
	fwrite(gJournalBuffer[player], JOURNAL_BLOCK, 1, file);
}

void FlushPCJournal(int player)
{
	char name[256];
	FILE *file;

	JournalFileName(player, name);
	file = fopen(name, "r+b");
	if (!file) {
		sprintf(zStr, "DEEP6: Unable To Open Journal File: %s", name);
		D6Err(zStr);
		return;
	}
	fseek(file, 0, SEEK_SET);
	fwrite(&gJournalHeader[player], sizeof(JournalHeader), 1, file);
	WritePCJournalBuffer(file, player);
	fclose(file);
}

void LoadPCJournals(void)
{
	int i, n;

	InitJournal();
	for (i = 0; i < gPartyN; i++) {
		n = gPartyI[i];
		if (pc[n].owner == gLocalPlayer) {
			gJournalPCSlot[n] = pc[n].rosterSlot;
			OpenPCJournal(n);
		}
	}
}

void FlushPCJournals(void)
{
	int i, n;

	for (i = 0; i < gPartyN; i++) {
		n = gPartyI[i];
		if (pc[n].owner == gLocalPlayer)
			FlushPCJournal(n);
	}
}

void ClosePCJournals(void)
{
	int i, n;

	for (i = 0; i < gPartyN; i++) {
		n = gPartyI[i];
		if (pc[n].owner == gLocalPlayer) {
			FlushPCJournal(n);
			DonePCJournal(n);
		}
	}
	DoneJournal();
}

void LoadLPCJournals(void)
{
	int i, n;

	InitJournal();
	for (i = 0; i < gLocalN; i++) {
		n = gLocalI[i];
		gJournalPCSlot[n] = lpc[n].rosterSlot;
		OpenPCJournal(n);
	}
}

void FlushLPCJournals(void)
{
	int i, player;

	for (i = 0; i < gLocalN; i++) {
		player = gLocalI[i];
		FlushPCJournal(player);
	}
}

void CloseLPCJournals(void)
{
	int i, n;

	for (i = 0; i < gLocalN; i++) {
		n = gLocalI[i];
		FlushPCJournal(n);
		DonePCJournal(n);
	}
	DoneJournal();
}

void GetPCJournal(int player, int slot)
{
	if (gJournalPCSlot[player] != slot) {
		if (gJournalPCSlot[player] != -1) {
			sprintf(zStr, "DEEP6: PC %d Journal Slot:%d Can't Get NewSlot:%d",
			    player, gJournalPCSlot[player], slot);
			D6Err(zStr);
		}
		gJournalPCSlot[player] = slot;
		OpenPCJournal(player);
	}
}

void DonePCJournal(int player)
{
	gJournalPCSlot[player] = -1;
}

JournalNpcKey *FindNpcKey(int player, int npc)
{
	JournalNpcKey *node;

	for (node = gJournalNpcKey; node; node = node->next) {
		if (node->pc == player && node->npc == npc)
			return node;
	}
	return 0;
}

JournalNpcKey *NewNpcKey(int player, int npc, const char *text)
{
	JournalNpcKey *current, *node = malloc(sizeof(*node));

	if (!node) {
		D6Debug("DEEP6: Malloc Error On JournalNpcKey", 1);
		return 0;
	}
	node->pc = player;
	node->npc = npc;
	if (text) {
		node->text = malloc(strlen(text) + 1);
		strcpy(node->text, text);
	} else {
		node->text = 0;
	}
	node->next = 0;
	if (!gJournalNpcKey) {
		gJournalNpcKey = node;
		return node;
	} else {
		current = gJournalNpcKey;
		while (current->next)
			current = current->next;
		current->next = node;
	}
	return node;
}

void ClearJournalNpcKey(int player, int npc)
{
	JournalNpcKey *node = FindNpcKey(player, npc);

	if (node && node->text) {
		free(node->text);
		node->text = 0;
	}
}

void PCJournalEntry(int player, int speaker, int npc, int line, const char *keyword)
{
	i16 lineIndex;
	char text[256];
	JournalNpcKey *node = 0;
	int start, offset, block, size, within, i, len, next;

	if (keyword) {
		start = 0;

		offset = 1;
		text[0] = '|';
		if (keyword[0] == '|') {
			while (keyword[start] && keyword[start] != ':')
				start++;
			start++;
			while (keyword[start] == ' ')
				start++;
		}
		while (keyword[start])
			text[offset++] = keyword[start++];
		text[offset] = 0;
		node = FindNpcKey(speaker, npc);
		if (!node) {
			node = NewNpcKey(speaker, npc, text);
			if (!node)
				return;
		} else {
			if (node->text)
				free(node->text);
			node->text = malloc(strlen(text) + 1);
			strcpy(node->text, text);
		}
	}

	if (line == -1)
		return;
	if (!node) {
		node = FindNpcKey(speaker, npc);
		if (!node) {
			node = NewNpcKey(speaker, npc, 0);
			if (!node)
				return;
		}
	}

	size = sizeof(next) + sizeof(lineIndex);
	if (node->text) {
		strcpy(text, node->text);
		len = strlen(node->text);
	} else {
		text[0] = 0;
		len = 0;
	}
	size += len + 1;
	lineIndex = line;
	next = 0;

	block = gJournalHeader[player].position / JOURNAL_BLOCK;
	within = gJournalHeader[player].position % JOURNAL_BLOCK;
	if (within + size >= JOURNAL_BLOCK) {
		offset = JOURNAL_BLOCK * (block + 1);
		UpdatePCJournalLastEntry(player, npc, offset);
		FlushPCJournal(player);
		gJournalHeader[player].position = offset;
		within = gJournalHeader[player].position % JOURNAL_BLOCK;
	} else {
		offset = gJournalHeader[player].position;
		UpdatePCJournalLastEntry(player, npc, offset);
	}

	if (gJournalHeader[player].entries[npc].first == -1)
		gJournalHeader[player].entries[npc].first = offset;
	gJournalHeader[player].entries[npc].last = offset;

	*(int *)&gJournalBuffer[player][within] = next;
	within += sizeof(next);
	*(i16 *)&gJournalBuffer[player][within] = lineIndex;
	within += sizeof(lineIndex);
	for (i = 0; i < len + 1; i++)
		gJournalBuffer[player][within++] = text[i];
	gJournalHeader[player].position += size;
}

void Journal_CreateNPCList(int player)
{
	int i;

	gJournalNPCListIDX = 0;
	for (i = 0; i < NPC_NUMOF; i++)
		if (gJournalHeader[player].entries[i].first != -1)
			gJournalNPCList[gJournalNPCListIDX++] = (u8)i;
}

void Journal_CreateGMList(int player)
{
	int i;

	gJournalNPCListIDX = 0;
	for (i = NPC_NUMOF; i < NPCREG_NUMOF; i++)
		if (gJournalHeader[player].entries[i].first != -1)
			gJournalNPCList[gJournalNPCListIDX++] = (u8)i;
}

void LoadJOURNALNPCStrings(int n)
{
	FILE *file = OpenPakFile("NPCDATA.PAK");
	int size = NpcPakHead.strings[n].length;

	gJournalNPCStrBuff = malloc(size);
	if (!gJournalNPCStrBuff) {
		sprintf(zStr, "W&W: Malloc Error NPCStrBuff (%d Bytes)", size);
		D6Err(zStr);
	}
	ReadNpcPakFile(gJournalNPCStrBuff, NPCPAK_STRINGS, n, file);
	ClosePakFile(file);
}

void LoadJOURNALGMStrings(int n)
{
	FILE *file = OpenPakFile("GMDATA.PAK");
	int size = GmPakHead.strings[n].length;

	gJournalNPCStrBuff = malloc(size);
	if (!gJournalNPCStrBuff) {
		sprintf(zStr, "W&W: Malloc Error GMStrBuff (%d Bytes)", size);
		D6Err(zStr);
	}
	ReadGmPakFile(gJournalNPCStrBuff, 2, n, file);
	ClosePakFile(file);
}

void FreeJOURNALNPCStrings(void)
{
	if (gJournalNPCStrBuff)
		free(gJournalNPCStrBuff);
	gJournalNPCStrBuff = 0;
}

void CleanJournalPage(void)
{
	int i;

	for (i = 0; i < gJourNPCTextIDX; i++) {
		if (gJourNPCText[i])
			free(gJourNPCText[i]);
		gJourNPCText[i] = 0;
	}
	gJourNPCTextIDX = 0;
}

void JournalPage(int player, int npc)
{
	int offset, next, block, within, loaded, i;
	i16 line;
	char text[256], *message;

	CleanJournalPage();
	offset = gJournalHeader[player].entries[npc].first;
	if (offset == -1)
		return;
	if (npc <= NPC_NUMOF)
		LoadJOURNALNPCStrings(npc);
	else
		LoadJOURNALGMStrings(npc % NPC_NUMOF);
	loaded = -1;
	do {
		block = offset / JOURNAL_BLOCK;
		within = offset % JOURNAL_BLOCK;
		if (block != loaded) {
			within = LoadJournalBufferBlock(player, offset);
			loaded = block;
		}
		next = *(int *)&gJournalScratch[within];
		within += sizeof(next);
		line = *(i16 *)&gJournalScratch[within];
		within += sizeof(line);
		for (i = 0; gJournalScratch[within + i]; i++)
			text[i] = gJournalScratch[within + i];
		text[i] = 0;
		if (*text) {
			gJourNPCText[gJourNPCTextIDX] = malloc(strlen(text) + 1);
			strcpy(gJourNPCText[gJourNPCTextIDX], text);
			gJourNPCTextIDX++;
		}
		message = gJournalNPCStrBuff + ((int *)gJournalNPCStrBuff)[1+line];
		gJourNPCText[gJourNPCTextIDX] = malloc(strlen(message) + 1);
		strcpy(gJourNPCText[gJourNPCTextIDX], message);
		gJourNPCTextIDX++;
		if (gJourNPCTextIDX >= MAX_JOURNALTEXT)
			next = 0;
		offset = next;
	} while (offset);
	FreeJOURNALNPCStrings();
}

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "pcstatus.h"
#include "soundfx.h"
#include "wbutton.h"
#include "spoke.h"
#include "screen.h"
#include "rgb16.h"
#include "audioc.h"
#include "cardctrl.h"
#include "compass.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "d6string.h"
#include "d6win95.h"
#include "deep6.h"
#include "frate.h"
#include "globals.h"
#include "jentry.h"
#include "lmouse.h"
#include "menu.h"
#include "mousetim.h"
#include "pccreate.h"
#include "pcinvent.h"
#include "shopball.h"
#include "soundefx.h"
#include "townsmit.h"
#include "journal.h"

#define MAX_JOURNALPAGE (64)
#define INDEXPAGE_LINES (8)

#define JOURNALINDEX_MAIN (0)
#define JOURNALINDEX_QUESTS (1)
#define JOURNALINDEX_CHARACTERS (2)
#define NUM_JOURNALINDEX (3)
#define JOURNALINDEX_ENTRY (0x10000)

#define JRBUTT_PREV (0)
#define JRBUTT_NEXT (1)
#define JRBUTT_INDEXPREV (2)
#define JRBUTT_INDEXNEXT (3)
#define JRBUTT_NUMOF (5)

#define JRBUTT_X (367)
#define JRBUTT_PREV_Y (172)
#define JRBUTT_NEXT_Y (198)
#define JRBUTT_SIZE (22)
#define JRBUTT_INDEX_X (394)
#define JRBUTT_INDEXPREV_Y (173)
#define JRBUTT_INDEXNEXT_Y (344)
#define JRBUTT_INDEX_WIDTH (133)
#define JRBUTT_INDEX_HEIGHT (12)

#define INDEXLINE_X (396)
#define INDEXLINE_Y (193)
#define INDEXLINE_WIDTH (129)
#define INDEXLINE_HEIGHT (15)

#define JOURNALPAGE_X (131)
#define JOURNALPAGE_Y (176)
#define JOURNALPAGE_WIDTH (200)
#define JOURNALPAGE_CENTER (231)
#define JOURNALPAGE_BOTTOM (334)
#define JOURNALLINE_HEIGHT (12)

#define JRUPDATE_PAGE (1)
#define JRUPDATE_INDEX (4)

int jnpcPageLine[MAX_JOURNALPAGE];
int gJourIndexI, gJourIndexN;
Button *gJourButt[JRBUTT_NUMOF];
int JROpPress[JRBUTT_NUMOF];
int gJRButtI, gJRButtN;
extern char *gJourNPCText[];
int indexType = 0, indexPage = 0, jnpcNPC = -1, jnpcPage = 0;

extern int gStatusPCIdx;
extern int gPCNextButtI, gPCNextButtN;
extern int gPCNextPress[];
extern int gProcButtons;

extern int gStatusPCCameraIdx, gWVFlag;

void InitJournalBook(void)
{
	gJourButt[JRBUTT_PREV] = Button_Create("j4leftu.bmp", "j4leftd.bmp");
	gJourButt[JRBUTT_NEXT] = Button_Create("j4rightu.bmp", "j4rightd.bmp");
	gJourButt[JRBUTT_INDEXPREV] = Button_Create("j4pageuf.bmp", "j4pageuo.bmp");
	gJourButt[JRBUTT_INDEXNEXT] = Button_Create("j4pagedf.bmp", "j4pagedo.bmp");
}

void DoneJournalBook(void)
{
	Button_Destroy(gJourButt[JRBUTT_PREV]);
	Button_Destroy(gJourButt[JRBUTT_NEXT]);
	Button_Destroy(gJourButt[JRBUTT_INDEXPREV]);
	Button_Destroy(gJourButt[JRBUTT_INDEXNEXT]);
}

int Journal_SetMFields(int field)
{
	gJRButtI = field;
	buttX[field] = JRBUTT_X;
	buttY[field] = JRBUTT_PREV_Y;
	buttVal[field] = JRBUTT_PREV;
	SetMField(buttX[field], buttY[field], buttX[field] + JRBUTT_SIZE, buttY[field] + JRBUTT_SIZE);
	field++;
	buttX[field] = JRBUTT_X;
	buttY[field] = JRBUTT_NEXT_Y;
	buttVal[field] = JRBUTT_NEXT;
	SetMField(buttX[field], buttY[field], buttX[field] + JRBUTT_SIZE, buttY[field] + JRBUTT_SIZE);
	field++;
	buttX[field] = JRBUTT_INDEX_X;
	buttY[field] = JRBUTT_INDEXPREV_Y;
	buttVal[field] = JRBUTT_INDEXPREV;
	SetMField(buttX[field], buttY[field], buttX[field] + JRBUTT_INDEX_WIDTH, buttY[field] + JRBUTT_INDEX_HEIGHT);
	field++;
	buttX[field] = JRBUTT_INDEX_X;
	buttY[field] = JRBUTT_INDEXNEXT_Y;
	buttVal[field] = JRBUTT_INDEXNEXT;
	SetMField(buttX[field], buttY[field], buttX[field] + JRBUTT_INDEX_WIDTH, buttY[field] + JRBUTT_INDEX_HEIGHT);
	field++;
	gJRButtN = field - gJRButtI;
	return field;
}

int Journal_SetIndexPage(int field, int type, int page)
{
	int npc_index, used, line, y, x;
	int i, npc, current;

	line = 0;
	gJourIndexI = field;
	gJourIndexN = 0;
	x = INDEXLINE_X;
	y = INDEXLINE_Y;
	used = 0;
	npc_index = page * INDEXPAGE_LINES;
	if (!type) {
		for (i = 0; i < NUM_JOURNALINDEX; i++) {
			current = field;
			buttX[current] = x;
			buttY[current] = y + 16 * line;
			buttVal[current] = i;
			buttText[current] = jindexDEFSTR[i];
			SetMField(buttX[current], buttY[current], buttX[current] + INDEXLINE_WIDTH,
			    buttY[current] + INDEXLINE_HEIGHT);
			field++;
			used++;
			line++;
		}
	} else {
		if (page == 0) {
			current = field;
			buttX[current] = x;
			buttY[current] = y + 16 * line;
			buttVal[current] = 0;
			buttText[current] = jindexDEFSTR[3];
			SetMField(buttX[current], buttY[current], buttX[current] + INDEXLINE_WIDTH,
			    buttY[current] + INDEXLINE_HEIGHT);
			field++;
			used++;
			line++;
		} else
			npc_index--;
		while (used < INDEXPAGE_LINES && npc_index < gJournalNPCListIDX) {
			npc = gJournalNPCList[npc_index];
			buttX[field] = x;
			buttY[field] = y + 16 * line;
			buttVal[field] = JOURNALINDEX_ENTRY + npc;
			buttText[field] = JournalNPCName[npc];
			SetMField(buttX[field], buttY[field], buttX[field] + INDEXLINE_WIDTH, buttY[field] + INDEXLINE_HEIGHT);
			field++;
			used++;
			line++;
			npc_index++;
		}
	}
	gJourIndexN = field - gJourIndexI;
	return field;
}

int Journal_WrapNPCText(int entry)
{
	Rect page;
	char text[256], *line, *source;
	int n, font, width, length, used;

	page.left = JOURNALPAGE_X;
	if (jnpcNPC == -1)
		return -1;
	strcpy(zStr, JournalNPCName[jnpcNPC]);
	width = Font_StrWidth(10, zStr);
	Text_FGSTR(10, zStr, JOURNALPAGE_CENTER - width / 2, JOURNALPAGE_Y, COLOR_LIGHTGRAY);

	page.top = 194;
	for (; page.top < 322; entry++) {
		if (entry >= gJourNPCTextIDX)
			break;
		source = gJourNPCText[entry];
		n = 0;
		for (used = 0; source[used]; used++) {
			if (source[used] != '~')
				text[n++] = source[used];
		}
		text[n] = 0;

		line = text;
		used = 0;
		do {
			while (line[used] == ' ')
				used++;
			if (line[used] == '|') {
				used++;
				font = 10;
			} else
				font = 8;
			length = Font_StrMax(font, line + used, JOURNALPAGE_WIDTH);
			if (length < strlen(line + used)) {
				while (length > 0 && line[used + length - 1] != ' ')
					length--;
				if (length <= 0)
					length = Font_StrMax(font, line + used, JOURNALPAGE_WIDTH);
			}
			if (line[used + length] && page.top + 2 * JOURNALLINE_HEIGHT >= JOURNALPAGE_BOTTOM)
				goto page_number;
			if (length > 0) {
				strncpy(zStr, line + used, length);
				zStr[length] = 0;
				Text_FGSTR(font, zStr, page.left, page.top, COLOR_LIGHTGRAY);
				page.top += JOURNALLINE_HEIGHT;
				used += length;
			}
		} while (line[used]);

		page.top += 6;
	}

page_number:
	sprintf(zStr, journalstr[0], jnpcPage + 1);
	width = Font_StrWidth(8, zStr);
	Text_FGSTR(8, zStr, JOURNALPAGE_CENTER - width / 2, JOURNALPAGE_BOTTOM, COLOR_LIGHTGRAY);
	if (entry >= gJourNPCTextIDX)
		return -1;
	return entry;
}

void CenterJournalText(char *text, int x, int y, int row, int heading)
{
	int font, width;

	font = heading ? 10 : 8;
	width = Font_StrWidth(font, text);
	x = x + JOURNALPAGE_WIDTH / 2 - width / 2;
	y += row * JOURNALLINE_HEIGHT;
	Text_FGSTR(font, text, x, y, COLOR_WHITE);
}

void DrawJournalText(char *left, int x, int y, int row, int heading,
	char *right, int right_x, int right_heading)
{
	int font = heading ? 10 : 8;

	y += row * JOURNALLINE_HEIGHT;
	Text_FGSTR(font, left, x, y, COLOR_WHITE);
	font = right_heading ? 10 : 8;
	Text_FGSTR(font, right, right_x, y, COLOR_WHITE);
}

char *MakeRoleLvlString(int level, int role, char *text)
{
	if (level > 0) {
		if (level < 10)
			sprintf(text, journalstr[1], splvlstr[level], rolestr[role]);
		else
			sprintf(text, journalstr[2], level, rolestr[role]);
	} else
		sprintf(text, journalstr[3], rolestr[role]);
	return text;
}

void JournalExpPage(PC *player)
{
	char name[256];
	i16 levels[16], roles[16];
	int count, i, j, k, inserted, row, right;
	int x = JOURNALPAGE_X, y = JOURNALPAGE_Y, width, limit;

	row = 0;
	CenterJournalText(player->name, x, y, row++, 1);
	MakeRoleLvlString(player->level, player->role, name);
	CenterJournalText(name, x, y, row, 0);
	row++;

	count = 0;
	i = 0;
	for (; i < ROLE_NUMOF; i++) {
		if (player->roleLevel[i] > 0) {
			inserted = 0;
			for (j = 0; j < count && !inserted; j++) {
				if (player->roleLevel[i] > levels[j]) {
					for (k = count; k > j; k--) {
						levels[k] = levels[k - 1];
						roles[k] = roles[k - 1];
					}
					levels[j] = player->roleLevel[i];
					roles[j] = i;
					inserted = 1;
					count++;
				}
			}
			if (!inserted) {
				levels[count] = player->roleLevel[i];
				roles[count++] = i;
			}
		}
	}

	limit = min(count, 2);
	for (i = 0; i < limit; i++) {
		MakeRoleLvlString(player->roleLevel[roles[i]], roles[i], name);
		CenterJournalText(name, x, y, row, 0);
		row++;
	}

	row = 5;
	sprintf(zStr, "%d", player->experience);
	width = Font_StrWidth(8, zStr);
	DrawJournalText(journalstr[4], x + 10, y, row++, 0, zStr, x + 186 - width, 0);
	sprintf(zStr, "%d", player->nextLevelExp);
	width = Font_StrWidth(8, zStr);
	DrawJournalText(journalstr[5], x + 10, y, row++, 0, zStr, x + 186 - width, 0);

	j = player->nextLevelExp - player->experience;
	if (j <= 0) {
		strcpy(zStr, journalstr[6]);
		width = Font_StrWidth(8, zStr);
		DrawJournalText(journalstr[7], x + 10, y, row, 0, zStr, x + 186 - width, 1);
	} else {
		sprintf(zStr, "%d", j);
		width = Font_StrWidth(8, zStr);
		DrawJournalText(journalstr[8], x + 10, y, row, 0, zStr, x + 186 - width, 0);
	}

	width = Font_StrWidth(8, journalstr[9]);
	right = x + 186 - width;
	j = x + 10;
	row += 2;
	for (i = 0; i <= GUILD_BUSHI; i++) {
		if (player->membership[i] > 0) {
			sprintf(zStr, journalstr[10], player->membership[i]);
			DrawJournalText(guildstr[i], j, y, row, 0, zStr, right, 0);
			row++;
		}
	}
}

void Journal_Draw(PC *player, int refresh)
{
	Point pos;
	int field, i, color, x;

	gMyClipL = 0;
	gMyClipR = SCREEN_WIDTH;
	gMyClipT = 0;
	gMyClipB = SCREEN_HEIGHT;
	if (refresh)
		DrawOvlydrop(OVLYDROP_JOURNAL);
	pos.x = JRBUTT_X;
	pos.y = JRBUTT_PREV_Y;
	Button_SetPosition(gJourButt[JRBUTT_PREV], pos);
	Button_Draw(gJourButt[JRBUTT_PREV]);
	pos.y = JRBUTT_NEXT_Y;
	Button_SetPosition(gJourButt[JRBUTT_NEXT], pos);
	Button_Draw(gJourButt[JRBUTT_NEXT]);
	pos.x = JRBUTT_INDEX_X;
	pos.y = JRBUTT_INDEXPREV_Y;
	Button_SetPosition(gJourButt[JRBUTT_INDEXPREV], pos);
	Button_Draw(gJourButt[JRBUTT_INDEXPREV]);
	pos.y = JRBUTT_INDEXNEXT_Y;
	Button_SetPosition(gJourButt[JRBUTT_INDEXNEXT], pos);
	Button_Draw(gJourButt[JRBUTT_INDEXNEXT]);
	if (refresh) {
		color = gRGBBitsType == RGB_555 ? 0x18c5 : 0x31a5;
		for (i = 0; i < gJourIndexN; i++) {
			field = i + gJourIndexI;
			if (jnpcNPC == -1) {
				if (!indexPage && !i)
					D6_Canvas_FillArea16(gCanvas, buttX[field], buttY[field], INDEXLINE_WIDTH, INDEXLINE_HEIGHT, color);
			} else if ((buttVal[field] & JOURNALINDEX_ENTRY) && (buttVal[field] & 0xffff) == jnpcNPC)
				D6_Canvas_FillArea16(gCanvas, buttX[field], buttY[field], INDEXLINE_WIDTH, INDEXLINE_HEIGHT, color);
			Text_FGSTR(6, buttText[field], buttX[field] + 2, buttY[field] + 1, COLOR_WHITE);
		}
		if (indexType > JOURNALINDEX_MAIN && INDEXPAGE_LINES * (indexPage + 1) < gJournalNPCListIDX) {
			strcpy(zStr, journalstr[11]);
			x = 460 - Font_StrWidth(6, zStr) / 2;
			Text_FGSTR(6, zStr, x, 321, COLOR_WHITE);
		}
		if (jnpcNPC == -1) {
			if (!indexType)
				JournalExpPage(player);
		} else
			jnpcPageLine[jnpcPage + 1] = Journal_WrapNPCText(jnpcPageLine[jnpcPage]);
	}
}

int Journal_HandleKeys(void)
{
	return 0;
}

int Journal_DoMouseFieldInput(int hit, int player)
{
	int result = 0;
	int field, value, op, width;

	if (!hit)
		return 0;
	if (BUTT_FIELD(hit, gPartyButtI, gPartyButtN)) {
		if (hit > 0) {
			hit = abs(hit) - 1;
			value = buttVal[hit];
			if (gPCStatusFlag == 1) {
				gStatusJumpPC = gStatusPCIdx;
				if (PCOKToSelect(gPartyI[value])) {
					gStatusJumpPC = gPartyI[value];
					if (gStatusJumpPC == gStatusPCIdx)
						Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
				} else
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
			} else if (gPCStatusFlag == 0) {
				gStatusJumpPC = gLocalI[value];
				if (gStatusJumpPC == gStatusPCIdx)
					Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
			}
			if (gStatusJumpPC != gStatusPCIdx)
				result = PCPAGE_NEWPC | PCPAGE_JOURNAL;
		} else {
			hit = abs(hit) - 1;
			value = buttVal[hit];
			if (gProcButtons & PROCBUTT_RIGHT) {
				gProcButtons &= ~PROCBUTT_RIGHT;
				if (gPCStatusFlag == 1) {
					gStatusJumpPC = gStatusPCIdx;
					if (PCOKToSelect(gPartyI[value]))
						gStatusJumpPC = gPartyI[value];
					else
						Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
				} else if (gPCStatusFlag == 0)
					gStatusJumpPC = gLocalI[value];
				if (gStatusJumpPC != gStatusPCIdx)
					result = PCPAGE_NEWPC | PCPAGE_JOURNAL;
			}
		}
	} else if (BUTT_FIELD(hit, gPCNextButtI, gPCNextButtN)) {
		if (hit > 0) {
			Audio__WavePlay(sfxHandle[SFX_PCNEXT], 0);
			hit = abs(hit) - 1;
			value = buttVal[hit];
			gPCNextPress[value] = 200;
			UpdatePCPREVNEXT(value, buttX[hit], buttY[hit], 1);
			if (gPCStatusFlag == 1) {
				if (value)
					gStatusJumpPC = PCSTATUSNextButton(gStatusPCIdx);
				else
					gStatusJumpPC = PCSTATUSPrevButton(gStatusPCIdx);
				if (gStatusJumpPC != gStatusPCIdx)
					result = PCPAGE_NEWPC | PCPAGE_JOURNAL;
			} else if (gPCStatusFlag == 0) {
				if (value)
					gStatusJumpPC = LPCSTATUSNextButton(gStatusPCIdx);
				else
					gStatusJumpPC = LPCSTATUSPrevButton(gStatusPCIdx);
				if (gStatusJumpPC != gStatusPCIdx)
					result = PCPAGE_NEWPC | PCPAGE_JOURNAL;
			}
		}
	} else if (BUTT_FIELD(hit, gBookButtI, gBookButtN)) {
		gTagFlag = 1;
		if (abs(hit) != SB_Tag.field) {
			field = abs(hit) - 1;
			strcpy(gTagStr, bopstr[193 + buttVal[field]]);
			width = gPcstIcon[buttVal[field]][0]->size.width / 2;
			ButtonTag(field, width, 5, gTagStr);
		}
		if (hit > 0) {
			Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
			value = buttVal[abs(hit) - 1];
			gBookPress[value] = 200;
			switch (value) {
			case PCBOOK_STATS: result = PCPAGE_SWITCH | PCPAGE_STATS; break;
			case PCBOOK_INVENTORY: result = PCPAGE_SWITCH | PCPAGE_INVENTORY; break;
			case PCBOOK_SPELLBOOK: result = PCPAGE_SWITCH | PCPAGE_SPELLBOOK; break;
			case PCBOOK_SKILLS: result = PCPAGE_SWITCH | PCPAGE_SKILLS; break;
			case PCBOOK_JOURNAL: result = PCPAGE_SWITCH | PCPAGE_JOURNAL; break;
			case PCBOOK_AUTOMAP: result = PCPAGE_SWITCH | PCPAGE_AUTOMAP; break;
			}
		}
	} else if (BUTT_FIELD(hit, gJourIndexI, gJourIndexN)) {
		if (hit > 0) {
			jnpcNPC = -1;
			jnpcPage = 0;
			jnpcPageLine[0] = 0;
			result = JRUPDATE_PAGE | JRUPDATE_INDEX;
			Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
			value = buttVal[abs(hit) - 1];
			if (value & JOURNALINDEX_ENTRY) {
				jnpcNPC = value & 0xffff;
				JournalPage(player, jnpcNPC);
			} else {
				indexType = value;
				indexPage = 0;
				if (value == JOURNALINDEX_QUESTS)
					Journal_CreateGMList(player);
				else if (value == JOURNALINDEX_CHARACTERS)
					Journal_CreateNPCList(player);
				CleanJournalPage();
			}
		}
	} else if (BUTT_FIELD(hit, gJRButtI, gJRButtN)) {
		if (hit > 0) {
			value = buttVal[abs(hit) - 1];
			Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
			Button_SetState(gJourButt[value], BUTTON_DOWN);
			Button_Draw(gJourButt[value]);
			JROpPress[value] = 200;
			result = JRUPDATE_PAGE;
			switch (value) {
			case JRBUTT_PREV:
				if (jnpcPage > 0)
					jnpcPage--;
				break;
			case JRBUTT_NEXT:
				if (jnpcPageLine[jnpcPage + 1] != -1 && ++jnpcPage >= MAX_JOURNALPAGE - 1)
					jnpcPage = MAX_JOURNALPAGE - 2;
				break;
			case JRBUTT_INDEXPREV:
				if (indexPage > 0) {
					indexPage--;
					result |= JRUPDATE_INDEX;
				}
				break;
			case JRBUTT_INDEXNEXT:
				value = NUM_JOURNALINDEX;
				if (indexType > JOURNALINDEX_MAIN)
					value += gJournalNPCListIDX;
				if (INDEXPAGE_LINES * (indexPage + 1) < value) {
					indexPage++;
					result |= JRUPDATE_INDEX;
				}
				break;
			case 4:
				break;
			}
		}
	} else if (BUTT_FIELD(hit, gExitButtI, gExitButtN)) {
		if (hit > 0) {
			hit = abs(hit) - 1;
			Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
			gJumpModule = SHOPOP_DONE;
			gJumpTime = 200;
			gNewInfoReady = 1;
		}
	} else if (BUTT_FIELD(hit, gShopOpButtI, gShopOpButtN)) {
		gTagFlag = 1;
		if (abs(hit) != SB_Tag.field) {
			value = buttVal[abs(hit) - 1];
			ShopTag(abs(hit) - 1, value);
		}
		if (hit > 0) {
			hit = abs(hit) - 1;
			value = buttVal[hit];
			op = gShopOpVal[value];
			ClearShopOpGlow();
			gShopOpGlow[value] = 1;
			gShopOpPress[value] = 200;
			UpdateShopBalls(gShopOpButtI, gShopOpButtN, 1);
			SB_DrawTag(1);
			UpdateRefList();
			SB_EraseTag(0);
			Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
			switch (op) {
			case SHOPOP_RENAMEPC: case SHOPOP_DELETEPC: case SHOPOP_LEVELUP:
				gJumpModule = op;
				gJumpTime = 200;
				break;
			case SHOPOP_POOLGOLD:
				if (gPCStatusFlag == 0) {
					PoolPCGold(&lpc[gStatusPCIdx], -1);
					gShopOpGlow[value] = 0;
				}
				break;
			case SHOPOP_DONE:
				gJumpModule = SHOPOP_DONE;
				gJumpTime = 200;
				break;
			}
			gNewInfoReady = 1;
		}
	}
	return result;
}

int UpdateJROpButtons(void)
{
	int i, changed = 0;

	for (i = 0; i < JRBUTT_NUMOF; i++) {
		if (JROpPress[i]) {
			if (JROpPress[i] > g_frameMS)
				JROpPress[i] -= g_frameMS;
			else {
				JROpPress[i] = 0;
				Button_SetState(gJourButt[i], BUTTON_UP);
				changed = 1;
			}
		}
	}
	return changed;
}

int PCJournal(PC *player, int index, int camera)
{
	char name[256];
	int result, done, dirty, field, hit, action, header, acquired;

	UseMousePointer(mousePtr[MPTR_HOURGLASS]);
	InitJournalBook();
	gMyClipL = 0;
	gMyClipR = SCREEN_WIDTH;
	gMyClipT = 0;
	gMyClipB = SCREEN_HEIGHT;
	gStatusPCIdx = index;
	ClearKeyStates();
	ClearMouseButtons();
	InitPCStatusHeader(player);
	gWVFlag = 0;
	gTHWVFlag = 0;
	if (gPCStatusFlag == 1) {
		gWVFlag = 1;
		gStatusPCCameraIdx = camera;
		InitWVCamera(camera);
		EFX_Camera = &WVCamera;
	} else if (gTownThumb)
		gTHWVFlag = 1;
	gNewInfoReady = 1;
	memset(JROpPress, 0, sizeof JROpPress);
	dirty = 1;
	acquired = 0;
	if (gJournalPCSlot[gStatusPCIdx] == -1) {
		acquired = 1;
		GetPCJournal(gStatusPCIdx, player->rosterSlot);
	} else
		FlushPCJournal(gStatusPCIdx);
	CleanJournalPage();
	gSpecialPointer = -1;
	indexType = 0;
	indexPage = 0;
	jnpcNPC = -1;
	jnpcPage = 0;
	result = 1;
	gJumpModule = -1;
	gJumpTime = 0;
	done = 0;

	do {
		if (g_CardFlag) {
			g_CardOrderFlag = -1;
			Card_InitScene();
		}
		CheckW95Msg();
		gTagFlag = 0;
		if (SB_Tag.field)
			SB_EraseTag(0);
		header = 0;
		if (dirty) {
			DrawPCStatusHeader(player);
			header = 1;
		}
		if (gWVFlag)
			ShowWorldView(0);
		else if (gTHWVFlag)
			DrawTownThumb(gTownThumb);
		dirty = gNewInfoReady;
		dirty |= UpdatePcstBookFields();
		dirty |= UpdateJROpButtons();
		for (;;) {
			ClearTarget();
			nMouseFields = 0;
			if (!gPCStatusFlag) {
				DrawScrollGold(gStatusPCIdx);
				if (!gLexiRefresh)
					gLexiRefresh = gNewInfoReady;
				field = LPCStatusUpdate(gStatusPCIdx, 0);
			} else if (gPCStatusFlag == 1)
				field = PCUpdateCheck(gStatusPCIdx, 0);
			if (gPCStatusFlag == 1)
				DrawCompass(gMonster[gStatusPCIdx].rotation[1]);
			gMoveArrowButtI = 0;
			gMoveArrowButtN = 0;
			DrawMainLip();
			field = Journal_SetMFields(field);
			field = Journal_SetIndexPage(field, indexType, indexPage);
			field = SetPcstBookFields(field, PCBOOK_JOURNAL, dirty | header);
			field = SetSTATButtons(player, field);
			field = SetPCNEXTButtons(field);
			hit = ProcessMouseIO(IOMODE_MENU);
			ProcessKeyboardIO(IOMODE_MENU);
			UpdateNPCCursor();
			if (gJumpModule != -1) {
				if (gJumpTime > g_frameMS) {
					if (SB_Tag.field)
						gTagFlag = 1;
					gJumpTime -= g_frameMS;
				} else {
					if (SB_Tag.field)
						SB_FreeTag();
					switch (gJumpModule) {
					case SHOPOP_RENAMEPC:
						if (gPCDeleteFlag) {
							strcpy(name, journalstr[12]);
							GetPCName(player, name);
						}
						gShopOpGlow[0] = 0;
						break;
					case SHOPOP_DELETEPC:
						if (gPCDeleteFlag && DeletePC(player, gStatusPCIdx))
							done = result = 1;
						gShopOpGlow[1] = 0;
						break;
					case SHOPOP_LEVELUP:
						PCLevelUp(player, gStatusPCIdx);
						gShopOpGlow[2] = 0;
						break;
					case SHOPOP_DONE:
						done = result = 1;
						gShopOpGlow[4] = 0;
						break;
					}
					gJumpModule = -1;
					gJumpTime = 0;
					gNewInfoReady = 1;
					gShopOpButtN = 0;
				}
				break;
			}
			action = Journal_DoMouseFieldInput(hit, gStatusPCIdx);
			if (action & PCPAGE_NEWPC) {
				result = action;
				done = 1;
			} else if (action & PCPAGE_SWITCH) {
				result = action;
				done = 1;
			} else if (action && (!dirty || (action & JRUPDATE_INDEX))) {
				dirty = 1;
				continue;
			}
			break;
		}
		Journal_Draw(player, dirty);
		if (gSpecialPointer == -1) {
			UseMousePointer(mousePtr[MPTR_POINT]);
			gSpecialPointer = 1;
		}
		LexiRefresh();
		UpdateShopBalls(gShopOpButtI, gShopOpButtN, dirty);
		if (SB_Tag.field) {
			if (!gTagFlag)
				SB_FreeTag();
			else
				SB_DrawTag(1);
		}
		UpdateRefList();
		if (dirty)
			D6StatusUpdateWorldView();
		else if (gWVFlag || gTHWVFlag)
			UpdateWVWindow();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!done);

	if (g_CardFlag) {
		scr_ForceClip = 1;
		Card_InitScene();
		g_CardOrderFlag = 1;
		Card_CompleteScene(SCENE_NOVIEW);
	}
	if (SB_Tag.field)
		SB_FreeTag();
	nMouseFields = 0;
	SetPcstBookFields(0, PCBOOK_JOURNAL, 1);
	CleanJournalPage();
	if (acquired)
		DonePCJournal(gStatusPCIdx);
	DoneJournalBook();
	DonePCStatusHeader(player);
	if (gPCStatusFlag == 1)
		EFX_Camera = gCamera;
	DoneOvlydrop();
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	hotkeyMODE = HOTKEY_NONE;
	if (g_CardFlag)
		scr_ForceClip = 0;
	return result;
}

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "d6pc.h"
#include "monster.h"
#include "mouse.h"
#include "shop.h"
#include "rect.h"
#include "pcstatus.h"
#include "soundfx.h"
#include "audioc.h"
#include "cardctrl.h"
#include "combat.h"
#include "compass.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "d6string.h"
#include "d6win95.h"
#include "deep6.h"
#include "frate.h"
#include "globals.h"
#include "lmouse.h"
#include "menu.h"
#include "mousetim.h"
#include "pccreate.h"
#include "pcinvent.h"
#include "screen.h"
#include "shopball.h"
#include "soundefx.h"
#include "textmsg.h"
#include "townsmit.h"
#include "camera.h"
#include "pcstats.h"

#define STATRESIST_NUMOF (8)

int gPCStatButtI = 0, gPCStatButtN = 0;
u8 statsResist[STATRESIST_NUMOF] = {
	RESIST_MAGIC, RESIST_FIRE, RESIST_COLD, RESIST_ELEMENTS,
	RESIST_MIND, RESIST_PARALYSIS, RESIST_POISON, RESIST_DEATH
};

void DrawStat(const char *label, int value, int x, int y)
{
	int width;

	Text_FGSTR(6, label, x, y, COLOR_BLACK);
	sprintf(zStr, "%c%d", value >= 0 ? '+' : '-', abs(value));
	width = Font_StrWidth(6, zStr);
	Text_FGSTR(6, zStr, x + 108 - width, y, COLOR_BLACK);
}

void DrawStatAC(const char *label, int value, int x, int y)
{
	int width;

	Text_FGSTR(6, label, x, y, COLOR_BLACK);
	sprintf(zStr, "%c%d.%02d", value >= 0 ? '+' : '-', abs(value) / 100, abs(value) % 100);
	width = Font_StrWidth(6, zStr);
	Text_FGSTR(6, zStr, x + 108 - width, y, COLOR_BLACK);
}

void DrawStatVanilla(const char *label, int value, int x, int y)
{
	int width;

	Text_FGSTR(6, label, x, y, COLOR_BLACK);
	sprintf(zStr, "%d", value);
	width = Font_StrWidth(6, zStr);
	Text_FGSTR(6, zStr, x + 108 - width, y, COLOR_BLACK);
}

void PCStatDisplay(PC *pc)
{
	int i, slot, speed;
	int x, y, type, resistance, width;
	int left = 280, top = 192;

	DrawStat(pccrstr[116], pc->attack - 10, left, top);
	DrawStatAC(pccrstr[118], pc->armorRating, left + 133, top);
	top += 18;
	DrawStat(pccrstr[117], pc->parry, left, top);
	DrawStat(pccrstr[119], pc->shield, left + 133, top);
	top += 18;
	speed = (3000 - pc->rampUp) / 100;
	if (speed < 0)
		speed = 0;
	DrawStat(pccrstr[122], speed, left, top);
	top += 18;
	DrawStatVanilla(pccrstr[120], pc->kills[KILLS_OWN], left, top);
	DrawStatVanilla(pccrstr[121], pc->kills[KILLS_ASSIST], left + 133, top);

	for (slot = 0, i = 0; i < STATRESIST_NUMOF; i++, slot++) {
		x = 280 + (slot / 4) * 133;
		y = 286 + (slot % 4) * 18;
		type = statsResist[i];
		Text_FGSTR(6, resiststr[type], x, y, COLOR_BLACK);
		resistance = pc->adjustedResist[type] + PCSpecialResist(pc, type);
		if (type == RESIST_ELEMENTS) {
			resistance += pc->adjustedResist[RESIST_PETRIFICATION] + PCSpecialResist(pc, RESIST_PETRIFICATION);
			resistance += pc->adjustedResist[RESIST_EARTH] + PCSpecialResist(pc, RESIST_EARTH);
			resistance += pc->adjustedResist[RESIST_WIND] + PCSpecialResist(pc, RESIST_WIND);
			resistance /= 4;
		}
		resistance = ((resistance + 2) / 5) * 5;
		if (resistance > MAX_RESISTANCE)
			resistance = MAX_RESISTANCE;
		sprintf(zStr, "%d%c", resistance, '%');
		width = Font_StrWidth(6, zStr);
		Text_FGSTR(6, zStr, x + 108 - width, y, COLOR_BLACK);
	}
}

int StatRequest(PC *pc, int field, int draw)
{
	gPCStatButtI = field;
	gPCStatButtN = 0;
	if (draw) {
		DrawOvlydrop(OVLYDROP_STATS);
		PCAbilSet(pc);
		PCStatDisplay(pc);
	}
	return field;
}

extern int gStatusPCIdx, gStatusPCCameraIdx;
extern int gWVFlag;
extern int gPCNextButtI, gPCNextButtN;
extern int gPCNextPress[];
extern u8 gProcButtons;

int PCStatBook(PC *character, int index, int context)
{
	char line[256];
	int done, result, dirty, header, field, hit, button, value, op;
	int overParty, info, lastField, page;

	UseMousePointer(mousePtr[MPTR_HOURGLASS]);
	gStatusPCIdx = index;
	ClearKeyStates();
	ClearMouseButtons();
	InitPCStatusHeader(character);
	gWVFlag = 0;
	gTHWVFlag = 0;
	if (gPCStatusFlag == 1) {
		gWVFlag = 1;
		gStatusPCCameraIdx = context;
		InitWVCamera(context);
		EFX_Camera = &WVCamera;
	} else if (gTownThumb)
		gTHWVFlag = 1;
	gSpecialPointer = -1;
	gNewInfoReady = 1;
	dirty = 1;
	lastField = 0;
	info = 1;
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
			DrawPCStatusHeader(character);
			header = 1;
		}
		if (gWVFlag)
			ShowWorldView(0);
		else if (gTHWVFlag)
			DrawTownThumb(gTownThumb);
		dirty = gNewInfoReady;
		dirty |= UpdatePcstBookFields();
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
		field = StatRequest(character, field, dirty);
		field = SetPcstBookFields(field, PCBOOK_STATS, header | dirty);
		field = SetSTATButtons(character, field);
		field = SetPCNEXTButtons(field);
		hit = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		overParty = 0;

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
						strcpy(line, spokestr[66]);
						GetPCName(character, line);
					}
					gShopOpGlow[0] = 0;
					break;
				case SHOPOP_DELETEPC:
					if (gPCDeleteFlag && DeletePC(character, gStatusPCIdx))
						done = result = 1;
					gShopOpGlow[1] = 0;
					break;
				case SHOPOP_LEVELUP:
					PCLevelUp(character, gStatusPCIdx);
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
		} else if (hit) {
			if (BUTT_FIELD(hit, gPartyButtI, gPartyButtN)) {
				overParty = 1;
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
					if (gStatusJumpPC != gStatusPCIdx) {
						result = PCPAGE_NEWPC | PCPAGE_STATS;
						done = 1;
					}
				} else {
					hit = abs(hit) - 1;
					value = buttVal[hit];
					if (gProcButtons & PROCBUTT_RIGHT) {
						gProcButtons &= ~PROCBUTT_RIGHT;
						if (gPCStatusFlag == 1) {
							gStatusJumpPC = gStatusPCIdx;
							if (PCOKToSelect(gPartyI[value])) {
								gStatusJumpPC = gPartyI[value];
							} else
								Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
						} else if (gPCStatusFlag == 0) {
							gStatusJumpPC = gLocalI[value];
						}
						if (gStatusJumpPC != gStatusPCIdx) {
							result = PCPAGE_NEWPC | PCPAGE_STATS;
							done = 1;
						}
					}
					if (hit + 1 != lastField) {
						if (gPCStatusFlag == 1)
							sprintf(line, tshopstr[110], pc[gPartyI[value]].name);
						else if (!gPCStatusFlag)
							sprintf(line, tshopstr[110], lpc[gLocalI[value]].name);
						DisplayInfoBarLine(line, 1);
					}
					info = 1;
					lastField = hit + 1;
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
						if (gStatusJumpPC != gStatusPCIdx) {
							result = PCPAGE_NEWPC | PCPAGE_STATS;
							done = 1;
						}
					} else if (gPCStatusFlag == 0) {
						if (value)
							gStatusJumpPC = LPCSTATUSNextButton(gStatusPCIdx);
						else
							gStatusJumpPC = LPCSTATUSPrevButton(gStatusPCIdx);
						if (gStatusJumpPC != gStatusPCIdx) {
							result = PCPAGE_NEWPC | PCPAGE_STATS;
							done = 1;
						}
					}
				}
			} else if (BUTT_FIELD(hit, gBookButtI, gBookButtN)) {
				gTagFlag = 1;
				if (abs(hit) != SB_Tag.field) {
					page = abs(hit) - 1;

					strcpy(gTagStr, bopstr[193 + buttVal[page]]);
					ButtonTag(page, gPcstIcon[buttVal[page]][0]->size.width / 2, 5, gTagStr);
				}
				if (hit > 0) {
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					value = buttVal[abs(hit) - 1];
					gBookPress[value] = 200;
					switch (value) {
					case PCBOOK_STATS:
						result = PCPAGE_SWITCH | PCPAGE_STATS;
						done = 1;
						break;
					case PCBOOK_INVENTORY:
						result = PCPAGE_SWITCH | PCPAGE_INVENTORY;
						done = 1;
						break;
					case PCBOOK_SPELLBOOK:
						result = PCPAGE_SWITCH | PCPAGE_SPELLBOOK;
						done = 1;
						break;
					case PCBOOK_SKILLS:
						result = PCPAGE_SWITCH | PCPAGE_SKILLS;
						done = 1;
						break;
					case PCBOOK_JOURNAL:
						result = PCPAGE_SWITCH | PCPAGE_JOURNAL;
						done = 1;
						break;
					case PCBOOK_AUTOMAP:
						result = PCPAGE_SWITCH | PCPAGE_AUTOMAP;
						done = 1;
						break;
					}
				}
			} else if (BUTT_FIELD(hit, gPCStatButtI, gPCStatButtN)) {
				button = abs(hit) - 1;
			} else if (BUTT_FIELD(hit, gExitButtI, gExitButtN)) {
				if (hit > 0) {
					button = abs(hit) - 1;
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					gJumpModule = SHOPOP_DONE;
					gJumpTime = 200;
					gNewInfoReady = 1;
				}
			} else if (BUTT_FIELD(hit, gShopOpButtI, gShopOpButtN)) {
				gTagFlag = 1;
				if (abs(hit) != SB_Tag.field)
					ShopTag(abs(hit) - 1, buttVal[abs(hit) - 1]);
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
						if (!gPCStatusFlag) {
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
		}
		if (!overParty && info) {
			ClearInfoBarLine(1);
			lastField = info = 0;
		}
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
	SetPcstBookFields(0, PCBOOK_STATS, 1);
	DonePCStatusHeader(character);
	if (gPCStatusFlag == 1)
		EFX_Camera = gCamera;
	DoneOvlydrop();
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	hotkeyMODE = -1;
	if (g_CardFlag)
		scr_ForceClip = 0;
	return result;
}

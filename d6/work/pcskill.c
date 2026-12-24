#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "pcstatus.h"
#include "soundfx.h"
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
#include "rgb16.h"
#include "pcskill.h"

#define MAX_TRAITLIST (10)

extern int gStatusPCIdx;
extern int gPCNextButtI, gPCNextButtN;
extern int gPCNextPress[];
extern u8 gProcButtons;
extern int gStatusPCCameraIdx, gWVFlag;
int traitList[MAX_TRAITLIST], traitIDX = 0, gSkillMeter[SKILL_NUMOF];

int HasPCTrait(const PC *pc, unsigned trait)
{
	return (pc->trait[trait >> 5] & (1U << (trait & 31))) != 0;
}

int HasTrait(int actor, unsigned trait)
{
	if (actor < 0 || actor > MAX_PC)
		return 0;
	if (!gMonster[actor].active)
		return 0;
	return HasPCTrait(&pc[actor], trait);
}

int OKHasTrait(int actor, unsigned trait)
{
	if (actor < 0 || actor > MAX_PC)
		return 0;
	if (!gMonster[actor].active || gMonster[actor].status)
		return 0;
	return HasPCTrait(&pc[actor], trait);
}

void TakePCTrait(PC *pc, unsigned trait)
{
	pc->trait[trait >> 5] &= ~(1U << (trait & 31));
}

void GivePCTrait(PC *pc, unsigned trait)
{
	pc->trait[trait >> 5] |= 1U << (trait & 31);
}

void MakeTraitList(PC *pc)
{
	int trait;

	traitIDX = 0;
	for (trait = 0; trait < TRAIT_NUMOF; trait++)
		if (pc->trait[(unsigned)trait >> 5] & (1U << (trait & 31)))
			traitList[traitIDX++] = trait;
}

int gPCTraitButtI, gPCTraitButtN, gPCSkillButtI, gPCSkillButtN;

int TraitRequest(PC *pc, int field, int draw, int selected)
{
	int i, id, x, y;
	int color = gRGBBitsType == RGB_555 ? 0x842 : 0x1082;
	int count;

	gPCTraitButtN = 0;
	gPCTraitButtI = field;
	count = min(traitIDX, MAX_TRAITLIST);
	for (i = 0; i < count; i++) {
		id = traitList[i];
		x = 400;
		y = 182 + 17 * i;
		buttX[field] = x;
		buttY[field] = y;
		buttVal[field] = id;
		SetMField(buttX[field], buttY[field], buttX[field] + 123, buttY[field] + 14);
		field++;
		if (draw) {
			if (selected == id)
				D6_Canvas_FillArea16(gCanvas, x + 1, y + 2, 122, 15, color);
			Text_FGSTR(6, epowerstr[id], x + 3, y + 3, COLOR_BLACK);
		}
	}
	gPCTraitButtN = field - gPCTraitButtI;
	return field;
}

int SkillMeter(PC *actor, int skill)
{
	int level, lower, upper;

	SkillLevel(actor, skill);
	level = XSkillLevel(actor, skill);
	lower = SkillAtLevel(actor, skill, level);
	upper = SkillAtLevel(actor, skill, level + 1);
	return (actor->skills[skill] - lower) * 100 / (upper - lower);
}

void LoadSkillMeters(PC *actor)
{
	int i;

	memset(gSkillMeter, 0, sizeof(gSkillMeter));
	for (i = 0; i < SKILL_NUMOF; i++)
		if (actor->skills[i] > 0)
			gSkillMeter[i] = SkillMeter(actor, i);
}

int SkillRequest(PC *pc, int field, int draw, int selected)
{
	int color, meter;
	int skill, row, column, x, y, width;
	Point at;

	color = gRGBBitsType == RGB_555 ? 0x842 : 0x1082;
	meter = gRGBBitsType == RGB_555 ? 0x2504 : 0x4a04;
	gPCSkillButtN = 0;
	gPCSkillButtI = field;
	if (draw)
		DrawOvlydrop(OVLYDROP_SKILLS);
	row = 0;
	for (skill = 1, column = 0; skill < SKILL_NUMOF && column < 2; skill++) {
		if (pc->skills[skill] > 0) {
			x = 115 + column * 139;
			y = 182 + row * 17;
			buttX[field] = x;
			buttY[field] = y;
			buttVal[field] = skill;
			SetMField(buttX[field], buttY[field], buttX[field] + 123, buttY[field] + 14);
			field++;
			if (draw) {
				if (selected == skill)
					D6_Canvas_FillArea16(gCanvas, x + 1, y, 98, 15, color);
				Text_FGSTR(6, skillstr[skill], x + 3, y + 1, COLOR_BLACK);
				at.x = x + 102;
				at.y = y;
				D6_Bitmap_Draw16(gSkillBox, gCanvas, at);
				sprintf(zStr, "%d", SkillLevel(pc, skill));
				width = gSkillMeter[skill] * SKILLMETER_WIDTH / 100;
				if (width < 0)
					width = 0;
				else if (width > SKILLMETER_WIDTH)
					width = SKILLMETER_WIDTH;
				if (width > 0)
					D6_Canvas_FillArea16(gCanvas, x + 103, y + 1, width, 12, meter);
				width = Font_StrWidth(6, zStr);
				Text_FGSTR(6, zStr, x + 114 - width / 2, y + 1, COLOR_OFFWHITE);
			}
			if (++row == MAX_SKILLROW) {
				row = 0;
				column++;
			}
		}
	}
	gPCSkillButtN = field - gPCSkillButtI;
	return field;
}

int PCSkillBook(PC *player, int index, int camera)
{
	char text[256];
	int done, result, dirty, header, field, value, button, hit, op;
	int skill, trait, overTrait, overSkill, overParty, last, info;

	UseMousePointer(mousePtr[MPTR_HOURGLASS]);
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
	gSpecialPointer = -1;
	gNewInfoReady = 1;
	dirty = 1;
	overSkill = 0;
	overTrait = 0;
	skill = -1;
	trait = -1;
	last = 0;
	info = 1;
	result = 1;
	gJumpModule = -1;
	gJumpTime = 0;
	LoadSkillMeters(player);
	done = 0;
	MakeTraitList(player);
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
		if (!overSkill && skill != -1) {
			skill = -1;
			dirty = 1;
		}
		if (!overTrait && trait != -1) {
			trait = -1;
			dirty = 1;
		}
		for (;;) {
			ClearTarget();
			nMouseFields = 0;
			if (!gPCStatusFlag) {
				DrawScrollGold(gStatusPCIdx);
				if (!gLexiRefresh)
					gLexiRefresh = gNewInfoReady;
				field = PCTownUpdate(gStatusPCIdx, 0);
			} else if (gPCStatusFlag == 1)
				field = PCUpdateCheck(gStatusPCIdx, 0);
			if (gPCStatusFlag == 1)
				DrawCompass(gMonster[gStatusPCIdx].rotation[1]);
			gMoveArrowButtI = 0;
			gMoveArrowButtN = 0;
			DrawTextLip();
			field = SkillRequest(player, field, dirty, skill);
			field = TraitRequest(player, field, dirty, trait);
			field = SetPcstBookFields(field, PCBOOK_SKILLS, header | dirty);
			field = SetSTATButtons(player, field);
			field = SetPCNEXTButtons(field);
			overSkill = 0;
			overTrait = 0;
			overParty = 0;
			hit = ProcessMouseIO(IOMODE_MENU);
			ProcessKeyboardIO(IOMODE_MENU);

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
							strcpy(text, spokestr[66]);
							GetPCName(player, text);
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
			} else if (hit) {
				if (BUTT_FIELD(hit, gPartyButtI, gPartyButtN)) {
					overParty = 1;
					if (hit > 0) {
						button = abs(hit) - 1;
						value = buttVal[button];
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
							result = PCPAGE_NEWPC | PCPAGE_SKILLS;
							done = 1;
						}
					} else {
						button = abs(hit) - 1;
						value = buttVal[button];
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
								result = PCPAGE_NEWPC | PCPAGE_SKILLS;
								done = 1;
							}
						}
						if (button + 1 != last) {
							if (gPCStatusFlag == 1)
								sprintf(text, tshopstr[110], pc[gPartyI[value]].name);
							else if (!gPCStatusFlag)
								sprintf(text, tshopstr[110], lpc[gLocalI[value]].name);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						last = button + 1;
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
								result = PCPAGE_NEWPC | PCPAGE_SKILLS;
								done = 1;
							}
						} else if (gPCStatusFlag == 0) {
							if (value)
								gStatusJumpPC = LPCSTATUSNextButton(gStatusPCIdx);
							else
								gStatusJumpPC = LPCSTATUSPrevButton(gStatusPCIdx);
							if (gStatusJumpPC != gStatusPCIdx) {
								result = PCPAGE_NEWPC | PCPAGE_SKILLS;
								done = 1;
							}
						}
					}
				} else if (BUTT_FIELD(hit, gBookButtI, gBookButtN)) {
					gTagFlag = 1;
					if (abs(hit) != SB_Tag.field) {
						button = abs(hit) - 1;
						strcpy(gTagStr, bopstr[193 + buttVal[button]]);
						ButtonTag(button, gPcstIcon[buttVal[button]][0]->size.width / 2, 5, gTagStr);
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
				} else if (BUTT_FIELD(hit, gPCSkillButtI, gPCSkillButtN)) {
					button = abs(hit) - 1;
					overSkill = 1;
					if (skill != buttVal[button]) {
						skill = buttVal[button];
						dirty = 1;
						continue;
					}
				} else if (BUTT_FIELD(hit, gPCTraitButtI, gPCTraitButtN)) {
					button = abs(hit) - 1;
					overTrait = 1;
					if (trait != buttVal[button]) {
						dirty = 1;
						trait = buttVal[button];
						continue;
					}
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
			break;
		}
		if (!overParty && info) {
			ClearInfoBarLine(1);
			last = info = 0;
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
	SetPcstBookFields(0, PCBOOK_SKILLS, 1);
	DonePCStatusHeader(player);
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

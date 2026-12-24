#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "pcstatus.h"
#include "soundfx.h"
#include "spells.h"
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
#include "pcspell.h"

extern int gStatusPCIdx;
extern int gPCNextButtI, gPCNextButtN;
extern int gPCNextPress[];
extern u8 gProcButtons;
extern int gStatusPCCameraIdx, gWVFlag;

int gJumpPCSelectDef = -1;
i8 gSpellMaskType[SCHOOL_NUMOF + 1] = {
	-1, SCHOOL_STONE, SCHOOL_FIEND, SCHOOL_SPIRIT, SCHOOL_MOON, SCHOOL_VINE, SCHOOL_SUN
};

Point spellHiNamePos[SCHOOL_NUMOF] = {
	{83,1}, {7,44}, {183,34}, {185,158}, {10,153}, {86,215}
};

Point spellTypeButtonPos[SCHOOL_NUMOF] = {
	{65,0}, {4,33}, {145,28}, {146,116}, {6,116}, {61,166}
};

Point MPageBallPOS[SCHOOL_NUMOF] = {
	{315,54}, {271,81}, {358,82}, {357,131}, {271,131}, {315,157}
};

int fizzleFrame = 0, fizzleTime = 0;
i16 manaColor[SCHOOL_NUMOF][2] = {{241,99}, {242,163}, {102,110}, {64,79}, {113,119}, {34,46}};
i16 greyColor[SCHOOL_NUMOF] = {5, 4, 6, 1, 3, 2};
int gPCSpellButtN, gPCSpellButtI;
extern Bmp16 *gSpellHiName[], *gSpellManaBall[];
extern Bmp16 *gSpellMPageBall[];

extern void D6_Bitmap_XDrawArea16(Bmp16 *, int, int, int, int, Canvas *, int, int);

void HiliteSpellName(int school)
{
	Point at;

	at.x = OVLYDROP_X + spellHiNamePos[school].x;
	at.y = OVLYDROP_Y + spellHiNamePos[school].y;
	D6_Bitmap_XDraw16(gSpellHiName[school], gCanvas, at);
}

int SpellMaskField(int x, int y)
{
	int width, height, cx = x - OVLYDROP_X, cy = y - OVLYDROP_Y;
	i8 pixel;
	i8 *row;
	Bitmap *mask = gSpellMask;

	width = mask->size.width;
	height = mask->size.height;
	if (cx < 0 || cx >= width || cy < 0 || cy >= height)
		return -1;
	row = mask->surface;
	cy *= width;
	pixel = *(row + cy + cx);
	if (pixel < 0 || pixel > SCHOOL_NUMOF)
		return -1;
	return gSpellMaskType[pixel];
}

void DrawGreySpellMaxA(PC *pc, const int *maximum)
{
	int enable[256], i;
	int x = 118, y = 155;

	memset(enable, 0, sizeof(enable));
	for (i = 0; i < SCHOOL_NUMOF; i++)
		if (!maximum[i])
			enable[greyColor[i]] = 1;
	D6_Bitmap_MultiMaskDraw16(gSpellGrey, gSpellGreyMask, gCanvas, x, y, enable);
}

void DrawGreySpell(PC *pc)
{
	int i;
	int enable[256];
	int y;
	int x;

	x = 118;
	y = 155;
	memset(enable, 0, sizeof(enable));
	for (i = 0; i < SCHOOL_NUMOF; i++)
		if (!pc->maxMana[i])
			enable[greyColor[i]] = 1;
	D6_Bitmap_MultiMaskDraw16(gSpellGrey, gSpellGreyMask, gCanvas, x, y, enable);
}

void DrawManaBall(PC *pc, int school, int draw)
{
	Point at;
	Size size;
	int fill;
	Bmp16 *ball;

	if (school == -1 || !pc->maxMana[school])
		return;
	at.x = 195;
	at.y = 236;
	fill = 0;
	if (pc->maxMana[school] > 0) {
		fill = (pc->mana[school] * 33) / pc->maxMana[school];
		if (fill <= 0) {
			fill = 0;
			if (pc->mana[school] > 0)
				fill = 1;
		} else if (fill > 33)
			fill = 33;
	}
	if (draw && fill > 0) {
		fill += 2;
		D6_Bitmap_DrawArea16(gSpellManaBall[school], 0, gSpellManaBall[school]->size.height - fill,
		    gSpellManaBall[school]->size.width, fill, gCanvas, at.x, at.y + gSpellManaBall[school]->size.height - fill);
	}
	if (draw) {
		ball = gSpellManaBall[school];
		size.width = ball->size.width;
		size.height = ball->size.height;
		Screen_UpdateArea(at, size);
	}
}

void DrawSpellMPage(PC *pc)
{
	Point pos;
	long school;
	int fill;
	Bmp16 *ball;

	pos.x = 356;
	pos.y = 151;
	D6_Bitmap_Draw16(gSpellMPage, gCanvas, pos);
	for (school = 0; school < SCHOOL_NUMOF; school++) {
		if (pc->maxMana[school] > 0) {
			pos.x = OVLYDROP_X + MPageBallPOS[school].x;
			pos.y = OVLYDROP_Y + MPageBallPOS[school].y;
			fill = pc->mana[school] * 30 / pc->maxMana[school];
			if (fill <= 0) {
				fill = 0;
				if (pc->mana[school] > 0)
					fill = 1;
			} else if (fill > 30)
				fill = 30;
			if (fill > 0) {
				fill += 3;
				ball = gSpellMPageBall[school];
				D6_Bitmap_XDrawArea16(ball, 0, ball->size.height - fill, ball->size.width, fill,
				    gCanvas, pos.x, pos.y + ball->size.height - fill);
			}
		}
	}
}

extern Bmp16 *gSpellButton[];

int SpellRequest(PC *pc, int field, int school, int hover, int draw, int selected)
{
	int y, center, number;
	Point at;
	int count, width, id, nameX, x;
	char *name;
	unsigned bit;
	long level;

	if (draw) {
		DrawOvlydrop(OVLYDROP_SPELLBOOK);
		if (school == -1)
			DrawSpellMPage(pc);
		else
			DrawSpellbookHead(school);
		if (hover >= 0 && hover < SCHOOL_NUMOF && school == -1)
			HiliteSpellName(hover);
	}

	DrawManaBall(pc, school, draw);
	gPCSpellButtI = field;
	gPCSpellButtN = 0;
	if (school == -1) {
		if (draw)
			DrawGreySpell(pc);
		return field;
	}

	at.x = spellTypeButtonPos[school].x + OVLYDROP_X;
	at.y = spellTypeButtonPos[school].y + OVLYDROP_Y;
	if (draw) {
		if (pc->maxMana[school] > 0)
			D6_Bitmap_Draw16(gSpellButton[school], gCanvas, at);
		DrawGreySpell(pc);
		if (pc->maxMana[school] > 0)
			HiliteSpellName(school);
	}

	for (level = 0; level < SPELLRANK_NUMOF; level++) {
		count = 0;
		number = level + 1;
		for (bit = 0; bit < MAX_RANKSPELL; bit++) {
			if (pc->known[school][level] & (1U << bit)) {
				id = gSpellIndex[school][level][bit];
				name = gSpellData[id].name;
				center = 386;
				if (level > 2)
					center = 480;
				y = 189 + count * 10;
				if (level < 3)
					y += (level + 1) * 44;
				else
					y += (level - 3) * 44;
				if (!count) {
					sprintf(zStr, pccrstr[107], number);
					width = Font_StrWidth(9, zStr);
					x = center - width / 2;
					Text_FGSTR(9, zStr, x, y - 11, COLOR_BLACK);
				}
				width = Font_StrWidth(8, name);
				nameX = center - width / 2;
				if (draw) {
					if (id != selected)
						Text_FGSTR(8, name, nameX, y, COLOR_BLACK);
					else if (!gSpellData[id].goodBad)
						Text_FGSTR(10, name, nameX, y, COLOR_RED);
					else
						Text_FGSTR(11, name, nameX, y, COLOR_BLUE);
				}
				count++;
				buttX[field] = nameX - 1;
				buttY[field] = y;
				buttVal[field] = gSpellIndex[school][level][bit];
				SetMField(buttX[field], buttY[field], buttX[field] + width + 2, buttY[field] + 10);
				field++;
			}
		}
	}

	gPCSpellButtN = field - gPCSpellButtI;
	sprintf(zStr, pccrstr[108]);
	width = Font_StrWidth(9, zStr);
	x = 386 - width / 2;
	Text_FGSTR(9, zStr, x, 188, COLOR_BLACK);
	sprintf(zStr, "%d/%d", pc->mana[school], pc->maxMana[school]);
	width = Font_StrWidth(8, zStr);
	x = 386 - width / 2;
	Text_FGSTR(8, zStr, x, 199, COLOR_BLACK);
	return field;
}

int PCSpellBook(PC *player, int index, int camera)
{
	char text[256];
	int done, result, dirty, header, field, hit, button, value, op;
	int school, hoverSchool, spell, last;
	int overParty, overSchool, overSpell, info;
	int mask, mouseX, mouseY;

	g_CardDupBackBuffer = 1;
	Card_SetTimerThread(CARDTIMER_START);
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
	hoverSchool = -1;
	overSchool = 0;
	last = 0;
	overSpell = 0;
	info = 1;
	result = 1;
	school = gJumpPCSelectDef;
	spell = -1;
	done = 0;
	Card_SetTimerThread(CARDTIMER_STOP);
	gJumpModule = -1;
	gJumpTime = 0;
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
		if (!overSpell) {
			if (spell != -1)
				dirty = 1;
			spell = -1;
		}
		if (!overSchool) {
			if (hoverSchool != -1)
				dirty = 1;
			hoverSchool = -1;
		}
		overSchool = 0;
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
			field = SpellRequest(player, field, school, hoverSchool, dirty, spell);
			field = SetPcstBookFields(field, PCBOOK_SPELLBOOK, dirty | header);
			field = SetSTATButtons(player, field);
			field = SetPCNEXTButtons(field);
			hit = ProcessMouseIO(IOMODE_MENU);
			ProcessKeyboardIO(IOMODE_MENU);
			overSpell = 0;
			overParty = 0;
			mouseX = gMousepos.x;
			mouseY = gMousepos.y;
			mask = SpellMaskField(mouseX, mouseY);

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
			} else if (mask != -1) {
				if (player->maxMana[mask] > 0) {
					if (gProcButtons & PROCBUTT_LEFT) {
						Audio__WavePlay(sfxHandle[SFX_PCNEXT], 0);
						school = mask;
						dirty = 1;
						continue;
					}
					overSchool = 1;
					if (hoverSchool != mask) {
						hoverSchool = mask;
						dirty = 1;
						continue;
					}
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
							gJumpPCSelectDef = school;
							result = PCPAGE_NEWPC | PCPAGE_SPELLBOOK;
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
								gJumpPCSelectDef = school;
								result = PCPAGE_NEWPC | PCPAGE_SPELLBOOK;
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
								gJumpPCSelectDef = school;
								result = PCPAGE_NEWPC | PCPAGE_SPELLBOOK;
								done = 1;
							}
						} else if (gPCStatusFlag == 0) {
							if (value)
								gStatusJumpPC = LPCSTATUSNextButton(gStatusPCIdx);
							else
								gStatusJumpPC = LPCSTATUSPrevButton(gStatusPCIdx);
							if (gStatusJumpPC != gStatusPCIdx) {
								gJumpPCSelectDef = school;
								result = PCPAGE_NEWPC | PCPAGE_SPELLBOOK;
								done = 1;
							}
						}
					}
				} else if (BUTT_FIELD(hit, gBookButtI, gBookButtN)) {
					gTagFlag = 1;
					if (abs(hit) != SB_Tag.field) {
						button = abs(hit) - 1;
						value = buttVal[button];
						strcpy(gTagStr, bopstr[193 + value]);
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
				} else if (BUTT_FIELD(hit, gPCSpellButtI, gPCSpellButtN)) {
					button = abs(hit) - 1;
					overSpell = 1;
					if (spell != buttVal[button]) {
						spell = buttVal[button];
						dirty = 1;
						continue;
					}
					if (hit > 0 && gPCStatusFlag == 1) {
						if (gSpellData[buttVal[button]].goodBad == MAGIC_ARTIFACT)
							Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
						else {
							gMonster[gStatusPCIdx].selectedSpell = buttVal[button];
							done = result = 1;
							Audio__WavePlay(sfxHandle[SFX_GETSPELL], 0);
						}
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
			if (gProcButtons & PROCBUTT_RIGHT) {
				gProcButtons &= ~PROCBUTT_RIGHT;
				if (school != -1) {
					school = -1;
					dirty = 1;
					continue;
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
	SetPcstBookFields(0, PCBOOK_SPELLBOOK, 1);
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

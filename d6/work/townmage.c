#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spells.h"
#include "window.h"
#include "pcstatus.h"
#include "soundfx.h"
#include "anim.h"
#include "audioc.h"
#include "bmp16.h"
#include "cardctrl.h"
#include "checksum.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "d6string.h"
#include "d6win95.h"
#include "deep6.h"
#include "dialog.h"
#include "frate.h"
#include "globals.h"
#include "guild.h"
#include "jentry.h"
#include "langutil.h"
#include "lmouse.h"
#include "menu.h"
#include "mousetim.h"
#include "msgreq.h"
#include "pccreate.h"
#include "pcinvent.h"
#include "screen.h"
#include "segwrite.h"
#include "shopball.h"
#include "soundefx.h"
#include "textmsg.h"
#include "townhall.h"
#include "townsmit.h"
#include "towntmpl.h"
#include "winmain.h"
#include "townmage.h"

extern Bmp16 *gArrowButt[ARROWBUTT_NUMOF][NUM_BUTTSTATES];
extern int Random(int);
extern int gProcButtons;
extern int gPCNextButtI, gPCNextButtN;

int gMageNum;
int gMageGM[TOWN_NUMOF] = { GM_ROENDALF, GM_XANDER, GM_SABASTIO };
int gEnchantItem = 0;
int gEnchantItemSlot = -1;
StockEntry gMageInitInv[MAX_SHOPITEM] = {
	{ 49, 3 }, { 714, 1 }, { 21, 3 }, { 23, 3 },
	{ 40, 3 }, { 746, 5 }, { 747, 2 }, { 736, 5 },
	{ 737, 4 }, { 739, 2 }, { 84, 1 }, { 86, 1 },
	{ 750, 7 }, { 771, 2 }, { 22, 5 }, { 8, 99 },
	{ 82, 10 }, { 83, 5 }, { 147, 99 }, { 732, 3 },
	{ 734, 1 }, { 733, 1 }, { 801, 5 }, { 761, 3 },
	{ 569, 1 }, { 570, 1 }
};

void SaveMageInventory(int);
void CreateMageInventory(int);

extern int itemEnchantType[];

void LoadMAGEButtons(void), DoneMAGEButtons(void);
void LoadMageInventory(int);
char mageInvFilNam[32];

int enchantCount[ITEMENCHANT_NUMOF];
extern int gPCNextPress[];

int SetMAGEGUILDTrainButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(1, SHOPOP_TRAINING, bopstr[53], 52, 208, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[54], 67, 252, field);
	field = SetSHOPOPField(5, SHOPOP_POOLGOLD, bopstr[119], 35, 286, field);
	field = SetSHOPOPField(6, SHOPOP_DONE, bopstr[55], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void MAGEGUILDTrainReq(int refresh, int page)
{
	Point at;
	int field;

	gMyClipL = WORLDVIEW_X;
	gMyClipR = WORLDVIEW_RIGHT;
	gMyClipT = 0;
	gMyClipB = WORLDVIEW_BOTTOM;
	at.x = WORLDVIEW_X;
	at.y = WORLDVIEW_Y;
	D6_Bitmap_Draw16(gShopBack, gCanvas, at);
	DrawAnim();
	DrawTextLip();
	nMouseFields = 0;
	ClearOps();
	field = PCTownUpdate(gConPC, 0);
	GetTrainFlags(gConPC, GUILD_WIZARD);
	field = NewTRAINREQ(field, page);
	field = SetMAGEGUILDTrainButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6MAGEGUILDTrain(void)
{
	char text[256];
	int dirty, field, last, info, context, op, training, selected, page, done;

	InitShopOp();
	page = 0;
	gShopOpGlow[1] = 1;
	last = 0;
	MAGEGUILDTrainReq(1, page);
	gJumpModule = -1;
	gJumpTime = 0;
	done = context = 0;
	info = 1;
	do {
		if (g_CardFlag) {
			g_CardOrderFlag = -1;
			Card_InitScene();
		}
		CheckW95Msg();
		gTagFlag = 0;
		if (SB_Tag.field)
			SB_EraseTag(0);
		dirty = AnimCheck();
		if (dirty || g_CardFlag)
			MAGEGUILDTrainReq(0, page);
		GMUpdate();
		field = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (CheckBlockInput(field)) {
			field = 0;
			gProcButtons = 0;
		}
		if (gJumpModule == -1)
			context = 0;
		if (gJumpModule != -1) {
			if (gJumpTime > g_frameMS) {
				if (SB_Tag.field)
					gTagFlag = 1;
				gJumpTime -= g_frameMS;
			} else {
				if (SB_Tag.field)
					SB_FreeTag();
				switch (gJumpModule) {
				case SHOPOP_DONE: done = 1; break;
				}
				context = 0;
				gJumpModule = -1;
				gJumpTime = 0;
				last = 0;
			}
		} else if (field) {
			if (BUTT_FIELD(field, gPartyButtI, gPartyButtN)) {
				if (field > 0)
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
				else if (gProcButtons & PROCBUTT_RIGHT) {
					gProcButtons &= ~PROCBUTT_RIGHT;
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
				}
			} else if (BUTT_FIELD(field, gPCNextButtI, gPCNextButtN)) {
				if (field > 0)
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
			} else if (BUTT_FIELD(field, gShopButtI, gShopButtN)) {
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					training = buttVal[field];
					if (GUILDTrain(gConPC, training, GUILD_WIZARD))
						PressROLEREQButt(trainType[training].icon, field);
					MAGEGUILDTrainReq(0, page);
					last = 0;
					dirty = 1;
				} else {
					field = abs(field) - 1;
					training = buttVal[field];
					if (last != field + 1)
						GUILDTrainText(gConPC, training, GUILD_WIZARD, 1);
					info = 1;
					last = field + 1;
				}
			} else if (BUTT_FIELD(field, gArrowButtI, gArrowButtN)) {
				if (field > 0) {
					field = abs(field) - 1;
					if (buttVal[field]) {
						if (page < (trainTypeN - 1) / MAX_SHOPROW) {
							page++;
							PressARROWButt(gArrowButt[ARROWBUTT_RIGHT][BUTT_UP], gArrowButt[ARROWBUTT_RIGHT][BUTT_DOWN], field);
							MAGEGUILDTrainReq(0, page);
							dirty = 1;
						}
					} else if (page > 0) {
						page--;
						PressARROWButt(gArrowButt[ARROWBUTT_LEFT][BUTT_UP], gArrowButt[ARROWBUTT_LEFT][BUTT_DOWN], field);
						MAGEGUILDTrainReq(0, page);
						dirty = 1;
					}
				} else
					last = abs(field);
			} else if (BUTT_FIELD(field, gShopOpButtI, gShopOpButtN)) {
				gTagFlag = 1;
				if (abs(field) != SB_Tag.field)
					ShopTag(abs(field) - 1, buttVal[abs(field) - 1]);
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					selected = buttVal[field];
					op = gShopOpVal[selected];
					if (op != SHOPOP_REVIEW && op != SHOPOP_POOLGOLD)
						ClearShopOpGlow();
					gShopOpGlow[selected] = 1;
					gShopOpPress[selected] = 200;
					UpdateShopBalls(gShopOpButtI, gShopOpButtN, 1);
					SB_DrawTag(1);
					UpdateRefList();
					SB_EraseTag(0);
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					switch (op) {
					case SHOPOP_REVIEW:
						if (SB_Tag.field)
							SB_FreeTag();
						ClearInfoBarLine(1);
						PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
						gShopOpGlow[selected] = 0;
						DrawMain();
						MAGEGUILDTrainReq(0, page);
						gNewInfoReady = dirty = 1;
						break;
					case SHOPOP_POOLGOLD:
						PoolPCGold(&lpc[gConPC], -1);
						gShopOpGlow[selected] = 0;
						break;
					case SHOPOP_DONE: gJumpModule = op; gJumpTime = 200; break;
					}
					last = 0;
				} else {
					field = abs(field) - 1;
					selected = buttVal[field];
					op = gShopOpVal[selected];
					switch (op) {
					case SHOPOP_TRAINING:
						if (last != field + 1)
							GuildOptionText(gConPC, op, 1);
						info = 1;
						break;
					case SHOPOP_REVIEW:
						if (last != field + 1) {
							strcpy(text, tshopstr[112]);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_POOLGOLD:
						if (last != field + 1) {
							sprintf(text, tshopstr[111], lpc[gConPC].name);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_DONE:
						if (last != field + 1) {
							strcpy(text, tshopstr[144]);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					}
					last = field + 1;
				}
			} else if (BUTT_FIELD(field, gLexiButtI, gLexiButtN)) {
				if (PCReply[gConPC].active)
					GMProcessReply(gConPC, field);
			} else if (BUTT_FIELD(field, gSkullButtI, gSkullButtN) && field > 0) {
				Shop2ScrollDialog(gConPC, MAGEGUILDTrainReq, page);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				MAGEGUILDTrainReq(0, page);
				dirty = 1;
			}
			last = 0;
		}
		if (PCReply[gConPC].active)
			GMDrawReplyWord(PCReply[gConPC].response, PCLexicon[gConPC].key, gConPC);
		else if (!context && info) {
			ClearInfoBarLine(1);
			sprintf(text, tshopstr[149], lpc[gConPC].name, lpc[gConPC].gold);
			DisplayInfoBarLine(text, 1);
			info = 0;
		}
		UpdateShopBalls(gShopOpButtI, gShopOpButtN, 0);
		if (SB_Tag.field) {
			if (!gTagFlag)
				SB_FreeTag();
			else
				SB_DrawTag(1);
		}
		UpdateRefList();
		CheckDialogQueue();
		CheckSFXQueue();
		CheckShopMsgQueue();
		DisplayDialogText(gNewInfoReady);
		LexiRefresh();
		if (dirty)
			Screen_Update();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!done);
	g_CardOrderFlag = 1;
	if (SB_Tag.field)
		SB_FreeTag();
	ClearInfoBarLine(1);
	InitShopOp();
}

void MAGEGUILDRoleAscension(int pc)
{
	long i;
	int pending;

	memset(XAbil, 0, sizeof(XAbil));
	memset(roleok, 0, sizeof(roleok));
	roleok[ROLE_BARD] = ROLEOK_YES;
	roleok[ROLE_SAMURAI] = ROLEOK_YES;
	roleok[ROLE_WARLOCK] = ROLEOK_YES;
	pending = -1;
	RoleQualify(&lpc[pc], roleok, XAbil);
	for (i = 0; i < ROLE_NUMOF; i++) {
		if (lpc[pc].roleProgress[i] < 0)
			pending = i;
		if (roleok[i] > 0) {
			if (lpc[pc].roleProgress[i] < 0) {
				pending = i;
				roleok[i] = ROLEOK_INTRAINING;
			}
			if (i == lpc[pc].role || lpc[pc].roleLevel[i] > 0)
				roleok[i] = ROLEOK_COMPLETED;
		}
	}
	if (pending >= 0) {
		for (i = 0; i < ROLE_NUMOF; i++)
			if (roleok[i] == ROLEOK_YES)
				roleok[i] = ROLEOK_OTHERQUEST;
	}
}

int MAGEGUILDNewRole(int pc, int role)
{
	int price, points;

	if (lpc[pc].roleProgress[role] >= 0 && roleok[role] != ROLEOK_INTRAINING) {
		if (roleok[role] != ROLEOK_YES)
			return 0;
		price = GetGUILDRolePrice(pc, role);
		points = 0;
		if (price > lpc[pc].gold) {
			GMProcessButton(pc, GMBUTT_NOGOLD);
			return 0;
		}
		if (lpc[pc].points < points)
			return 0;
		TakePCGold(&lpc[pc], -1, price);
		lpc[pc].points -= points;
	}
	GuildTrainRole(pc, role);
	return 1;
}

int SetMAGEGUILDRoleButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(0, SHOPOP_ROLE, bopstr[56], 7, 208, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[57], 67, 252, field);
	field = SetSHOPOPField(5, SHOPOP_POOLGOLD, bopstr[119], 35, 286, field);
	field = SetSHOPOPField(6, SHOPOP_DONE, bopstr[58], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void MAGEGUILDRoleReq(int refresh, int page)
{
	Point at;
	int field;

	gMyClipL = WORLDVIEW_X;
	gMyClipR = WORLDVIEW_RIGHT;
	gMyClipT = 0;
	gMyClipB = WORLDVIEW_BOTTOM;
	at.x = WORLDVIEW_X;
	at.y = WORLDVIEW_Y;
	D6_Bitmap_Draw16(gShopBack, gCanvas, at);
	DrawAnim();
	DrawTextLip();
	nMouseFields = 0;
	ClearOps();
	field = PCTownUpdate(gConPC, 0);
	field = NewROLEREQ(field, page);
	field = SetMAGEGUILDRoleButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6MAGEGUILDRole(void)
{
	char text[256];
	int dirty, field, last, info, context, op, selected, page, done, refresh;

	InitShopOp();
	gShopOpGlow[0] = 1;
	MAGEGUILDRoleAscension(gConPC);
	page = 0;
	last = 0;
	context = 0;
	done = refresh = 0;
	MAGEGUILDRoleReq(1, page);
	info = 1;
	gJumpTime = 0;
	gJumpModule = -1;
	do {
		if (g_CardFlag) {
			g_CardOrderFlag = -1;
			Card_InitScene();
		}
		CheckW95Msg();
		gTagFlag = 0;
		if (SB_Tag.field)
			SB_EraseTag(0);
		dirty = AnimCheck();
		if (dirty || g_CardFlag)
			MAGEGUILDRoleReq(0, page);
		GMUpdate();
		if (refresh) {
			MAGEGUILDRoleAscension(gConPC);
			MAGEGUILDRoleReq(1, page);
			refresh = 0;
			last = 0;
			dirty = 1;
		}
		field = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (CheckBlockInput(field)) {
			field = 0;
			gProcButtons = 0;
		}
		if (gJumpModule == -1)
			context = 0;
		if (gJumpModule != -1) {
			if (gJumpTime > g_frameMS) {
				if (SB_Tag.field)
					gTagFlag = 1;
				gJumpTime -= g_frameMS;
			} else {
				if (SB_Tag.field)
					SB_FreeTag();
				switch (gJumpModule) {
				case SHOPOP_DONE: done = 1; break;
				}
				context = 0;
				gJumpModule = -1;
				gJumpTime = 0;
				last = 0;
			}
		} else if (field) {
			if (BUTT_FIELD(field, gPartyButtI, gPartyButtN)) {
				if (field > 0)
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
				else if (gProcButtons & PROCBUTT_RIGHT) {
					gProcButtons &= ~PROCBUTT_RIGHT;
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
				}
			} else if (BUTT_FIELD(field, gPCNextButtI, gPCNextButtN)) {
				if (field > 0)
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
			} else if (BUTT_FIELD(field, gShopButtI, gShopButtN)) {
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					selected = buttVal[field];
					if (MAGEGUILDNewRole(gConPC, selected)) {
						refresh = 1;
						PressROLEREQButt(selected, field);
					}
					MAGEGUILDRoleAscension(gConPC);
					MAGEGUILDRoleReq(1, page);
					last = 0;
					dirty = 1;
				} else {
					field = abs(field) - 1;
					selected = buttVal[field];
					if (last != field + 1)
						GUILDRoleText(gConPC, selected, 1);
					info = 1;
					last = field + 1;
				}
			} else if (BUTT_FIELD(field, gArrowButtI, gArrowButtN)) {
				if (field > 0) {
					field = abs(field) - 1;
					if (buttVal[field]) {
						if (page < RoleNumPages()) {
							PressARROWButt(gArrowButt[ARROWBUTT_RIGHT][BUTT_UP], gArrowButt[ARROWBUTT_RIGHT][BUTT_DOWN], field);
							page++;
							MAGEGUILDRoleReq(0, page);
							dirty = 1;
						}
					} else if (page > 0) {
						PressARROWButt(gArrowButt[ARROWBUTT_LEFT][BUTT_UP], gArrowButt[ARROWBUTT_LEFT][BUTT_DOWN], field);
						page--;
						MAGEGUILDRoleReq(0, page);
						dirty = 1;
					}
				} else
					last = abs(field);
			} else if (BUTT_FIELD(field, gShopOpButtI, gShopOpButtN)) {
				gTagFlag = 1;
				if (abs(field) != SB_Tag.field)
					ShopTag(abs(field) - 1, buttVal[abs(field) - 1]);
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					selected = buttVal[field];
					op = gShopOpVal[selected];
					if (op != SHOPOP_REVIEW && op != SHOPOP_POOLGOLD)
						ClearShopOpGlow();
					gShopOpGlow[selected] = 1;
					gShopOpPress[selected] = 200;
					UpdateShopBalls(gShopOpButtI, gShopOpButtN, 1);
					SB_DrawTag(1);
					UpdateRefList();
					SB_EraseTag(0);
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					switch (op) {
					case SHOPOP_REVIEW:
						if (SB_Tag.field)
							SB_FreeTag();
						ClearInfoBarLine(1);
						PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
						gShopOpGlow[selected] = 0;
						DrawMain();
						MAGEGUILDRoleReq(0, page);
						gNewInfoReady = dirty = 1;
						break;
					case SHOPOP_POOLGOLD:
						PoolPCGold(&lpc[gConPC], -1);
						gShopOpGlow[selected] = 0;
						break;
					case SHOPOP_DONE: gJumpModule = op; gJumpTime = 200; break;
					}
					last = 0;
				} else {
					field = abs(field) - 1;
					selected = buttVal[field];
					op = gShopOpVal[selected];
					switch (op) {
					case SHOPOP_ROLE:
						if (last != field + 1)
							GuildOptionText(gConPC, op, 1);
						info = 1;
						break;
					case SHOPOP_REVIEW:
						if (last != field + 1) {
							strcpy(text, tshopstr[112]);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_POOLGOLD:
						if (last != field + 1) {
							sprintf(text, tshopstr[111], lpc[gConPC].name);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_DONE:
						if (last != field + 1) {
							strcpy(text, tshopstr[144]);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					}
					last = field + 1;
				}
			} else if (BUTT_FIELD(field, gLexiButtI, gLexiButtN)) {
				if (PCReply[gConPC].active)
					GMProcessReply(gConPC, field);
			} else if (BUTT_FIELD(field, gSkullButtI, gSkullButtN) && field > 0) {
				Shop2ScrollDialog(gConPC, MAGEGUILDRoleReq, page);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				MAGEGUILDRoleReq(0, page);
				dirty = 1;
			}
			last = 0;
		}
		if (PCReply[gConPC].active)
			GMDrawReplyWord(PCReply[gConPC].response, PCLexicon[gConPC].key, gConPC);
		else if (!context && info) {
			ClearInfoBarLine(1);
			sprintf(text, tshopstr[150], lpc[gConPC].name, lpc[gConPC].gold);
			DisplayInfoBarLine(text, 1);
			info = 0;
		}
		UpdateShopBalls(gShopOpButtI, gShopOpButtN, 0);
		if (SB_Tag.field) {
			if (!gTagFlag)
				SB_FreeTag();
			else
				SB_DrawTag(1);
		}
		UpdateRefList();
		CheckDialogQueue();
		CheckSFXQueue();
		CheckShopMsgQueue();
		DisplayDialogText(gNewInfoReady);
		LexiRefresh();
		if (dirty)
			Screen_Update();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!done);
	g_CardOrderFlag = 1;
	if (SB_Tag.field)
		SB_FreeTag();
	ClearInfoBarLine(1);
	InitShopOp();
}

void Deep6MAGEGUILDQuest(void)
{
	gBlockInput = 500;
	GMProcessButton(gConPC, GMBUTT_QUESTS);
}

void LoadMAGEGUILDButtons(void)
{
	gShopBall[0][BALL_UP] = Bmp16_MaskLoadFromBMP("ICROLEU.BMP", BMP_COLORKEY);
	gShopBall[0][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICROLEO.BMP", BMP_COLORKEY);
	gShopBall[0][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICROLED.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_UP] = Bmp16_MaskLoadFromBMP("ICTRAINU.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICTRAINO.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICTRAIND.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_UP] = Bmp16_MaskLoadFromBMP("ICQUESTU.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICQUESTO.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICQUESTD.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_UP] = Bmp16_MaskLoadFromBMP("ICSPECU.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICSPECO.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICSPECD.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_UP] = Bmp16_MaskLoadFromBMP("ICPCINVU.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICPCINVO.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICPCINVD.BMP", BMP_COLORKEY);
	gShopBall[5][BALL_UP] = Bmp16_MaskLoadFromBMP("ICPOOLU.BMP", BMP_COLORKEY);
	gShopBall[5][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICPOOLO.BMP", BMP_COLORKEY);
	gShopBall[5][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICPOOLD.BMP", BMP_COLORKEY);
	gShopBall[6][BALL_UP] = Bmp16_MaskLoadFromBMP("ICEXITU.BMP", BMP_COLORKEY);
	gShopBall[6][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICEXITO.BMP", BMP_COLORKEY);
	gShopBall[6][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICEXITD.BMP", BMP_COLORKEY);
	gShopBall[7][BALL_UP] = Bmp16_MaskLoadFromBMP("ICLBUYU.BMP", BMP_COLORKEY);
	gShopBall[7][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICLBUYO.BMP", BMP_COLORKEY);
	gShopBall[7][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICLBUYD.BMP", BMP_COLORKEY);
	LoadRoleIcons();
}

int SetMAGEGUILDButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(0, SHOPOP_ROLE, bopstr[59], 7, 208, field);
	field = SetSHOPOPField(1, SHOPOP_TRAINING, bopstr[60], 52, 208, field);
	field = SetSHOPOPField(2, SHOPOP_QUESTS, bopstr[61], 3, 252, field);
	field = SetSHOPOPField(3, SHOPOP_SPECIALS, bopstr[62], 35, 252, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[63], 67, 252, field);
	field = SetSHOPOPField(5, SHOPOP_POOLGOLD, bopstr[64], 35, 286, field);
	field = SetSHOPOPField(6, SHOPOP_DONE, bopstr[65], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void MAGEGUILDReq(int refresh)
{
	Point at;
	int field;

	gMyClipL = WORLDVIEW_X;
	gMyClipR = WORLDVIEW_RIGHT;
	gMyClipT = 0;
	gMyClipB = WORLDVIEW_BOTTOM;
	at.x = WORLDVIEW_X;
	at.y = WORLDVIEW_Y;
	D6_Bitmap_Draw16(gShopBack, gCanvas, at);
	DrawAnim();
	DrawTextLip();
	nMouseFields = 0;
	ClearOps();
	field = PCTownUpdate(gConPC, 0);
	field = SetMAGEGUILDButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6MAGEGUILD(void)
{
	char text[256];
	int dirty, field, last, info, context, selected, op;
	int done;

	DoneMAGEButtons();
	LoadMAGEGUILDButtons();
	InitShopOp();
	MAGEGUILDReq(1);
	last = 0;
	gJumpModule = -1;
	gJumpTime = 0;
	info = 1;
	context = 0;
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
		dirty = AnimCheck();
		if (dirty || g_CardFlag)
			MAGEGUILDReq(0);
		GMUpdate();
		field = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (CheckBlockInput(field)) {
			field = 0;
			gProcButtons = 0;
		}
		if (gJumpModule == -1)
			context = 0;
		if (gJumpModule != -1) {
			if (gJumpTime > g_frameMS) {
				if (SB_Tag.field)
					gTagFlag = 1;
				gJumpTime -= g_frameMS;
			} else {
				if (SB_Tag.field)
					SB_FreeTag();
				switch (gJumpModule) {
				case SHOPOP_ROLE: Deep6MAGEGUILDRole(); break;
				case SHOPOP_TRAINING: Deep6MAGEGUILDTrain(); break;
				case SHOPOP_QUESTS: Deep6MAGEGUILDQuest(); break;
				case SHOPOP_SPECIALS: Deep6GUILDSpecial(GUILD_WIZARD); break;
				case SHOPOP_DONE: done = 1; break;
				}
				context = 0;
				last = 0;
				gJumpModule = -1;
				gJumpTime = 0;
				MAGEGUILDReq(1);
			}
		} else if (field) {
			if (BUTT_FIELD(field, gPartyButtI, gPartyButtN)) {
				if (field > 0)
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
				else if (gProcButtons & PROCBUTT_RIGHT) {
					gProcButtons &= ~PROCBUTT_RIGHT;
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
				}
			} else if (BUTT_FIELD(field, gPCNextButtI, gPCNextButtN)) {
				if (field > 0)
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
			} else if (BUTT_FIELD(field, gShopOpButtI, gShopOpButtN)) {
				gTagFlag = 1;
				if (abs(field) != SB_Tag.field)
					ShopTag(abs(field) - 1, buttVal[abs(field) - 1]);
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					selected = buttVal[field];
					op = gShopOpVal[selected];
					if (op != SHOPOP_REVIEW && op != SHOPOP_POOLGOLD)
						ClearShopOpGlow();
					gShopOpGlow[selected] = 1;
					gShopOpPress[selected] = 200;
					UpdateShopBalls(gShopOpButtI, gShopOpButtN, 1);
					SB_DrawTag(1);
					UpdateRefList();
					SB_EraseTag(0);
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					switch (op) {
					case SHOPOP_ROLE:
					case SHOPOP_TRAINING:
					case SHOPOP_QUESTS:
					case SHOPOP_SPECIALS: gJumpModule = op; gJumpTime = 200; break;
					case SHOPOP_REVIEW:
						if (SB_Tag.field)
							SB_FreeTag();
						ClearInfoBarLine(1);
						PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
						gShopOpGlow[selected] = 0;
						DrawMain();
						MAGEGUILDReq(0);
						gNewInfoReady = dirty = 1;
						break;
					case SHOPOP_POOLGOLD:
						PoolPCGold(&lpc[gConPC], -1);
						gShopOpGlow[selected] = 0;
						break;
					case SHOPOP_DONE: gJumpModule = op; gJumpTime = 200; break;
					}
					last = 0;
				} else {
					field = abs(field) - 1;
					selected = buttVal[field];
					op = gShopOpVal[selected];
					switch (op) {
					case SHOPOP_ROLE:
					case SHOPOP_TRAINING:
					case SHOPOP_QUESTS:
					case SHOPOP_SPECIALS:
						if (last != field + 1)
							GuildOptionText(gConPC, op, 1);
						info = 1;
						break;
					case SHOPOP_REVIEW:
						if (last != field + 1) {
							strcpy(text, tshopstr[112]);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_POOLGOLD:
						if (last != field + 1) {
							sprintf(text, tshopstr[111], lpc[gConPC].name);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_DONE:
						if (last != field + 1) {
							strcpy(text, tshopstr[137]);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					}
					last = field + 1;
				}
			} else if (BUTT_FIELD(field, gLexiButtI, gLexiButtN)) {
				if (PCReply[gConPC].active)
					GMProcessReply(gConPC, field);
			} else if (BUTT_FIELD(field, gSkullButtI, gSkullButtN) && field > 0) {
				ShopScrollDialog(gConPC, MAGEGUILDReq);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				MAGEGUILDReq(0);
				dirty = 1;
			}
			last = 0;
		}
		if (PCReply[gConPC].active)
			GMDrawReplyWord(PCReply[gConPC].response, PCLexicon[gConPC].key, gConPC);
		else if (!context && info) {
			ClearInfoBarLine(1);
			sprintf(text, tshopstr[114], lpc[gConPC].name, lpc[gConPC].gold);
			DisplayInfoBarLine(text, 1);
			info = 0;
		}
		UpdateShopBalls(gShopOpButtI, gShopOpButtN, 0);
		if (SB_Tag.field) {
			if (!gTagFlag)
				SB_FreeTag();
			else
				SB_DrawTag(1);
		}
		UpdateRefList();
		CheckDialogQueue();
		CheckSFXQueue();
		CheckShopMsgQueue();
		DisplayDialogText(gNewInfoReady);
		LexiRefresh();
		if (dirty)
			Screen_Update();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!done);
	g_CardOrderFlag = 1;
	if (SB_Tag.field)
		SB_FreeTag();
	ClearInfoBarLine(1);
	DoneMAGEButtons();
	InitShopOp();
	LoadMAGEButtons();
}

int CountItemEnchants(PC *player, int id, int slot)
{
	ItemEnchantment *item;
	int remainder, addedSpell, count, i, result, total;

	memset(enchantCount, 0, sizeof(enchantCount));
	if (slot == -1) {
		result = 0;
	} else {
		item = &player->inventory[slot].enchant;
		total = 0;
		for (i = addedSpell = 0; i < ITEMENCHANT_NUMOF; i++) {
			switch (i) {
			case ITEMENCHANT_ZAP:
			case ITEMENCHANT_FLAMESTRIKE:
			case ITEMENCHANT_ICEBALL:
				if (!Item[id].spell && item->spell && !addedSpell) {
					addedSpell = 1;
					enchantCount[i]++;
					total++;
				}
				break;
			case ITEMENCHANT_PROFIRE:
				count = item->resist[RESIST_FIRE];
				count /= 20;
				enchantCount[i] = count;
				total += count;
				break;
			case ITEMENCHANT_PROICE:
				count = item->resist[RESIST_COLD];
				count /= 20;
				enchantCount[i] = count;
				total += count;
				break;
			case ITEMENCHANT_PROMAGIC:
				count = item->resist[RESIST_MAGIC];
				count /= 20;
				enchantCount[i] = count;
				total += count;
				break;
			case ITEMENCHANT_HIT:
				count = item->enchantLevel;
				if (Item[id].enchantLevel < 0)
					count -= Item[id].enchantLevel;
				if (count < 0)
					count = 0;
				enchantCount[i] = count;
				total += count;
				break;
			case ITEMENCHANT_DAMAGE:
				count = item->damage.bonus - Item[id].damage.bonus;
				enchantCount[i] = count;
				total += count;
				break;
			case ITEMENCHANT_TOUGHNESS:
				count = item->toughness - Item[id].toughness;
				if (count > 0) {
					remainder = count % 20;
					count /= 20;
					if (remainder)
						count++;
				} else {
					count = 0;
				}
				enchantCount[i] = count;
				total += count;
				break;
			case ITEMENCHANT_ARMOR:
				count = item->armor - Item[id].armor;
				enchantCount[i] = count;
				total += count;
				break;
			case ITEMENCHANT_REGENERATE:
				count = item->regen;
				if (count > 0) {
					enchantCount[i] = count;
					total += count;
				}
				break;
			case ITEMENCHANT_SPECIAL:
				if (item->special > 0) {
					enchantCount[i]++;
					total++;
				}
				break;
			case ITEMENCHANT_RECHARGE:
				break;
			}
		}
		result = total;
	}
	return result;
}

int ICanEnchant(int pc, int id, int slot, int mode)
{
	int count, level, skill, allow, limit;

	if (mode == SHOPMODE_ENCHANT && (Item[id].type == ITEMTYPE_SHIELD || Item[id].type == ITEMTYPE_AMMO ||
	    (Item[id].type == ITEMTYPE_WEAPON && Item[id].subtype)))
		return -1;
	count = CountItemEnchants(&lpc[pc], id, slot);
	skill = mode == SHOPMODE_ENCHANT ? SKILL_ENCHANTS : SKILL_BLESSINGS;
	level = SkillLevel(&lpc[pc], skill);
	if (level <= count)
		return 0;
	if (mode == SHOPMODE_ENCHANT) {
		allow = HasSpell(&lpc[pc], SPELL_ARTIFACTOFFIRE);
		allow |= HasSpell(&lpc[pc], SPELL_ARTIFACTOFICE);
		allow |= HasSpell(&lpc[pc], SPELL_ARTIFACTOFSTONE);
	} else {
		allow = HasSpell(&lpc[pc], SPELL_ARTIFACTOFSPIRIT);
		allow |= HasSpell(&lpc[pc], SPELL_ARTIFACTOFVINES);
		allow |= HasSpell(&lpc[pc], SPELL_ARTIFACTOFPAIN);
	}
	if (mode == SHOPMODE_ENCHANT && lpc[pc].inventory[slot].enchant.spell > 0) {
		int baseCharges;
		if (Item[id].type != ITEMTYPE_POTION && Item[id].type != ITEMTYPE_POWDER &&
		    Item[id].type != ITEMTYPE_SCROLL && Item[id].type != ITEMTYPE_LIGHT)
			allow = 1;
		if (Item[id].spell > 0) {
			baseCharges = Item[id].charges.count * Item[id].charges.sides;
			limit = baseCharges + Item[id].charges.bonus;
		} else {
			limit = XSkillLevel(&lpc[pc], skill);
		}
		if (limit <= lpc[pc].inventory[slot].quantity)
			allow = 0;
	}
	return allow ? level - count : -1;
}

void GetItemEnchantFlags(int pc, int id, int slot, int mode)
{
	u8 flags[13];
	long i;
	int limit;

	itemEnchantN = 0;
	memset(flags, 0, sizeof(flags));
	for (i = ITEMENCHANT_ZAP; i < ITEMENCHANT_NUMOF; i++) {
		if (Item[id].enchantMask & (1 << i))
			flags[i] = 1;
	}
	if (Item[id].type != ITEMTYPE_POTION && Item[id].type != ITEMTYPE_POWDER &&
	    Item[id].type != ITEMTYPE_SCROLL && Item[id].type != ITEMTYPE_LIGHT)
		flags[ITEMENCHANT_RECHARGE] = 1;
	if (lpc[pc].inventory[slot].enchant.spell > 0) {
		flags[ITEMENCHANT_FLAMESTRIKE] = 0;
		flags[ITEMENCHANT_ICEBALL] = 0;
		flags[ITEMENCHANT_ZAP] = 0;
		if (Item[id].spell > 0)
			limit = Item[id].charges.count * Item[id].charges.sides + Item[id].charges.bonus;
		else
			limit = XSkillLevel(&lpc[pc], SKILL_ENCHANTS);
		if (limit <= lpc[pc].inventory[slot].quantity)
			flags[ITEMENCHANT_RECHARGE] = 0;
	} else {
		flags[ITEMENCHANT_RECHARGE] = 0;
	}
	if (lpc[pc].inventory[slot].enchant.toughness >= MAX_ITEMTOUGHNESS)
		flags[ITEMENCHANT_TOUGHNESS] = 0;
	if (lpc[pc].inventory[slot].enchant.regen >= 3)
		flags[ITEMENCHANT_REGENERATE] = 0;
	if (lpc[pc].inventory[slot].enchant.resist[RESIST_FIRE] >= 80)
		flags[ITEMENCHANT_PROFIRE] = 0;
	if (lpc[pc].inventory[slot].enchant.resist[RESIST_COLD] >= 80)
		flags[ITEMENCHANT_PROICE] = 0;
	if (lpc[pc].inventory[slot].enchant.resist[RESIST_MAGIC] >= 80)
		flags[ITEMENCHANT_PROMAGIC] = 0;
	if (lpc[pc].inventory[slot].enchant.special > 0)
		flags[ITEMENCHANT_SPECIAL] = 0;
	if (!lpc[pc].inventory[slot].enchant.spell)
		flags[ITEMENCHANT_RECHARGE] = 0;
	flags[ITEMENCHANT_SPECIAL] = 0;
	if (mode == SHOPMODE_ENCHANT) {
		flags[ITEMENCHANT_HIT] = 0;
		flags[ITEMENCHANT_REGENERATE] = 0;
		flags[ITEMENCHANT_TOUGHNESS] = 0;
		flags[ITEMENCHANT_DAMAGE] = 0;
		flags[ITEMENCHANT_ARMOR] = 0;
	} else {
		flags[ITEMENCHANT_FLAMESTRIKE] = 0;
		flags[ITEMENCHANT_ICEBALL] = 0;
		flags[ITEMENCHANT_ZAP] = 0;
		flags[ITEMENCHANT_PROFIRE] = 0;
		flags[ITEMENCHANT_PROICE] = 0;
		flags[ITEMENCHANT_PROMAGIC] = 0;
		flags[ITEMENCHANT_RECHARGE] = 0;
	}
	if (!HasSpell(&lpc[pc], SPELL_ARTIFACTOFFIRE)) {
		flags[ITEMENCHANT_FLAMESTRIKE] = 0;
		flags[ITEMENCHANT_PROFIRE] = 0;
	}
	if (!HasSpell(&lpc[pc], SPELL_ARTIFACTOFICE)) {
		flags[ITEMENCHANT_ICEBALL] = 0;
		flags[ITEMENCHANT_PROICE] = 0;
	}
	if (!HasSpell(&lpc[pc], SPELL_ARTIFACTOFSTONE)) {
		flags[ITEMENCHANT_ZAP] = 0;
		flags[ITEMENCHANT_ARMOR] = 0;
	}
	if (!HasSpell(&lpc[pc], SPELL_ARTIFACTOFSPIRIT)) {
		flags[ITEMENCHANT_HIT] = 0;
		flags[ITEMENCHANT_REGENERATE] = 0;
	}
	if (!HasSpell(&lpc[pc], SPELL_ARTIFACTOFVINES))
		flags[ITEMENCHANT_TOUGHNESS] = 0;
	if (!HasSpell(&lpc[pc], SPELL_ARTIFACTOFPAIN)) {
		flags[ITEMENCHANT_DAMAGE] = 0;
		flags[ITEMENCHANT_PROMAGIC] = 0;
	}
	for (i = ITEMENCHANT_ZAP; i < ITEMENCHANT_NUMOF; i++)
		if (flags[i])
			itemEnchantType[itemEnchantN++] = i;
}

void GetEnchantItemName(PC *pc, const char *prompt, ItemSlot *slot)
{
	char name[80];
	Window *window;
	int x, y, row, caption, result, height, width, halfwidth;

	width = gMsgReqBack->size.width;
	height = gMsgReqBack->size.height;
	halfwidth = width / 2;
	x = SCREEN_WIDTH / 2 - halfwidth;
	y = WORLDVIEW_BOTTOM - height - 28;
	window = MsgReqWindow(x, y, 1);
	DrawMsgReq(x, y, 0);
	caption = halfwidth - Font_StrWidth(6, prompt) / 2;
	row = y + 22;
	Text_FGSTR(6, prompt, caption + x, row, COLOR_WHITE);
	MsgReqWindow_Update(window);
	strcpy(name, slot->enchant.name);
	do {
		result = MsgReqInputStrVerify(name, x, y, 20, 2, 3);
	} while (!name[0]);
	if (result)
		strcpy(slot->enchant.name, name);
	UpperCaseName(slot->enchant.name);
	FreeMsgReqWindow(window);
}

int CumulateValue(int value, int levels)
{
	int total = 0;

	while (levels > 0) {
		--levels;
		total += value;
		value *= 2;
	}
	return total;
}

int CumulatePrice(int value, int levels)
{
	int price = 0;

	while (levels > 0) {
		price = value;
		levels--;
		value *= 2;
	}
	return price;
}

int CalcEnchantItemValue(PC *player, int id, int slot)
{
	int used, total, count, limit, i, base, level;

	if (slot == -1)
		return 0;
	level = CountItemEnchants(player, id, slot) + 1;
	for (total = 0, used = 0, i = ITEMENCHANT_ZAP; i < ITEMENCHANT_NUMOF; i++) {
		count = enchantCount[i];
		base = 0;
		if (count > 0) {
			switch (i) {
			case ITEMENCHANT_ZAP:
				count = player->inventory[slot].quantity;
				base = count * 200;
				count = 1;
				break;
			case ITEMENCHANT_FLAMESTRIKE:
				count = player->inventory[slot].quantity;
				base = count * 300;
				count = 1;
				break;
			case ITEMENCHANT_ICEBALL:
				count = player->inventory[slot].quantity;
				base = count * 400;
				count = 1;
				break;
			case ITEMENCHANT_PROFIRE:
			case ITEMENCHANT_PROICE:
			case ITEMENCHANT_PROMAGIC:
				if (!used) {
					base = 2500;
					if (Item[id].type == ITEMTYPE_ARMOR) {
						if (Item[id].subtype == ARMORTYPE_HELM)
							base = base * ACBodyPart[ARMORTYPE_HEAD] / 100;
						else
							base = base * ACBodyPart[Item[id].subtype] / 100;
					}
					count = enchantCount[ITEMENCHANT_PROFIRE] + enchantCount[ITEMENCHANT_PROICE] + enchantCount[ITEMENCHANT_PROMAGIC];
					used = 1;
				}
				break;
			case ITEMENCHANT_HIT:
			case ITEMENCHANT_DAMAGE:
				base = 1000;
				break;
			case ITEMENCHANT_TOUGHNESS:
				base = Item[id].price * level;
				break;
			case ITEMENCHANT_ARMOR:
				base = 1000;
				break;
			case ITEMENCHANT_REGENERATE:
				base = 10000;
				break;
			case ITEMENCHANT_SPECIAL:
				base = 5000;
				break;
			case ITEMENCHANT_RECHARGE:
				count = 0;
				break;
			}
			total += CumulateValue(base, count);
		}
	}
	if (Item[id].flags & ITEM_STACK) {
		limit = Item[id].charges.count * Item[id].charges.sides + Item[id].charges.bonus;
		if (limit > 0)
			total = player->inventory[slot].quantity * total / limit;
	}
	return total;
}

int GetEnchantItemPrice(int pc, int type, int mode)
{
	int id = gEnchantItem, n, level, base, count, limit, missing, skill;
	PC *player;
	ItemEnchantment *item;

	if (gEnchantItemSlot == -1)
		return 0;
	n = gEnchantItemSlot;
	player = &lpc[pc];
	item = &player->inventory[n].enchant;
	level = CountItemEnchants(player, id, n) + 1;
	base = 0;
	count = enchantCount[type] + 1;
	skill = mode == SHOPMODE_ENCHANT ? SKILL_ENCHANTS : SKILL_BLESSINGS;
	switch (type) {
	case ITEMENCHANT_ZAP: base = 200 * XSkillLevel(player, skill); count = 1; break;
	case ITEMENCHANT_FLAMESTRIKE: base = 300 * XSkillLevel(player, skill); count = 1; break;
	case ITEMENCHANT_ICEBALL: base = 400 * XSkillLevel(player, skill); count = 1; break;
	case ITEMENCHANT_PROFIRE:
	case ITEMENCHANT_PROICE:
	case ITEMENCHANT_PROMAGIC:
		base = 2500;
		if (Item[id].type == ITEMTYPE_ARMOR) {
			if (Item[id].subtype == ARMORTYPE_HELM)
				base = base * ACBodyPart[ARMORTYPE_HEAD] / 100;
			else
				base = base * ACBodyPart[Item[id].subtype] / 100;
		}
		count = enchantCount[ITEMENCHANT_PROFIRE] + enchantCount[ITEMENCHANT_PROICE] + enchantCount[ITEMENCHANT_PROMAGIC];
		++count;
		break;
	case ITEMENCHANT_HIT:
	case ITEMENCHANT_DAMAGE:
	case ITEMENCHANT_ARMOR: base = 1000; break;
	case ITEMENCHANT_TOUGHNESS: base = Item[id].price * level; break;
	case ITEMENCHANT_REGENERATE: base = 10000; break;
	case ITEMENCHANT_SPECIAL: base = 5000; break;
	case ITEMENCHANT_RECHARGE:
		if (Item[gEnchantItem].spell > 0) {
			limit = Item[gEnchantItem].charges.count * Item[gEnchantItem].charges.sides + Item[gEnchantItem].charges.bonus;
			if (limit < 1)
				limit = 1;
			missing = limit - lpc[pc].inventory[gEnchantItemSlot].quantity;
			if (missing < 0)
				missing = 0;
			base = missing * Item[id].price / limit;
		} else if (item->spell > 0) {
			switch (item->spell) {
			case SPELL_ZAP: base = 200; break;
			case SPELL_FLAMESTRIKE: base = 300; break;
			case SPELL_ICEBALL: base = 400; break;
			}
			limit = XSkillLevel(&lpc[pc], skill);
			if (limit < 1)
				limit = 1;
			missing = limit - lpc[pc].inventory[gEnchantItemSlot].quantity;
			if (missing < 0)
				missing = 0;
			base *= missing;
		}
		count = 1;
		break;
	}
	n = CumulatePrice(base, count);
	if (Item[gEnchantItem].flags & ITEM_STACK) {
		limit = Item[gEnchantItem].charges.count * Item[gEnchantItem].charges.sides + Item[gEnchantItem].charges.bonus;
		if (limit > 0)
			n = n * lpc[pc].inventory[gEnchantItemSlot].quantity / limit;
	}
	return n;
}

void EnchantItemText(int pc, int type, int update, int mode)
{
	char kind[80], name[80], text[256];
	int price;

	SmitItemName(pc, gEnchantItem, gEnchantItemSlot, name);
	UpperCaseName(name);
	price = GetEnchantItemPrice(pc, type, mode);
	kind[0] = 0;
	switch (mode) {
	case SHOPMODE_ENCHANT: strcpy(kind, tshopstr[19]); break;
	case SHOPMODE_BLESS: strcpy(kind, tshopstr[20]); break;
	}
	sprintf(text, tshopstr[21], name, itemenchantstr[type], kind, price);
	DisplayInfoBarLine(text, update);
}

void EnchantItem(int pc, int type, int mode)
{
	ItemEnchantment *item = &lpc[pc].inventory[gEnchantItemSlot].enchant;
	int skill = mode == SHOPMODE_ENCHANT ? SKILL_ENCHANTS : SKILL_BLESSINGS;
	int level = XSkillLevel(&lpc[pc], skill);
	int limit;

	switch (type) {
	case ITEMENCHANT_ZAP:
		item->spell = SPELL_ZAP;
		lpc[pc].inventory[gEnchantItemSlot].quantity = level;
		break;
	case ITEMENCHANT_FLAMESTRIKE:
		item->spell = SPELL_FLAMESTRIKE;
		lpc[pc].inventory[gEnchantItemSlot].quantity = level;
		break;
	case ITEMENCHANT_ICEBALL:
		item->spell = SPELL_ICEBALL;
		lpc[pc].inventory[gEnchantItemSlot].quantity = level;
		break;
	case ITEMENCHANT_PROFIRE:
		item->resist[RESIST_FIRE] += 20;
		if (item->resist[RESIST_FIRE] > MAX_ITEMRESIST)
			item->resist[RESIST_FIRE] = MAX_ITEMRESIST;
		break;
	case ITEMENCHANT_PROICE:
		item->resist[RESIST_COLD] += 20;
		if (item->resist[RESIST_COLD] > MAX_ITEMRESIST)
			item->resist[RESIST_COLD] = MAX_ITEMRESIST;
		break;
	case ITEMENCHANT_PROMAGIC:
		item->resist[RESIST_MAGIC] += 20;
		if (item->resist[RESIST_MAGIC] > MAX_ITEMRESIST)
			item->resist[RESIST_MAGIC] = MAX_ITEMRESIST;
		break;
	case ITEMENCHANT_HIT:
		item->enchantLevel++;
		item->hitBonus++;
		break;
	case ITEMENCHANT_DAMAGE:
		item->damage.bonus++;
		item->damage.sides++;
		break;
	case ITEMENCHANT_TOUGHNESS:
		item->toughness += 20;
		if (item->toughness > MAX_ITEMTOUGHNESS)
			item->toughness = MAX_ITEMTOUGHNESS;
		break;
	case ITEMENCHANT_ARMOR:
		item->armor++;
		break;
	case ITEMENCHANT_REGENERATE:
		item->regen++;
		break;
	case ITEMENCHANT_RECHARGE:
		if (Item[gEnchantItem].spell > 0) {
			limit = Item[gEnchantItem].charges.count * Item[gEnchantItem].charges.sides + Item[gEnchantItem].charges.bonus;
			if (limit > lpc[pc].inventory[gEnchantItemSlot].quantity)
				lpc[pc].inventory[gEnchantItemSlot].quantity = limit;
		} else if (item->spell > 0 && level > lpc[pc].inventory[gEnchantItemSlot].quantity) {
			lpc[pc].inventory[gEnchantItemSlot].quantity = level;
		}
		break;
	}
	lpc[pc].inventory[gEnchantItemSlot].flags |= INV_IDENTIFIED | INV_ENCHANTED;
}

int BlessEnchantItem(int pc, int type, int mode)
{
	int price = GetEnchantItemPrice(pc, type, mode);

	if (price > lpc[pc].gold) {
		GMProcessButton(pc, GMBUTT_NOGOLD);
		return 0;
	}
	TakePCGold(&lpc[pc], -1, price);
	EnchantItem(pc, type, mode);
	return 1;
}

void BuyEnchantText(int update)
{
	char name[80], text[256];

	strcpy(name, lpc[gConPC].name);
	UpperCaseName(name);
	text[0] = 0;
	if (!gShopButtN)
		sprintf(text, tshopstr[22], name);
	else
		sprintf(text, tshopstr[23], name, lpc[gConPC].gold);
	if (text[0])
		DisplayInfoBarLine(text, update);
}

int SetMAGEENCHANTITEMButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(2, SHOPOP_ENCHANT, bopstr[66], 3, 252, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[67], 67, 252, field);
	field = SetSHOPOPField(6, SHOPOP_POOLGOLD, bopstr[74], 35, 286, field);
	field = SetSHOPOPField(7, SHOPOP_DONE, bopstr[68], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void MAGEENCHANTITEMReq(int refresh, int page)
{
	Point at;
	int field;

	gMyClipL = WORLDVIEW_X;
	gMyClipR = WORLDVIEW_RIGHT;
	gMyClipT = 0;
	gMyClipB = WORLDVIEW_BOTTOM;
	at.x = WORLDVIEW_X;
	at.y = WORLDVIEW_Y;
	D6_Bitmap_Draw16(gShopBack, gCanvas, at);
	DrawAnim();
	DrawTextLip();
	nMouseFields = 0;
	ClearOps();
	field = PCTownUpdate(gConPC, 0);
	GetItemEnchantFlags(gConPC, gEnchantItem, gEnchantItemSlot, SHOPMODE_ENCHANT);
	field = NewENCHANTREQ(field, gEnchantItem, page);
	field = SetMAGEENCHANTITEMButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6MAGEENCHANTItem(void)
{
	int field, context, done, op, info, over, last, dirty, page, selected;
	char text[256];

	InitShopOp();
	page = 0;
	gShopOpGlow[2] = 1;
	last = 0;
	MAGEENCHANTITEMReq(1, page);
	gJumpModule = -1;
	gJumpTime = 0;
	context = 0;
	info = 1;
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
		dirty = AnimCheck();
		if (dirty || g_CardFlag)
			MAGEENCHANTITEMReq(0, page);
		GMUpdate();
		field = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (CheckBlockInput(field)) {
			field = 0;
			gProcButtons = 0;
		}
		if (gJumpModule == -1)
			context = 0;
		if (gJumpModule != -1) {
			if (gJumpTime > g_frameMS) {
				if (SB_Tag.field)
					gTagFlag = 1;
				gJumpTime -= g_frameMS;
			} else {
				if (SB_Tag.field)
					SB_FreeTag();
				switch (gJumpModule) {
				case SHOPOP_DONE: done = 1; break;
				}
				context = 0;
				gJumpModule = -1;
				gJumpTime = 0;
				last = 0;
			}
		} else if (field) {
			if (BUTT_FIELD(field, gPartyButtI, gPartyButtN)) {
				if (field > 0)
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
				else if (gProcButtons & PROCBUTT_RIGHT) {
					gProcButtons &= ~PROCBUTT_RIGHT;
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
				}
			} else if (BUTT_FIELD(field, gPCNextButtI, gPCNextButtN)) {
				if (field > 0)
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
			} else if (BUTT_FIELD(field, gShopButtI, gShopButtN)) {
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					op = buttVal[field];
					if (BlessEnchantItem(gConPC, itemEnchantType[op], SHOPMODE_ENCHANT)) {
						PressITEMREQButt(gEnchantItem, field);
						strcpy(text, tshopstr[24]);
						GetEnchantItemName(&lpc[gConPC], text, &lpc[gConPC].inventory[gEnchantItemSlot]);
					}
					MAGEENCHANTITEMReq(0, page);
					last = 0;
					if (itemEnchantN <= 0 || ICanEnchant(gConPC, gEnchantItem, gEnchantItemSlot, SHOPMODE_ENCHANT) <= 0) {
						gJumpModule = SHOPOP_DONE;
						gJumpTime = 200;
					}
					dirty = 1;
				} else {
					field = abs(field) - 1;
					over = buttVal[field];
					if (last != field + 1)
						EnchantItemText(gConPC, itemEnchantType[over], 1, SHOPMODE_ENCHANT);
					info = 1;
					last = field + 1;
				}
			} else if (BUTT_FIELD(field, gArrowButtI, gArrowButtN)) {
				if (field > 0) {
					field = abs(field) - 1;
					if (buttVal[field]) {
						if (page < (itemEnchantN - 1) / MAX_SHOPROW) {
							page++;
							PressARROWButt(gArrowButt[ARROWBUTT_RIGHT][BUTT_UP], gArrowButt[ARROWBUTT_RIGHT][BUTT_DOWN], field);
							MAGEENCHANTITEMReq(0, page);
							dirty = 1;
						}
					} else if (page > 0) {
						page--;
						PressARROWButt(gArrowButt[ARROWBUTT_LEFT][BUTT_UP], gArrowButt[ARROWBUTT_LEFT][BUTT_DOWN], field);
						MAGEENCHANTITEMReq(0, page);
						dirty = 1;
					}
				} else
					last = abs(field);
			} else if (BUTT_FIELD(field, gShopOpButtI, gShopOpButtN)) {
				gTagFlag = 1;
				if (abs(field) != SB_Tag.field)
					ShopTag(abs(field) - 1, buttVal[abs(field) - 1]);
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					selected = buttVal[field];
					op = gShopOpVal[selected];
					if (op != SHOPOP_REVIEW && op != SHOPOP_POOLGOLD)
						ClearShopOpGlow();
					gShopOpGlow[selected] = 1;
					gShopOpPress[selected] = 200;
					UpdateShopBalls(gShopOpButtI, gShopOpButtN, 1);
					SB_DrawTag(1);
					UpdateRefList();
					SB_EraseTag(0);
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					switch (op) {
					case SHOPOP_REVIEW:
						if (SB_Tag.field)
							SB_FreeTag();
						ClearInfoBarLine(1);
						PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
						gShopOpGlow[selected] = 0;
						DrawMain();
						MAGEENCHANTITEMReq(0, page);
						gNewInfoReady = dirty = 1;
						break;
					case SHOPOP_POOLGOLD:
						PoolPCGold(&lpc[gConPC], -1);
						gShopOpGlow[selected] = 0;
						break;
					case SHOPOP_DONE: gJumpModule = op; gJumpTime = 200; break;
					}
					last = 0;
				} else {
					field = abs(field) - 1;
					over = buttVal[field];
					op = gShopOpVal[over];
					switch (op) {
					case SHOPOP_REVIEW:
						if (last != field + 1) {
							strcpy(text, tshopstr[112]);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_POOLGOLD:
						if (last != field + 1) {
							sprintf(text, tshopstr[111], lpc[gConPC].name);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_DONE:
						if (last != field + 1) {
							strcpy(text, tshopstr[151]);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					}
					last = field + 1;
				}
			} else if (BUTT_FIELD(field, gLexiButtI, gLexiButtN)) {
				if (PCReply[gConPC].active)
					GMProcessReply(gConPC, field);
			} else if (BUTT_FIELD(field, gSkullButtI, gSkullButtN) && field > 0) {
				Shop2ScrollDialog(gConPC, MAGEENCHANTITEMReq, page);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				MAGEENCHANTITEMReq(0, page);
				dirty = 1;
			}
			last = 0;
		}
		if (PCReply[gConPC].active)
			GMDrawReplyWord(PCReply[gConPC].response, PCLexicon[gConPC].key, gConPC);
		else if (!context && info) {
			ClearInfoBarLine(1);
			BuyEnchantText(1);
			info = 0;
		}
		UpdateShopBalls(gShopOpButtI, gShopOpButtN, 0);
		if (SB_Tag.field) {
			if (!gTagFlag)
				SB_FreeTag();
			else
				SB_DrawTag(1);
		}
		UpdateRefList();
		CheckDialogQueue();
		CheckSFXQueue();
		CheckShopMsgQueue();
		DisplayDialogText(gNewInfoReady);
		LexiRefresh();
		if (dirty)
			Screen_Update();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!done);
	g_CardOrderFlag = 1;
	if (SB_Tag.field)
		SB_FreeTag();
	ClearInfoBarLine(1);
	InitShopOp();
}

int SetMAGEBUYSELLButtons(int field, int mode)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	switch (mode) {
	case SHOPMODE_BUY:
		field = SetSHOPOPField(0, SHOPOP_BUY, bopstr[69], 7, 208, field);
		break;
	case SHOPMODE_SELL:
		field = SetSHOPOPField(1, SHOPOP_SELL, bopstr[70], 52, 208, field);
		break;
	case SHOPMODE_ENCHANT:
		field = SetSHOPOPField(2, SHOPOP_ENCHANT, bopstr[71], 3, 252, field);
		break;
	case SHOPMODE_IDENTIFY:
		field = SetSHOPOPField(3, SHOPOP_IDENTIFY, bopstr[72], 35, 252, field);
		break;
	}
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[73], 67, 252, field);
	field = SetSHOPOPField(6, SHOPOP_POOLGOLD, bopstr[74], 35, 286, field);
	field = SetSHOPOPField(7, SHOPOP_DONE, bopstr[75], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void BuySellMageReq(int view, int refresh, int page)
{
	Point at;
	int field;

	gMyClipL = WORLDVIEW_X;
	gMyClipR = WORLDVIEW_RIGHT;
	gMyClipT = 0;
	gMyClipB = WORLDVIEW_BOTTOM;
	at.x = WORLDVIEW_X;
	at.y = WORLDVIEW_Y;
	D6_Bitmap_Draw16(gShopBack, gCanvas, at);
	DrawAnim();
	DrawTextLip();
	nMouseFields = 0;
	ClearOps();
	field = PCTownUpdate(gConPC, 0);
	gShopButtI = field;
	gShopButtN = 0;
	field = NewITEMREQ(view, field, page);
	field = SetMAGEBUYSELLButtons(field, gSellFlag);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	DrawShopBoxDisplay();
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

int MageFetchPCInventory(int view)
{
	if (gSellFlag) {
		view = SHOPLIST_PC;
		switch (gSellFlag) {
		case SHOPMODE_SELL: ConvertPCInventoryToSmit(gConPC, view); break;
		case SHOPMODE_ENCHANT: ConvertPCENCHANTInventoryToSmit(gConPC, view); break;
		case SHOPMODE_IDENTIFY: ConvertPCIDInventoryToSmit(gConPC, view); break;
		}
	}
	return view;
}

void Deep6BuySellMage(int view, int mode)
{
	char text[256];
	int dirty, field, last, info, context, selected, op, party, page, row, pages, done, item, result, slot;

	InitShopOp();
	InitShopBoxDisplay();
	switch (mode) {
	case SHOPMODE_BUY: gShopOpGlow[0] = 1; break;
	case SHOPMODE_SELL: gShopOpGlow[1] = 1; break;
	case SHOPMODE_ENCHANT: gShopOpGlow[2] = 1; break;
	case SHOPMODE_IDENTIFY: gShopOpGlow[3] = 1; break;
	}
	gSellFlag = mode;
	view = MageFetchPCInventory(view);
	page = 0;
	BuySellMageReq(view, 1, page);
	gJumpModule = -1;
	gJumpTime = context = last = 0;
	info = 1;
	done = 0;
	BuySellText(gSellFlag, 1);
	gEnchantItemSlot = -1;
	gEnchantItem = 0;
	do {
		if (g_CardFlag) {
			g_CardOrderFlag = -1;
			Card_InitScene();
		}
		CheckW95Msg();
		CheckShopBoxDisplay();
		gTagFlag = 0;
		if (SB_Tag.field)
			SB_EraseTag(0);
		dirty = AnimCheck();
		if (dirty || g_CardFlag)
			BuySellMageReq(view, 0, page);
		GMUpdate();
		CheckPCNEXTFields();
		field = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (CheckBlockInput(field)) {
			gProcButtons = 0;
			field = 0;
		}
		if (gJumpModule == -1)
			context = 0;
		if (gJumpModule != -1) {
			if (gJumpTime > g_frameMS) {
				if (SB_Tag.field)
					gTagFlag = 1;
				gJumpTime -= g_frameMS;
			} else {
				if (SB_Tag.field)
					SB_FreeTag();
				switch (gJumpModule) {
				case SHOPOP_ENCHANTITEM:
					if (gEnchantItemSlot != -1 && gEnchantItem > 0) {
						Deep6MAGEENCHANTItem();
						gEnchantItemSlot = -1;
						gEnchantItem = 0;
					}
					pages = SmitNumPages(SHOPLIST_PC);
					gShopBoxRec.timer = 0;
					BuySellMageReq(view, 0, page);
					dirty = 1;
					if (page > pages && --page < 0)
						page = 0;
					break;
				case SHOPOP_DONE: done = 1; break;
				}
				context = 0;
				gJumpModule = -1;
				gJumpTime = 0;
				last = 0;
			}
		} else if (field) {
			if (BUTT_FIELD(field, gPartyButtI, gPartyButtN)) {
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					party = buttVal[field];
					Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
					if (gLocalI[party] != gConPC) {
						SwapLocalReplyLock(gConPC, gLocalI[party]);
						gConPC = gLocalI[party];
						GMGreet(gConPC);
						view = MageFetchPCInventory(view);
					}
					BuySellMageReq(view, 0, page);
					dirty = 1;
				} else {
					field = abs(field) - 1;
					party = buttVal[field];
					if (gProcButtons & PROCBUTT_RIGHT) {
						gProcButtons &= ~PROCBUTT_RIGHT;
						if (gLocalI[party] != gConPC) {
							Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
							SwapLocalReplyLock(gConPC, gLocalI[party]);
							gConPC = gLocalI[party];
							GMGreet(gConPC);
						}
						ClearInfoBarLine(1);
						PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
						DrawMain();
						view = MageFetchPCInventory(view);
						BuySellMageReq(view, 0, page);
						gNewInfoReady = dirty = 1;
					}
				}
				if (last != field + 1) {
					sprintf(text, tshopstr[110], lpc[gLocalI[party]].name);
					DisplayInfoBarLine(text, 1);
				}
				info = 1;
				last = field + 1;
			} else if (BUTT_FIELD(field, gPCNextButtI, gPCNextButtN)) {
				if (field > 0) {
					Audio__WavePlay(sfxHandle[SFX_PCNEXT], 0);
					field = abs(field) - 1;
					selected = buttVal[field];
					gPCNextPress[selected] = 200;
					UpdatePCPREVNEXT(selected, buttX[field], buttY[field], 1);
					selected = selected ? LPCSTATUSNextButton(gConPC) :
					                      LPCSTATUSPrevButton(gConPC);
					if (selected != gConPC) {
						SwapLocalReplyLock(gConPC, selected);
						gConPC = selected;
						GMGreet(selected);
						view = MageFetchPCInventory(view);
					}
					BuySellMageReq(view, 0, page);
					dirty = info = 1;
				}
			} else if (BUTT_FIELD(field, gShopButtI, gShopButtN)) {
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					selected = buttVal[field];
					switch (gSellFlag) {
					case SHOPMODE_BUY:
						item = gSmitInfo[view][selected].item;
						slot = -1;
						result = BuyItem(view, gConPC, selected);
						pages = SmitNumPages(view);
						break;
					case SHOPMODE_SELL:
						item = gSmitInfo[SHOPLIST_PC][selected].item;
						slot = correspondingPCSlot[selected];
						result = SellItem(view, gConPC, selected);
						view = MageFetchPCInventory(view);
						pages = SmitNumPages(SHOPLIST_PC);
						break;
					case SHOPMODE_ENCHANT:
						item = gSmitInfo[SHOPLIST_PC][selected].item;
						slot = correspondingPCSlot[selected];
						if (slot != -1 && item > 0 && ICanEnchant(gConPC, item, slot, gSellFlag) > 0) {
							gEnchantItemSlot = slot;
							gEnchantItem = item;
							PressITEMREQButt(item, field);
							result = 0;
							gJumpModule = SHOPOP_ENCHANTITEM;
							gJumpTime = 200;
						}
						break;
					case SHOPMODE_IDENTIFY:
						item = gSmitInfo[SHOPLIST_PC][selected].item;
						slot = correspondingPCSlot[selected];
						result = IdentifyItem(view, gConPC, selected);
						pages = SmitNumPages(SHOPLIST_PC);
						break;
					}
					if (result) {
						PressITEMREQButt(item, field);
						if (page > pages && --page < 0)
							page = 0;
					}
					BuySellMageReq(view, 0, page);
					PCShopBoxDisplay(&lpc[gConPC], item, slot, gSellFlag);
					last = 0;
					gShopBoxRec.timer = SHOPBOX_TIME;
					ItemText(&lpc[gConPC], item, 1, slot);
					dirty = info = 1;
				} else {
					field = abs(field) - 1;
					row = buttVal[field];
					if (gSellFlag) {
						item = gSmitInfo[SHOPLIST_PC][row].item;
						slot = correspondingPCSlot[row];
					} else {
						item = gSmitInfo[view][row].item;
						slot = -1;
					}
					if (last != field + 1 || dirty) {
						PCShopBoxDisplay(&lpc[gConPC], item, slot, gSellFlag);
						gShopBoxRec.timer = SHOPBOX_TIME;
					}
					if (last != field + 1)
						ItemText(&lpc[gConPC], item, 1, slot);
					info = 1;
					last = field + 1;
				}
			} else if (BUTT_FIELD(field, gArrowButtI, gArrowButtN)) {
				if (field > 0) {
					field = abs(field) - 1;
					if (buttVal[field]) {
						if (gSellFlag)
							pages = SmitNumPages(SHOPLIST_PC);
						else
							pages = SmitNumPages(view);
						if (page < pages) {
							page++;
							PressARROWButt(gArrowButt[ARROWBUTT_RIGHT][BUTT_UP], gArrowButt[ARROWBUTT_RIGHT][BUTT_DOWN], field);
							BuySellMageReq(view, 0, page);
							dirty = 1;
						}
					} else if (page > 0) {
						page--;
						PressARROWButt(gArrowButt[ARROWBUTT_LEFT][BUTT_UP], gArrowButt[ARROWBUTT_LEFT][BUTT_DOWN], field);
						BuySellMageReq(view, 0, page);
						dirty = 1;
					}
				} else
					last = abs(field);
			} else if (BUTT_FIELD(field, gShopOpButtI, gShopOpButtN)) {
				gTagFlag = 1;
				if (abs(field) != SB_Tag.field)
					ShopTag(abs(field) - 1, buttVal[abs(field) - 1]);
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					selected = buttVal[field];
					op = gShopOpVal[selected];
					if (op != SHOPOP_REVIEW && op != SHOPOP_POOLGOLD)
						ClearShopOpGlow();
					gShopOpGlow[selected] = 1;
					gShopOpPress[selected] = 200;
					UpdateShopBalls(gShopOpButtI, gShopOpButtN, 1);
					SB_DrawTag(1);
					UpdateRefList();
					SB_EraseTag(0);
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					switch (op) {
					case SHOPOP_REVIEW:
						if (SB_Tag.field)
							SB_FreeTag();
						ClearInfoBarLine(1);
						PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
						gShopOpGlow[selected] = 0;
						DrawMain();
						dirty = 1;
						view = MageFetchPCInventory(view);
						BuySellMageReq(view, 0, page);
						gNewInfoReady = 1;
						break;
					case SHOPOP_POOLGOLD:
						PoolPCGold(&lpc[gConPC], -1);
						gShopOpGlow[selected] = 0;
						break;
					case SHOPOP_DONE:
						gJumpModule = op;
						gJumpTime = 200;
						break;
					}
					last = 0;
				} else {
					field = abs(field) - 1;
					selected = buttVal[field];
					op = gShopOpVal[selected];
					switch (op) {
					case SHOPOP_BUY:
						if (last != field + 1)
							BuyText(gConPC, 1);
						info = 1;
						break;
					case SHOPOP_SELL:
						if (last != field + 1)
							SellText(gConPC, 1);
						info = 1;
						break;
					case SHOPOP_REPAIR:
						if (last != field + 1)
							RepairText(gConPC, 1);
						info = 1;
						break;
					case SHOPOP_IDENTIFY:
						if (last != field + 1)
							IdentifyText(gConPC, 1);
						info = 1;
						break;
					case SHOPOP_REVIEW:
						if (last != field + 1) {
							strcpy(text, tshopstr[112]);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_POOLGOLD:
						if (last != field + 1) {
							sprintf(text, tshopstr[111], lpc[gConPC].name);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_DONE:
						if (last != field + 1) {
							strcpy(text, tshopstr[137]);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					}
					last = field + 1;
				}
			} else if (BUTT_FIELD(field, gLexiButtI, gLexiButtN)) {
				if (PCReply[gConPC].active)
					GMProcessReply(gConPC, field);
			} else if (BUTT_FIELD(field, gSkullButtI, gSkullButtN) && field > 0) {
				Shop3ScrollDialog(gConPC, BuySellMageReq, page, view);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				BuySellMageReq(view, 0, page);
				dirty = 1;
			}
			last = 0;
		}
		if (PCReply[gConPC].active)
			GMDrawReplyWord(PCReply[gConPC].response, PCLexicon[gConPC].key, gConPC);
		else if (!context && info) {
			ClearInfoBarLine(1);
			BuySellText(gSellFlag, 1);
			info = 0;
		}
		UpdateShopBalls(gShopOpButtI, gShopOpButtN, 0);
		if (SB_Tag.field) {
			if (!gTagFlag)
				SB_FreeTag();
			else
				SB_DrawTag(1);
		}
		UpdateRefList();
		CheckDialogQueue();
		CheckSFXQueue();
		CheckShopMsgQueue();
		DisplayDialogText(gNewInfoReady);
		LexiRefresh();
		if (dirty)
			Screen_Update();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!done);
	g_CardOrderFlag = 1;
	if (SB_Tag.field)
		SB_FreeTag();
	ClearInfoBarLine(1);
	InitShopOp();
}

void LoadMAGEButtons(void)
{
	gShopBall[0][BALL_UP] = Bmp16_MaskLoadFromBMP("ICLBUYU.BMP", BMP_COLORKEY);
	gShopBall[0][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICLBUYO.BMP", BMP_COLORKEY);
	gShopBall[0][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICLBUYD.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_UP] = Bmp16_MaskLoadFromBMP("ICLSELLU.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICLSELLO.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICLSELLD.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_UP] = Bmp16_MaskLoadFromBMP("ICENCHNU.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICENCHNO.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICENCHND.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_UP] = Bmp16_MaskLoadFromBMP("ICIDENTU.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICIDENTO.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICIDENTD.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_UP] = Bmp16_MaskLoadFromBMP("ICPCINVU.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICPCINVO.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICPCINVD.BMP", BMP_COLORKEY);
	gShopBall[5][BALL_UP] = Bmp16_MaskLoadFromBMP("ICGUILDU.BMP", BMP_COLORKEY);
	gShopBall[5][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICGUILDO.BMP", BMP_COLORKEY);
	gShopBall[5][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICGUILDD.BMP", BMP_COLORKEY);
	gShopBall[6][BALL_UP] = Bmp16_MaskLoadFromBMP("ICPOOLU.BMP", BMP_COLORKEY);
	gShopBall[6][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICPOOLO.BMP", BMP_COLORKEY);
	gShopBall[6][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICPOOLD.BMP", BMP_COLORKEY);
	gShopBall[7][BALL_UP] = Bmp16_MaskLoadFromBMP("ICEXITU.BMP", BMP_COLORKEY);
	gShopBall[7][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICEXITO.BMP", BMP_COLORKEY);
	gShopBall[7][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICEXITD.BMP", BMP_COLORKEY);
}

void DoneMAGEButtons(void)
{
	int i, j;

	for (i = 0; i < SHOPBALL_NUMOF; i++) {
		for (j = 0; j < NUM_BALLSTATES; j++) {
			if (gShopBall[i][j])
				Bitmap_Free(gShopBall[i][j]);
			gShopBall[i][j] = NULL;
		}
	}
}

void InitMage(void)
{
	InitI99Icons();
	gShopBack = Bmp16_LoadFromBMP("SHOPMAGI.BMP");
	InitDialogWindow();
	LoadAnim(KEEPER_MAGE01 + gTownNumber);
	SetAnimSeq(SKSEQ_TALKA + Random(3));
	gMyClipL = WORLDVIEW_X;
	gMyClipR = WORLDVIEW_RIGHT;
	gMyClipT = 0;
	gMyClipB = WORLDVIEW_BOTTOM;
	DrawBmp16(gShopBack, WORLDVIEW_X, WORLDVIEW_Y);
	DrawAnim();
	WipeUp(gWipeX, gWipeY, 18, 18);
	gMyClipL = 0;
	gMyClipR = SCREEN_WIDTH;
	gMyClipT = 0;
	gMyClipB = SCREEN_HEIGHT;
	gInvReqBack = Bmp16_LoadFromBMP("SHOPINV0.BMP");
	gInv7Slot = Bmp16_LoadFromBMP("SHOP7SLOT.BMP");
	gArrowButt[ARROWBUTT_LEFT][BUTT_UP] = Bmp16_LoadFromBMP("SLEFTUP.BMP");
	gArrowButt[ARROWBUTT_LEFT][BUTT_DOWN] = Bmp16_LoadFromBMP("SLEFTDN.BMP");
	gArrowButt[ARROWBUTT_RIGHT][BUTT_UP] = Bmp16_LoadFromBMP("SRIGHTUP.BMP");
	gArrowButt[ARROWBUTT_RIGHT][BUTT_DOWN] = Bmp16_LoadFromBMP("SRIGHTDN.BMP");
	LoadMAGEButtons();
	LoadLPCJournals();
	LoadWorldGameData();
	Audio__WavePlay(sfxHandle[SFX_MAGICSHOPPE1], 0);
}

void DoneMage(void)
{
	int i;

	DoneI99Icons();
	DoneDialogWindow();
	FreeRoleIcons();
	CloseLPCJournals();
	for (i = 0; i < ARROWBUTT_NUMOF; i++) {
		Bitmap_Free(gArrowButt[i][BUTT_DOWN]);
		Bitmap_Free(gArrowButt[i][BUTT_UP]);
	}
	Bitmap_Free(gInv7Slot);
	Bitmap_Free(gInvReqBack);
	FreeAnim();
	DoneMAGEButtons();
	Bitmap_Free(gShopBack);
}

int MageGuildJoin(int pc)
{
	if (lpc[pc].gold < GUILDJOIN_FEE) {
		GMProcessButton(pc, GMBUTT_NOGOLD);
		return 0;
	}
	TakePCGold(&lpc[pc], -1, GUILDJOIN_FEE);
	lpc[pc].membership[GUILD_WIZARD] = 1;
	return 1;
}

int MageGuildEligible(int pc)
{
	i16 role;

	if (lpc[pc].membership[GUILD_WIZARD] > 0)
		return 1;
	role = lpc[pc].role;
	return role == ROLE_WIZARD || role == ROLE_BARD || role == ROLE_SAMURAI || role == ROLE_WARLOCK ||
	    role == ROLE_ASSASSIN || role == ROLE_ZENMASTER || lpc[pc].roleProgress[ROLE_BARD] ||
	    lpc[pc].roleProgress[ROLE_SAMURAI] || lpc[pc].roleProgress[ROLE_WARLOCK] ||
	    lpc[pc].roleProgress[ROLE_ASSASSIN] || lpc[pc].roleProgress[ROLE_ZENMASTER];
}

void MageGuildText(int pc, int update)
{
	char name[80], text[256];
	int rank;

	strcpy(name, lpc[pc].name);
	UpperCaseName(name);
	rank = lpc[pc].membership[GUILD_WIZARD];
	text[0] = 0;
	if (rank > 0)
		sprintf(text, tshopstr[25], name, rank);
	else if (rank < 0)
		sprintf(text, tshopstr[26], name);
	else if (MageGuildEligible(pc))
		sprintf(text, tshopstr[27], name, GUILDJOIN_FEE);
	else
		sprintf(text, tshopstr[28], name);
	if (text[0])
		DisplayInfoBarLine(text, update);
}

void EnchantText(int pc, int update)
{
	long i;
	int id, count;
	PC *player;
	char name[80], text[256];

	strcpy(name, lpc[pc].name);
	UpperCaseName(name);

	count = 0;
	player = &lpc[pc];
	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		id = player->inventory[i].id;
		if (!id ||
		    (Item[id].flags & ITEM_NOENCHANT) ||
		    !Item[id].enchantMask)
			continue;
		if (Item[id].type == ITEMTYPE_WEAPON || Item[id].type == ITEMTYPE_ARMOR ||
		    Item[id].type == ITEMTYPE_AMMO || Item[id].type == ITEMTYPE_SHIELD || Item[id].type == ITEMTYPE_JEWELRY)
			count++;
	}
	for (i = 0; i < PACK_NUMOF; i++) {
		id = player->inventory[i].id;
		if (!id || Item[id].type == ITEMTYPE_STORAGE ||
		    (Item[id].flags & ITEM_NOENCHANT) ||
		    !Item[id].enchantMask)
			continue;
		if (Item[id].type == ITEMTYPE_WEAPON || Item[id].type == ITEMTYPE_ARMOR ||
		    Item[id].type == ITEMTYPE_AMMO || Item[id].type == ITEMTYPE_SHIELD || Item[id].type == ITEMTYPE_JEWELRY)
			count++;
	}

	if (!count)
		sprintf(text, tshopstr[29], name);
	else if (count > 1)
		sprintf(text, tshopstr[31], name, count);
	else
		sprintf(text, tshopstr[30], name, count);
	DisplayInfoBarLine(text, update);
}

int SetMAGEButtons(int field)
{
	int label;

	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(0, SHOPOP_BUY, bopstr[76], 7, 208, field);
	field = SetSHOPOPField(1, SHOPOP_SELL, bopstr[77], 52, 208, field);
	field = SetSHOPOPField(2, SHOPOP_ENCHANT, bopstr[78], 3, 252, field);
	field = SetSHOPOPField(3, SHOPOP_IDENTIFY, bopstr[79], 35, 252, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[80], 67, 252, field);
	label = 176;
	if (lpc[gConPC].membership[GUILD_WIZARD] > 0)
		label = 175;
	else if (MageGuildEligible(gConPC))
		label = 81;
	field = SetSHOPOPField(5, SHOPOP_GUILD, bopstr[label], 3, 286, field);
	field = SetSHOPOPField(6, SHOPOP_POOLGOLD, bopstr[82], 35, 286, field);
	field = SetSHOPOPField(7, SHOPOP_EXIT, bopstr[83], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void MageReq(int refresh)
{
	Point at;
	int field;

	gMyClipL = WORLDVIEW_X;
	gMyClipR = WORLDVIEW_RIGHT;
	gMyClipT = 0;
	gMyClipB = WORLDVIEW_BOTTOM;
	at.x = WORLDVIEW_X;
	at.y = WORLDVIEW_Y;
	D6_Bitmap_Draw16(gShopBack, gCanvas, at);
	DrawAnim();
	DrawTextLip();
	nMouseFields = 0;
	ClearOps();
	field = PCTownUpdate(gConPC, 0);
	field = SetMAGEButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6Mage(void)
{
	char text[256];
	int dirty, field, last, info, context, selected, op;

	Card_SetTimerThread(CARDTIMER_START);
	UseMousePointer(mousePtr[MPTR_HOURGLASS]);
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	gEnchantItemSlot = -1;
	gEnchantItem = 0;
	gMageNum = gTownNumber;
	InitShopOp();
	InitMage();
	gBlockInput = 500;
	GMInitSpoke();
	GMInitGM(gMageGM[gTownNumber]);
	LoadMageInventory(gMageNum);
	UseMousePointer(mousePtr[MPTR_POINT]);
	GMGreet(gConPC);
	MageReq(1);
	Card_SetTimerThread(CARDTIMER_STOP);
	gJumpModule = -1;
	gJumpTime = context = 0;
	last = 0;
	info = 1;
	while (gGameState == GS_MAGE) {
		if (g_CardFlag) {
			g_CardOrderFlag = -1;
			Card_InitScene();
		}
		CheckW95Msg();
		gTagFlag = 0;
		if (SB_Tag.field)
			SB_EraseTag(0);
		dirty = AnimCheck();
		if (dirty || g_CardFlag)
			MageReq(0);
		GMUpdate();
		CheckPCNEXTFields();
		field = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (CheckBlockInput(field)) {
			field = 0;
			gProcButtons = 0;
		}
		if (gJumpModule == -1)
			context = 0;
		if (gJumpModule != -1) {
			if (gJumpTime > g_frameMS) {
				if (SB_Tag.field)
					gTagFlag = 1;
				gJumpTime -= g_frameMS;
			} else {
				if (SB_Tag.field)
					SB_FreeTag();
				switch (gJumpModule) {
				case SHOPOP_BUY: Deep6BuySellMage(gMageNum, SHOPMODE_BUY); break;
				case SHOPOP_SELL: Deep6BuySellMage(gMageNum, SHOPMODE_SELL); break;
				case SHOPOP_ENCHANT: Deep6BuySellMage(gMageNum, SHOPMODE_ENCHANT); break;
				case SHOPOP_IDENTIFY: Deep6BuySellMage(gMageNum, SHOPMODE_IDENTIFY); break;
				case SHOPOP_GUILD: Deep6MAGEGUILD(); break;
				}
				context = 0;
				last = 0;
				gJumpModule = -1;
				gJumpTime = 0;
				MageReq(1);
			}
		} else if (field) {
			if (BUTT_FIELD(field, gPartyButtI, gPartyButtN)) {
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					selected = buttVal[field];
					Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
					if (gLocalI[selected] != gConPC) {
						SwapLocalReplyLock(gConPC, gLocalI[selected]);
						gConPC = gLocalI[selected];
						GMGreet(gConPC);
					}
					MageReq(0);
					dirty = 1;
				} else {
					field = abs(field) - 1;
					selected = buttVal[field];
					if (gProcButtons & PROCBUTT_RIGHT) {
						gProcButtons &= ~PROCBUTT_RIGHT;
						if (gLocalI[selected] != gConPC) {
							Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
							SwapLocalReplyLock(gConPC, gLocalI[selected]);
							gConPC = gLocalI[selected];
							GMGreet(gConPC);
						}
						ClearInfoBarLine(1);
						PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
						DrawMain();
						MageReq(0);
						gNewInfoReady = dirty = 1;
					}
				}
				if (last != field + 1) {
					sprintf(text, tshopstr[110], lpc[gLocalI[selected]].name);
					DisplayInfoBarLine(text, 1);
				}
				info = 1;
				last = field + 1;
			} else if (BUTT_FIELD(field, gPCNextButtI, gPCNextButtN)) {
				if (field > 0) {
					Audio__WavePlay(sfxHandle[SFX_PCNEXT], 0);
					field = abs(field) - 1;
					selected = buttVal[field];
					gPCNextPress[selected] = 200;
					UpdatePCPREVNEXT(selected, buttX[field], buttY[field], 1);
					selected = selected ? LPCSTATUSNextButton(gConPC) : LPCSTATUSPrevButton(gConPC);
					if (selected != gConPC) {
						SwapLocalReplyLock(gConPC, selected);
						gConPC = selected;
						GMGreet(selected);
					}
					MageReq(0);
					dirty = info = 1;
				}
			} else if (BUTT_FIELD(field, gShopOpButtI, gShopOpButtN)) {
				gTagFlag = 1;
				if (abs(field) != SB_Tag.field)
					ShopTag(abs(field) - 1, buttVal[abs(field) - 1]);
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					selected = buttVal[field];
					op = gShopOpVal[selected];
					if (op != SHOPOP_REVIEW && op != SHOPOP_POOLGOLD)
						ClearShopOpGlow();
					if (op == SHOPOP_GUILD && !MageGuildEligible(gConPC))
						Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
					else {
						gShopOpGlow[selected] = 1;
						gShopOpPress[selected] = 200;
						UpdateShopBalls(gShopOpButtI, gShopOpButtN, 1);
						SB_DrawTag(1);
						UpdateRefList();
						SB_EraseTag(0);
						Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					}
					switch (op) {
					case SHOPOP_BUY:
						GMProcessButton(gConPC, 0);
						gJumpModule = SHOPOP_BUY;
						gJumpTime = 200;
						break;
					case SHOPOP_SELL:
						GMProcessButton(gConPC, 1);
						gJumpModule = SHOPOP_SELL;
						gJumpTime = 200;
						break;
					case SHOPOP_ENCHANT:
						GMProcessButton(gConPC, 2);
						gJumpModule = SHOPOP_ENCHANT;
						gJumpTime = 200;
						break;
					case SHOPOP_IDENTIFY:
						GMProcessButton(gConPC, 3);
						gJumpModule = SHOPOP_IDENTIFY;
						gJumpTime = 200;
						break;
					case SHOPOP_GUILD:
						if (MageGuildEligible(gConPC)) {
							if (!lpc[gConPC].membership[GUILD_WIZARD] && !MageGuildJoin(gConPC))
								GMProcessButton(gConPC, GMBUTT_NOGOLD);
							if (lpc[gConPC].membership[GUILD_WIZARD] > 0) {
								GMProcessButton(gConPC, 4);
								gJumpModule = SHOPOP_GUILD;
								gJumpTime = 200;
							}
						}
						break;
					case SHOPOP_REVIEW:
						if (SB_Tag.field)
							SB_FreeTag();
						ClearInfoBarLine(1);
						PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
						gShopOpGlow[selected] = 0;
						DrawMain();
						MageReq(0);
						gNewInfoReady = dirty = 1;
						break;
					case SHOPOP_POOLGOLD:
						PoolPCGold(&lpc[gConPC], -1);
						gShopOpGlow[selected] = 0;
						break;
					case SHOPOP_EXIT: GMProcessButton(gConPC, 5); break;
					}
					last = 0;
				} else {
					field = abs(field) - 1;
					selected = buttVal[field];
					op = gShopOpVal[selected];
					switch (op) {
					case SHOPOP_BUY:
						if (last != field + 1)
							BuyText(gConPC, 1);
						info = 1;
						break;
					case SHOPOP_SELL:
						if (last != field + 1)
							SellText(gConPC, 1);
						info = 1;
						break;
					case SHOPOP_ENCHANT:
						if (last != field + 1)
							EnchantText(gConPC, 1);
						info = 1;
						break;
					case SHOPOP_IDENTIFY:
						if (last != field + 1)
							IdentifyText(gConPC, 1);
						info = 1;
						break;
					case SHOPOP_GUILD:
						if (last != field + 1)
							MageGuildText(gConPC, 1);
						info = 1;
						break;
					case SHOPOP_REVIEW:
						if (last != field + 1) {
							strcpy(text, tshopstr[112]);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_POOLGOLD:
						if (last != field + 1) {
							sprintf(text, tshopstr[111], lpc[gConPC].name);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_EXIT:
						if (last != field + 1) {
							strcpy(text, tshopstr[113]);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					}
					last = field + 1;
				}
			} else if (BUTT_FIELD(field, gLexiButtI, gLexiButtN)) {
				if (PCReply[gConPC].active)
					GMProcessReply(gConPC, field);
			} else if (BUTT_FIELD(field, gSkullButtI, gSkullButtN) && field > 0) {
				ShopScrollDialog(gConPC, MageReq);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				MageReq(0);
				dirty = 1;
			}
			last = 0;
		}
		if (PCReply[gConPC].active)
			GMDrawReplyWord(PCReply[gConPC].response, PCLexicon[gConPC].key, gConPC);
		else if (!context && info) {
			ClearInfoBarLine(1);
			sprintf(text, tshopstr[114], lpc[gConPC].name, lpc[gConPC].gold);
			DisplayInfoBarLine(text, 1);
			info = 0;
		}
		UpdateShopBalls(gShopOpButtI, gShopOpButtN, 0);
		if (SB_Tag.field) {
			if (!gTagFlag)
				SB_FreeTag();
			else
				SB_DrawTag(1);
		}
		UpdateRefList();
		CheckDialogQueue();
		CheckSFXQueue();
		CheckShopMsgQueue();
		DisplayDialogText(gNewInfoReady);
		LexiRefresh();
		if (dirty)
			Screen_Update();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	g_CardOrderFlag = 1;
	if (SB_Tag.field)
		SB_FreeTag();
	ClearInfoBarLine(1);
	SaveMageInventory(gMageNum);
	GMDoneGM();
	DoneGM();
	DoneMage();
}

void MakeMageInventoryFileName(char *filename, int town)
{
	sprintf(filename, "D6MAGE%02d.DAT", town);
}

void LoadMageInventory(int town)
{
	FILE *file;
	int i;
	unsigned checksum;

	CreateMageInventory(town);
	for (i = 0; i < MAX_SHOPITEM; i++)
		gSmitIDENTIFY[town][i] = -1;
	MakeMageInventoryFileName(mageInvFilNam, town);
	file = fopen(mageInvFilNam, "rb");
	if (!file) {
		SaveMageInventory(town);
		file = fopen(mageInvFilNam, "rb");
	}
	if (!file) {
		sprintf(zStr, "TOWNMAGE: Error opening input file %s", mageInvFilNam);
		D6Err(zStr);
		return;
	}
	if (fread(gSmitInfo[town], sizeof(gSmitInfo[town]), 1, file) != 1) {
		sprintf(zStr, "TOWNMAGE: Error reading file %s", mageInvFilNam);
		D6Err(zStr);
		return;
	}
	if (fread(&checksum, sizeof(checksum), 1, file) != 1) {
		sprintf(zStr, "TOWNMAGE: Error reading file %s checksum", mageInvFilNam);
		D6Err(zStr);
		return;
	}
	if (CheckSum(gSmitInfo[town], sizeof(gSmitInfo[town])) != checksum) {
		sprintf(zStr, "TOWNMAGE: Checksum Error in file %s", mageInvFilNam);
		D6Err(zStr);
		return;
	}
	fclose(file);
}

void SaveMageInventory(int town)
{
	FILE *file;
	unsigned checksum;

	MakeMageInventoryFileName(mageInvFilNam, town);
	file = fopen(mageInvFilNam, "wb");
	if (!file) {
		sprintf(zStr, "TOWNMAGE: Error opening output file %s", mageInvFilNam);
		D6Err(zStr);
		return;
	}
	if (fwrite(gSmitInfo[town], sizeof(gSmitInfo[town]), 1, file) != 1) {
		sprintf(zStr, "TOWNMAGE: Error writing file %s", mageInvFilNam);
		D6Err(zStr);
		return;
	}
	checksum = CheckSum(gSmitInfo[town], sizeof(gSmitInfo[town]));
	if (fwrite(&checksum, sizeof(checksum), 1, file) != 1) {
		sprintf(zStr, "TOWNMAGE: Error writing file %s checksum", mageInvFilNam);
		D6Err(zStr);
		return;
	}
	fclose(file);
}

void CreateMageInventory(int town)
{
	int i;

	memset(gSmitInfo[town], 0, sizeof(gSmitInfo[town]));
	for (i = 0; gMageInitInv[i].item > 0; i++) {
		gSmitInfo[town][i].item = gMageInitInv[i].item;
		gSmitInfo[town][i].quantity = gMageInitInv[i].quantity;
		gSmitIDENTIFY[town][i] = -1;
	}
}

int BasicEnchantOK(int id, int mode)
{
	int eligible;

	if (Item[id].flags & ITEM_NOENCHANT)
		return 0;
	if (!Item[id].enchantMask)
		return 0;
	eligible = 0;
	if (Item[id].type == ITEMTYPE_WEAPON || Item[id].type == ITEMTYPE_ARMOR ||
	    Item[id].type == ITEMTYPE_AMMO || Item[id].type == ITEMTYPE_SHIELD ||
	    Item[id].type == ITEMTYPE_JEWELRY)
		eligible = 1;
	if (mode == SHOPMODE_ENCHANT && (Item[id].type == ITEMTYPE_AMMO || Item[id].type == ITEMTYPE_SHIELD ||
	    (Item[id].type == ITEMTYPE_WEAPON && Item[id].subtype)))
		eligible = 0;
	return eligible;
}

void ConvertPCENCHANTInventoryToSmit(int pc, int view)
{
	int i, id, count;
	PC *player = &lpc[pc];

	memset(gSmitInfo[view], 0, sizeof(gSmitInfo[view]));
	memset(correspondingPCSlot, 0, sizeof(correspondingPCSlot));
	count = 0;
	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		id = player->inventory[i].id;
		if (!id || !(player->inventory[i].flags & INV_IDENTIFIED) || Item[id].type == ITEMTYPE_STORAGE)
			continue;
		if (count >= MAX_SHOPITEM)
			return;
		if (!BasicEnchantOK(id, gSellFlag))
			continue;
		gSmitInfo[view][count].item = id;
		gSmitInfo[view][count].quantity = 1;
		gSmitIDENTIFY[view][count] = i;
		correspondingPCSlot[count] = i;
		count++;
	}
	for (i = 0; i < PACK_NUMOF; i++) {
		id = player->inventory[i].id;
		if (!id || !(player->inventory[i].flags & INV_IDENTIFIED) || Item[id].type == ITEMTYPE_STORAGE)
			continue;
		if (count >= MAX_SHOPITEM)
			return;
		if (Item[id].type == ITEMTYPE_GOLD || (Item[id].flags & ITEM_QUEST) || (Item[id].flags & ITEM_NOSELL) ||
		    (player->inventory[i].flags & INV_EQUIPPED))
			;
		if (!BasicEnchantOK(id, gSellFlag))
			continue;
		gSmitInfo[view][count].item = id;
		gSmitInfo[view][count].quantity = 1;
		gSmitIDENTIFY[view][count] = i;
		correspondingPCSlot[count] = i;
		count++;
	}
}

void PutItemInMageInventory(ItemSlot *slot)
{
	int id = slot->id;

	if (id && !(slot->flags & INV_ENCHANTED) && Item[id].price > 0 &&
	    Item[id].type != ITEMTYPE_GOLD) {
		LoadMageInventory(gTownNumber);
		AddItemToSmitInventory(gTownNumber, id);
		SaveMageInventory(gTownNumber);
	}
}

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
#include "towndojo.h"

extern Bmp16 *gArrowButt[ARROWBUTT_NUMOF][NUM_BUTTSTATES];
extern int Random(int);
extern int gProcButtons;
extern int gPCNextButtI, gPCNextButtN;

char dojoInvFilNam[32];
int gDojoNum;

int gDojoGM[TOWN_NUMOF] = { GM_MASTERWU, GM_MASTERWU, GM_ASAMI };
StockEntry gDojoInitInv[MAX_SHOPITEM] = {
	{ 15, 5 }, { 26, 8 }, { 12, 3 }, { 564, 8 },
	{ 123, 2 }, { 5, 10 }, { 44, 12 }, { 45, 12 },
	{ 542, 12 }, { 543, 3 }, { 544, 3 }, { 545, 3 },
	{ 546, 3 }, { 551, 1 }, { 552, 1 }, { 553, 1 },
	{ 434, 2 }, { 453, 6 }
};

extern int gPCNextPress[];

void LoadDOJOButtons(void);
void DoneDOJOButtons(void);
void LoadDojoInventory(int);
void SaveDojoInventory(int);
void CreateDojoInventory(int);

int SetDOJOGUILDTrainButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(1, SHOPOP_TRAINING, bopstr[11], 52, 208, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[12], 67, 252, field);
	field = SetSHOPOPField(5, SHOPOP_POOLGOLD, bopstr[119], 35, 286, field);
	field = SetSHOPOPField(6, SHOPOP_DONE, bopstr[13], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void DOJOGUILDTrainReq(int refresh, int page)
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
	GetTrainFlags(gConPC, GUILD_BUSHI);
	field = NewTRAINREQ(field, page);
	field = SetDOJOGUILDTrainButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6DOJOGUILDTrain(void)
{
	char text[256];
	int dirty, field, last, info, context, op, training, selected, page, done;

	InitShopOp();
	page = 0;
	gShopOpGlow[1] = 1;
	last = 0;
	DOJOGUILDTrainReq(1, page);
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
			DOJOGUILDTrainReq(0, page);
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
					if (GUILDTrain(gConPC, training, GUILD_BUSHI))
						PressROLEREQButt(trainType[training].icon, field);
					DOJOGUILDTrainReq(0, page);
					last = 0;
					dirty = 1;
				} else {
					field = abs(field) - 1;
					training = buttVal[field];
					if (last != field + 1)
						GUILDTrainText(gConPC, training, GUILD_BUSHI, 1);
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
							DOJOGUILDTrainReq(0, page);
							dirty = 1;
						}
					} else if (page > 0) {
						page--;
						PressARROWButt(gArrowButt[ARROWBUTT_LEFT][BUTT_UP], gArrowButt[ARROWBUTT_LEFT][BUTT_DOWN], field);
						DOJOGUILDTrainReq(0, page);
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
						DOJOGUILDTrainReq(0, page);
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
				Shop2ScrollDialog(gConPC, DOJOGUILDTrainReq, page);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				DOJOGUILDTrainReq(0, page);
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

void DOJOGUILDRoleAscension(int pc)
{
	long i;
	int pending;

	memset(XAbil, 0, sizeof(XAbil));
	memset(roleok, 0, sizeof(roleok));
	roleok[ROLE_SAMURAI] = ROLEOK_YES;
	roleok[ROLE_MONK] = ROLEOK_YES;
	roleok[ROLE_NINJA] = ROLEOK_YES;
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

int DOJOGUILDNewRole(int pc, int role)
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

int SetDOJOGUILDRoleButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(0, SHOPOP_ROLE, bopstr[14], 7, 208, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[15], 67, 252, field);
	field = SetSHOPOPField(5, SHOPOP_POOLGOLD, bopstr[119], 35, 286, field);
	field = SetSHOPOPField(6, SHOPOP_DONE, bopstr[16], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void DOJOGUILDRoleReq(int refresh, int page)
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
	field = SetDOJOGUILDRoleButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6DOJOGUILDRole(void)
{
	char text[256];
	int dirty, field, last, info, context, op, selected, page, done, refresh;

	InitShopOp();
	gShopOpGlow[0] = 1;
	DOJOGUILDRoleAscension(gConPC);
	page = 0;
	last = 0;
	context = 0;
	done = refresh = 0;
	DOJOGUILDRoleReq(1, page);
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
			DOJOGUILDRoleReq(0, page);
		GMUpdate();
		if (refresh) {
			DOJOGUILDRoleAscension(gConPC);
			DOJOGUILDRoleReq(1, page);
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
					if (DOJOGUILDNewRole(gConPC, selected)) {
						refresh = 1;
						PressROLEREQButt(selected, field);
					}
					DOJOGUILDRoleAscension(gConPC);
					DOJOGUILDRoleReq(1, page);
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
							DOJOGUILDRoleReq(0, page);
							dirty = 1;
						}
					} else if (page > 0) {
						PressARROWButt(gArrowButt[ARROWBUTT_LEFT][BUTT_UP], gArrowButt[ARROWBUTT_LEFT][BUTT_DOWN], field);
						page--;
						DOJOGUILDRoleReq(0, page);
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
						DOJOGUILDRoleReq(0, page);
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
				Shop2ScrollDialog(gConPC, DOJOGUILDRoleReq, page);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				DOJOGUILDRoleReq(0, page);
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

void Deep6DOJOGUILDQuest(void)
{
	gBlockInput = 500;
	GMProcessButton(gConPC, GMBUTT_QUESTS);
}

void LoadDOJOGUILDButtons(void)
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

int SetDOJOGUILDButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(0, SHOPOP_ROLE, bopstr[17], 7, 208, field);
	field = SetSHOPOPField(1, SHOPOP_TRAINING, bopstr[18], 52, 208, field);
	field = SetSHOPOPField(2, SHOPOP_QUESTS, bopstr[19], 3, 252, field);
	field = SetSHOPOPField(3, SHOPOP_SPECIALS, bopstr[20], 35, 252, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[21], 67, 252, field);
	field = SetSHOPOPField(5, SHOPOP_POOLGOLD, bopstr[22], 35, 286, field);
	field = SetSHOPOPField(6, SHOPOP_DONE, bopstr[23], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void DOJOGUILDReq(int refresh)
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
	field = SetDOJOGUILDButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6DOJOGUILD(void)
{
	char text[256];
	int dirty, field, last, info, context, selected, op;
	int done;

	DoneDOJOButtons();
	LoadDOJOGUILDButtons();
	InitShopOp();
	DOJOGUILDReq(1);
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
			DOJOGUILDReq(0);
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
				case SHOPOP_ROLE: Deep6DOJOGUILDRole(); break;
				case SHOPOP_TRAINING: Deep6DOJOGUILDTrain(); break;
				case SHOPOP_QUESTS: Deep6DOJOGUILDQuest(); break;
				case SHOPOP_SPECIALS: Deep6GUILDSpecial(GUILD_BUSHI); break;
				case SHOPOP_DONE: done = 1; break;
				}
				context = 0;
				last = 0;
				gJumpModule = -1;
				gJumpTime = 0;
				DOJOGUILDReq(1);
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
						DOJOGUILDReq(0);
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
							strcpy(text, tshopstr[141]);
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
				ShopScrollDialog(gConPC, DOJOGUILDReq);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				DOJOGUILDReq(0);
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
	DoneDOJOButtons();
	InitShopOp();
	LoadDOJOButtons();
}

int SetDOJOBUYSELLButtons(int field, int mode)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	switch (mode) {
	case SHOPMODE_BUY:
		field = SetSHOPOPField(0, SHOPOP_BUY, bopstr[24], 7, 208, field);
		break;
	case SHOPMODE_SELL:
		field = SetSHOPOPField(1, SHOPOP_SELL, bopstr[25], 52, 208, field);
		break;
	}
	field = SetSHOPOPField(2, SHOPOP_REVIEW, bopstr[26], 67, 252, field);
	field = SetSHOPOPField(4, SHOPOP_POOLGOLD, bopstr[27], 35, 286, field);
	field = SetSHOPOPField(5, SHOPOP_DONE, bopstr[28], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void BuySellDojoReq(int view, int refresh, int page)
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
	field = NewITEMREQ(view, field, page);
	field = SetDOJOBUYSELLButtons(field, gSellFlag);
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

int DojoFetchPCInventory(int view)
{
	if (gSellFlag) {
		view = SHOPLIST_PC;
		switch (gSellFlag) {
		case SHOPMODE_SELL: ConvertPCInventoryToSmit(gConPC, view); break;
		}
	}
	return view;
}

void Deep6BuySellDojo(int view, int mode)
{
	char text[256];
	int dirty, field, last, info, context, selected, op, party, page, row, pages, done, item, result, slot;

	InitShopOp();
	InitShopBoxDisplay();
	switch (mode) {
	case SHOPMODE_BUY: gShopOpGlow[0] = 1; break;
	case SHOPMODE_SELL: gShopOpGlow[1] = 1; break;
	}
	gSellFlag = mode;
	view = DojoFetchPCInventory(view);
	page = 0;
	BuySellDojoReq(view, 1, page);
	gJumpModule = -1;
	gJumpTime = context = last = 0;
	info = 1;
	done = 0;
	BuySellText(gSellFlag, 1);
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
			BuySellDojoReq(view, 0, page);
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
						view = DojoFetchPCInventory(view);
					}
					BuySellDojoReq(view, 0, page);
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
						view = DojoFetchPCInventory(view);
						BuySellDojoReq(view, 0, page);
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
						view = DojoFetchPCInventory(view);
					}
					BuySellDojoReq(view, 0, page);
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
						view = DojoFetchPCInventory(view);
						pages = SmitNumPages(SHOPLIST_PC);
						break;
					}
					if (result) {
						PressITEMREQButt(item, field);
						if (page > pages && --page < 0)
							page = 0;
					}
					BuySellDojoReq(view, 0, page);
					PCShopBoxDisplay(&lpc[gConPC], item, slot, gSellFlag);
					gShopBoxRec.timer = SHOPBOX_TIME;
					ItemText(&lpc[gConPC], item, 1, slot);
					dirty = info = 1;
					last = 0;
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
							BuySellDojoReq(view, 0, page);
							dirty = 1;
						}
					} else if (page > 0) {
						page--;
						PressARROWButt(gArrowButt[ARROWBUTT_LEFT][BUTT_UP], gArrowButt[ARROWBUTT_LEFT][BUTT_DOWN], field);
						BuySellDojoReq(view, 0, page);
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
						view = DojoFetchPCInventory(view);
						BuySellDojoReq(view, 0, page);
						gNewInfoReady = dirty = 1;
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
							strcpy(text, tshopstr[140]);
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
				Shop3ScrollDialog(gConPC, BuySellDojoReq, page, view);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				BuySellDojoReq(view, 0, page);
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

void LoadDOJOButtons(void)
{
	int i;

	gShopBall[0][BALL_UP] = Bmp16_MaskLoadFromBMP("ICLBUYU.BMP", BMP_COLORKEY);
	gShopBall[0][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICLBUYO.BMP", BMP_COLORKEY);
	gShopBall[0][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICLBUYD.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_UP] = Bmp16_MaskLoadFromBMP("ICLSELLU.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICLSELLO.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICLSELLD.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_UP] = Bmp16_MaskLoadFromBMP("ICPCINVU.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICPCINVO.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICPCINVD.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_UP] = Bmp16_MaskLoadFromBMP("ICGUILDU.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICGUILDO.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICGUILDD.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_UP] = Bmp16_MaskLoadFromBMP("ICPOOLU.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICPOOLO.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICPOOLD.BMP", BMP_COLORKEY);
	gShopBall[5][BALL_UP] = Bmp16_MaskLoadFromBMP("ICEXITU.BMP", BMP_COLORKEY);
	gShopBall[5][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICEXITO.BMP", BMP_COLORKEY);
	gShopBall[5][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICEXITD.BMP", BMP_COLORKEY);
	for (i = 6; i < SHOPBALL_NUMOF; i++)
		gShopBall[i][BALL_DOWN] = gShopBall[i][BALL_OVER] = gShopBall[i][BALL_UP] = 0;
}

void DoneDOJOButtons(void)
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

void InitDojo(void)
{
	InitI99Icons();
	gShopBack = Bmp16_LoadFromBMP("SHOPDOJO.BMP");
	InitDialogWindow();
	LoadAnim(KEEPER_DOJO02 + gTownNumber - 1);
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
	LoadDOJOButtons();
	LoadLPCJournals();
	LoadWorldGameData();
	Audio__WavePlay(sfxHandle[SFX_BUSHIDOHO1], 0);
}

void DoneDojo(void)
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
	DoneDOJOButtons();
	Bitmap_Free(gShopBack);
}

int DojoGuildJoin(int pc)
{
	if (lpc[pc].gold < GUILDJOIN_FEE) {
		GMProcessButton(pc, GMBUTT_NOGOLD);
		return 0;
	}
	TakePCGold(&lpc[pc], -1, GUILDJOIN_FEE);
	lpc[pc].membership[GUILD_BUSHI] = 1;
	return 1;
}

int DojoGuildEligible(int pc)
{
	i16 role;

	if (lpc[pc].membership[GUILD_BUSHI] > 0)
		return 1;
	role = lpc[pc].role;
	return role == ROLE_SAMURAI || role == ROLE_MONK || role == ROLE_NINJA || role == ROLE_ASSASSIN ||
	    role == ROLE_ZENMASTER || lpc[pc].roleProgress[ROLE_SAMURAI] || lpc[pc].roleProgress[ROLE_MONK] ||
	    lpc[pc].roleProgress[ROLE_NINJA] || lpc[pc].roleProgress[ROLE_ASSASSIN] || lpc[pc].roleProgress[ROLE_ZENMASTER];
}

void DojoGuildText(int pc, int update)
{
	char name[80], text[256];
	int rank;

	strcpy(name, lpc[pc].name);
	UpperCaseName(name);
	rank = lpc[pc].membership[GUILD_BUSHI];
	text[0] = 0;
	if (rank > 0)
		sprintf(text, tshopstr[0], name, rank);
	else if (rank < 0)
		sprintf(text, tshopstr[1], name);
	else if (DojoGuildEligible(pc))
		sprintf(text, tshopstr[2], name, GUILDJOIN_FEE);
	else
		sprintf(text, tshopstr[3], name);
	if (text[0])
		DisplayInfoBarLine(text, update);
}

int SetDOJOButtons(int field)
{
	int label;

	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(0, SHOPOP_BUY, bopstr[29], 7, 208, field);
	field = SetSHOPOPField(1, SHOPOP_SELL, bopstr[30], 52, 208, field);
	field = SetSHOPOPField(2, SHOPOP_REVIEW, bopstr[31], 67, 252, field);
	label = 184;
	if (lpc[gConPC].membership[GUILD_BUSHI] > 0)
		label = 183;
	else if (DojoGuildEligible(gConPC))
		label = 32;
	field = SetSHOPOPField(3, SHOPOP_GUILD, bopstr[label], 3, 286, field);
	field = SetSHOPOPField(4, SHOPOP_POOLGOLD, bopstr[33], 35, 286, field);
	field = SetSHOPOPField(5, SHOPOP_EXIT, bopstr[34], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void DojoReq(int refresh)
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
	field = SetDOJOButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6BushiDojo(void)
{
	char text[256];
	int dirty, field, last, info, context, selected, op;

	Card_SetTimerThread(CARDTIMER_START);
	UseMousePointer(mousePtr[MPTR_HOURGLASS]);
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	gDojoNum = gTownNumber;
	InitShopOp();
	InitDojo();
	gBlockInput = 500;
	GMInitSpoke();
	GMInitGM(gDojoGM[gTownNumber]);
	LoadDojoInventory(gDojoNum);
	UseMousePointer(mousePtr[MPTR_POINT]);
	GMGreet(gConPC);
	DojoReq(1);
	Card_SetTimerThread(CARDTIMER_STOP);
	gJumpModule = -1;
	gJumpTime = context = 0;
	last = 0;
	info = 1;
	while (gGameState == GS_DOJO) {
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
			DojoReq(0);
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
				case SHOPOP_BUY: Deep6BuySellDojo(gDojoNum, SHOPMODE_BUY); break;
				case SHOPOP_SELL: Deep6BuySellDojo(gDojoNum, SHOPMODE_SELL); break;
				case SHOPOP_GUILD: Deep6DOJOGUILD(); break;
				}
				context = 0;
				last = 0;
				gJumpModule = -1;
				gJumpTime = 0;
				DojoReq(1);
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
					DojoReq(0);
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
						DojoReq(0);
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
					DojoReq(0);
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
					if (op == SHOPOP_GUILD && !DojoGuildEligible(gConPC))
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
					case SHOPOP_GUILD:
						if (DojoGuildEligible(gConPC)) {
							if (!lpc[gConPC].membership[GUILD_BUSHI] && !DojoGuildJoin(gConPC))
								GMProcessButton(gConPC, GMBUTT_NOGOLD);
							if (lpc[gConPC].membership[GUILD_BUSHI] > 0) {
								GMProcessButton(gConPC, 2);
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
						DojoReq(0);
						gNewInfoReady = dirty = 1;
						break;
					case SHOPOP_POOLGOLD:
						PoolPCGold(&lpc[gConPC], -1);
						gShopOpGlow[selected] = 0;
						break;
					case SHOPOP_EXIT: GMProcessButton(gConPC, 3); break;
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
					case SHOPOP_GUILD:
						if (last != field + 1)
							DojoGuildText(gConPC, 1);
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
							strcpy(text, tshopstr[120]);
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
				ShopScrollDialog(gConPC, DojoReq);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				DojoReq(0);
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
	SaveDojoInventory(gDojoNum);
	GMDoneGM();
	DoneGM();
	DoneDojo();
}

void MakeDojoInventoryFileName(char *filename, int town)
{
	sprintf(filename, "D6DOJO%02d.DAT", town);
}

void LoadDojoInventory(int town)
{
	FILE *file;
	int i;
	unsigned checksum;

	CreateDojoInventory(town);
	for (i = 0; i < MAX_SHOPITEM; i++)
		gSmitIDENTIFY[town][i] = -1;
	MakeDojoInventoryFileName(dojoInvFilNam, town);
	file = fopen(dojoInvFilNam, "rb");
	if (!file) {
		SaveDojoInventory(town);
		file = fopen(dojoInvFilNam, "rb");
	}
	if (!file) {
		sprintf(zStr, "TOWNDOJO: Error opening input file %s", dojoInvFilNam);
		D6Err(zStr);
		return;
	}
	if (fread(gSmitInfo[town], sizeof(gSmitInfo[town]), 1, file) != 1) {
		sprintf(zStr, "TOWNDOJO: Error reading file %s", dojoInvFilNam);
		D6Err(zStr);
		return;
	}
	if (fread(&checksum, sizeof(checksum), 1, file) != 1) {
		sprintf(zStr, "TOWNDOJO: Error reading file %s checksum", dojoInvFilNam);
		D6Err(zStr);
		return;
	}
	if (CheckSum(gSmitInfo[town], sizeof(gSmitInfo[town])) != checksum) {
		sprintf(zStr, "TOWNDOJO: Checksum Error in file %s", dojoInvFilNam);
		D6Err(zStr);
		return;
	}
	fclose(file);
}

void SaveDojoInventory(int town)
{
	FILE *file;
	unsigned checksum;

	MakeDojoInventoryFileName(dojoInvFilNam, town);
	file = fopen(dojoInvFilNam, "wb");
	if (!file) {
		sprintf(zStr, "TOWNDOJO: Error opening output file %s", dojoInvFilNam);
		D6Err(zStr);
		return;
	}
	if (fwrite(gSmitInfo[town], sizeof(gSmitInfo[town]), 1, file) != 1) {
		sprintf(zStr, "TOWNDOJO: Error writing file %s", dojoInvFilNam);
		D6Err(zStr);
		return;
	}
	checksum = CheckSum(gSmitInfo[town], sizeof(gSmitInfo[town]));
	if (fwrite(&checksum, sizeof(checksum), 1, file) != 1) {
		sprintf(zStr, "TOWNDOJO: Error writing file %s checksum", dojoInvFilNam);
		D6Err(zStr);
		return;
	}
	fclose(file);
}

void CreateDojoInventory(int town)
{
	int i;

	memset(gSmitInfo[town], 0, sizeof(gSmitInfo[town]));
	for (i = 0; gDojoInitInv[i].item > 0; i++) {
		gSmitInfo[town][i].item = gDojoInitInv[i].item;
		gSmitInfo[town][i].quantity = gDojoInitInv[i].quantity;
		gSmitIDENTIFY[town][i] = -1;
	}
}

void PutItemInDojoInventory(ItemSlot *slot)
{
	int id = slot->id;

	if (id && !(slot->flags & INV_ENCHANTED) && Item[id].price > 0 &&
	    Item[id].type != ITEMTYPE_GOLD) {
		LoadDojoInventory(gTownNumber);
		AddItemToSmitInventory(gTownNumber, id);
		SaveDojoInventory(gTownNumber);
	}
}

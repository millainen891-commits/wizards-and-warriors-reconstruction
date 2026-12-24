#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "pcstatus.h"
#include "soundfx.h"
#include "anim.h"
#include "audioc.h"
#include "bmp16.h"
#include "cardctrl.h"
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
#include "pcinvent.h"
#include "screen.h"
#include "segwrite.h"
#include "shopball.h"
#include "soundefx.h"
#include "textmsg.h"
#include "townsmit.h"
#include "townhall.h"

extern Bmp16 *gArrowButt[ARROWBUTT_NUMOF][NUM_BUTTSTATES];
extern int Random(int);
extern int gProcButtons;
extern int gPCNextButtI, gPCNextButtN;

extern void ConvertPCGoldToHall(int, int), ConvertBANKGoldToHall(int, int);
extern int gHallGM[];
extern int gPCNextPress[];
extern int gHallNum;
extern void DepositText(int, int), WithdrawText(int, int);
extern void LoadHALLButtons(void), DoneHALLButtons(void);

void SwapLocalReplyLock(int old, int dest)
{
	if (PCReply[old].active) {
		memcpy(&PCReply[dest], &PCReply[old], sizeof(PCReply[old]));
		PCReply[old].active = 0;
		PCReply[dest].active = 1;
	}
}

int SetWORKBANKButtons(int field, int mode)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	switch (mode) {
	case BANKMODE_DEPOSIT:
		field = SetSHOPOPField(0, SHOPOP_DEPOSIT, bopstr[35], 7, 208, field);
		break;
	case BANKMODE_WITHDRAW:
		field = SetSHOPOPField(1, SHOPOP_WITHDRAW, bopstr[36], 52, 208, field);
		break;
	}
	field = SetSHOPOPField(2, SHOPOP_REVIEW, bopstr[37], 67, 252, field);
	field = SetSHOPOPField(3, SHOPOP_DONE, bopstr[38], 67, 286, field);
	field = SetSHOPOPField(4, SHOPOP_POOLGOLD, bopstr[47], 35, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void BankItemText(PC *owner, int view, int row, int line)
{
	char name[80], text[256];
	int id = gSmitInfo[view][row].item, quantity = gSmitInfo[view][row].quantity;

	strcpy(name, Item[id].name);
	sprintf(text, tshopstr[4], quantity);
	if (*text)
		GMDisplayInfoBarLine(text, line);
}

void WorkBankText(int mode, int update)
{
	char name[80], text[256];

	strcpy(name, lpc[gConPC].name);
	UpperCaseName(name);
	*text = 0;
	switch (mode) {
	case BANKMODE_DEPOSIT:
		if (!gShopButtN)
			sprintf(text, tshopstr[5], name);
		else
			sprintf(text, tshopstr[6], name, lpc[gConPC].gold);
		break;
	case BANKMODE_WITHDRAW:
		if (!gShopButtN)
			sprintf(text, tshopstr[7], name);
		else
			sprintf(text, tshopstr[8], name, lpc[gConPC].gold);
		break;
	}
	if (*text)
		GMDisplayInfoBarLine(text, update);
}

int BankDeposit(int view, int owner, int row)
{
	int id = gSmitInfo[view][row].item, slot = correspondingPCSlot[row];
	int amount;

	if (Item[id].type != ITEMTYPE_GOLD || slot == -1) {
		gSmitInfo[view][row].quantity = 0;
		gSmitInfo[view][row].item = 0;
		return 0;
	}
	amount = lpc[owner].inventory[slot].quantity;
	lpc[owner].bankGold += amount;
	lpc[owner].gold -= amount;
	lpc[owner].inventory[slot].quantity = 0;
	if (slot)
		lpc[owner].inventory[slot].id = 0;
	GMProcessButton(owner, GMBUTT_DEPOSIT);
	return 1;
}

int BankWithdraw(int view, int owner, int row)
{
	ItemSlot gold;
	int amount;

	if (Item[gSmitInfo[view][row].item].type != ITEMTYPE_GOLD) {
		gSmitInfo[view][row].quantity = 0;
		gSmitInfo[view][row].item = 0;
		return 0;
	}
	amount = gSmitInfo[view][row].quantity;
	ItemToInv(&gold, ITEMID_GOLD, ITEMINIT_FULL);
	gold.quantity = amount;
	GiveItemToPC(&lpc[owner], -1, ITEMID_GOLD, ITEMINIT_COPY, &gold, &amount);
	lpc[owner].bankGold -= amount;
	gSmitInfo[view][row].quantity -= amount;
	if (gSmitInfo[view][row].quantity <= 0)
		gSmitInfo[view][row].item = 0;
	if (amount > 0)
		GMProcessButton(owner, GMBUTT_WITHDRAW);
	if (gSmitInfo[view][row].item)
		GMProcessButton(owner, GMBUTT_NOROOM);
	return 1;
}

void WorkBankReq(int view, int refresh, int page)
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
	field = SetWORKBANKButtons(field, gSellFlag);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

int BankFetchPCInventory(void)
{
	int view = SHOPLIST_PC;

	switch (gSellFlag) {
	case BANKMODE_DEPOSIT: ConvertPCGoldToHall(gConPC, view); break;
	case BANKMODE_WITHDRAW: ConvertBANKGoldToHall(gConPC, view); break;
	}
	return view;
}

void Deep6WorkBank(int view, int mode)
{
	char text[256];
	int dirty, field, last, info, context, selected;
	int page, done, pages;

	InitShopOp();
	switch (mode) {
	case BANKMODE_DEPOSIT: gShopOpGlow[0] = 1; break;
	case BANKMODE_WITHDRAW: gShopOpGlow[1] = 1; break;
	}
	gSellFlag = mode;
	view = BankFetchPCInventory();
	page = 0;
	WorkBankReq(view, 1, page);
	gJumpModule = -1;
	gJumpTime = context = last = 0;
	info = 1;
	done = 0;
	WorkBankText(gSellFlag, 1);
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
			WorkBankReq(view, 0, page);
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
				case SHOPOP_DONE: done = 1; break;
				}
				context = 0;
				gJumpModule = -1;
				gJumpTime = 0;
				last = 0;
			}
		} else if (field) {
			if (BUTT_FIELD(field, gPartyButtI, gPartyButtN)) {
				int party;
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					party = buttVal[field];
					Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
					if (gLocalI[party] != gConPC) {
						SwapLocalReplyLock(gConPC, gLocalI[party]);
						gConPC = gLocalI[party];
						GMGreet(gConPC);
						view = BankFetchPCInventory();
					}
					WorkBankReq(view, 0, page);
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
						view = BankFetchPCInventory();
						WorkBankReq(view, 0, page);
						gNewInfoReady = dirty = 1;
					}
				}
				if (last != field + 1) {
					sprintf(text, tshopstr[110], lpc[gLocalI[party]].name);
					GMDisplayInfoBarLine(text, 1);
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
						view = BankFetchPCInventory();
					}
					WorkBankReq(view, 0, page);
					dirty = info = 1;
				}
			} else if (BUTT_FIELD(field, gShopButtI, gShopButtN)) {
				int result;
				int item;
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					selected = buttVal[field];
					switch (gSellFlag) {
					case BANKMODE_DEPOSIT:
						item = gSmitInfo[view][selected].item;
						result = BankDeposit(view, gConPC, selected);
						view = BankFetchPCInventory();
						pages = SmitNumPages(view);
						break;
					case BANKMODE_WITHDRAW:
						item = gSmitInfo[view][selected].item;
						result = BankWithdraw(view, gConPC, selected);
						view = BankFetchPCInventory();
						pages = SmitNumPages(view);
						break;
					}
					if (result) {
						PressITEMREQButt(item, field);
						if (page > pages && --page < 0)
							page = 0;
					}
					WorkBankReq(view, 0, page);
					dirty = 1;
					last = 0;
				} else {
					field = abs(field) - 1;
					selected = buttVal[field];
					if (last != field + 1) {
						if (gSellFlag)
							item = gSmitInfo[view][selected].item;
						else
							item = gSmitInfo[view][selected].item;
						BankItemText(&lpc[gConPC], view, selected, 1);
					}
					info = 1;
					last = field + 1;
				}
			} else if (BUTT_FIELD(field, gArrowButtI, gArrowButtN)) {
				if (field > 0) {
					field = abs(field) - 1;
					if (buttVal[field]) {
						if (gSellFlag)
							pages = SmitNumPages(view);
						else
							pages = SmitNumPages(view);
						if (page < pages) {
							page++;
							PressARROWButt(gArrowButt[ARROWBUTT_RIGHT][BUTT_UP], gArrowButt[ARROWBUTT_RIGHT][BUTT_DOWN], field);
							WorkBankReq(view, 0, page);
							dirty = 1;
						}
					} else if (page > 0) {
						page--;
						PressARROWButt(gArrowButt[ARROWBUTT_LEFT][BUTT_UP], gArrowButt[ARROWBUTT_LEFT][BUTT_DOWN], field);
						WorkBankReq(view, 0, page);
						dirty = 1;
					}
				} else
					last = abs(field);
			} else if (BUTT_FIELD(field, gShopOpButtI, gShopOpButtN)) {
				int op;
				gTagFlag = 1;
				if (abs(field) != SB_Tag.field)
					ShopTag(abs(field) - 1, buttVal[abs(field) - 1]);
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					field = buttVal[field];
					op = gShopOpVal[field];
					if (op != SHOPOP_REVIEW && op != SHOPOP_POOLGOLD)
						ClearShopOpGlow();
					gShopOpGlow[field] = 1;
					gShopOpPress[field] = 200;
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
						gShopOpGlow[field] = 0;
						DrawMain();
						view = BankFetchPCInventory();
						WorkBankReq(view, 0, page);
						gNewInfoReady = dirty = 1;
						break;
					case SHOPOP_POOLGOLD:
						PoolPCGold(&lpc[gConPC], -1);
						gShopOpGlow[field] = 0;
						break;
					case SHOPOP_DONE:
						gJumpModule = op;
						gJumpTime = 200;
						break;
					}
					last = 0;
				} else {
					field = abs(field) - 1;
					op = gShopOpVal[buttVal[field]];
					switch (op) {
					case SHOPOP_DEPOSIT:
						if (last != field + 1) {
							DepositText(gConPC, 1);
						}
						info = 1;
						break;
					case SHOPOP_WITHDRAW:
						if (last != field + 1) {
							WithdrawText(gConPC, 1);
						}
						info = 1;
						break;
					case SHOPOP_REVIEW:
						if (last != field + 1) {
							strcpy(text, tshopstr[112]);
							GMDisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_POOLGOLD:
						if (last != field + 1) {
							sprintf(text, tshopstr[111], lpc[gConPC].name);
							GMDisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_EXIT:
						if (last != field + 1) {
							strcpy(text, tshopstr[141]);
							GMDisplayInfoBarLine(text, 1);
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
				Shop3ScrollDialog(gConPC, WorkBankReq, page, view);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				WorkBankReq(view, 0, page);
				dirty = 1;
			}
			last = 0;
		}
		if (PCReply[gConPC].active)
			GMDrawReplyWord(PCReply[gConPC].response, PCLexicon[gConPC].key, gConPC);
		else if (!context && info) {
			ClearInfoBarLine(1);
			WorkBankText(gSellFlag, 1);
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

void DepositText(int pc, int update)
{
	char name[80], text[256];
	PC *player = &lpc[pc];
	long i;
	int id, count = 0;

	strcpy(name, player->name);
	UpperCaseName(name);
	for (i = 0; i < PACK_NUMOF; i++) {
		id = player->inventory[i].id;
		if (id && Item[id].type != ITEMTYPE_STORAGE && Item[id].type == ITEMTYPE_GOLD &&
		    player->inventory[i].quantity > 0)
			count++;
	}
	if (!count)
		sprintf(text, tshopstr[9], name);
	else
		sprintf(text, tshopstr[10], name, count);
	GMDisplayInfoBarLine(text, update);
}

void WithdrawText(int pc, int update)
{
	char name[80], text[256];

	strcpy(name, lpc[pc].name);
	UpperCaseName(name);
	sprintf(text, tshopstr[11], name, lpc[pc].bankGold);
	GMDisplayInfoBarLine(text, update);
}

void NoticeText(int pc, int update)
{
	char name[80], text[256];

	strcpy(name, gGMaster[gHallGM[gTownNumber]]);
	sprintf(text, tshopstr[124], name);
	GMDisplayInfoBarLine(text, update);
}

void HallQuestText(int pc, int update)
{
	char text[256];

	strcpy(text, tshopstr[125]);
	GMDisplayInfoBarLine(text, update);
}

void LoadBANKButtons(void)
{
	int i;

	gShopBall[0][BALL_UP] = Bmp16_MaskLoadFromBMP("ICDEPOSU.BMP", BMP_COLORKEY);
	gShopBall[0][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICDEPOSO.BMP", BMP_COLORKEY);
	gShopBall[0][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICDEPOSD.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_UP] = Bmp16_MaskLoadFromBMP("ICWITHDU.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICWITHDO.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICWITHDD.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_UP] = Bmp16_MaskLoadFromBMP("ICPCINVU.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICPCINVO.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICPCINVD.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_UP] = Bmp16_MaskLoadFromBMP("ICEXITU.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICEXITO.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICEXITD.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_UP] = Bmp16_MaskLoadFromBMP("ICPOOLU.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICPOOLO.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICPOOLD.BMP", BMP_COLORKEY);
	for (i = 5; i < SHOPBALL_NUMOF; i++) {
		gShopBall[i][BALL_UP] = 0;
		gShopBall[i][BALL_OVER] = 0;
		gShopBall[i][BALL_DOWN] = 0;
	}
}

int SetBANKButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(0, SHOPOP_DEPOSIT, bopstr[39], 7, 208, field);
	field = SetSHOPOPField(1, SHOPOP_WITHDRAW, bopstr[40], 52, 208, field);
	field = SetSHOPOPField(2, SHOPOP_REVIEW, bopstr[41], 67, 252, field);
	field = SetSHOPOPField(3, SHOPOP_DONE, bopstr[42], 67, 286, field);
	field = SetSHOPOPField(4, SHOPOP_POOLGOLD, bopstr[47], 35, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void BankReq(int refresh)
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
	field = SetBANKButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6Bank(int town)
{
	char text[256];
	int dirty, field, last, info, context, selected, op;
	int done, party;

	DoneHALLButtons();
	LoadBANKButtons();
	InitShopOp();
	BankReq(1);
	gJumpModule = -1;
	last = 0;
	info = 1;
	gJumpTime = 0;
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
			BankReq(0);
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
				case SHOPOP_DEPOSIT: Deep6WorkBank(town, BANKMODE_DEPOSIT); break;
				case SHOPOP_WITHDRAW: Deep6WorkBank(town, BANKMODE_WITHDRAW); break;
				case SHOPOP_DONE: done = 1; break;
				}
				context = 0;
				gJumpModule = -1;
				gJumpTime = 0;
				BankReq(1);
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
					}
					BankReq(0);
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
						BankReq(0);
						gNewInfoReady = dirty = 1;
					}
				}
				if (last != field + 1) {
					sprintf(text, tshopstr[110], lpc[gLocalI[party]].name);
					GMDisplayInfoBarLine(text, 1);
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
					BankReq(0);
					dirty = info = 1;
				}
			} else if (BUTT_FIELD(field, gShopOpButtI, gShopOpButtN)) {
				gTagFlag = 1;
				if (abs(field) != SB_Tag.field)
					ShopTag(abs(field) - 1, buttVal[abs(field) - 1]);
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					field = buttVal[field];
					op = gShopOpVal[field];
					if (op != SHOPOP_REVIEW && op != SHOPOP_POOLGOLD)
						ClearShopOpGlow();
					gShopOpGlow[field] = 1;
					gShopOpPress[field] = 200;
					UpdateShopBalls(gShopOpButtI, gShopOpButtN, 1);
					SB_DrawTag(1);
					UpdateRefList();
					SB_EraseTag(0);
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					switch (op) {
					case SHOPOP_DEPOSIT: gJumpModule = SHOPOP_DEPOSIT; gJumpTime = 200; break;
					case SHOPOP_WITHDRAW: gJumpModule = SHOPOP_WITHDRAW; gJumpTime = 200; break;
					case SHOPOP_REVIEW:
						if (SB_Tag.field)
							SB_FreeTag();
						ClearInfoBarLine(1);
						PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
						gShopOpGlow[field] = 0;
						DrawMain();
						BankReq(0);
						gNewInfoReady = dirty = 1;
						break;
					case SHOPOP_POOLGOLD:
						PoolPCGold(&lpc[gConPC], -1);
						gShopOpGlow[field] = 0;
						break;
					case SHOPOP_DONE: gJumpModule = SHOPOP_DONE; gJumpTime = 200; break;
					}
					last = 0;
				} else {
					field = abs(field) - 1;
					selected = buttVal[field];
					op = gShopOpVal[selected];
					switch (op) {
					case SHOPOP_DEPOSIT:
						if (last != field + 1)
							DepositText(gConPC, 1);
						info = 1;
						break;
					case SHOPOP_WITHDRAW:
						if (last != field + 1)
							WithdrawText(gConPC, 1);
						info = 1;
						break;
					case SHOPOP_REVIEW:
						if (last != field + 1) {
							strcpy(text, tshopstr[112]);
							GMDisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_POOLGOLD:
						if (last != field + 1) {
							sprintf(text, tshopstr[111], lpc[gConPC].name);
							GMDisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_EXIT:
						if (last != field + 1) {
							strcpy(text, tshopstr[141]);
							GMDisplayInfoBarLine(text, 1);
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
				ShopScrollDialog(gConPC, BankReq);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				BankReq(0);
				dirty = 1;
			}
			last = 0;
		}
		if (PCReply[gConPC].active)
			GMDrawReplyWord(PCReply[gConPC].response, PCLexicon[gConPC].key, gConPC);
		else if (!context && info) {
			ClearInfoBarLine(1);
			sprintf(text, tshopstr[114], lpc[gConPC].name, lpc[gConPC].gold);
			GMDisplayInfoBarLine(text, 1);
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
	DoneHALLButtons();
	InitShopOp();
	LoadHALLButtons();
}

void Deep6HALLQuest(void)
{
	gBlockInput = 500;
	GMProcessButton(gConPC, GMBUTT_QUESTS);
}

void LoadHALLButtons(void)
{
	int i;

	gShopBall[0][BALL_UP] = Bmp16_MaskLoadFromBMP("ICNEWSU.BMP", BMP_COLORKEY);
	gShopBall[0][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICNEWSO.BMP", BMP_COLORKEY);
	gShopBall[0][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICNEWSD.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_UP] = Bmp16_MaskLoadFromBMP("ICBANKU.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICBANKO.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICBANKD.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_UP] = Bmp16_MaskLoadFromBMP("ICQUESTU.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICQUESTO.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICQUESTD.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_UP] = Bmp16_MaskLoadFromBMP("ICPCINVU.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICPCINVO.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICPCINVD.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_UP] = Bmp16_MaskLoadFromBMP("ICPOOLU.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICPOOLO.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICPOOLD.BMP", BMP_COLORKEY);
	gShopBall[5][BALL_UP] = Bmp16_MaskLoadFromBMP("ICEXITU.BMP", BMP_COLORKEY);
	gShopBall[5][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICEXITO.BMP", BMP_COLORKEY);
	gShopBall[5][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICEXITD.BMP", BMP_COLORKEY);
	for (i = 6; i < SHOPBALL_NUMOF; i++) {
		gShopBall[i][BALL_UP] = 0;
		gShopBall[i][BALL_OVER] = 0;
		gShopBall[i][BALL_DOWN] = 0;
	}
}

void DoneHALLButtons(void)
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

void InitHall(void)
{
	InitI99Icons();
	gShopBack = Bmp16_LoadFromBMP("SHOPHALL.BMP");
	InitDialogWindow();
	LoadAnim(KEEPER_TOWNHALL01 + gTownNumber);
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
	LoadHALLButtons();
	LoadLPCJournals();
	LoadWorldGameData();
	Audio__WavePlay(sfxHandle[SFX_TOWNHALL], 0);
}

void DoneHall(void)
{
	int i;

	DoneI99Icons();
	DoneDialogWindow();
	CloseLPCJournals();
	for (i = 0; i < ARROWBUTT_NUMOF; i++) {
		Bitmap_Free(gArrowButt[i][BUTT_DOWN]);
		Bitmap_Free(gArrowButt[i][BUTT_UP]);
	}
	Bitmap_Free(gInv7Slot);
	Bitmap_Free(gInvReqBack);
	FreeAnim();
	DoneHALLButtons();
	Bitmap_Free(gShopBack);
}

int SetHALLButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(0, SHOPOP_NEWS, bopstr[43], 7, 208, field);
	field = SetSHOPOPField(1, SHOPOP_BANK, bopstr[44], 52, 208, field);
	field = SetSHOPOPField(2, SHOPOP_QUESTS, bopstr[45], 3, 252, field);
	field = SetSHOPOPField(3, SHOPOP_REVIEW, bopstr[46], 67, 252, field);
	field = SetSHOPOPField(4, SHOPOP_POOLGOLD, bopstr[47], 35, 286, field);
	field = SetSHOPOPField(5, SHOPOP_EXIT, bopstr[48], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void HallReq(int refresh)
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
	field = SetHALLButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6Hall(void)
{
	char text[256];
	int dirty, field, last, info, context, selected, op;

	Card_SetTimerThread(CARDTIMER_START);
	UseMousePointer(mousePtr[MPTR_HOURGLASS]);
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	gHallNum = gTownNumber;
	InitShopOp();
	InitHall();
	gBlockInput = 500;
	GMInitSpoke();
	GMInitGM(gHallGM[gTownNumber]);
	UseMousePointer(mousePtr[MPTR_POINT]);
	GMGreet(gConPC);
	HallReq(1);
	Card_SetTimerThread(CARDTIMER_STOP);
	gJumpModule = -1;
	gJumpTime = context = 0;
	last = 0;
	info = 1;
	while (gGameState == GS_HALL) {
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
			HallReq(0);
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
				case SHOPOP_BANK: Deep6Bank(gHallNum); break;
				case SHOPOP_QUESTS: Deep6HALLQuest(); break;
				}
				context = 0;
				gJumpModule = -1;
				gJumpTime = 0;
				HallReq(1);
				last = 0;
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
					HallReq(0);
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
						HallReq(0);
						gNewInfoReady = dirty = 1;
					}
				}
				if (last != field + 1) {
					sprintf(text, tshopstr[110], lpc[gLocalI[selected]].name);
					GMDisplayInfoBarLine(text, 1);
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
					HallReq(0);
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
					gShopOpGlow[selected] = 1;
					gShopOpPress[selected] = 200;
					UpdateShopBalls(gShopOpButtI, gShopOpButtN, 1);
					SB_DrawTag(1);
					UpdateRefList();
					SB_EraseTag(0);
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					switch (op) {
					case SHOPOP_NEWS: GMProcessButton(gConPC, 0); break;
					case SHOPOP_BANK:
						GMProcessButton(gConPC, 1);
						gJumpModule = SHOPOP_BANK;
						gJumpTime = 200;
						break;
					case SHOPOP_QUESTS: gJumpModule = op; gJumpTime = 200; break;
					case SHOPOP_REVIEW:
						if (SB_Tag.field)
							SB_FreeTag();
						ClearInfoBarLine(1);
						PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
						gShopOpGlow[selected] = 0;
						DrawMain();
						HallReq(0);
						gNewInfoReady = dirty = 1;
						break;
					case SHOPOP_POOLGOLD:
						PoolPCGold(&lpc[gConPC], -1);
						gShopOpGlow[selected] = 0;
						break;
					case SHOPOP_EXIT: GMProcessButton(gConPC, 2); break;
					}
					last = 0;
				} else {
					field = abs(field) - 1;
					selected = buttVal[field];
					op = gShopOpVal[selected];
					switch (op) {
					case SHOPOP_NEWS:
						if (last != field + 1)
							NoticeText(gConPC, 1);
						info = 1;
						break;
					case SHOPOP_BANK:
						if (last != field + 1)
							WithdrawText(gConPC, 1);
						info = 1;
						break;
					case SHOPOP_QUESTS:
						if (last != field + 1)
							HallQuestText(gConPC, 1);
						info = 1;
						break;
					case SHOPOP_REVIEW:
						if (last != field + 1) {
							strcpy(text, tshopstr[112]);
							GMDisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_POOLGOLD:
						if (last != field + 1) {
							sprintf(text, tshopstr[111], lpc[gConPC].name);
							GMDisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_EXIT:
						if (last != field + 1) {
							strcpy(text, tshopstr[121]);
							GMDisplayInfoBarLine(text, 1);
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
				ShopScrollDialog(gConPC, HallReq);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				HallReq(0);
				dirty = 1;
			}
			last = 0;
		}
		if (PCReply[gConPC].active)
			GMDrawReplyWord(PCReply[gConPC].response, PCLexicon[gConPC].key, gConPC);
		else if (!context && info) {
			ClearInfoBarLine(1);
			sprintf(text, tshopstr[114], lpc[gConPC].name, lpc[gConPC].gold);
			GMDisplayInfoBarLine(text, 1);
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
	GMDoneGM();
	DoneGM();
	DoneHall();
}

void ConvertPCGoldToHall(int pc, int view)
{
	int i, id, count;
	PC *player = &lpc[pc];

	memset(gSmitInfo[view], 0, sizeof(gSmitInfo[view]));
	memset(correspondingPCSlot, 0, sizeof(correspondingPCSlot));
	count = 0;
	for (i = 0; i < PACK_NUMOF; i++) {
		id = player->inventory[i].id;
		if (!id || Item[id].type == ITEMTYPE_STORAGE)
			continue;
		if (Item[id].type != ITEMTYPE_GOLD || player->inventory[i].quantity <= 0)
			continue;
		gSmitInfo[view][count].item = ITEMID_GOLD;
		gSmitInfo[view][count].quantity = player->inventory[i].quantity;
		gSmitIDENTIFY[view][count] = -1;
		correspondingPCSlot[count] = i;
		count++;
	}
}

void ConvertBANKGoldToHall(int pc, int view)
{
	int count, gold, quantity;

	memset(gSmitInfo[view], 0, sizeof(gSmitInfo[view]));
	memset(correspondingPCSlot, 0, sizeof(correspondingPCSlot));
	count = 0;
	gold = lpc[pc].bankGold;
	while (gold > 0) {
		quantity = gold > MAX_GOLD ? MAX_GOLD : gold;
		gSmitInfo[view][count].item = ITEMID_GOLD;
		gSmitInfo[view][count].quantity = quantity;
		gSmitIDENTIFY[view][count] = -1;
		gold -= quantity;
		count++;
	}
}

int gHallNum = 0;
int gHallGM[TOWN_NUMOF] = { GM_SIRELGAR, GM_BARRENHAWK, GM_BRINSLY };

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
#include "townhall.h"
#include "townsmit.h"
#include "towntvrn.h"

extern Bmp16 *gArrowButt[ARROWBUTT_NUMOF][NUM_BUTTSTATES];
extern int Random(int);
extern int gProcButtons;
extern int gPCNextButtI, gPCNextButtN;

int gTavernNum = 0;
int gDrinksServed = 0;
int gTavernGM[TOWN_NUMOF] = { GM_GALLIWAG, GM_ALONSO, GM_HOLTHORNE };

int GetDrinkPrice(int pc)
{
	if (lpc[pc].ability[ABILITY_FORTITUDE] + 1 < gDrinksServed ||
	    lpc[pc].fatigue > 3 * lpc[pc].maxFatigue / 4)
		return 0;
	return 10;
}

int DrinkAle(int payer, int tavern)
{
	if (!GetDrinkPrice(payer)) {
		GMProcessButton(gConPC, GMBUTT_NODRINK);
		return 0;
	}
	if (lpc[payer].gold < 10) {
		GMProcessButton(gConPC, GMBUTT_NOGOLD);
		return 0;
	}
	TakePCGold(&lpc[payer], -1, 10);
	gDrinksServed++;
	lpc[gConPC].fatigue += Random(10) + 10;
	if (lpc[gConPC].fatigue > lpc[gConPC].maxFatigue)
		lpc[gConPC].fatigue = lpc[gConPC].maxFatigue;
	GMProcessButton(gConPC, GMBUTT_DRINK + gDrinksServed);
	return 1;
}

void DrinkAleText(int pc, int update)
{
	char line[256], name[80];
	int price = GetDrinkPrice(pc);

	strcpy(name, lpc[pc].name);
	UpperCaseName(name);
	if (!price)
		sprintf(line, tshopstr[102], name);
	else
		sprintf(line, tshopstr[103], name, price);
	DisplayInfoBarLine(line, update);
}

void BarChatText(int pc, int update)
{
	char line[256], name[80];

	strcpy(name, gGMaster[gTavernGM[gTownNumber]]);
	sprintf(line, tshopstr[126], name);
	DisplayInfoBarLine(line, update);
}

void LoadTAVERNButtons(void)
{
	int i;

	gShopBall[0][BALL_UP] = Bmp16_MaskLoadFromBMP("ICBEERU.BMP", BMP_COLORKEY);
	gShopBall[0][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICBEERO.BMP", BMP_COLORKEY);
	gShopBall[0][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICBEERD.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_UP] = Bmp16_MaskLoadFromBMP("ICCHATU.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICCHATO.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICCHATD.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_UP] = Bmp16_MaskLoadFromBMP("ICPCINVU.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICPCINVO.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICPCINVD.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_UP] = Bmp16_MaskLoadFromBMP("ICPOOLU.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICPOOLO.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICPOOLD.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_UP] = Bmp16_MaskLoadFromBMP("ICEXITU.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICEXITO.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICEXITD.BMP", BMP_COLORKEY);
	for (i = 5; i < SHOPBALL_NUMOF; i++) {
		gShopBall[i][BALL_UP] = 0;
		gShopBall[i][BALL_OVER] = 0;
		gShopBall[i][BALL_DOWN] = 0;
	}
}

void DoneTAVERNButtons(void)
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

void InitTavern(void)
{
	InitI99Icons();
	gShopBack = Bmp16_LoadFromBMP("SHOPTVRN.BMP");
	InitDialogWindow();
	LoadAnim(KEEPER_BAR01 + gTownNumber);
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
	LoadTAVERNButtons();
	LoadLPCJournals();
	LoadWorldGameData();
	Audio__WavePlay(sfxHandle[SFX_TAVERN1], 0);
}

void DoneTavern(void)
{
	DoneI99Icons();
	DoneDialogWindow();
	CloseLPCJournals();
	FreeAnim();
	DoneTAVERNButtons();
	Bitmap_Free(gShopBack);
}

int SetTAVERNButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(0, SHOPOP_DRINK, bopstr[163], 7, 208, field);
	field = SetSHOPOPField(1, SHOPOP_CHAT, bopstr[164], 52, 208, field);
	field = SetSHOPOPField(2, SHOPOP_REVIEW, bopstr[165], 67, 252, field);
	field = SetSHOPOPField(3, SHOPOP_POOLGOLD, bopstr[166], 35, 286, field);
	field = SetSHOPOPField(4, SHOPOP_EXIT, bopstr[167], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void TavernReq(int refresh)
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
	field = SetTAVERNButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

extern int gPCNextPress[];

void Deep6Tavern(void)
{
	char text[256];
	int dirty, field, last, info, context, selected;

	Card_SetTimerThread(CARDTIMER_START);
	UseMousePointer(mousePtr[MPTR_HOURGLASS]);
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	gTavernNum = gTownNumber;
	gDrinksServed = 0;
	InitShopOp();
	InitTavern();
	gBlockInput = 500;
	GMInitSpoke();
	GMInitGM(gTavernGM[gTownNumber]);
	UseMousePointer(mousePtr[MPTR_POINT]);
	GMGreet(gConPC);
	TavernReq(1);
	Card_SetTimerThread(CARDTIMER_STOP);
	gJumpModule = -1;
	gJumpTime = context = 0;
	last = 0;
	info = 1;
	while (gGameState == GS_TAVERN) {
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
			TavernReq(0);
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
				case SHOPOP_DRINK: DrinkAle(gConPC, gTavernNum); break;
				}
				context = 0;
				gJumpModule = -1;
				gJumpTime = 0;
				TavernReq(1);
				last = 0;
			}
		} else if (field) {
			if (BUTT_FIELD(field, gPartyButtI, gPartyButtN)) {
				int partyIndex;
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					partyIndex = buttVal[field];
					Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
					if (gLocalI[partyIndex] != gConPC) {
						SwapLocalReplyLock(gConPC, gLocalI[partyIndex]);
						gConPC = gLocalI[partyIndex];
						GMGreet(gConPC);
					}
					TavernReq(0);
					dirty = 1;
				} else {
					field = abs(field) - 1;
					partyIndex = buttVal[field];
					if (gProcButtons & PROCBUTT_RIGHT) {
						gProcButtons &= ~PROCBUTT_RIGHT;
						if (gLocalI[partyIndex] != gConPC) {
							Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
							SwapLocalReplyLock(gConPC, gLocalI[partyIndex]);
							gConPC = gLocalI[partyIndex];
							GMGreet(gConPC);
						}
						ClearInfoBarLine(1);
						PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
						DrawMain();
						TavernReq(0);
						gNewInfoReady = dirty = 1;
					}
				}
				if (last != field + 1) {
					sprintf(text, tshopstr[110], lpc[gLocalI[partyIndex]].name);
					DisplayInfoBarLine(text, 1);
				}
				info = 1;
				last = field + 1;
			} else if (BUTT_FIELD(field, gPCNextButtI, gPCNextButtN)) {
				if (field > 0) {
					int choice;
					Audio__WavePlay(sfxHandle[SFX_PCNEXT], 0);
					field = abs(field) - 1;
					choice = buttVal[field];
					gPCNextPress[choice] = 200;
					UpdatePCPREVNEXT(choice, buttX[field], buttY[field], 1);
					choice = choice ? LPCSTATUSNextButton(gConPC) :
					                  LPCSTATUSPrevButton(gConPC);
					if (choice != gConPC) {
						SwapLocalReplyLock(gConPC, choice);
						gConPC = choice;
						GMGreet(choice);
					}
					TavernReq(0);
					dirty = info = 1;
				}
			} else if (BUTT_FIELD(field, gShopOpButtI, gShopOpButtN)) {
				gTagFlag = 1;
				if (abs(field) != SB_Tag.field)
					ShopTag(abs(field) - 1, buttVal[abs(field) - 1]);
				context = 1;
				if (field > 0) {
					int operation, index;
					field = abs(field) - 1;
					index = buttVal[field];
					operation = gShopOpVal[index];
					if (operation != SHOPOP_REVIEW && operation != SHOPOP_POOLGOLD)
						ClearShopOpGlow();
					gShopOpGlow[index] = 1;
					gShopOpPress[index] = 200;
					UpdateShopBalls(gShopOpButtI, gShopOpButtN, 1);
					SB_DrawTag(1);
					UpdateRefList();
					SB_EraseTag(0);
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					switch (operation) {
					case SHOPOP_CHAT: GMProcessButton(gConPC, 0); break;
					case SHOPOP_DRINK:
						gJumpModule = SHOPOP_DRINK;
						gJumpTime = 200;
						break;
					case SHOPOP_REVIEW:
						if (SB_Tag.field)
							SB_FreeTag();
						ClearInfoBarLine(1);
						PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
						gShopOpGlow[index] = 0;
						DrawMain();
						TavernReq(0);
						gNewInfoReady = dirty = 1;
						break;
					case SHOPOP_POOLGOLD:
						PoolPCGold(&lpc[gConPC], -1);
						gShopOpGlow[index] = 0;
						break;
					case SHOPOP_EXIT: GMProcessButton(gConPC, 2); break;
					}
					last = 0;
				} else {
					int operation;
					field = abs(field) - 1;
					selected = buttVal[field];
					operation = gShopOpVal[selected];
					switch (operation) {
					case SHOPOP_CHAT:
						if (last != field + 1)
							BarChatText(gConPC, 1);
						info = 1;
						break;
					case SHOPOP_DRINK:
						if (last != field + 1)
							DrinkAleText(gConPC, 1);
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
							strcpy(text, tshopstr[122]);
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
				ShopScrollDialog(gConPC, TavernReq);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				TavernReq(0);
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
	GMDoneGM();
	DoneGM();
	DoneTavern();
}

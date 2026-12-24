#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dinput.h>
#include "spoke.h"
#include "netmsg.h"
#include "town.h"
#include "pcstatus.h"
#include "soundfx.h"
#include "screen.h"
#include "anim.h"
#include "audioc.h"
#include "avi.h"
#include "bmp16.h"
#include "cardctrl.h"
#include "config.h"
#include "d6glob.h"
#include "d6iosys.h"
#include "d6spoke.h"
#include "d6string.h"
#include "d6win95.h"
#include "deep6.h"
#include "dialog.h"
#include "events.h"
#include "globals.h"
#include "guild.h"
#include "jentry.h"
#include "lmouse.h"
#include "menu.h"
#include "mousetim.h"
#include "msgreq.h"
#include "pccreate.h"
#include "pcinvent.h"
#include "segwrite.h"
#include "shopball.h"
#include "soundefx.h"
#include "textmsg.h"
#include "townavi.h"
#include "townsmit.h"
#include "townyard.h"
#include "wclock.h"
#include "townhub.h"

int gTownScrollCommand = TOWNSCROLL_NONE;
int gLastScrollCommand = TOWNSCROLL_OFF;
int gTownButtI = 0;
int gTownButtN = 0;
int gGarethLoadedFlag = 0;
int TownHub_handle;
extern int Random(int);
extern Bmp16 *gTownArrow[2][2];
extern HWND gHWnd;
char *townAvi[TOWN_NUMOF] = {"townavi/townhub1.avi", "townavi/townhub2.avi", "townavi/townhub3.avi"};

char *townMask[TOWN_NUMOF] = {"townavi/townmsk1.avi", "townavi/townmsk2.avi", "townavi/townmsk3.avi"};

int gArrowPress[2];
int TownHub_canvasDirty;
int TownHUB_pointerType;
extern int Avi__Init(HWND window);

void InitGareth(void)
{
	if (gGarethLoadedFlag)
		return;
	InitDialogWindow();
	LoadAnim(KEEPER_GARETH);
	SetAnimSeq(SKSEQ_TALKA + Random(3));
	LoadLPCJournals();
	GMInitSpoke();
	GMInitGM(21);
	GMGreet(gConPC);
	gGarethLoadedFlag = 1;
	LoadWorldGameData();
	WState[SPOKE_OUTDOOR0][31] = 1;
	SetWorldTime(gWorldStartTime);
	SaveWorldGameData();
}

void DoneGareth(void)
{
	if (!gGarethLoadedFlag)
		return;
	DoneDialogWindow();
	GMDoneGM();
	DoneGM();
	CloseLPCJournals();
	FreeAnim();
	gGarethFlag = 0;
	gInitGarethFlag = 0;
	ConfigOptions_Write();
	gGarethLoadedFlag = 0;
}

void LoadTOWNButtons(void)
{
	int i;

	gTownArrow[0][0] = Bmp16_LoadFromBMP("LEFTUP.BMP");
	gTownArrow[0][1] = Bmp16_LoadFromBMP("LEFTDP.BMP");
	gTownArrow[1][0] = Bmp16_LoadFromBMP("RIGHTUP.BMP");
	gTownArrow[1][1] = Bmp16_LoadFromBMP("RIGHTDP.BMP");
	gShopBall[0][0] = Bmp16_MaskLoadFromBMP("ICTOWN0U.BMP", BMP_COLORKEY);
	gShopBall[0][1] = Bmp16_MaskLoadFromBMP("ICTOWN0O.BMP", BMP_COLORKEY);
	gShopBall[0][2] = Bmp16_MaskLoadFromBMP("ICTOWN0D.BMP", BMP_COLORKEY);
	gShopBall[1][0] = Bmp16_MaskLoadFromBMP("ICTOWN1U.BMP", BMP_COLORKEY);
	gShopBall[1][1] = Bmp16_MaskLoadFromBMP("ICTOWN1O.BMP", BMP_COLORKEY);
	gShopBall[1][2] = Bmp16_MaskLoadFromBMP("ICTOWN1D.BMP", BMP_COLORKEY);
	gShopBall[2][0] = Bmp16_MaskLoadFromBMP("ICTOWN2U.BMP", BMP_COLORKEY);
	gShopBall[2][1] = Bmp16_MaskLoadFromBMP("ICTOWN2O.BMP", BMP_COLORKEY);
	gShopBall[2][2] = Bmp16_MaskLoadFromBMP("ICTOWN2D.BMP", BMP_COLORKEY);
	gShopBall[3][0] = Bmp16_MaskLoadFromBMP("ICPCINVU.BMP", BMP_COLORKEY);
	gShopBall[3][1] = Bmp16_MaskLoadFromBMP("ICPCINVO.BMP", BMP_COLORKEY);
	gShopBall[3][2] = Bmp16_MaskLoadFromBMP("ICPCINVD.BMP", BMP_COLORKEY);
	gShopBall[4][0] = Bmp16_MaskLoadFromBMP("ICPOOLU.BMP", BMP_COLORKEY);
	gShopBall[4][1] = Bmp16_MaskLoadFromBMP("ICPOOLO.BMP", BMP_COLORKEY);
	gShopBall[4][2] = Bmp16_MaskLoadFromBMP("ICPOOLD.BMP", BMP_COLORKEY);
	for (i = 5; i < SHOPBALL_NUMOF; i++) {
		gShopBall[i][0] = 0;
		gShopBall[i][1] = 0;
		gShopBall[i][2] = 0;
	}
}

void DoneTOWNButtons(void)
{
	long i, j;

	for (i = 0; i < SHOPBALL_NUMOF; i++) {
		for (j = 0; j < 3; j++) {
			if (gShopBall[i][j])
				Bitmap_Free(gShopBall[i][j]);
			gShopBall[i][j] = 0;
		}
	}
	for (j = 0; j < 2; j++) {
		Bitmap_Free(gTownArrow[j][0]);
		Bitmap_Free(gTownArrow[j][1]);
	}
}

extern int TownAVI_Draw(HDC, HWND, int, u16 *, int);

int SetTOWNButtons(int field)
{
	char name[80];
	int first, second;

	gShopOpButtI = field;
	gShopOpButtN = 0;
	if (gMultiPlayer || gLocalN > 0) {
		if (gLocalN > 0) {
			field = SetSHOPOPField(3, SHOPOP_REVIEW, bopstr[132], 67, 252, field);
			field = SetSHOPOPField(4, SHOPOP_POOLGOLD, bopstr[134], 35, 286, field);
		}
	} else {
		first = gTownNumber ? 0 : 1;
		second = gTownNumber != TOWN_BRIMLOCH ? 2 : 1;
		strcpy(name, townName[first]);
		field = SetSHOPOPField(first, first + SHOPOP_VALEIA, name, 7, 208, field);
		strcpy(name, townName[second]);
		field = SetSHOPOPField(second, second + SHOPOP_VALEIA, name, 52, 208, field);
	}
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void InitTown(int town)
{
	char *avi, *mask;

	UseMousePointer(mousePtr[MPTR_HOURGLASS]);
	town %= TOWN_NUMOF;
	avi = townAvi[town];
	mask = townMask[town];
	Avi__Init(gHWnd);
	TownHub_handle = TownAVI_Init(avi, mask);
	UseMousePointer(mousePtr[MPTR_POINT]);
}

int DoneTown(void)
{
	TownAVI_Fini(TownHub_handle);
	return Avi__Fini();
}

int DrawTheTown(int field)
{
	HWND window = gHWnd;
	HDC dc = GetDC(window);

	TownAVI_Draw(dc, window, TownHub_handle, (u16 *)gCanvas->surface, gCanvas->pitch / 2);
	ReleaseDC(window, dc);
	gArrowButtI = field;
	if (gTownScrollCommand != TOWNSCROLL_OFF) {
		MakeARROWButt(field++, 0, gTownArrow[0][gArrowPress[0]],
			WORLDVIEW_X + 8, WORLDVIEW_HEIGHT - gTownArrow[0][0]->size.height - 8);
		MakeARROWButt(field++, 1, gTownArrow[1][gArrowPress[1]],
			WORLDVIEW_X + WORLDVIEW_WIDTH - gTownArrow[0][0]->size.width - 8,
			WORLDVIEW_HEIGHT - gTownArrow[0][0]->size.height - 8);
	}
	gArrowButtN = field - gArrowButtI;
	gTownButtI = field;
	buttX[field] = WORLDVIEW_X;
	buttY[field] = WORLDVIEW_Y;
	buttVal[field] = 0;
	SetMField(buttX[field], buttY[field], buttX[field] + WORLDVIEW_WIDTH, buttY[field] + WORLDVIEW_HEIGHT);
	field++;
	gTownButtN = field - gTownButtI;
	return field;
}

void TownBuild(int refresh)
{
	int i, field, member, candidate, replace = 1;

	for (i = 0; i < gLocalN && replace; i++) {
		if (gLocalI[i] == gConPC && !lpc[gConPC].status)
			replace = 0;
	}
	if (replace) {
		member = -1;
		for (i = 0; i < gLocalN && member == -1; i++) {
			candidate = gLocalI[i];
			if (!lpc[candidate].status)
				member = candidate;
		}
		if (member != -1)
			gConPC = member;
	}
	nMouseFields = 0;
	D6_Bitmap_DrawArea16(gMainLeft, 0, 206, 100, 110, gCanvas, 0, 206);
	field = DrawTheTown(0);
	if (gGarethLoadedFlag)
		DrawAnim();
	DrawTextLip();
	AddOp(OP_QUIT, 0, bopstr[49]);
	AddOp(OP_OPTIONS, 1, bopstr[50]);
	if (!gMultiPlayer)
		AddOp(OP_LOADGAME, 2, bopstr[51]);
	else
		AddOp(OP_NONE, 2, NULL);
	field = PCTownUpdate(gConPC, field);
	field = SetTOWNButtons(field);
	field = SetPCNEXTButtons(field);
	SetDialogSkull(gConPC, field);
	if (gLocalN > 0) {
		DrawScrollGold(gConPC);
		if (!gLexiRefresh)
			gLexiRefresh = 1;
	}
	if (refresh) {
		if (gFadeInFlag) {
			gFadeInFlag = 0;
			FadeIn(gCanvas);
		} else
			Screen_Update();
	}
	TownHub_canvasDirty = 1;
}

void Deep6GarethTown(void)
{
	int pressed;

	gTownScrollCommand = TOWNSCROLL_OFF;
	gLastScrollCommand = TOWNSCROLL_OFF;
	gArrowPress[0] = 0;
	gArrowPress[1] = 0;
	Card_SetTimerThread(CARDTIMER_START);
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	gPCStatusFlag = 0;
	NewPLoc(PLOC_TOWN);
	InitShopOp();
	InitOps();
	InitGareth();
	LoadTOWNButtons();
	DrawMain();
	TownAVI_SetInnCenter();
	TownAVI_fieldTyp = TOWNFIELD_NONE;
	TownAVI_fieldVal = -1;
	TownBuild(1);
	Card_SetTimerThread(CARDTIMER_STOP);
	gGameState = -1;
	do {
		if (g_CardFlag) {
			g_CardOrderFlag = -1;
			Card_InitScene();
		}
		CheckW95Msg();
		if (AnimCheck() || g_CardFlag)
			TownBuild(0);
		GMUpdate();
		UpdateOps();
		pressed = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (BUTT_FIELD(pressed, gSkullButtI, gSkullButtN) && pressed > 0)
			ShopScrollDialog(gConPC, TownBuild);
		UpdateShopBalls(gShopOpButtI, gShopOpButtN, 0);
		UpdateRefList();
		CheckDialogQueue();
		CheckSFXQueue();
		CheckShopMsgQueue();
		DisplayDialogText(gNewInfoReady);
		if (TownHub_canvasDirty) {
			Screen_Update();
			TownHub_canvasDirty = 0;
		}
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
		if (IO_KeyDown(DIK_ESCAPE) & 1)
			gGameState = GS_TOWN;
	} while (gGameState != GS_TOWN);
	if (gRestartCDROMTime) {
		gRestartCDROMTime = -1;
		CheckSFXQueue();
	}
	g_CardOrderFlag = 1;
	DoneTOWNButtons();
	DoneGareth();
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
}

extern int gPCNextButtI, gPCNextButtN;
extern int gDragButtI, gDragButtN;
extern int gPCNextPress[];
extern u8 gProcButtons;

#define IN_FIELD(hit, first, count) ((hit) > (first) && (hit) <= (first) + (count))

void Deep6Town(void)
{
	int pressed, hit, previous, field, row, op, index, slot, cursor, oldCursor;
	int currentDialog, currentInfo, resetDialog, resetInfo;
	int activeAVI, oldAVI, redraw, pending;
	char text[256];

	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	if (gInitGarethFlag)
		Deep6GarethTown();
	gTownScrollCommand = TOWNSCROLL_NONE;
	gLastScrollCommand = TOWNSCROLL_OFF;
	gArrowPress[0] = 0;
	gArrowPress[1] = 0;
	gPCStatusFlag = 0;
	NewPLoc(PLOC_TOWN);
	InitShopOp();
	InitOps();
	LoadTOWNButtons();
	DrawMain();
	TownAVI_SetInnCenter();
	TownAVI_fieldTyp = TOWNFIELD_NONE;
	TownAVI_fieldVal = -1;
	TownBuild(1);
	strcpy(iMsg0, townCall[gTownNumber]);
	iMsg1[0] = 0;
	iMsg2[0] = 0;
	DisplayTextAlign3(iMsg0, iMsg1, iMsg2, 1);
	resetDialog = 1;
	resetInfo = 1;
	TownHUB_pointerType = 0;
	UseMousePointer(mousePtr[MPTR_POINT]);
	oldCursor = 0;
	oldAVI = -1;
	activeAVI = 0;
	hit = 0;
	Card_SetTimerThread(CARDTIMER_STOP);
	pending = 0;
	while (gGameState == GS_TOWN) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		gTagFlag = 0;
		if (SB_Tag.field)
			SB_EraseTag(0);
		UpdateOps();
		CheckPCNEXTFields();
		currentDialog = 0;
		currentInfo = 0;
		if (!activeAVI)
			oldAVI = -1;
		activeAVI = 0;
		TownHUB_pointerType = 0;
		pressed = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		previous = hit;
		hit = abs(pressed);
		redraw = 0;
		if (gTownScrollCommand != gLastScrollCommand)
			redraw = 1;
		gLastScrollCommand = gTownScrollCommand;
		redraw |= TownAVI_Update(TownHub_handle);
		if (gNewInfoReady || gNewOpsReady || redraw) {
			TownBuild(0);
			gNewInfoReady = 0;
			gNewOpsReady = 0;
			resetDialog = 1;
			resetInfo = 1;
		}
		gTownScrollCommand = TOWNSCROLL_NONE;
		gArrowPress[0] = 0;
		gArrowPress[1] = 0;
		if (IN_FIELD(hit, gArrowButtI, gArrowButtN)) {
			if (gProcButtons & PROCBUTT_LEFTHELD) {
				pressed = abs(pressed) - 1;
				switch (buttVal[pressed]) {
				case 0:
					gTownScrollCommand = TOWNSCROLL_LEFT;
					gArrowPress[0] = 1;
					break;
				case 1:
					gTownScrollCommand = TOWNSCROLL_RIGHT;
					gArrowPress[1] = 1;
					break;
				}
			}
		} else if (IN_FIELD(hit, gPartyButtI, gPartyButtN)) {
			currentInfo = 1;
			if (pressed > 0) {
				if (gLocalN > 0) {
					Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
					field = buttVal[abs(pressed) - 1];
					gConPC = gLocalI[field];
					TownBuild(0);
				}
			} else if (gProcButtons & PROCBUTT_RIGHT) {
				gProcButtons &= ~PROCBUTT_RIGHT;
				if (gLocalN > 0) {
					row = buttVal[abs(pressed) - 1];
					if (gLocalI[row] != gConPC) {
						Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
						gConPC = gLocalI[row];
					}
					ClearInfoBarLine(1);
					PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
					TownBuild(0);
				}
			}
			if (previous != hit && gLocalN > 0) {
				sprintf(text, tshopstr[110], lpc[gLocalI[buttVal[abs(pressed) - 1]]].name);
				DisplayInfoBarLine(text, 1);
				resetInfo = 1;
			}
		} else if (IN_FIELD(hit, gPCNextButtI, gPCNextButtN)) {
			if (pressed > 0 && gLocalN > 0) {
				Audio__WavePlay(sfxHandle[SFX_PCNEXT], 0);
				pressed = abs(pressed) - 1;
				op = buttVal[pressed];
				gPCNextPress[op] = 200;
				UpdatePCPREVNEXT(op, buttX[pressed], buttY[pressed], 1);
				if (op)
					gConPC = LPCSTATUSNextButton(gConPC);
				else
					gConPC = LPCSTATUSPrevButton(gConPC);
				TownBuild(0);
				resetInfo = 1;
			}
		} else if (IN_FIELD(hit, gDragButtI, gDragButtN)) {
			if (!gMultiPlayer && pressed > 0) {
				if (SB_Tag.field)
					SB_FreeTag();
				slot = buttVal[abs(pressed) - 1];
				DragLPC(gLocalI[slot], slot);
				TownBuild(0);
			}
		} else if (IN_FIELD(hit, gShopOpButtI, gShopOpButtN)) {
			gTagFlag = 1;
			if (abs(pressed) != SB_Tag.field)
				ShopTag(abs(pressed) - 1, buttVal[abs(pressed) - 1]);
			currentInfo = 1;
			if (pressed > 0) {
				pressed = abs(pressed) - 1;
				field = buttVal[pressed];
				op = gShopOpVal[field];
				ClearShopOpGlow();
				gShopOpPress[field] = 200;
				UpdateShopBalls(gShopOpButtI, gShopOpButtN, 1);
				SB_DrawTag(1);
				UpdateRefList();
				SB_EraseTag(0);
				Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
				switch (op) {
				case SHOPOP_VALEIA:
					if (gTownNumber != TOWN_VALEIA) {
						DoneTown();
						gTownNumber = TOWN_VALEIA;
						InitTown(gTownNumber);
						TownBuild(0);
					}
					break;
				case SHOPOP_ISHADNHA:
					if (gTownNumber != TOWN_ISHADNHA) {
						DoneTown();
						gTownNumber = TOWN_ISHADNHA;
						InitTown(gTownNumber);
						TownBuild(0);
					}
					break;
				case SHOPOP_BRIMLOCHROON:
					if (gTownNumber != TOWN_BRIMLOCH) {
						DoneTown();
						gTownNumber = TOWN_BRIMLOCH;
						InitTown(gTownNumber);
						TownBuild(0);
					}
					break;
				case SHOPOP_REVIEW:
					if (gLocalN > 0) {
						if (SB_Tag.field)
							SB_FreeTag();
						ClearInfoBarLine(1);
						PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
						gShopOpGlow[field] = 0;
						TownBuild(0);
					}
					break;
				case SHOPOP_POOLGOLD:
					if (gLocalN > 0) {
						PoolPCGold(&lpc[gConPC], -1);
						gShopOpGlow[field] = 0;
					}
					break;
				}
				ShopTag(pressed, field);
				currentInfo = 0;
				resetInfo = 1;
				currentDialog = 0;
				resetDialog = 1;
			} else if (previous != hit) {
				pressed = abs(pressed) - 1;
				field = buttVal[pressed];
				op = gShopOpVal[field];
				switch (op) {
				case SHOPOP_VALEIA:
					if (gTownNumber == TOWN_VALEIA)
						sprintf(text, townCall[0]);
					else
						sprintf(text, tshopstr[107], townCall[0]);
					break;
				case SHOPOP_ISHADNHA:
					if (gTownNumber == TOWN_ISHADNHA)
						sprintf(text, townCall[1]);
					else
						sprintf(text, tshopstr[107], townCall[1]);
					break;
				case SHOPOP_BRIMLOCHROON:
					if (gTownNumber == TOWN_BRIMLOCH)
						sprintf(text, townCall[2]);
					else
						sprintf(text, tshopstr[107], townCall[2]);
					break;
				case SHOPOP_REVIEW:
					strcpy(text, tshopstr[112]);
					DisplayInfoBarLine(text, 1);
					break;
				case SHOPOP_POOLGOLD:
					sprintf(text, tshopstr[111], lpc[gConPC].name);
					DisplayInfoBarLine(text, 1);
					break;
				}
				DisplayInfoBarLine(text, 1);
				resetInfo = 1;
			}
		} else if (IN_FIELD(hit, gOpButtI, gOpButtN)) {
			gTagFlag = 1;
			if (abs(pressed) != SB_Tag.field) {
				field = abs(pressed) - 1;
				index = field - gOpButtI;
				ButtonTag(field, gOpBall[index][0]->size.width / 2, 5, gOpStr[index]);
			}
			currentInfo = 1;
			field = hit - 1;
			if (pressed > 0) {
				PressOp(field - gOpButtI);
				switch (buttVal[field]) {
				case OP_QUIT:
					if (SB_Tag.field)
						SB_FreeTag();
					strcpy(text, tshopstr[14]);
					if (YNReq(text)) {
						Card_SetTimerThread(CARDTIMER_START);
						PartyToInn();
						gGameState = GS_MAIN;
						Card_SetTimerThread(CARDTIMER_STOP);
					}
					break;
				case OP_LOADGAME:
					gGameState = GS_LOADGAME;
					break;
				case OP_OPTIONS:
					if (SB_Tag.field)
						SB_FreeTag();
					ConFig_Display(&lpc[gConPC], gConPC, gConPC);
					break;
				}
				TownBuild(0);
			} else if (previous != hit) {
				switch (buttVal[field]) {
				case OP_QUIT: strcpy(text, tshopstr[15]); break;
				case OP_LOADGAME: strcpy(text, tshopstr[17]); break;
				case OP_OPTIONS: strcpy(text, tshopstr[18]); break;
				}
				DisplayInfoBarLine(text, 1);
				resetInfo = 1;
			}
		} else if (IN_FIELD(hit, gSkullButtI, gSkullButtN)) {
		} else if (IN_FIELD(hit, gTownButtI, gTownButtN)) {
			if (pressed > 0) {
				gWipeX = gMousepos.x;
				gWipeY = gMousepos.y;
				if (TownAVI_fieldTyp == TOWNFIELD_SHOP) {
					currentDialog = 1;
					currentInfo = 1;
					if (TownAVI_fieldVal > 0)
						TownHUB_pointerType = 1;
					switch (TownAVI_fieldVal) {
					case 0: currentDialog = 0; currentInfo = 0; break;
					case TOWNSHOP_SMIT: if (gLocalN > 0) gGameState = GS_SMIT; break;
					case TOWNSHOP_HALL: if (gLocalN > 0) gGameState = GS_HALL; break;
					case TOWNSHOP_YARD: if (gLocalN > 0) gGameState = GS_YARD; break;
					case TOWNSHOP_INN: gGameState = GS_INN; break;
					case TOWNSHOP_MAGE: if (gLocalN > 0) gGameState = GS_MAGE; break;
					case TOWNSHOP_TAVERN: if (gLocalN > 0) gGameState = GS_TAVERN; break;
					case TOWNSHOP_TEMPLE: if (gLocalN > 0) gGameState = GS_TEMPLE; break;
					case TOWNSHOP_PAWN: if (gLocalN > 0) gGameState = GS_PAWN; break;
					case TOWNSHOP_DOJO: if (gLocalN > 0) gGameState = GS_DOJO; break;
					}
				} else if (TownAVI_fieldTyp == TOWNFIELD_GATE) {
					TownHUB_pointerType = 1;
					currentDialog = 1;
					currentInfo = 1;
					gSpokeEntryNum = TownAVI_fieldVal;
					if (gTownNumber == TOWN_BRIMLOCH && TownAVI_fieldVal == TOWNGATE_WHARF && !gPartyWarshipFlag)
						TownHUB_pointerType = 2;
					else if (gLocalN > 0)
						gGameState = GS_SPOKE;
				}
			} else if (pressed < 0) {
				if (gLocalN > 0 || TownAVI_fieldVal == TOWNSHOP_INN) {
					if (TownAVI_fieldTyp == TOWNFIELD_SHOP) {
						if (TownAVI_fieldVal > 0) {
							TownHUB_pointerType = 1;
							currentDialog = 1;
							currentInfo = 1;
							activeAVI = 1;
							if (TownAVI_fieldVal != oldAVI) {
								oldAVI = TownAVI_fieldVal;
								sprintf(text, tshopstr[13], shopstr[TownAVI_fieldVal]);
								DisplayInfoBarLine(text, 1);
								strcpy(iMsg1, shopstr[TownAVI_fieldVal]);
								iMsg2[0] = 0;
								DisplayTextAlign3(iMsg0, iMsg1, iMsg2, 1);
							}
							resetInfo = 1;
							resetDialog = 1;
						}
					} else if (TownAVI_fieldTyp == TOWNFIELD_GATE) {
						TownHUB_pointerType = 1;
						if (gTownNumber == TOWN_BRIMLOCH && TownAVI_fieldVal == TOWNGATE_WHARF && !gPartyWarshipFlag)
							TownHUB_pointerType = 2;
						currentDialog = 1;
						currentInfo = 1;
						activeAVI = 1;
						if (TownAVI_fieldVal != oldAVI) {
							oldAVI = TownAVI_fieldVal;
							if (gTownNumber == TOWN_BRIMLOCH && TownAVI_fieldVal == TOWNGATE_WHARF &&
							    !gPartyWarshipFlag)
								strcpy(text, tshopstr[177]);
							else
								strcpy(text, tshopstr[109]);
							DisplayInfoBarLine(text, 1);
							strcpy(iMsg1, tspokestr[(2 * gTownNumber + TownAVI_fieldVal) * 2]);
							strcpy(iMsg2, tspokestr[(2 * gTownNumber + TownAVI_fieldVal) * 2 + 1]);
							DisplayTextAlign3(iMsg0, iMsg1, iMsg2, 1);
						}
						resetInfo = 1;
						resetDialog = 1;
					}
				} else if (TownAVI_fieldTyp == TOWNFIELD_GATE ||
					(TownAVI_fieldTyp == TOWNFIELD_SHOP && TownAVI_fieldVal > 0)) {
					TownHUB_pointerType = 2;
					currentInfo = 1;
					activeAVI = 1;
					if (TownAVI_fieldVal != oldAVI) {
						oldAVI = TownAVI_fieldVal;
						strcpy(text, tshopstr[108]);
						DisplayInfoBarLine(text, 1);
						iMsg1[0] = 0;
						iMsg2[0] = 0;
						DisplayTextAlign3(iMsg0, iMsg1, iMsg2, 1);
						resetDialog = 0;
					}
					resetInfo = 1;
				}
			}
		} else if (pending) {
			TownHub_canvasDirty = 1;
			pending = 0;
		}
		if (!currentDialog && resetDialog) {
			strcpy(iMsg0, townCall[gTownNumber]);
			iMsg1[0] = 0;
			iMsg2[0] = 0;
			DisplayTextAlign3(iMsg0, iMsg1, iMsg2, 1);
			resetDialog = 0;
		}
		if (!currentInfo && resetInfo) {
			ClearInfoBarLine(1);
			resetInfo = 0;
		}
		cursor = TownAVI_pointerType * 10 + TownHUB_pointerType;
		if (cursor != oldCursor) {
			oldCursor = cursor;
			switch (TownHUB_pointerType) {
			case 0:
				switch (TownAVI_pointerType) {
				case 0: UseMousePointer(mousePtr[MPTR_POINT]); break;
				case 1: UseMousePointer(mousePtr[MPTR_WALK]); break;
				case 2: UseMousePointer(mousePtr[MPTR_WALK]); break;
				}
				break;
			case 1: UseMousePointer(mousePtr[MPTR_POINT]); break;
			case 2: UseMousePointer(mousePtr[MPTR_NOTARGET]); break;
			}
		}
		UpdateShopBalls(gShopOpButtI, gShopOpButtN, 0);
		if (SB_Tag.field) {
			if (!gTagFlag)
				SB_FreeTag();
			else
				SB_DrawTag(1);
		}
		UpdateRefList();
		if (TownHub_canvasDirty) {
			Screen_Update();
			TownHub_canvasDirty = 0;
		}
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	if (SB_Tag.field)
		SB_FreeTag();
	DoneTOWNButtons();
}

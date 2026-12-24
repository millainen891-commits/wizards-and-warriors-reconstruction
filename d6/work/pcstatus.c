#include <math.h>
#include <stdlib.h>
#include "netmsg.h"
#include "soundfx.h"
#include "audioc.h"
#include "bmp16.h"
#include "cardctrl.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "d6string.h"
#include "deep6.h"
#include "dialog.h"
#include "globals.h"
#include "journal.h"
#include "levelmap.h"
#include "menu.h"
#include "pccreate.h"
#include "pcinvent.h"
#include "pcmodel.h"
#include "pcskill.h"
#include "pcspell.h"
#include "pcstats.h"
#include "screen.h"
#include "shopball.h"
#include "soundefx.h"
#include "winmain.h"
#include "pcstatus.h"

Bmp16 *gSaveBall[SHOPBALL_NUMOF][NUM_BALLSTATES];
int gStatusJumpPC = -1, gStatusMouseWait = 0, gTHWVFlag = 0;
Bmp16 *gTownThumb = NULL;
int spellPageLoaded = 0;
int gExitButtI, gExitButtN;
extern Bmp16 *gSpellManaBall[], *gSpellHiName[], *gSpellButton[], *gSpellMPageBall[];

void DrawTownThumb(Bmp16 *thumb)
{
	Point pos;

	pos.x = SMALLVIEW_X;
	pos.y = SMALLVIEW_Y;
	D6_Bitmap_Draw16(gTownThumb, gCanvas, pos);
}

Bmp16 *CreateTownThumb(void)
{
	int x, y, sx, sy;
	double step_x = (double)WORLDVIEW_WIDTH / SMALLVIEW_WIDTH, step_y = (double)WORLDVIEW_HEIGHT / SMALLVIEW_HEIGHT;
	double px, py;
	u16 *dst, *row;
	Bmp16 *thumb = malloc(sizeof(Bitmap));

	thumb->size.width = SMALLVIEW_WIDTH;
	thumb->size.height = SMALLVIEW_HEIGHT;
	thumb->surface = malloc(SMALLVIEW_WIDTH * SMALLVIEW_HEIGHT * sizeof(u16));
	if (!thumb->surface)
		D6Err("DEEP6: Malloc Error On TownThumb");
	dst = (u16 *)thumb->surface;
	for (py = 0, y = 0; y < SMALLVIEW_HEIGHT; y++) {
		sy = (int)floor(py + 0.5);
		if (sy >= WORLDVIEW_HEIGHT)
			sy = WORLDVIEW_HEIGHT - 1;
		row = (u16 *)gCanvas->surface + sy * SCREEN_WIDTH + WORLDVIEW_X;
		for (px = 0, x = 0; x < SMALLVIEW_WIDTH; x++) {
			sx = (int)floor(px + 0.5);
			if (sx >= WORLDVIEW_WIDTH)
				sx = WORLDVIEW_WIDTH - 1;
			*dst++ = row[sx];
			px += step_x;
		}
		py += step_y;
	}
	return thumb;
}

int SetSTATButtons(PC *pc, int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	if (pc->experience >= pc->nextLevelExp)
		field = SetSHOPOPField(2, SHOPOP_LEVELUP, bopstr[6], 7, 208, field);
	else if (gPCDeleteFlag) {
		field = SetSHOPOPField(0, SHOPOP_RENAMEPC, bopstr[7], 7, 208, field);
		field = SetSHOPOPField(1, SHOPOP_DELETEPC, bopstr[8], 52, 208, field);
	}
	if (!gPCStatusFlag)
		field = SetSHOPOPField(3, SHOPOP_POOLGOLD, bopstr[9], 35, 286, field);
	field = SetSHOPOPField(4, SHOPOP_DONE, bopstr[10], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;

	gExitButtI = field;
	buttX[field] = SMALLVIEW_X;
	buttY[field] = SMALLVIEW_Y;
	buttVal[field] = 1;
	SetMField(buttX[field], buttY[field], buttX[field] + SMALLVIEW_WIDTH, buttY[field] + SMALLVIEW_HEIGHT);
	field++;
	gExitButtN = field - gExitButtI;
	return field;
}

void LoadSTATButtons(void)
{
	int i, j;

	for (i = 0; i < SHOPBALL_NUMOF; i++)
		for (j = 0; j < NUM_BALLSTATES; j++)
			gSaveBall[i][j] = gShopBall[i][j];
	for (i = 0; i < STATBALL_NUMOF; i++)
		for (j = 0; j < NUM_BALLSTATES; j++)
			gShopBall[i][j] = gStatBall[i][j];
	gShopBall[7][BALL_DOWN] = gShopBall[7][BALL_OVER] = gShopBall[7][BALL_UP] = NULL;
}

void DoneSTATButtons(void)
{
	int i, j;

	for (i = 0; i < SHOPBALL_NUMOF; i++)
		for (j = 0; j < NUM_BALLSTATES; j++)
			gShopBall[i][j] = gSaveBall[i][j];
}

void LoadSpellPage(void)
{
	if (spellPageLoaded)
		return;

	g_CardDupBackBuffer = 1;
	Card_SetTimerThread(CARDTIMER_START);
	gSpellMPage = Bmp16_LoadFromBMP("MANACIRCLE.BMP");
	gSpellMask = Bitmap_LoadFromBMP("SPELLMASK.BMP");
	gManaStencil = Bitmap_LoadFromBMP("MANASTEN.BMP");
	gSpellGrey = Bmp16_LoadFromBMP("PCST5DMG.BMP");
	gSpellGreyMask = Bitmap_LoadFromBMP("PCST5DMGX.BMP");
	gSpellManaBall[0] = Bmp16_LoadFromBMP("SPIRITMANA.BMP");
	gSpellManaBall[1] = Bmp16_LoadFromBMP("SUNMANA.BMP");
	gSpellManaBall[2] = Bmp16_LoadFromBMP("MOONMANA.BMP");
	gSpellManaBall[3] = Bmp16_LoadFromBMP("VINEMANA.BMP");
	gSpellManaBall[4] = Bmp16_LoadFromBMP("STONEMANA.BMP");
	gSpellManaBall[5] = Bmp16_LoadFromBMP("FIENDMANA.BMP");
	gSpellHiName[0] = Bmp16_MaskLoadFromBMP("SPIRITT.BMP", BMP_COLORKEY);
	gSpellHiName[1] = Bmp16_MaskLoadFromBMP("SUNT.BMP", BMP_COLORKEY);
	gSpellHiName[2] = Bmp16_MaskLoadFromBMP("MOONT.BMP", BMP_COLORKEY);
	gSpellHiName[3] = Bmp16_MaskLoadFromBMP("VINET.BMP", BMP_COLORKEY);
	gSpellHiName[4] = Bmp16_MaskLoadFromBMP("STONET.BMP", BMP_COLORKEY);
	gSpellHiName[5] = Bmp16_MaskLoadFromBMP("FIENDT.BMP", BMP_COLORKEY);
	gSpellButton[0] = Bmp16_LoadFromBMP("SPIRITD.BMP");
	gSpellButton[1] = Bmp16_LoadFromBMP("SUND.BMP");
	gSpellButton[2] = Bmp16_LoadFromBMP("MOOND.BMP");
	gSpellButton[3] = Bmp16_LoadFromBMP("VINED.BMP");
	gSpellButton[4] = Bmp16_LoadFromBMP("STONED.BMP");
	gSpellButton[5] = Bmp16_LoadFromBMP("FIENDD.BMP");
	gSpellMPageBall[0] = Bmp16_MaskLoadFromBMP("SPIRITBALL.BMP", BMP_COLORKEY);
	gSpellMPageBall[1] = Bmp16_MaskLoadFromBMP("SUNBALL.BMP", BMP_COLORKEY);
	gSpellMPageBall[2] = Bmp16_MaskLoadFromBMP("MOONBALL.BMP", BMP_COLORKEY);
	gSpellMPageBall[3] = Bmp16_MaskLoadFromBMP("VINEBALL.BMP", BMP_COLORKEY);
	gSpellMPageBall[4] = Bmp16_MaskLoadFromBMP("STONEBALL.BMP", BMP_COLORKEY);
	gSpellMPageBall[5] = Bmp16_MaskLoadFromBMP("FIENDBALL.BMP", BMP_COLORKEY);
	Card_SetTimerThread(CARDTIMER_STOP);
	spellPageLoaded = 1;
}

void UnloadSpellPage(void)
{
	int i;

	if (!spellPageLoaded)
		return;
	Bitmap_Free(gSpellMPage);
	Bitmap_Free(gSpellMask);
	Bitmap_Free(gManaStencil);
	Bitmap_Free(gSpellGrey);
	Bitmap_Free(gSpellGreyMask);
	for (i = 0; i < SCHOOL_NUMOF; i++)
		Bitmap_Free(gSpellMPageBall[i]);
	for (i = 0; i < SCHOOL_NUMOF; i++)
		Bitmap_Free(gSpellManaBall[i]);
	for (i = 0; i < SCHOOL_NUMOF; i++)
		Bitmap_Free(gSpellHiName[i]);
	for (i = 0; i < SCHOOL_NUMOF; i++)
		Bitmap_Free(gSpellButton[i]);
	spellPageLoaded = 0;
}

void InitI99Icons(void)
{
	long i;

	for (i = 0; i < I99ICON_NUMOF; i++)
		gI99Icon[i] = NULL;
}

void DoneI99Icons(void)
{
	long i;

	for (i = 0; i < I99ICON_NUMOF; i++) {
		if (gI99Icon[i])
			Bitmap_Free(gI99Icon[i]);
		gI99Icon[i] = NULL;
	}
}

int PCStatusSwitchBox(PC *member, int index, int context, int page)
{
	PC *player;
	int result, last_page, changed;
	int initial_index, initial_page;

	SetDialogWindow(DIALOGSIZE_SMALL);
	gPCModel = NULL;
	if (gTownThumb)
		Bitmap_Free(gTownThumb);
	gTownThumb = NULL;
	if (!gPCStatusFlag)
		gTownThumb = CreateTownThumb();
	InitI99Icons();
	LoadSTATButtons();
	player = member;
	initial_index = index;
	initial_page = page;
	changed = 0;
	gStatusMouseWait = 1;
	gJumpPCSelectDef = -1;
	spellPageLoaded = 0;
	for (;;) {
		CurrentPCLevel(player, 1);
		gStatusJumpPC = -1;
		InitShopOp();
		ClearOps();
		if (gPCStatusFlag == 1) {
			KillMoveSFX();
			UpdateReadyData(index);
			gLocalAckno = ACKNO_WAIT;
			NetMsg_REVIEW(index, 1);
			WaitForNetAckno();
		}
		gRefreshScreen = 1;
		do {
			last_page = page;
			switch (page) {
			case PCPAGE_STATS: result = PCStatBook(player, index, context); break;
			case PCPAGE_INVENTORY: result = PCInventory(player, index, context); break;
			case PCPAGE_SPELLBOOK:
				if (!spellPageLoaded)
					LoadSpellPage();
				result = PCSpellBook(player, index, context);
				break;
			case PCPAGE_SKILLS: result = PCSkillBook(player, index, context); break;
			case PCPAGE_JOURNAL: result = PCJournal(player, index, context); break;
			case PCPAGE_AUTOMAP: result = Levelmap_DoMapView(player, index, context); break;
			}
			page = 0;
			if (result & PCPAGE_SWITCH)
				page = result & 0xffff;
		} while (page);
		if (result & PCPAGE_NEWPC)
			changed = 1;
		if (gPCModel) {
			PCMUnloadModel();
			gPCModel = NULL;
		}
		gPCMModelInUse = 0;
		if (gPCStatusFlag == 1) {
			gLocalAckno = ACKNO_WAIT;
			NetMsg_REVIEW(index, 0);
			WaitForNetAckno();
		} else if (gPCStatusFlag == 0 && gLocalS[index]) {
			RecordPC(player, -1);
		}
		if ((result & PCPAGE_NEWPC) && gStatusJumpPC != -1) {
			page = result & 0xffff;
			if (gPCStatusFlag == 1) {
				index = gStatusJumpPC;
				player = &pc[index];
			} else if (gPCStatusFlag == 0) {
				index = gStatusJumpPC;
				player = &lpc[index];
			}
			Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
		} else
			break;
	}
	if (changed && index != initial_index)
		result = 1;
	if (last_page != initial_page)
		result = 1;
	DoneSTATButtons();
	if (gTownThumb) {
		Bitmap_Free(gTownThumb);
		gTownThumb = NULL;
	}
	if (spellPageLoaded) {
		UnloadSpellPage();
		spellPageLoaded = 0;
	}
	DoneI99Icons();
	gNewInfoReady = 1;
	gDrawMain = 1;
	gRefreshScreen = -1;
	return result;
}

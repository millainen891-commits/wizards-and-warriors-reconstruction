#include <stddef.h>
#include <fcntl.h>
#include <io.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "netmsg.h"
#include "segwrite.h"
#include "soundfx.h"
#include "spells.h"
#include "window.h"
#include "pcstatus.h"
#include "audioc.h"
#include "bmp16.h"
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
#include "jentry.h"
#include "langutil.h"
#include "lmouse.h"
#include "menu.h"
#include "monmdl.h"
#include "mousetim.h"
#include "msgreq.h"
#include "pcinvent.h"
#include "pcmodel.h"
#include "pcskill.h"
#include "pcspell.h"
#include "pcstats.h"
#include "pcsttext.h"
#include "screen.h"
#include "shopball.h"
#include "soundefx.h"
#include "textmsg.h"
#include "townsmit.h"
#include "winmain.h"
#include "mouse.h"
#include "rgb16.h"
#include "pccreate.h"

extern int ChooseSkill(PC *, int, int, const char *), ChooseSpell(PC *, int, int, const int *);
void LoadRoleButts(void), FreeRoleButts(void);

Bmp16 *gBackdrop;
Bmp16 *rosterPicHead[PORTRAIT_NUMOF];

#define PCSTAT_READY (0)
#define PCSTAT_DEAD (1)
#define PCSTAT_STONE (2)
#define PCSTAT_OTHERTOWN (3)
#define PCSTAT_MORGUE (4)
#define PCSTAT_ADVENTURE (5)

#define ABILREQ_CONTINUE (999)
#define GOBUTT_DONE (1)
#define GOBUTT_CONTINUE (2)

#define ABILMARK_RAISED (1)
#define ABILMARK_LIT (2)
#define ABILMARK_WASLIT (4)

struct { int start, multiplier, divisor; } expBase[ROLE_NUMOF] = {
	{1000, 3, 2},
	{1100, 3, 2},
	{1100, 3, 2},
	{900, 3, 2},
	{1100, 3, 2},
	{1200, 3, 2},
	{1200, 3, 2},
	{1200, 3, 2},
	{1100, 3, 2},
	{1200, 3, 2},
	{1300, 3, 2},
	{1300, 3, 2},
	{1500, 3, 2},
	{1500, 3, 2},
	{1500, 3, 2}
};

int GendAbil[GENDER_NUMOF][ABILITY_NUMOF] = {
	{1, 0, 0, 0, 0, 1, 0, 0},
	{0, 0, 0, 0, 1, 0, 0, 1}
};

u8 RoleAbilRank[ROLE_NUMOF][ABILITY_NUMOF] = {
	{0, 5, 4, 3, 6, 7, 2, 1},
	{1, 6, 2, 4, 3, 7, 5, 0},
	{2, 6, 7, 1, 5, 4, 0, 3},
	{3, 4, 1, 6, 0, 2, 5, 7},
	{0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0}
};

int ClanAbil[CLAN_NUMOF][ABILITY_NUMOF] = {
	{0, 0, 0, 0, 0, 0, 0, 0},
	{-1, 2, 0, 0, 1, -1, 0, -1},
	{2, -1, 0, 0, -2, 1, 0, 0},
	{-2, 0, 0, 2, 0, -2, 0, 2},
	{-3, 0, 2, 0, 3, -2, 0, 0},
	{3, 2, 2, -3, -4, 0, 0, 0},
	{-1, 0, 1, 0, 2, -1, -1, 0},
	{2, -2, 0, 0, 0, 2, 0, -2},
	{-2, 1, 0, 2, 2, -3, 0, 0},
	{2, 0, 0, -2, 2, 0, -2, 0}
};

int rolebonus[ROLE_NUMOF] = {6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 0, 0, 0};
u8 roleMinAbil[ROLE_NUMOF][ABILITY_NUMOF] = {
	{9, 0, 0, 0, 0, 8, 0, 0},
	{0, 9, 0, 0, 0, 0, 8, 0},
	{0, 0, 9, 0, 0, 0, 0, 8},
	{0, 0, 0, 9, 8, 0, 0, 0},
	{8, 0, 8, 9, 9, 8, 0, 0},
	{0, 10, 0, 10, 8, 0, 8, 0},
	{8, 8, 0, 10, 10, 8, 8, 0},
	{8, 0, 10, 8, 8, 8, 0, 10},
	{12, 0, 0, 8, 8, 12, 0, 8},
	{8, 8, 10, 8, 10, 8, 10, 8},
	{8, 8, 8, 10, 10, 8, 10, 8},
	{0, 10, 10, 0, 0, 8, 10, 10},
	{15, 15, 15, 15, 15, 15, 15, 15},
	{15, 15, 15, 15, 15, 15, 15, 15},
	{15, 15, 15, 15, 15, 15, 15, 15}
};

int CharHtWt[CLAN_NUMOF][GENDER_NUMOF][2] = {
	{{506, 150}, {504, 110}},
	{{508, 125}, {506, 100}},
	{{406, 195}, {404, 175}},
	{{400, 85}, {310, 80}},
	{{306, 60}, {303, 50}},
	{{500, 265}, {500, 265}},
	{{510, 170}, {508, 155}},
	{{404, 175}, {402, 165}},
	{{306, 70}, {304, 60}},
	{{600, 200}, {600, 190}}
};

struct { int die, divisor; } CharHD[ROLE_NUMOF] = {
	{10, 4},
	{5, 8},
	{7, 6},
	{6, 7},
	{8, 6},
	{6, 7},
	{10, 5},
	{12, 4},
	{14, 4},
	{8, 6},
	{8, 6},
	{5, 8},
	{10, 6},
	{12, 6},
	{12, 4}
};

u8 skilltable[SKILL_NUMOF][ROLE_NUMOF] = {
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{1, 0, 0, 1, 1, 1, 1, 1, 1, 0, 1, 0, 1, 1, 1},
	{1, 0, 0, 1, 1, 1, 1, 1, 1, 0, 1, 0, 1, 1, 1},
	{1, 0, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1},
	{1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
	{1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1},
	{1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1},
	{1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1},
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 1, 1, 0},
	{0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0},
	{0, 0, 1, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 1, 1},
	{0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0},
	{0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 1, 1, 1, 0},
	{0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0},
	{0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1},
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0},
	{1, 0, 0, 0, 1, 0, 1, 1, 1, 0, 0, 0, 0, 1, 1},
	{1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1},
	{0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0},
	{0, 0, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 0},
	{0, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1},
	{0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 1, 0, 1, 1, 0},
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0}
};

int gStatusPCIdx;
int gPCCRJournalPCSlot;

int gStatusPCCameraIdx;
int gWVFlag;
int gExitN;
int gExitI;

i16 ClanResist[CLAN_NUMOF][RESIST_NUMOF] = {
	{0, 0, 15, 5, 25, 15, 0, 0, 0, 5, 5, 100, 0, 0, 10, 0},
	{10, 0, 25, 0, 15, 10, 0, 0, 0, 0, 0, 100, 10, 0, 15, 0},
	{0, 25, 0, 5, 15, 5, 25, 0, 5, 15, 0, 100, 0, 0, 0, 0},
	{5, 0, 0, 15, 50, 5, 0, 0, 0, 0, 0, 100, 10, 0, 0, 0},
	{20, 0, 15, 0, 20, 35, 0, 0, 0, 0, 0, 100, 10, 0, 0, 0},
	{20, 0, 30, 0, 5, 0, 0, 15, 0, 10, 0, 100, 15, 0, 15, 0},
	{5, 0, 0, 5, 50, 5, 10, 0, 10, 0, 15, 100, 0, 0, 0, 0},
	{5, 15, 0, 20, 5, 0, 15, 10, 0, 15, 10, 100, 10, 0, 10, 0},
	{10, 0, 25, 25, 0, 0, 25, 0, 0, 0, 0, 100, 0, 0, 25, 0},
	{10, 0, 0, 10, 15, 0, 0, 15, 0, 25, 25, 100, 0, 20, 0, 0}
};

char *serialIDtagrev = "BWD006280WWD#RES";
int gCurrBackdrop = -1;
const char *backname[] = {"SHOPINN.BMP", "PCST5DH.BMP"};
int gCurrOvlydrop = -1;
const char *ovlyname[] = {
	"PCST5DI.BMP", "PCST5DM.BMP", "PCST5DS.BMP", "PCST5DJ.BMP", "PCST4DX.BMP", "PCST4DB.BMP", "PCST5DA.BMP", "PCST5DB.BMP", "PCST5DP.BMP"
};

int gBookButtI;
int gBookButtN;
int gCurrSpellHead = -1;
int roleok[ROLE_NUMOF];
Bmp16 *gSpellHead = NULL;
i16 ACBodyPart[ARMORTYPE_NUMOF] = {40, 30, 20, 15, 15, 0};
Bmp16 *roleIcon[ROLE_NUMOF];
i16 PCButtX[12] = {22, 89, 156, 223, 22, 89, 156, 223, 156, 223, 290, 357};
i16 PCButtY[12] = {87, 87, 87, 87, 179, 179, 179, 179, 271, 271, 271, 271};
i16 BookDrawX[3] = {21, 109, 199};
i16 BookDrawY[3] = {224, 224, 224};
i16 BookSelectX[3] = {21, 110, 199};
i16 BookSelectY[3] = {224, 224, 224};
int gPartyOut = 0;
int pcDeleteFlag = 0;
int gCreateFlag = 0;
i16 SpellTypeAbil[SCHOOL_NUMOF] = {
	ABILITY_SPIRITUALITY, ABILITY_INTELLECT, ABILITY_WILL, ABILITY_SPIRITUALITY, ABILITY_INTELLECT, ABILITY_WILL
};

int gAbilMarkerFlag = 0;
i16 AbilMarker[ABILITY_NUMOF] = {0, 0, 0, 0, 0, 0, 0, 0};
i16 AbilX[ABILITY_NUMOF] = {141, 141, 141, 141, 141, 141, 141, 141};
i16 AbilY[ABILITY_NUMOF] = {290, 196, 214, 308, 326, 344, 232, 250};
i16 AbilButtX[ABILITY_NUMOF] = {15, 15, 15, 15, 15, 15, 15, 15};
i16 AbilButtY[ABILITY_NUMOF] = {286, 192, 210, 304, 322, 340, 228, 246};
int gInitInnFlag = 0;
int gPortraitsLoaded = 0;
int gRoleIconsLoaded = 0;
int gSpellBookUp = -1;
i16 picPort[CLAN_NUMOF][GENDER_NUMOF][2] = {
	{{0, 9}, {9, 9}},
	{{18, 3}, {21, 3}},
	{{24, 4}, {28, 3}},
	{{31, 3}, {34, 3}},
	{{37, 3}, {40, 3}},
	{{45, 1}, {52, 1}},
	{{46, 1}, {54, 1}},
	{{43, 1}, {44, 1}},
	{{47, 1}, {51, 1}},
	{{48, 1}, {53, 1}}
};

int gInnRecallFlag = 0;
char lptabil[] = {30, 0}, rptabil[] = {31, 0};
Bmp16 *gOvlydrop;
extern void PCDrawAbil(PC *, int, int);
extern int SpellCount(const PC *, int, int, int);
int gBookPress[PCBOOK_NUMOF];
extern int Random(int);
int XAbil[ROLE_NUMOF][ABILITY_NUMOF];
extern int RollHpMax(PC *);
Camera WVCamera;
extern Bmp16 *gPicButt;
extern void PCNameSet(PC *);
int gSkillButtI;
int gSkillButtN;
Bmp16 *picIcon[12];
extern int gProcButtons;
int gPCSpellSelect;

RosterHeader rosterHead;

int gNumInRoster;
extern Bmp16 *gSpellButton[];
int rolerem[ROLE_NUMOF];

int roll[ABILITY_NUMOF];
int gABPnts;

void ClearWeapons(PC *p);
void SetPCThHc(PC *p);
void DeletePCFromRoster(int slot);
int ChooseSpellReq(PC *p, int field, int school, int selected, int hover, int draw, const int *cap);
int ChooseSkillReq(PC *p, int field, int selected, int draw);
void DoneTINNButtons(void);

int UpdatePcstBookFields(void)
{
	int i, expired = 0;

	for (i = 0; i < PCBOOK_NUMOF; i++) {
		if (!gBookPress[i])
			continue;
		if (gBookPress[i] > g_frameMS)
			gBookPress[i] -= g_frameMS;
		else {
			gBookPress[i] = 0;
			expired = 1;
		}
	}
	return expired;
}

int SetPcstBookFields(int field, int selected, int draw)
{
	long i;
	int state;
	Point at;

	gBookButtI = field;
	for (i = 0; i < PCBOOK_NUMOF; i++) {
		state = i == selected;
		if (gBookPress[i])
			state = 2;
		at.x = 108 + 34 * i;
		at.y = 88;
		if (draw) {
			D6_Bitmap_XDraw16(gPcstIcon[i][state], gCanvas, at);
			if (g_CardFlag)
				Screen_UpdateArea(at, gPcstIcon[i][state]->size);
		}
		buttX[field] = at.x;
		buttY[field] = at.y;
		buttVal[field] = i;
		SetMField(buttX[field], buttY[field],
		    buttX[field] + gPcstIcon[i][BALL_UP]->size.width,
		    buttY[field] + gPcstIcon[i][BALL_UP]->size.height);
		field++;
	}
	gBookButtN = field - gBookButtI;
	return field;
}

int GetMaxAirSupply(int index, int base)
{
	int skill, total;

	gMonster[index].baseMaxAir = base + 10;
	gMonster[index].breathElapsed = 0;
	if (index >= MAX_PC)
		total = gMonster[index].baseMaxAir;
	else {
		skill = pc[index].skills[SKILL_ATHLETICS];
		if (skill > 3000)
			skill = 3000;
		gMonster[index].baseMaxAir += skill / 50;
		total = gMonster[index].baseMaxAir;
		if (PCHaveEquipped(&pc[index], ITEMID_UNDERWATERHELM) != -1) {
			total += 120;
			if (PCHaveEquipped(&pc[index], ITEMID_UNDERWATERBREATHER) != -1)
				total += 600;
		}
	}
	return total;
}

int GetCurrAirSupply(int index)
{
	int slot, total = gMonster[index].baseAir;

	if (index < MAX_PC) {
		PC *p = &pc[index];
		slot = PCHaveEquipped(p, ITEMID_UNDERWATERHELM);
		if (slot != -1) {
			total += pc[index].inventory[slot].quantity;
			slot = PCHaveEquipped(p, ITEMID_UNDERWATERBREATHER);
			if (slot != -1)
				total += pc[index].inventory[slot].quantity;
		}
	}
	return total;
}

int ChangeAirSupply(int index, int base)
{
	gMonster[index].maxAir = GetMaxAirSupply(index, base);
	return gMonster[index].currentAir = GetCurrAirSupply(index);
}

int PCList[MAX_ROSTER];
int gABPntAdd[ABILITY_NUMOF];

void UseAirSupply(int index, int amount)
{
	int slot;

	if (OKHasTrait(index, TRAIT_IRONLUNG))
		amount -= amount / 2;
	gMonster[index].currentAir -= amount;
	do {
		if (index >= MAX_PC)
			break;
		slot = PCHaveEquipped(&pc[index], ITEMID_UNDERWATERHELM);
		if (slot == -1)
			break;
		if (amount < pc[index].inventory[slot].quantity) {
			pc[index].inventory[slot].quantity -= amount;
			return;
		}
		amount -= pc[index].inventory[slot].quantity;
		pc[index].inventory[slot].quantity = 0;
		slot = PCHaveEquipped(&pc[index], ITEMID_UNDERWATERBREATHER);
		if (slot == -1)
			break;
		if (amount < pc[index].inventory[slot].quantity) {
			pc[index].inventory[slot].quantity -= amount;
			return;
		}
		amount -= pc[index].inventory[slot].quantity;
		pc[index].inventory[slot].quantity = 0;
	} while (0);
	if (amount < gMonster[index].baseAir)
		gMonster[index].baseAir -= amount;
	else
		gMonster[index].baseAir = 0;
	gMonster[index].breathElapsed = 0;
}

void RefreshAirSupply(int index)
{
	int slot;

	if (index < MAX_PC) {
		slot = PCHaveEquipped(&pc[index], ITEMID_UNDERWATERHELM);
		if (slot != -1)
			pc[index].inventory[slot].quantity = 120;
		slot = PCHaveEquipped(&pc[index], ITEMID_UNDERWATERBREATHER);
		if (slot != -1)
			pc[index].inventory[slot].quantity = 600;
	}
	gMonster[index].breathElapsed = 0;
	gMonster[index].breathDelay = 4000;
	gMonster[index].baseAir = gMonster[index].baseMaxAir;
	gMonster[index].currentAir = gMonster[index].maxAir;
}

char *InvName(ItemSlot *inv)
{
	int named = (inv->flags & INV_IDENTIFIED) != 0;

	if (named)
		return inv->enchant.name;
	return Item[inv->id].alternateName;
}

Bmp16 *LoadPCPortrait(int id)
{
	char path[80];

	SetFileNum("PCHEAD00.BMP", zStr, id);
	sprintf(path, "portrait/%s", zStr);
	return Bmp16_LoadFromBMP(path);
}

Bmp16 *FreePCPortrait(Bmp16 *bitmap)
{
	if (bitmap)
		Bitmap_Free(bitmap);
	return NULL;
}

void InitWVCamera(int slot)
{
	Size size;
	Point origin;
	vec3_t position;

	VectorCopy(gMonster[slot].position, position);
	origin.x = SMALLVIEW_X;
	origin.y = SMALLVIEW_Y;
	size.width = SMALLVIEW_WIDTH;
	size.height = SMALLVIEW_HEIGHT;
	position[1] += gMonster[slot].height - 113.0f;
	Camera_Init(&WVCamera, gCanvas, position, size, origin);
	WVCamera.angle[0] = PCCamRotation[slot][0];
	WVCamera.angle[1] = gMonster[slot].rotation[1];
	WVCamera.angle[2] = PCCamRotation[slot][2];
	Camera_UpdateMatrix(&WVCamera);
	WVCamera.depth = gCamera->depth;
}

void UpdateWVWindow(void)
{
	Point at;
	Size area;

	at.x = SMALLVIEW_X;
	at.y = SMALLVIEW_Y;
	area.width = SMALLVIEW_WIDTH;
	area.height = SMALLVIEW_HEIGHT;
	if (g_CardFlag)
		Card_CompleteScene(SCENE_SMALLVIEW);
	else
		Screen_UpdateArea(at, area);
}

void ShowWorldView(int refresh)
{
	int size = gWorldViewSize;
	int x = gWorldView_x, y = gWorldView_y, w = gWorldView_w, h = gWorldView_h;

	gWorldViewSize = 0;
	gWorldView_x = SMALLVIEW_X;
	gWorldView_y = SMALLVIEW_Y;
	gWorldView_w = SMALLVIEW_WIDTH;
	gWorldView_h = SMALLVIEW_HEIGHT;
	GetMonsterRamping();
	D6PCStatusProcessSpoke(&WVCamera, gStatusPCCameraIdx);
	gWorldViewSize = size;
	gWorldView_x = x;
	gWorldView_y = y;
	gWorldView_w = w;
	gWorldView_h = h;
	if (refresh)
		UpdateWVWindow();
}

int roster_fd;

void SaveRosterHead(void)
{
	_lseek(roster_fd, 0, SEEK_SET);
	write(roster_fd, &rosterHead, sizeof(rosterHead));
}

void LoadPC(int slot, PC *dest)
{
	_lseek(roster_fd, rosterHead.offset[slot], SEEK_SET);
	read(roster_fd, dest, sizeof(*dest));
}

void SavePC(int slot, const PC *src, int status)
{
	rosterHead.offset[slot] = sizeof(rosterHead) + slot * sizeof(PC);
	_lseek(roster_fd, rosterHead.offset[slot], SEEK_SET);
	write(roster_fd, src, sizeof(*src));
	rosterHead.status[slot] = status;
	SaveRosterHead();
}

void RecordPC(const PC *p, int status)
{
	int slot = p->rosterSlot;

	roster_fd = open("ROSTER.DAT", O_RDWR | O_BINARY);
	if (roster_fd == -1)
		D6Err("DEEP6: Can't Open ROSTER.DAT");
	_lseek(roster_fd, 0, SEEK_SET);
	read(roster_fd, &rosterHead, sizeof(rosterHead));
	if (!rosterHead.offset[slot]) {
		status = 0;
		D6Debug("DEEP6: RecordPC PCPtr == 0 Error", 1);
	} else {
		_lseek(roster_fd, rosterHead.offset[slot], SEEK_SET);
		write(roster_fd, p, sizeof(*p));
	}
	if (status != -1) {
		rosterHead.status[slot] = status;
		SaveRosterHead();
	}
	close(roster_fd);
}

void DrawPCGrave(PC *p, int slot)
{
	int x = 115 + 69 * (slot % 3), y = 54 + 111 * (2 - slot / 3);
	int head;
	char name[80];
	Point at;

	at.x = x; at.y = y;
	D6_Bitmap_Draw16(gPicButt, gCanvas, at);
	D6_Canvas_OutLArea(gCanvas, x - 1, y - 1, gPicButt->size.width + 2, gPicButt->size.height + 2, COLOR_BLACK);
	head = GetDeadPortraitNum(p);
	if (!gDeadPortrait[head])
		gDeadPortrait[head] = LoadDeadPortrait(head);
	at.x += 4; at.y += 4;
	D6_Bitmap_Draw16(gDeadPortrait[head], gCanvas, at);
	strcpy(name, p->name);
	UpperAllName(name);
	Text_FGSGSTR(4, name, x + 30 - Font_StrWidth(4, name) / 2, !(slot % 2) ? y - 13 : y + 68, COLOR_GOLD, COLOR_BLACK);
}

PC tempPC;

void PartyToTempleGraveyard(void)
{
	long i;
	int grave, marked[MAX_ROSTER];
	Bmp16 *back;
	Point at;
	char archive[80];

	gLocalN = 0;
	for (i = 0; i < MAX_PC; i++)
		gLocalS[i] = 0;
	gConPC = 0;
	back = Bmp16_LoadFromBMP("HELLBACK.BMP");
	at.x = WORLDVIEW_X; at.y = WORLDVIEW_Y;
	D6_Bitmap_Draw16(back, gCanvas, at);
	roster_fd = open("ROSTER.DAT", O_RDWR | O_BINARY);
	if (roster_fd == -1)
		D6Err("DEEP6: Can't Open ROSTER.DAT");
	_lseek(roster_fd, 0, SEEK_SET);
	read(roster_fd, &rosterHead, sizeof(rosterHead));
	close(roster_fd);
	memset(marked, 0, sizeof(marked));
	for (i = 0; i < sizeof(marked) / sizeof(marked[0]); i++) {
		if (rosterHead.status[i] == ROSTER_OUT)
			marked[i] = 1;
	}
	strcpy(archive, "D6ARCHIV.DAT");
	if (!access(archive, 0)) {
		UseMousePointer(mousePtr[MPTR_HOURGLASS]);
		RestoreArchive(archive);
	}
	roster_fd = open("ROSTER.DAT", O_RDWR | O_BINARY);
	if (roster_fd == -1)
		D6Err("DEEP6: Can't Open ROSTER.DAT");
	_lseek(roster_fd, 0, SEEK_SET);
	read(roster_fd, &rosterHead, sizeof(rosterHead));
	for (i = grave = 0; i < MAX_ROSTER; i++) {
		rosterHead.status[i] = ROSTER_INN;
		if (marked[i]) {
			LoadPC(i, &tempPC);
			if (tempPC.status < STATUS_DEAD)
				tempPC.status = STATUS_DEAD;
			tempPC.currentHP = 0;
			DrawPCGrave(&tempPC, grave++);
			SavePC(i, &tempPC, rosterHead.status[i]);
		}
	}
	_lseek(roster_fd, 0, SEEK_SET);
	write(roster_fd, &rosterHead, sizeof(rosterHead));
	close(roster_fd);
	SaveArchive(archive);
	UseMousePointer(mousePtr[MPTR_POINT]);
	nMouseFields = 0;
	ClearMouseButtons();
	ClearKeyStates();
	nMouseFields = 0;
	gNewInfoReady = 1;
	ClearOps();
	DrawMain();
	PCTownUpdate(gConPC, 0);
	at.x = 67; at.y = 286;
	D6_Bitmap_XDraw16(gStatBall[4][BALL_UP], gCanvas, at);
	nMouseFields = 0;
	Screen_Update();
	gProcButtons = 0;
	while (gGameState == GS_GRAVEYARD) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (gProcButtons & (PROCBUTT_LEFT | PROCBUTT_RIGHT)) {
			at.x = 67; at.y = 286;
			Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
			D6_Bitmap_XDraw16(gStatBall[4][BALL_OVER], gCanvas, at);
			Screen_Update();
			gProcButtons = 0;
			gGameState = GS_TOWN;
		}
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	gGameState = GS_TOWN;
	Bitmap_Free(back);
}

void PartyResetToInn(void)
{
	int i, archived;

	roster_fd = open("ROSTER.DAT", O_RDWR | O_BINARY);
	if (roster_fd == -1)
		return;
	_lseek(roster_fd, 0, SEEK_SET);
	read(roster_fd, &rosterHead, sizeof(rosterHead));
	strcpy(zStr, "D6ARCHIV.DAT");
	archived = 0;
	if (!access(zStr, 0))
		archived = 1;
	for (i = 0; i < MAX_ROSTER; i++) {
		if (!archived)
			rosterHead.status[i] = ROSTER_INN;
		if (rosterHead.status[i] == ROSTER_PARTY)
			rosterHead.status[i] = ROSTER_INN;
	}
	SaveRosterHead();
	close(roster_fd);
}

void PartyToInn(void)
{
	int i;

	if (gLocalN <= 0)
		return;
	roster_fd = open("ROSTER.DAT", O_RDWR | O_BINARY);
	if (roster_fd == -1)
		D6Err("DEEP6: Can't Open ROSTER.DAT");
	_lseek(roster_fd, 0, SEEK_SET);
	read(roster_fd, &rosterHead, sizeof(rosterHead));
	for (i = 0; i < gLocalN; i++) {
		_lseek(roster_fd, rosterHead.offset[lpc[gLocalI[i]].rosterSlot], SEEK_SET);
		write(roster_fd, &lpc[gLocalI[i]], sizeof(PC));
		rosterHead.status[lpc[gLocalI[i]].rosterSlot] = ROSTER_INN;
	}
	SaveRosterHead();
	close(roster_fd);
	gLocalN = 0;
	for (i = 0; i < MAX_PC; i++) {
		gLocalS[i] = 0;
		gLocalI[i] = 0;
	}
}

int CarryLoad(const PC *p)
{
	int i, id, left, right, amount, weight;

	left = -1;
	right = -1;
	weight = 0;
	for (i = 0; i < PACK_NUMOF; i++) {
		id = p->inventory[i].id;
		if (id) {
			if (Item[id].type == ITEMTYPE_STORAGE) {
				if (!Item[id].subtype)
					left = i;
				else if (Item[id].subtype == 1)
					right = i;
			}
			if (Item[id].type == ITEMTYPE_GOLD)
				amount = 0;
			else if (Item[id].flags & ITEM_STACK)
				amount = Item[id].weight * p->inventory[i].quantity;
			else
				amount = Item[id].weight;
			weight += amount;
		}
	}
	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		id = p->inventory[i].id;
		if (id) {
			if (Item[id].type == ITEMTYPE_GOLD)
				amount = 0;
			else if (Item[id].flags & ITEM_STACK)
				amount = Item[id].weight * p->inventory[i].quantity;
			else
				amount = Item[id].weight;
			weight += amount;
		}
	}
	if (left != -1 && right != -1)
		return weight;
	return weight;
}

void ResetPC(PC *p)
{
	long i;

	memset(p, 0, sizeof(*p));
	p->name[0] = 0;
	p->gender = -1;
	p->clan = -1;
	p->role = -1;
	p->alignment = -1;
	p->alignType = -1;
	for (i = 0; i < ABILITY_NUMOF; i++)
		p->ability[i] = 0;
	p->age = 0;
	p->weight = 0;
	p->height = 0;
	p->worldHeight = 0;
	p->speed = 0;
	p->currentHP = 0;
	p->maxHP = 0;
	memset(p->mana, 0, sizeof(p->mana));
	memset(p->maxMana, 0, sizeof(p->maxMana));
	p->status = -1;
	p->maxFatigue = -1;
	p->fatigue = -1;
	p->experience = -1;
	p->level = 0;
	p->unk_011A = -1;
	p->gold = -1;
	p->points = -1;
	p->unk_274E = -1;
	p->model = -1;
	p->portrait = -1;
	p->orderOps.banner = 0;
	p->orderOps.stoneOp = STONEOP_NORMAL;
	p->orderOps.follow = 1;
	p->form = FORM_NORMAL;
	p->townNumber = 0;
	p->formDuration = 0;
	p->training = 0;
	p->bankGold = 0;
}

void AlignString(const PC *p, char *out)
{
	int level, score;

	*out = 0;
	if (p->alignment == -1)
		return;

	score = p->alignType / 10;
	if (score < 0)
		score = 0;
	else if (score > 9)
		score = 9;
	switch (score) {
	case 0: case 1: case 2: case 3: case 4:
	case 5: case 6: case 7: case 8: case 9:
		break;
	}
	level = p->alignment / 33;
	if (level < 0)
		level = 0;
	else if (level > 2)
		level = 2;
	strcat(out, alignstr[level]);
}

void StatusString(const PC *p, char *out)
{
	int i, clear, ratio;
	const char *label;

	*out = 0;
	if (p->status) {
		strcpy(out, statusstr[p->status]);
	} else {
		clear = 1;
		for (i = 0; i < AFFLICT_NUMOF && clear; i++)
			if (i != AFFLICT_POISONINTERVAL && i != AFFLICT_POISONTIMER && p->affliction[i] > 0)
				clear = 0;
		ratio = 10 * p->fatigue / p->maxFatigue;
		if (ratio < 0)
			ratio = 0;
		else if (ratio > 10)
			ratio = 10;
		switch (ratio) {
		case 0: case 1:
			if (clear)
				strcpy(out, statusstr[0]);
			break;
		case 2: case 3: case 4:
			label = fatstr[0];
			goto copy_fatigue;
		case 5: case 6:
			label = fatstr[1];
			goto copy_fatigue;
		case 7: case 8:
			label = fatstr[2];
			goto copy_fatigue;
		case 9: case 10:
			label = fatstr[3];
copy_fatigue:
			strcpy(out, label);
			break;
		}
	}
}

void ReEquip(PC *p)
{
	long resistance;
	int old_primary, armor_value, value, j, defense[ARMORTYPE_NUMOF], armor[ARMORTYPE_NUMOF], resist[ARMORTYPE_NUMOF][RESIST_NUMOF], id;
	int ammo_type, i, defense_value, armor_bonus, old_alternate, resist_value;

	for (i = 0; i < PACK_NUMOF; i++)
		p->inventory[i].flags &= ~INV_EQUIPPED;
	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		if (p->inventory[i].id)
			p->inventory[i].flags |= INV_EQUIPPED;
		else
			p->inventory[i].flags = 0;
	}
	old_primary = p->equipment[EQUIP_PRIMARY];
	old_alternate = p->equipment[EQUIP_ALTERNATE];
	ClearWeapons(p);
	p->armor = 0;
	p->armorRating = 0;
	p->shield = 0;
	SetPCThHc(p);
	memcpy(p->adjustedResist, p->resist, sizeof(p->resist));
	memset(armor, 0, sizeof(armor));
	memset(defense, 0, sizeof(defense));
	memset(resist, 0, sizeof(resist));
	armor_bonus = 0;
	ammo_type = -1;
	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		id = p->inventory[i].id;
		if (id == 0)
			continue;
		if (Item[id].cursed == 1)
			p->inventory[i].flags |= INV_CURSED;
		switch (Item[id].type) {
		case ITEMTYPE_WEAPON:
			if (Item[id].flags & ITEM_2NDHAND) {
				if (!Item[id].subtype) {
					if (Item[id].flags & ITEM_2HANDED)
						p->equipment[EQUIP_PRIMARY] = i;
					else
						p->equipment[EQUIP_SECONDARY] = i;
				} else if (p->equipment[EQUIP_ALTERNATE] == -1)
					p->equipment[EQUIP_ALTERNATE] = i;
			} else {
				if (!Item[id].subtype)
					p->equipment[EQUIP_PRIMARY] = i;
				else if (p->equipment[EQUIP_ALTERNATE] == -1)
					p->equipment[EQUIP_ALTERNATE] = i;
			}
			if (Item[id].subtype == WEAPONTYPE_RANGE)
				ammo_type = Item[id].ammunition;
			break;
		case ITEMTYPE_AMMO:
			if (p->quiver == -1 && Item[id].subtype == ammo_type)
				p->quiver = i;
			break;
		case ITEMTYPE_ARMOR:
			if (Item[id].subtype >= 0 && Item[id].subtype < ARMORTYPE_NUMOF) {
				value = p->inventory[i].enchant.armor;
				armor[Item[id].subtype] += value;
				defense[Item[id].subtype] += p->inventory[i].enchant.parry;
				for (resistance = 0; resistance < RESIST_NUMOF; resistance++)
					resist[Item[id].subtype][resistance] += p->inventory[i].enchant.resist[resistance];
				if (Item[id].flags & ITEM_FULLSUIT)
					armor_bonus = 1;
			} else {
				sprintf(zStr, "%s ARMOR Invalid SUBTYPE=%d", Item[id].name, Item[id].subtype);
				D6Debug(zStr, 1);
			}
			break;
		case ITEMTYPE_SHIELD:
			p->shield += p->inventory[i].enchant.armor;
			break;
		case ITEMTYPE_JEWELRY:
			p->armor += p->inventory[i].enchant.armor;
			p->parry += p->inventory[i].enchant.parry;
			p->attack += p->inventory[i].enchant.hitBonus;
			for (j = 0; j < RESIST_NUMOF; j++)
				if (p->inventory[i].enchant.resist[j] > 0)
					p->adjustedResist[j] += p->inventory[i].enchant.resist[j];
			break;
		case ITEMTYPE_SCROLL:
		case ITEMTYPE_POTION:
		case ITEMTYPE_POWDER:
		case ITEMTYPE_KEY:
		case ITEMTYPE_BOOK:
		case ITEMTYPE_FOOD:
		case ITEMTYPE_GOLD:
		case ITEMTYPE_STORAGE:
		case ITEMTYPE_LIGHT:
			break;
		}
	}

	armor_value = p->inventory[SLOT_BODY].id;
	if (armor_value == ITEMID_WIZARDSROBE || armor_value == ITEMID_WIZARDSROBE2 || armor_value == ITEMID_WIZARDSROBE4 || armor_value == ITEMID_ROBE ||
	    armor_value == ITEMID_ROBE2 || armor_value == ITEMID_ROBE4 || armor_value == ITEMID_PRIESTSROBE || armor_value == ITEMID_PRIESTSROBE2 ||
	    armor_value == ITEMID_PRIESTSROBE4 || armor_value == ITEMID_SAMURAIKIMONO || armor_value == ITEMID_SAMURAIKIMONO2 || armor_value == ITEMID_SAMURAIKIMONO4 ||
	    armor_value == ITEMID_DRAGONKIMONO)
		armor_bonus = 1;
	else if (armor_value == ITEMID_SHITAGI || armor_value == ITEMID_SHITAGI2 || armor_value == ITEMID_NINJASHITAGI || armor_value == ITEMID_NINJASHITAGI2 ||
	    armor_value == ITEMID_ASSASSINSHITAGI || armor_value == ITEMID_ASSASSINSHITAGI3) {
		defense_value = p->inventory[SLOT_LEGS].id;
		if (defense_value == ITEMID_KOBAKAMA || defense_value == ITEMID_KOBAKAMA2 || defense_value == ITEMID_NINJAKOBAKAMA ||
		    defense_value == ITEMID_NINJAKOBAKAMA2 || defense_value == ITEMID_ASSASSINKOBAKAMA || defense_value == ITEMID_ASSASSINKOBAKAMA3)
			armor_bonus = 1;
	}

	armor[ARMORTYPE_HEAD] += armor[ARMORTYPE_HELM];
	defense[ARMORTYPE_HEAD] += defense[ARMORTYPE_HELM];
	armor_value = 0;
	defense_value = 0;
	for (i = 0; i < ARMORTYPE_HELM; i++) {
		value = ACBodyPart[i];
		armor_value += armor[i] * value;
		defense_value += defense[i] * value;
	}
	value = 100 * p->armor;
	p->armorRating = value + armor_value;
	armor_value /= 100;
	defense_value /= 100;
	p->armor += armor_value;
	p->parry += defense_value;
	if (armor_bonus && HasPCTrait(p, TRAIT_SPIRITSHIELD)) {
		p->armor += 4;
		p->armorRating += 400;
	}
	for (j = 0; j < RESIST_NUMOF; j++) {
		resist[ARMORTYPE_HEAD][j] += resist[ARMORTYPE_HELM][j];
		resist_value = 0;
		for (i = 0; i < ARMORTYPE_HELM; i++)
			resist_value += resist[i][j] * ACBodyPart[i];
		p->adjustedResist[j] += resist_value / 100;
		if (p->adjustedResist[j] > MAX_RESISTANCE)
			p->adjustedResist[j] = MAX_RESISTANCE;
		else if (p->adjustedResist[j] < 0)
			p->adjustedResist[j] = 0;
	}

	if (p->equipment[EQUIP_PRIMARY] == SLOT_PUNCH && p->equipment[EQUIP_SECONDARY] == -1 && p->equipment[EQUIP_ALTERNATE] == -1 && p->skills[SKILL_KUNGFU] > 0)
		p->equipment[EQUIP_SECONDARY] = SLOT_KICK;
	value = p->equipment[EQUIP_PRIMARY];
	if (value == old_alternate && p->equipment[EQUIP_ALTERNATE] == old_primary) {
		p->equipment[EQUIP_PRIMARY] = old_primary;
		p->equipment[EQUIP_ALTERNATE] = old_alternate;
	}
}

void PCCRWait(int remaining)
{
	while (remaining > g_frameMS) {
		remaining -= g_frameMS;
		CheckW95Msg();
	}
}

void PCCRDelay(int delay)
{
	int until = MMClockTicks() + delay;

	while ((int)MMClockTicks() < until) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		if (PCMAnimCheck(1))
			PCMShowModel(1, 1);
		if (gWVFlag)
			ShowWorldView(1);
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
}

int PCCRDrawScreen(PC *p, int field, int refresh)
{
	Point at;
	int i, cap[SCHOOL_NUMOF];

	at.x = WORLDVIEW_X; at.y = WORLDVIEW_Y;
	D6_Bitmap_Draw16(gBackdrop, gCanvas, at);
	DrawMainLip();
	PCNameSet(p);
	UpdatePcstBookFields();
	field = SetPcstBookFields(field, gSpellBookUp, 1);
	switch (gSpellBookUp) {
	case -2: break;
	case -1: DrawOvlydrop(OVLYDROP_BLANK); break;
	case PCBOOK_STATS:
		DrawOvlydrop(OVLYDROP_STATS);
		PCAbilSet(p);
		break;
	case PCBOOK_INVENTORY: DrawOvlydrop(OVLYDROP_INVENTORY); break;
	case PCBOOK_SPELLBOOK:
		memset(cap, 0, sizeof(cap));
		for (i = 0; i < SCHOOL_NUMOF; i++)
			if (p->maxMana[i] > 0)
				cap[i] = SPELLRANK_NUMOF;
		field = ChooseSpellReq(p, field, -1, -1, -1, 1, cap);
		break;
	case PCBOOK_SKILLS: DrawOvlydrop(OVLYDROP_SKILLS); field = ChooseSkillReq(p, field, -1, 1); break;
	case PCBOOK_JOURNAL: DrawOvlydrop(OVLYDROP_JOURNAL); break;
	case PCBOOK_AUTOMAP: DrawOvlydrop(OVLYDROP_AUTOMAP); break;
	case 6: DrawOvlydrop(OVLYDROP_PARCHMENT); DrawMainLip(); break;
	}
	PCMShowModel(0, 1);
	if (gWVFlag)
		ShowWorldView(0);
	if (refresh)
		Screen_Update();
	if (g_CardFlag && !gWVFlag) {
		if (g_CardOrderFlag > 0) {
			Card_InitScene();
			Card_CompleteScene(SCENE_NOVIEW);
		} else {
			Card_CompleteScene(SCENE_NOVIEW);
			Card_InitScene();
		}
	}
	return field;
}

void DrawPCButt(Bmp16 *base, Bmp16 *icon, int slot, int down)
{
	Point at;

	at.x = buttX[slot];
	at.y = buttY[slot] + down;
	D6_Bitmap_Draw16(base, gCanvas, at);
	at.x += 4;
	at.y += 4;
	D6_Bitmap_Draw16(icon, gCanvas, at);
	D6_Canvas_OutLArea(gCanvas, buttX[slot] - 1, buttY[slot] - 1,
	    base->size.width + 2, base->size.height + 2, COLOR_BLACK);
}

void UpdatePCButt(Bmp16 *image, int slot)
{
	Point at;
	Size size;

	at.x = buttX[slot] - 1;
	at.y = buttY[slot] - 1;
	size.width = image->size.width + 2;
	size.height = image->size.height + 2;
	Screen_UpdateArea(at, size);
}

void GhostPCButt(Bmp16 *image, int slot)
{
	Point at;

	at.x = buttX[slot];
	at.y = buttY[slot];
	D6_GhostDraw(image, gCanvas, at);
}

void PressPCButt(Bmp16 *base, Bmp16 *icon, int slot)
{
	Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
	DrawPCButt(base, icon, slot, 1);
	D6_Canvas_FillArea(gCanvas, buttX[slot], buttY[slot], base->size.width, 1, COLOR_BLACK);
	UpdatePCButt(base, slot);
	PCCRWait(300);
	DrawPCButt(base, icon, slot, 0);
	UpdatePCButt(base, slot);
}

void DrawROLEButt(Bmp16 *image, int slot, int down)
{
	Point at;

	at.x = buttX[slot];
	at.y = buttY[slot] + down;
	D6_Bitmap_Draw16(image, gCanvas, at);
	D6_Canvas_OutLArea(gCanvas, buttX[slot] - 1, buttY[slot] - 1,
	    image->size.width + 2, image->size.height + 2, COLOR_BLACK);
}

void UpdateROLEButt(Bmp16 *image, int slot)
{
	Point at;
	Size size;

	at.x = buttX[slot] - 1;
	at.y = buttY[slot] - 1;
	size.width = image->size.width + 2;
	size.height = image->size.height + 2;
	Screen_UpdateArea(at, size);
}

void PressROLEButt(Bmp16 *image, int slot)
{
	Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
	DrawROLEButt(image, slot, 1);
	D6_Canvas_FillArea(gCanvas, buttX[slot], buttY[slot], image->size.width, 1, COLOR_BLACK);
	UpdateROLEButt(image, slot);
	PCCRWait(300);
	DrawROLEButt(image, slot, 0);
	UpdateROLEButt(image, slot);
}

int SetSTATUSGOButtons(int flags, int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	if (flags & GOBUTT_DONE)
		field = SetSHOPOPField(4, SHOPOP_DONE, bopstr[0], 67, 286, field);
	if (flags & GOBUTT_CONTINUE)
		field = SetSHOPOPField(5, SHOPOP_CONTINUE, bopstr[174], 67, 252, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

int SetCREATEGOButtons(int flags, int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	if (flags & GOBUTT_DONE)
		field = SetSHOPOPField(4, SHOPOP_DONE, bopstr[0], 67, 286, field);
	if (flags & GOBUTT_CONTINUE)
		field = SetSHOPOPField(5, SHOPOP_CONTINUE, bopstr[174], 67, 252, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

int SetCREATEButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(4, SHOPOP_DONE, bopstr[0], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

int ButtPCReq(int count, void (*hover)(int), int default_message, int shop_message)
{
	char text[256];
	int pressed, action, field, result, previous, done, show_default, handled;

	ClearMouseButtons();
	result = -1;
	previous = -99;
	gShopOpButtI = count;
	gShopOpButtN = 0;
	field = SetSHOPOPField(4, SHOPOP_DONE, bopstr[0], 67, 286, count);
	gShopOpButtN = field - gShopOpButtI;
	Screen_Update();
	gJumpModule = -1;
	gJumpTime = 0;
	done = 0;
	show_default = 1;
	handled = 0;
	do {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		gTagFlag = 0;
		if (SB_Tag.field)
			SB_EraseTag(0);
		pressed = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (gJumpModule == -1)
			handled = 0;
		if (gJumpModule != -1) {
			if (gJumpTime > g_frameMS) {
				if (SB_Tag.field)
					gTagFlag = 1;
				gJumpTime -= g_frameMS;
			} else {
				if (SB_Tag.field)
					SB_FreeTag();
				switch (gJumpModule) {
				case SHOPOP_DONE:
					gShopOpGlow[3] = 0;
					done = 1;
					result = -1;
					break;
				}
				handled = 0;
				previous = 0;
				gJumpModule = -1;
				gJumpTime = 0;
			}
		} else if (pressed) {
			if (abs(pressed) > 0 && abs(pressed) <= count) {
				handled = 1;
				if (pressed > 0) {
					result = pressed - 1;
					done = 1;
				} else {
					pressed = abs(pressed) - 1;
					if (previous != pressed + 1 && hover)
						hover(pressed);
					show_default = 1;
					previous = pressed + 1;
				}
			} else if (BUTT_FIELD(pressed, gShopOpButtI, gShopOpButtN)) {
				gTagFlag = 1;
				if (abs(pressed) != SB_Tag.field)
					ShopTag(abs(pressed) - 1, buttVal[abs(pressed) - 1]);
				handled = 1;
				if (pressed > 0) {
					pressed = abs(pressed) - 1;
					action = gShopOpVal[buttVal[pressed]];
					ClearShopOpGlow();
					gShopOpGlow[buttVal[pressed]] = 1;
					gShopOpPress[buttVal[pressed]] = 200;
					UpdateShopBalls(gShopOpButtI, gShopOpButtN, 1);
					SB_DrawTag(1);
					UpdateRefList();
					SB_EraseTag(0);
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					if (action == SHOPOP_DONE) {
						gJumpModule = action;
						gJumpTime = 400;
						result = -1;
					}
					previous = 0;
				} else {
					pressed = abs(pressed) - 1;
					action = gShopOpVal[buttVal[pressed]];
					if (action == SHOPOP_DONE) {
						if (previous != pressed + 1) {
							strcpy(text, pccrstr[shop_message]);
							DisplayInfoBarLine(text, 1);
						}
						show_default = 1;
					}
					previous = pressed + 1;
				}
			}
		} else if (previous) {
			if (hover)
				hover(-1);
			previous = 0;
		}
		if (!handled && show_default) {
			strcpy(text, pccrstr[default_message]);
			DisplayInfoBarLine(text, 1);
			show_default = 0;
		}
		UpdateShopBalls(gShopOpButtI, gShopOpButtN, 0);
		if (SB_Tag.field) {
			if (!gTagFlag)
				SB_FreeTag();
			else
				SB_DrawTag(1);
		}
		UpdateRefList();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!done);
	if (SB_Tag.field)
		SB_FreeTag();
	ClearTextWindow(1);
	ClearInfoBarLine(1);
	if (g_CardFlag) {
		if (g_CardOrderFlag > 0)
			Card_CompleteScene(SCENE_NOVIEW);
		else
			Card_InitScene();
	}
	return result;
}

int GenderPicHead(int clan, int gender)
{
	switch (clan) {
	case CLAN_HUMAN: return !gender ? 0 : 9;
	case CLAN_ELF: return !gender ? 18 : 21;
	case CLAN_DWARF: return !gender ? 24 : 28;
	case CLAN_GNOME: return !gender ? 31 : 34;
	case CLAN_PIXIE: return !gender ? 37 : 40;
	case CLAN_OMPHAAZ: return !gender ? 45 : 52;
	case CLAN_WHISKAH: return !gender ? 46 : 54;
	case CLAN_GOURK: return !gender ? 43 : 44;
	case CLAN_RATLING: return !gender ? 47 : 51;
	case CLAN_LIZZORD: return !gender ? 48 : 53;
	}
	return 0;
}

void ShowGenderAbils(int index)
{
	char line[256];

	if (index == -1) {
		strcpy(line, pccrstr[68]);
		DisplayInfoBarLine(line, 1);
		ClearTextWindow(1);
	} else {
		sprintf(line, pccrstr[64], gendstr[index]);
		DisplayInfoBarLine(line, 1);
		sprintf(iMsg0, "%s", gendstr[index]);
		strcpy(iMsg1, mfadjstr[index]);
		iMsg2[0] = 0;
		iMsg3[0] = 0;
		DisplayTextAlign3(iMsg0, iMsg1, iMsg2, 1);
	}
}

int GenderReq(PC *p)
{
	int i, count;
	int center;

	nMouseFields = 0;
	for (i = 0; i < 2; i++) {
		buttX[i] = 251 + 79 * i;
		buttY[i] = 212;
	}
	count = 2;
	for (i = 0; i < count; i++) {
		picIcon[i] = rosterPicHead[GenderPicHead(p->clan, i)];
		DrawPCButt(gPicButt, picIcon[i], i, 0);
		center = buttX[i] + gPicButt->size.width / 2;
		Text_FGSTR(6, gendstr[i], center - Font_StrWidth(6, gendstr[i]) / 2, gPicButt->size.height + 4 + buttY[i], COLOR_WHITE);
		SetMField(buttX[i], buttY[i], buttX[i] + gPicButt->size.width, buttY[i] + gPicButt->size.height);
	}
	p->gender = ButtPCReq(count, ShowGenderAbils, 68, 70);
	if (p->gender == -1)
		return -1;
	PressPCButt(gPicButt, picIcon[p->gender], p->gender);
	return p->gender;
}

void ShowFaceAbils(int face)
{
	char line[256];

	if (face == -1) {
		strcpy(line, pccrstr[69]);
		DisplayInfoBarLine(line, 1);
		ClearTextWindow(1);
	} else {
		strcpy(line, pccrstr[65]);
		DisplayInfoBarLine(line, 1);
		ClearTextWindow(1);
	}
}

int FaceReq(PC *p)
{
	int choice, i, begin, count, gap, first, second;
	int firstX, secondX, firstY, secondY;

	p->face = 0;
	nMouseFields = 0;
	p->portrait = begin = picPort[p->clan][p->gender][0];
	count = picPort[p->clan][p->gender][1];
	if (count == 1)
		return 0;
	if (count > 4) {
		first = (count + 1) / 2;
		second = count - first;
		gap = 20;
		if (count > 10)
			gap = 10;
		firstX = (WORLDVIEW_WIDTH - 59 * first - (first - 1) * gap) / 2;
		secondX = (WORLDVIEW_WIDTH - 59 * second - (second - 1) * gap) / 2;
		firstY = 24;
		secondY = 129;
	} else {
		first = count;
		gap = 20;
		firstX = (WORLDVIEW_WIDTH - 59 * first - (first - 1) * gap) / 2;
		firstY = 76;
	}
	for (i = 0; i < count; i++) {
		if (i < first) {
			buttX[i] = OVLYDROP_X + i * 79 + firstX;
			buttY[i] = OVLYDROP_Y + firstY;
		} else {
			buttX[i] = OVLYDROP_X + secondX + (i - first) * 79;
			buttY[i] = OVLYDROP_Y + secondY;
		}
		picIcon[i] = rosterPicHead[begin + i];
		DrawPCButt(gPicButt, picIcon[i], i, 0);
		SetMField(buttX[i], buttY[i], buttX[i] + gPicButt->size.width, buttY[i] + gPicButt->size.height);
	}
	choice = ButtPCReq(count, ShowFaceAbils, 69, 70);
	if (choice == -1)
		return -1;
	p->face = choice;
	p->portrait = begin + p->face;
	PressPCButt(gPicButt, picIcon[p->face], p->face);
	return p->face;
}

int ClanPicHead(int clan)
{
	switch (clan) {
	case CLAN_HUMAN: return 0;
	case CLAN_ELF: return 18;
	case CLAN_DWARF: return 24;
	case CLAN_GNOME: return 31;
	case CLAN_PIXIE: return 37;
	case CLAN_OMPHAAZ: return 45;
	case CLAN_WHISKAH: return 46;
	case CLAN_GOURK: return 43;
	case CLAN_RATLING: return 47;
	case CLAN_LIZZORD: return 48;
	}
	return 0;
}

void ShowClanAbils(int index)
{
	char line[256];

	if (index == -1) {
		strcpy(line, pccrstr[67]);
		DisplayInfoBarLine(line, 1);
		ClearTextWindow(1);
	} else {
		sprintf(line, pccrstr[63], clanstr[index]);
		DisplayInfoBarLine(line, 1);
		sprintf(iMsg0, "%s", clanstr[index]);
		strcpy(iMsg1, clanadjstr[index][0]);
		strcpy(iMsg2, clanadjstr[index][1]);
		iMsg3[0] = 0;
		DisplayTextAlign3(iMsg0, iMsg1, iMsg2, 1);
	}
}

int ClanReq(PC *p)
{
	int center, height;
	int i, count, gap, first, second;
	int firstX, secondX, firstY, secondY;

	nMouseFields = 0;
	count = CLAN_NUMOF;
	if (count > 4) {
		first = (count + 1) / 2;
		second = count - first;
		gap = 20;
		if (count > 10)
			gap = 10;
		firstX = (WORLDVIEW_WIDTH - 59 * first - (first - 1) * gap) / 2;
		secondX = (WORLDVIEW_WIDTH - 59 * second - (second - 1) * gap) / 2;
		firstY = 24;
		secondY = 129;
	} else {
		first = count;
		gap = 20;
		firstX = (WORLDVIEW_WIDTH - 59 * first - (first - 1) * gap) / 2;
		firstY = 76;
	}
	for (i = 0; i < count; i++) {
		if (i < first) {
			buttX[i] = OVLYDROP_X + firstX + i * 79;
			buttY[i] = OVLYDROP_Y + firstY;
		} else {
			buttX[i] = OVLYDROP_X + secondX + (i - first) * 79;
			buttY[i] = OVLYDROP_Y + secondY;
		}
		picIcon[i] = rosterPicHead[ClanPicHead(i)];
		DrawPCButt(gPicButt, picIcon[i], i, 0);
		center = buttX[i] + gPicButt->size.width / 2;
		Text_FGSTR(6, clanstr[i], center - Font_StrWidth(6, clanstr[i]) / 2, gPicButt->size.height + 4 + buttY[i], COLOR_WHITE);
		height = gPicButt->size.height;
		SetMField(buttX[i], buttY[i], buttX[i] + gPicButt->size.width, buttY[i] + height);
	}
	p->clan = ButtPCReq(count, ShowClanAbils, 67, 71);
	if (p->clan == -1)
		return -1;
	PressPCButt(gPicButt, picIcon[p->clan], p->clan);
	return p->clan;
}

void MakeLCStr(char *out, const char *in)
{
	int i;

	out[0] = in[0];
	for (i = 1; i < strlen(in); i++) {
		out[i] = in[i];
		if (out[i] >= 'A' && out[i] <= 'Z')
			out[i] += 'a' - 'A';
	}
	out[strlen(in)] = 0;
}

void ShowRoleAbils(int index)
{
	char line[256];

	if (index == -1) {
		strcpy(line, pccrstr[66]);
		DisplayInfoBarLine(line, 1);
		ClearTextWindow(1);
	} else {
		sprintf(line, pccrstr[62], rolestr[index]);
		DisplayInfoBarLine(line, 1);
		strcpy(iMsg0, helprolestr[index]);
		iMsg1[0] = 0;
		iMsg2[0] = 0;
		iMsg3[0] = 0;
		FixFormatTextWindow(iMsg0, iMsg1, iMsg2, iMsg3, 1);
	}
}

void RoleQualify(const PC *p, int status[], int deficit[][ABILITY_NUMOF])
{
	long i;
	int j;

	for (i = 0; i < 12; i++) {
		if (!status[i])
			continue;
		for (j = 0; j < ABILITY_NUMOF; j++) {
			deficit[i][j] = roleMinAbil[i][j] - p->ability[j];
			if (deficit[i][j] > 0)
				status[i] = 2;
			else
				deficit[i][j] = 0;
		}
	}
}

int RoleReq(PC *p)
{
	Bmp16 *base;
	int center;
	int i, count, gap, first, second;
	int firstX, secondX, firstY, secondY;

	count = 4;
	nMouseFields = 0;
	if (count > 4) {
		first = (count + 1) / 2;
		second = count - first;
		gap = 20;
		if (count > 10)
			gap = 10;
		firstX = (WORLDVIEW_WIDTH - 59 * first - (first - 1) * gap) / 2;
		secondX = (WORLDVIEW_WIDTH - 59 * second - (second - 1) * gap) / 2;
		firstY = 24;
		secondY = 129;
	} else {
		first = count;
		gap = 20;
		firstX = (WORLDVIEW_WIDTH - 59 * first - (first - 1) * gap) / 2;
		firstY = 76;
	}
	for (i = 0; i < count; i++) {
		if (i < first) {
			buttX[i] = OVLYDROP_X + firstX + i * 79;
			buttY[i] = OVLYDROP_Y + firstY;
		} else {
			buttX[i] = OVLYDROP_X + secondX + (i - first) * 79;
			buttY[i] = OVLYDROP_Y + secondY;
		}
		DrawROLEButt(roleIcon[i], i, 0);
		center = buttX[i] + roleIcon[0]->size.width / 2;
		Text_FGSTR(6, rolestr[i], center - Font_StrWidth(6, rolestr[i]) / 2, roleIcon[0]->size.height + 4 + buttY[i], COLOR_WHITE);
		base = roleIcon[0];
		SetMField(buttX[i], buttY[i], buttX[i] + base->size.width, buttY[i] + base->size.height);
	}
	p->role = ButtPCReq(count, ShowRoleAbils, 66, 70);
	if (p->role == -1)
		return -1;
	PressROLEButt(roleIcon[p->role], p->role);
	return p->role;
}

void ShowButtAbils(PC *p, int index)
{
	long i;
	char text[256];

	for (i = 0; i < ABILITY_NUMOF; i++) {
		AbilMarker[i] &= ~ABILMARK_WASLIT;
		if (AbilMarker[i] & ABILMARK_LIT)
			AbilMarker[i] |= ABILMARK_WASLIT;
		AbilMarker[i] &= ~ABILMARK_LIT;
	}
	if (gABPnts == 0) {
		strcpy(text, pccrstr[74]);
		DisplayInfoBarLine(text, 1);
		ClearTextWindow(1);
	} else if (index == -1) {
		sprintf(text, pccrstr[12], gABPnts);
		DisplayInfoBarLine(text, 1);
		ClearTextWindow(1);
	} else {
		strcpy(zStr, abilstr[index]);
		UpperCaseName(zStr);
		sprintf(text, pccrstr[13], zStr, gABPnts);
		DisplayInfoBarLine(text, 1);
		strcpy(iMsg0, helpabilstr[index]);
		iMsg1[0] = 0;
		iMsg2[0] = 0;
		iMsg3[0] = 0;
		FixFormatTextWindow(iMsg0, iMsg1, iMsg2, iMsg3, 1);
		AbilMarker[index] |= ABILMARK_LIT;
		PCDrawAbil(p, index, 1);
	}
	for (i = 0; i < ABILITY_NUMOF; i++)
		if ((AbilMarker[i] & ABILMARK_WASLIT) && !(AbilMarker[i] & ABILMARK_LIT))
			PCDrawAbil(p, i, 1);
}

void PressABILButt(PC *p, int ability)
{
	Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
	PCDrawAbil(p, ability, 1);
}

int SetABILButtFields(int field)
{
	int i;

	for (i = 0; i < ABILITY_NUMOF; i++) {
		buttX[field] = AbilButtX[i] + 95;
		buttY[field] = AbilButtY[i] - 2;
		buttVal[field] = i;
		SetMField(buttX[field], buttY[field], AbilButtX[i] + 242, AbilButtY[i] + 16);
		field++;
	}
	return field;
}

int ABILButtReq(PC *p, int count, int creating)
{
	char text[256];
	int handled, pressed_action, idle, pressed, done, previous, field;
	int dirty, hover_action, first, result;

	ClearMouseButtons();
	InitShopOp();
	gNewInfoReady = 1;
	gJumpModule = -1;
	gJumpTime = 0;
	previous = -99;
	idle = 1;
	first = 1;
	done = 0;
	handled = 0;
	do {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		gTagFlag = 0;
		if (SB_Tag.field)
			SB_EraseTag(0);
		if (PCMAnimCheck(1) || gNewInfoReady || g_CardFlag)
			PCMShowModel(1, 1);
		if (gWVFlag)
			ShowWorldView(0);
		dirty = gNewInfoReady;
		dirty |= UpdatePcstBookFields();
		nMouseFields = 0;
		if (!gPCStatusFlag)
			PCTownUpdate(gStatusPCIdx, 0);
		else if (gPCStatusFlag == 1)
			PCUpdateCheck(gStatusPCIdx, 0);
		if (gPCStatusFlag == 1)
			DrawCompass(gMonster[gStatusPCIdx].rotation[1]);
		nMouseFields = 0;
		field = SetABILButtFields(0);
		if (creating)
			SetCREATEGOButtons(!gABPnts ? GOBUTT_DONE | GOBUTT_CONTINUE : GOBUTT_DONE, field);
		else
			SetSTATUSGOButtons(!gABPnts ? GOBUTT_CONTINUE : 0, field);
		pressed = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (gJumpModule == -1)
			handled = 0;
		if (gJumpModule != -1) {
			if (gJumpTime > g_frameMS) {
				if (SB_Tag.field)
					gTagFlag = 1;
				gJumpTime -= g_frameMS;
			} else {
				if (SB_Tag.field)
					SB_FreeTag();
				pressed = gJumpModule;
				switch (pressed) {
				case SHOPOP_CONTINUE:
					gShopOpGlow[4] = 0;
					result = ABILREQ_CONTINUE;
					goto finish;
				case SHOPOP_DONE:
					done = 1;
					gShopOpGlow[3] = 0;
					break;
				}
				handled = 0;
				previous = 0;
				gJumpModule = -1;
				gJumpTime = 0;
			}
		} else if (pressed) {
			if (abs(pressed) > 0 && abs(pressed) <= count) {
				handled = 1;
				if (pressed > 0) {
					if (SB_Tag.field)
						SB_FreeTag();
					result = pressed;
					goto finish;
				} else if (pressed < 0) {
					if (gProcButtons & PROCBUTT_RIGHT) {
						gProcButtons &= ~PROCBUTT_RIGHT;
						if (SB_Tag.field)
							SB_FreeTag();
						result = pressed;
						goto finish;
					}
					pressed = abs(pressed) - 1;
					if (previous != pressed + 1)
						ShowButtAbils(p, pressed);
					idle = 1;
					previous = pressed + 1;
				}
			} else if (BUTT_FIELD(pressed, gShopOpButtI, gShopOpButtN)) {
				gTagFlag = 1;
				if (abs(pressed) != SB_Tag.field)
					ShopTag(abs(pressed) - 1, buttVal[abs(pressed) - 1]);
				handled = 1;
				if (pressed > 0) {
					pressed = abs(pressed) - 1;
					pressed_action = gShopOpVal[buttVal[pressed]];
					ClearShopOpGlow();
					gShopOpGlow[buttVal[pressed]] = 1;
					gShopOpPress[buttVal[pressed]] = 200;
					UpdateShopBalls(gShopOpButtI, gShopOpButtN, 1);
					SB_DrawTag(1);
					UpdateRefList();
					SB_EraseTag(0);
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					switch (pressed_action) {
					case SHOPOP_CONTINUE:
						gJumpModule = pressed_action;
						gJumpTime = 400;
						break;
					case SHOPOP_DONE:
						gJumpModule = pressed_action;
						gJumpTime = 400;
						break;
					}
					previous = 0;
				} else {
					pressed = abs(pressed) - 1;
					hover_action = gShopOpVal[buttVal[pressed]];
					switch (hover_action) {
					case SHOPOP_CONTINUE:
						if (previous != pressed + 1) {
							strcpy(text, pccrstr[72]);
							DisplayInfoBarLine(text, 1);
						}
						idle = 1;
						break;
					case SHOPOP_DONE:
						if (previous != pressed + 1) {
							strcpy(text, pccrstr[70]);
							DisplayInfoBarLine(text, 1);
						}
						idle = 1;
						break;
					}
					previous = pressed + 1;
				}
			}
		} else if (previous) {
			idle = 1;
			previous = 0;
			handled = 0;
		}
		if (!handled && idle) {
			ShowButtAbils(p, -1);
			idle = 0;
		}
		UpdateShopBalls(gShopOpButtI, gShopOpButtN, 0);
		if (first) {
			RefreshShopBalls();
			first = 0;
		}
		if (SB_Tag.field) {
			if (!gTagFlag)
				SB_FreeTag();
			else
				SB_DrawTag(1);
		}
		UpdateRefList();
		if (dirty)
			D6StatusUpdateWorldView();
		else if (gWVFlag)
			UpdateWVWindow();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!done);
	if (SB_Tag.field)
		SB_FreeTag();
	ClearInfoBarLine(1);
	ClearTextWindow(1);
	return 0;
finish:
	if (g_CardFlag) {
		if (g_CardOrderFlag > 0)
			Card_CompleteScene(SCENE_NOVIEW);
		else
			Card_InitScene();
	}
	return result;
}

int gRosterN;

int ButtABReq(PC *p, int mode)
{
	long i;
	int value, field;

	gAbilMarkerFlag = 1;
	memset(AbilMarker, 0, sizeof(AbilMarker));
	nMouseFields = 0;
	for (i = 0; i < ABILITY_NUMOF; i++)
		gABPntAdd[i] = 0;
	ClearMouseButtons();
	for (;;) {
		value = ABILButtReq(p, 8, mode);
		if (value == ABILREQ_CONTINUE) {
			ClearTextWindow(1);
			gAbilMarkerFlag = 0;
			memset(AbilMarker, 0, sizeof(AbilMarker));
			return 0;
		}
		if (!value) {
			ClearTextWindow(1);
			gAbilMarkerFlag = 0;
			memset(AbilMarker, 0, sizeof(AbilMarker));
			return -1;
		}
		if (value > 0) {
			if (gABPnts > 0 && p->ability[field = value - 1] < MAX_BONUSABILITY) {
				PressABILButt(p, buttVal[field]);
				gABPntAdd[field]++;
				AbilMarker[field] |= ABILMARK_RAISED;
				p->ability[field]++;
				gABPnts--;
				PCDrawAbil(p, field, 1);
			} else
				Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
		} else if (value < 0) {
			int refund = abs(value);
			refund--;
			if (gABPntAdd[refund] > 0) {
				PressABILButt(p, buttVal[refund]);
				gABPntAdd[refund]--;
				if (gABPntAdd[refund] <= 0)
					AbilMarker[refund] &= ~ABILMARK_RAISED;
				gABPnts++;
				p->ability[refund]--;
				PCDrawAbil(p, refund, 1);
			} else
				Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
		}
	}
}

int MakeHeight(int input)
{
	int high = input / 100, low = input % 100;

	while (low >= 12) {
		low -= 12;
		high++;
	}
	return high * 100 + low;
}

void ClearWeapons(PC *p)
{
	ItemToInv(&p->inventory[SLOT_PUNCH], ITEMID_PUNCH, ITEMINIT_FULL);
	ItemToInv(&p->inventory[SLOT_KICK], ITEMID_KICK, ITEMINIT_FULL);
	ItemToInv(&p->inventory[SLOT_TAIL], ITEMID_TAIL, ITEMINIT_FULL);
	ItemToInv(&p->inventory[SLOT_BITE], ITEMID_BITE, ITEMINIT_FULL);
	p->equipment[EQUIP_PRIMARY] = SLOT_PUNCH;
	p->equipment[EQUIP_SECONDARY] = -1;
	p->equipment[EQUIP_ALTERNATE] = -1;
	p->equipment[EQUIP_ALTERNATE2] = -1;
	p->quiver = -1;
}

void SetPicture(PC *p)
{
	switch (p->clan) {
	case CLAN_HUMAN: p->model = p->gender ? MONMDL_HF : MONMDL_HM; break;
	case CLAN_ELF: p->model = p->gender ? MONMDL_EF : MONMDL_EM; break;
	case CLAN_DWARF: p->model = p->gender ? MONMDL_DF : MONMDL_DM; break;
	case CLAN_GNOME: p->model = p->gender ? MONMDL_GF : MONMDL_GM; break;
	case CLAN_PIXIE: p->model = p->gender ? MONMDL_PF : MONMDL_PM; break;
	case CLAN_OMPHAAZ: p->model = MONMDL_OM; break;
	case CLAN_WHISKAH: p->model = p->gender ? MONMDL_WF : MONMDL_WM; break;
	case CLAN_GOURK: p->model = p->gender ? MONMDL_KF : MONMDL_KM; break;
	case CLAN_RATLING: p->model = MONMDL_RM; break;
	case CLAN_LIZZORD: p->model = MONMDL_LM; break;
	}
}

int HasSpell(const PC *p, int id)
{
	int i;

	for (i = 0; i < SPELL_NUMOF; i++) {
		if (gSpellData[i].id == id) {
			if (p->known[gSpellData[i].school][gSpellData[i].rank - 1] &
			    (1 << (gSpellData[i].ordinal - 1)))
				return 1;
			return 0;
		}
	}
	return 0;
}

void LearnSpell(PC *p, int id)
{
	int i;

	for (i = 0; i < SPELL_NUMOF; i++) {
		if (gSpellData[i].id == id) {
			p->known[gSpellData[i].school][gSpellData[i].rank - 1] |= 1 << (gSpellData[i].ordinal - 1);
			break;
		}
	}
}

void ForgetSpell(PC *p, int id)
{
	int i;

	for (i = 0; i < SPELL_NUMOF; i++) {
		if (gSpellData[i].id == id) {
			p->known[gSpellData[i].school][gSpellData[i].rank - 1] &= ~(1 << (gSpellData[i].ordinal - 1));
			break;
		}
	}
}

int GetNewPCName(PC *p, const char *prompt, const char *subtitle)
{
	Window *window;
	char text[256];
	int input, row, y, caption, width, height, x, done, result;

	width = gMsgReqBack->size.width;
	height = gMsgReqBack->size.height;
	x = SCREEN_WIDTH / 2 - width / 2;
	y = WORLDVIEW_BOTTOM - height - 28;
	result = 0;
	done = 0;
	do {
		window = MsgReqWindow(x, y, 1);
		DrawMsgReq(x, y, 0);
		caption = width / 2 - Font_StrWidth(6, prompt) / 2;
		row = y + 12;
		caption += x;
		Text_FGSTR(6, prompt, caption, row, COLOR_WHITE);
		if (subtitle[0]) {
			caption = width / 2 - Font_StrWidth(6, subtitle) / 2;
			row = y + 28;
			caption += x;
			Text_FGSTR(6, subtitle, caption, row, COLOR_WHITE);
		}
		Audio__WavePlay(sfxHandle[SFX_RQREADY], 0);
		MsgReqWindow_Update(window);
		input = MsgReqInputStrVerify(p->name, x, y, 14, 2, 3);
		FreeMsgReqWindow(window);
		if (!input) {
			result = -1;
			done = 1;
		} else if (!p->name[0]) {
			strcpy(text, pccrstr[56]);
			if (YNReq(text)) {
				result = 0;
				done = 1;
			}
		} else {
			UpperCaseName(p->name);
			result = 1;
			done = 1;
		}
	} while (!done);
	return result;
}

int gRosterI;

void GetPCName(PC *p, const char *prompt)
{
	Window *window;
	int caption, row, width, x, height, y;

	width = gMsgReqBack->size.width;
	height = gMsgReqBack->size.height;
	x = SCREEN_WIDTH / 2 - width / 2;
	y = WORLDVIEW_BOTTOM - height - 28;
	window = MsgReqWindow(x, y, 1);
	DrawMsgReq(x, y, 0);
	caption = width / 2 - Font_StrWidth(6, prompt) / 2;
	row = y + 22;
	Text_FGSTR(6, prompt, caption + x, row, COLOR_WHITE);
	Audio__WavePlay(sfxHandle[SFX_RQREADY], 0);
	MsgReqWindow_Update(window);
	do {
		MsgReqInputStrVerify(p->name, x, y, 14, 2, 2);
	} while (!p->name[0]);
	UpperCaseName(p->name);
	FreeMsgReqWindow(window);
}

int CheckDelPCInventory(const PC *p)
{
	int i, id;

	for (i = 0; i < PACK_NUMOF; i++) {
		id = p->inventory[i].id;
		if (id && (Item[id].flags & ITEM_QUEST))
			return -1;
	}

	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		id = p->inventory[i].id;
		if (id && (Item[id].flags & ITEM_QUEST))
			return -1;
	}
	return 0;
}

int DeletePC(PC *p, int local)
{
	char text[256];
	int gold, i, j;

	if (CheckDelPCInventory(p)) {
		sprintf(text, pccrstr[85], p->name);
		D6Warn(text);
		return 0;
	}
	sprintf(text, pccrstr[14], p->name);
	if (!YNReq(text))
		return 0;
	gold = CountPCGold(p);
	EraseSnap(p);
	EraseJournal(p);
	DeletePCFromRoster(p->rosterSlot);
	gLocalS[local] = 0;
	gLocalN--;
	for (i = 0; i < gLocalN; i++)
		if (gLocalI[i] == local)
			break;
	if (i < gLocalN)
		for (j = i; j < gLocalN; j++)
			gLocalI[j] = gLocalI[j + 1];
	if (local == gConPC)
		gConPC = gLocalI[0];
	if (gLocalN > 0) {
		GivePCGold(&lpc[gConPC], -1, gold);
		sprintf(text, pccrstr[86], lpc[gConPC].name, gold);
		D6Warn(text);
	}
	return 1;
}

int ClassExpLevel(const PC *p, int role)
{
	int i, result;

	if (role == ROLE_BARBARIAN) {
		if (p->role == ROLE_BARBARIAN)
			result = p->level;
		else
			result = p->level / 2;
		if (p->roleLevel[ROLE_BARBARIAN] > result)
			result = p->roleLevel[ROLE_BARBARIAN];
		if (p->roleLevel[ROLE_WARRIOR] / 2 > result)
			result = p->roleLevel[ROLE_WARRIOR] / 2;
		if (p->roleLevel[ROLE_RANGER] / 2 > result)
			result = p->roleLevel[ROLE_RANGER] / 2;
		if (p->roleLevel[ROLE_SAMURAI] / 2 > result)
			result = p->roleLevel[ROLE_SAMURAI] / 2;
		if (p->roleLevel[ROLE_PALADIN] / 2 > result)
			result = p->roleLevel[ROLE_PALADIN] / 2;
		if (p->roleLevel[ROLE_NINJA] / 2 > result)
			result = p->roleLevel[ROLE_NINJA] / 2;
		if (p->roleLevel[ROLE_MONK] / 2 > result)
			result = p->roleLevel[ROLE_MONK] / 2;
		if (p->roleLevel[ROLE_ASSASSIN] / 2 > result)
			result = p->roleLevel[ROLE_ASSASSIN] / 2;
		if (p->roleLevel[ROLE_ZENMASTER] / 2 > result)
			result = p->roleLevel[ROLE_ZENMASTER] / 2;
		if (p->roleLevel[ROLE_VALKYRIE] / 2 > result)
			result = p->roleLevel[ROLE_VALKYRIE] / 2;
		return result;
	}

	if (role == ROLE_ROGUE) {
		result = 0;
		if (p->role == ROLE_ROGUE || p->role == ROLE_BARD || p->role == ROLE_BARBARIAN || p->role == ROLE_NINJA || p->role == ROLE_ASSASSIN)
			result = p->level;
		if (p->roleLevel[ROLE_ROGUE] > result)
			result = p->roleLevel[ROLE_ROGUE];
		if (p->roleLevel[ROLE_BARD] > result)
			result = p->roleLevel[ROLE_BARD];
		if (p->roleLevel[ROLE_BARBARIAN] > result)
			result = p->roleLevel[ROLE_BARBARIAN];
		if (p->roleLevel[ROLE_NINJA] > result)
			result = p->roleLevel[ROLE_NINJA];
		if (p->roleLevel[ROLE_ASSASSIN] > result)
			result = p->roleLevel[ROLE_ASSASSIN];
		return result;
	}

	if (role == ROLE_WIZARD) {
		result = 0;
		if (p->role == ROLE_WIZARD || p->role == ROLE_PRIEST || p->role == ROLE_RANGER || p->role == ROLE_BARD ||
		    p->role == ROLE_SAMURAI || p->role == ROLE_PALADIN || p->role == ROLE_MONK || p->role == ROLE_NINJA ||
		    p->role == ROLE_WARLOCK || p->role == ROLE_ASSASSIN || p->role == ROLE_ZENMASTER || p->role == ROLE_VALKYRIE)
			result = p->level;
		if (p->roleLevel[ROLE_WIZARD] > result)
			result = p->roleLevel[ROLE_WIZARD];
		if (p->roleLevel[ROLE_PRIEST] > result)
			result = p->roleLevel[ROLE_PRIEST];
		if (p->roleLevel[ROLE_RANGER] > result)
			result = p->roleLevel[ROLE_RANGER];
		if (p->roleLevel[ROLE_BARD] > result)
			result = p->roleLevel[ROLE_BARD];
		if (p->roleLevel[ROLE_SAMURAI] > result)
			result = p->roleLevel[ROLE_SAMURAI];
		if (p->roleLevel[ROLE_PALADIN] > result)
			result = p->roleLevel[ROLE_PALADIN];
		if (p->roleLevel[ROLE_MONK] > result)
			result = p->roleLevel[ROLE_MONK];
		if (p->roleLevel[ROLE_NINJA] > result)
			result = p->roleLevel[ROLE_NINJA];
		if (p->roleLevel[ROLE_WARLOCK] > result)
			result = p->roleLevel[ROLE_WARLOCK];
		if (p->roleLevel[ROLE_ASSASSIN] > result)
			result = p->roleLevel[ROLE_ASSASSIN];
		if (p->roleLevel[ROLE_ZENMASTER] > result)
			result = p->roleLevel[ROLE_ZENMASTER];
		if (p->roleLevel[ROLE_VALKYRIE] > result)
			result = p->roleLevel[ROLE_VALKYRIE];
		return result;
	}

	result = p->level;
	for (i = 0; i < ROLE_NUMOF; i++)
		if (p->roleLevel[i] > result)
			result = p->roleLevel[i];
	return result;
}

void SetClanResist(PC *p)
{
	int i, level = ClassExpLevel(p, 0);

	if (level > 15)
		level = 15;
	for (i = 0; i < RESIST_NUMOF; i++) {
		p->resist[i] = ClanResist[p->clan][i];
		p->resist[i] += level;
	}
}

int GetPCClanTrait(const PC *p)
{
	int trait = -1;

	switch (p->clan) {
	case CLAN_HUMAN: trait = TRAIT_NATURALLEADER; break;
	case CLAN_ELF: trait = TRAIT_QUICKLEARNER; break;
	case CLAN_DWARF: trait = TRAIT_WARCRY; break;
	case CLAN_GNOME: trait = TRAIT_LUCKYCHARM; break;
	case CLAN_PIXIE: trait = TRAIT_DODGE; break;
	case CLAN_OMPHAAZ: trait = TRAIT_MANASEED; break;
	case CLAN_WHISKAH: trait = TRAIT_NIGHTVISION; break;
	case CLAN_GOURK: trait = TRAIT_BLOODSCENT; break;
	case CLAN_RATLING: trait = TRAIT_GOLDDIGGER; break;
	case CLAN_LIZZORD: trait = TRAIT_SNAKESKIN; break;
	}
	return trait;
}

int GetPCRoleTrait(const PC *p)
{
	int trait = -1;

	switch (p->role) {
	case ROLE_RANGER: trait = TRAIT_HAWKSBROW; break;
	case ROLE_BARD: trait = TRAIT_MUSICIAN; break;
	case ROLE_SAMURAI: trait = TRAIT_ANCESTRALGUIDE; break;
	case ROLE_PALADIN: trait = TRAIT_NOBLECAUSE; break;
	case ROLE_BARBARIAN: trait = TRAIT_FURY; break;
	case ROLE_MONK: trait = TRAIT_NATURESKEEPER; break;
	case ROLE_NINJA: trait = TRAIT_CLOAKOFNIGHT; break;
	case ROLE_WARLOCK: trait = TRAIT_ANCIENTLORE; break;
	case ROLE_ASSASSIN: trait = TRAIT_BACKSTAB; break;
	case ROLE_ZENMASTER: trait = TRAIT_INVINCIBLEWILL; break;
	case ROLE_VALKYRIE: trait = TRAIT_GRAVEBIND; break;
	}
	return trait;
}

void SetPCThHc(PC *p)
{
	long i, level;
	int count = 0, hit = 0, defense = 0;
	int attack, guard;

	for (i = 0; i < ROLE_NUMOF; i++) {
		level = 0;
		if (i == p->role) {
			level = p->level;
			if (level < 1)
				level = 1;
		} else if (p->roleLevel[i] > 0)
			level = p->roleLevel[i];
		if (level > 0) {
			attack = 0;
			guard = 0;
			switch (i) {
			case ROLE_MONK: case ROLE_NINJA: case ROLE_ASSASSIN: case ROLE_ZENMASTER: attack = 2 * level; guard = level; break;
			case ROLE_SAMURAI: case ROLE_PALADIN: case ROLE_VALKYRIE: attack = 3 * level / 2; guard = level / 3; break;
			case ROLE_WARRIOR: case ROLE_BARBARIAN: attack = level; guard = level / 4; break;
			case ROLE_ROGUE: case ROLE_RANGER: attack = level; guard = level / 2; break;
			case ROLE_BARD: attack = 2 * level / 3; guard = level / 3; break;
			case ROLE_PRIEST: attack = 2 * level / 3; guard = level / 5; break;
			case ROLE_WIZARD: case ROLE_WARLOCK: attack = level / 2; guard = level / 5; break;
			}
			hit += attack;
			defense += guard;
			count++;
		}
	}
	if (count) {
		hit /= count;
		defense /= count;
	}
	hit += p->ability[ABILITY_DEXTERITY] / 3 - 3;
	p->attack = hit + 10;
	defense += 6 - p->height / 100;
	defense += 4 - p->weight / 50;
	defense += p->ability[ABILITY_AGILITY] / 3 - 3;
	p->parry = defense;
}

int gPCSpellSelDef;

void SetRampUp(PC *p)
{
	long i, level;
	int base, count, weighted, scaled, agility;
	int delay, reduction, adjustment;

	count = 0;
	base = 0;
	scaled = 0;
	weighted = 0;
	agility = 100 * (p->ability[ABILITY_AGILITY] / 3 - 3);
	for (i = 0; i < ROLE_NUMOF; i++) {
		level = 0;
		if (i == p->role) {
			level = p->level;
			if (level < 1)
				level = 1;
		} else if (p->roleLevel[i] > 0)
			level = p->roleLevel[i];
		if (level > 0) {
			if (level > 12)
				level = 12;
			delay = 0;
			reduction = 0;
			switch (i) {
			case ROLE_ZENMASTER: delay = 1600; reduction = 80; break;
			case ROLE_ASSASSIN: delay = 1700; reduction = 75; break;
			case ROLE_MONK: delay = 1800; reduction = 70; break;
			case ROLE_NINJA: delay = 1900; reduction = 65; break;
			case ROLE_SAMURAI: delay = 2000; reduction = 60; break;
			case ROLE_VALKYRIE: delay = 2100; reduction = 55; break;
			case ROLE_ROGUE: delay = 2200; reduction = 55; break;
			case ROLE_RANGER: delay = 2300; reduction = 50; break;
			case ROLE_PALADIN: delay = 2400; reduction = 50; break;
			case ROLE_BARBARIAN: delay = 2500; reduction = 45; break;
			case ROLE_WARRIOR: delay = 2600; reduction = 45; break;
			case ROLE_BARD: delay = 2700; reduction = 40; break;
			case ROLE_PRIEST: delay = 2800; reduction = 35; break;
			case ROLE_WIZARD: delay = 2900; reduction = 35; break;
			case ROLE_WARLOCK: delay = 3000; reduction = 30; break;
			}
			reduction *= level;
			adjustment = agility * level / 12;
			base += delay;
			scaled += reduction;
			weighted += adjustment;
			count++;
		}
	}
	if (count) {
		base /= count;
		scaled /= count;
		weighted /= count;
	}
	if (agility > 0)
		agility += weighted;
	p->rampUp = base - agility - scaled;
	if (p->rampUp < 500)
		p->rampUp = 500;
}

void InnBackdrop(int index)
{
	if (index != gCurrBackdrop) {
		if (gBackdrop)
			Bitmap_Free(gBackdrop);
		gCurrBackdrop = index;
		gBackdrop = Bmp16_LoadFromBMP(backname[index]);
	}
}

void InnOvlydrop(int index)
{
	if (index != gCurrOvlydrop) {
		if (gOvlydrop)
			Bitmap_Free(gOvlydrop);
		gCurrOvlydrop = index;
		gOvlydrop = Bmp16_LoadFromBMP(ovlyname[index]);
	}
}

void InitPCStatusHeader(PC *p)
{
	int portrait = MyPCPortrait(p);

	rosterPicHead[portrait] = LoadPCPortrait(portrait);
}

void DonePCStatusHeader(PC *p)
{
	int portrait = MyPCPortrait(p);

	rosterPicHead[portrait] = FreePCPortrait(rosterPicHead[portrait]);
}

void DrawPCStatusHeader(PC *p)
{
	Point at;

	InnBackdrop(BACKDROP_STATUS);
	at.x = WORLDVIEW_X;
	at.y = WORLDVIEW_Y;
	D6_Bitmap_Draw16(gBackdrop, gCanvas, at);
	PCNameSet(p);
	REVIEWPlotStatusIcons(p, gPCStatusFlag == 1 ? gStatusPCIdx : -1, 171, 48);
}

void DrawOvlydrop(int index)
{
	Point at;

	InnOvlydrop(index);
	at.x = OVLYDROP_X;
	at.y = OVLYDROP_Y;
	D6_Bitmap_Draw16(gOvlydrop, gCanvas, at);
}

void DoneOvlydrop(void)
{
	if (gOvlydrop)
		Bitmap_Free(gOvlydrop);
	gCurrOvlydrop = -1;
	gOvlydrop = NULL;
}

int gCreateBonus;

void DrawSpellbookHead(int index)
{
	Point at;
	char path[256];

	if (index != gCurrSpellHead) {
		if (gSpellHead)
			Bitmap_Free(gSpellHead);
		gCurrSpellHead = index;
		sprintf(path, "SPHEAD%02d.BMP", index);
		gSpellHead = Bmp16_LoadFromBMP(path);
	}
	at.x = 356;
	at.y = 152;
	D6_Bitmap_Draw16(gSpellHead, gCanvas, at);
}

void DoneSpellHead(void)
{
	if (gSpellHead)
		Bitmap_Free(gSpellHead);
	gCurrSpellHead = -1;
	gSpellHead = NULL;
}

void ResetLexicon(PC *p)
{
	p->lexiconN = 3;
	p->lexicon[0] = 0;
	p->lexicon[1] = 1;
	p->lexicon[2] = 2;
}

void FillLexicon(PC *p)
{
	int i;

	p->lexiconN = LEXIKEY_NUMOF;
	for (i = 0; i < p->lexiconN; i++)
		p->lexicon[i] = i;
}

int InitSpellAvail(PC *p, int school1, int school2, int a, int b, int c)
{
	int first = SpellCount(p, school1, 1, 0);
	int second = SpellCount(p, school2, 1, 0);
	int n = 0;

	if (first) {
		p->skills[SKILL_SPIRITCRAFT + school1] = 100 + p->ability[a] + p->ability[b] + p->ability[c];
		n++;
	}
	if (second) {
		p->skills[SKILL_SPIRITCRAFT + school2] = 100 + p->ability[a] + p->ability[b] + p->ability[c];
		n++;
	}
	return n;
}

int gCreateRoll[ABILITY_NUMOF];

void GenerateAbilRolls(void)
{
	int i, j, swap;
	Dice dice;

	dice.count = 3;
	dice.sides = 4;
	dice.bonus = 0;
	for (i = 0; i < ABILITY_NUMOF; i++)
		gCreateRoll[i] = DiceRoll(dice);
	for (i = 0; i < ABILITY_NUMOF; i++)
		for (j = i + 1; j < ABILITY_NUMOF; j++)
			if (gCreateRoll[i] < gCreateRoll[j]) {
				swap = gCreateRoll[i];
				gCreateRoll[i] = gCreateRoll[j];
				gCreateRoll[j] = swap;
			}
	gCreateBonus = Random(5) + 4;
	if (Random(20) == 18) {
		gCreateBonus += 5;
		if (Random(20) == 18)
			gCreateBonus += 5;
	}
}

void AssignAbilRolls(PC *p)
{
	int deficit, i, ability, minimum, balance;
	int current;

	for (i = 0; i < ABILITY_NUMOF; i++) {
		ability = RoleAbilRank[p->role][i];
		p->ability[ability] = gCreateRoll[i];
	}
	for (i = 0; i < ABILITY_NUMOF; i++) {
		p->ability[i] += ClanAbil[p->clan][i];
		p->ability[i] += GendAbil[p->gender][i];
	}
	balance = gCreateBonus;
	for (i = 0; i < ABILITY_NUMOF; i++) {
		ability = RoleAbilRank[p->role][i];
		minimum = roleMinAbil[p->role][ability];
		if (minimum < 1)
			minimum = 1;
		current = p->ability[ability];
		if (current < minimum) {
			deficit = minimum - current;
			p->ability[ability] = minimum;
			balance -= deficit;
		}
	}
	if (balance < 0)
		balance = 0;
	gABPnts = balance;
}

int pcStatus[MAX_ROSTER];
int LoadRoster(void);

void CreateChar(void)
{
	PC *p;
	i16 saved_skills[40];
	char prompt[256];
	long i;
	int result, picks, caster, total, model_loaded, slot, caps[SCHOOL_NUMOF];

	if (gNumInRoster == MAX_ROSTER)
		return;
	for (i = 0; i < MAX_ROSTER; ++i)
		if (!rosterHead.offset[i])
			break;
	if (i == MAX_ROSTER)
		return;
	if (g_CardFlag)
		g_CardOrderFlag = -1;
	Card_SetTimerThread(CARDTIMER_START);
	slot = i;
	spellPageLoaded = 0;
	LoadRoleButts();
	model_loaded = 0;
	InnBackdrop(BACKDROP_STATUS);
	InnOvlydrop(OVLYDROP_BLANK);
	gWVFlag = 0;
	gSpellBookUp = -1;
	gPCSpellSelDef = -1;
	gPCSpellSelect = -1;
	gStatusPCIdx = 0;
	p = &tempPC;
	ResetPC(p);
	nMouseFields = 0;
	InitShopOp();
	ClearOps();
	LPCStatusUpdate(gConPC, 0);
	PCBox(0, -1, 1, 0, 0);
	p->name[0] = 0;
	GenerateAbilRolls();

choose_clan:
	p->clan = -1;
	p->role = -1;
	p->gender = -1;
	nMouseFields = 0;
	PCCRDrawScreen(p, 0, 1);
	if (ClanReq(p) == -1)
		goto finish;
choose_gender:
	Card_SetTimerThread(CARDTIMER_START);
	p->role = -1;
	p->gender = -1;
	nMouseFields = 0;
	PCCRDrawScreen(p, 0, 1);
	if (GenderReq(p) == -1)
		goto choose_clan;
choose_face:
	Card_SetTimerThread(CARDTIMER_START);
	p->role = -1;
	nMouseFields = 0;
	PCCRDrawScreen(p, 0, 1);
	p->face = 0;
	if (FaceReq(p) == -1)
		goto choose_gender;
	p->shortHair = 0;
choose_role:
	Card_SetTimerThread(CARDTIMER_START);
	p->role = -1;
	nMouseFields = 0;
	PCCRDrawScreen(p, 0, 1);
	if (RoleReq(p) == -1) {
		if (picPort[p->clan][p->gender][1] > 1)
			goto choose_face;
		goto choose_gender;
	}
	p->model = 0;
	SetPicture(p);
	PCMInit(p, 0, 0, PCMODEL_Y, 0, PCMODEL_LIGHT);
	PCMLoadModel(0);
	model_loaded = 1;
	gPCModelATime = 0;
choose_abilities:
	Card_SetTimerThread(CARDTIMER_STOP);
	InnOvlydrop(OVLYDROP_BLANK);
	gSpellBookUp = PCBOOK_STATS;
	AssignAbilRolls(p);
	nMouseFields = 0;
	PCCRDrawScreen(p, 0, 1);
	if (ButtABReq(p, 1) == -1) {
		if (model_loaded) {
			model_loaded = 0;
			PCMUnloadModel();
			LPCStatusUpdate(gConPC, 0);
			PCBox(0, -1, 1, 0, 0);
		}
		gSpellBookUp = -1;
		goto choose_role;
	}
	nMouseFields = 0;
	PCCRDrawScreen(p, 0, 1);
	p->alignment = 50;
	p->alignType = 50;
	p->age = 18 + p->ability[ABILITY_FORTITUDE]/8 + p->ability[ABILITY_WILL]/8 + p->ability[ABILITY_INTELLECT]/8 +
	         p->ability[ABILITY_SPIRITUALITY]/8 + p->ability[ABILITY_PRESENCE]/4 - p->ability[ABILITY_DEXTERITY]/8 - p->ability[ABILITY_AGILITY]/4;
	p->height = CharHtWt[p->clan][p->gender][0] + p->ability[ABILITY_FORTITUDE]/4 + p->ability[ABILITY_PRESENCE]/3 + p->ability[ABILITY_STRENGTH]/4 - p->ability[ABILITY_AGILITY]/4;
	p->height = MakeHeight(p->height);
	p->worldHeight = (12 * (p->height / 100) + p->height % 100) * 1024 / 54.0;
	p->weight = CharHtWt[p->clan][p->gender][1] + 2*p->ability[ABILITY_FORTITUDE] + p->ability[ABILITY_STRENGTH] - 2*p->ability[ABILITY_AGILITY];
	p->experience = 0;
	p->nextLevelExp = expBase[p->role].start;
	p->level = 1;
	p->unk_011A = 0;
	p->maxHP = RollHpMax(p);
	p->currentHP = p->maxHP;
	p->maxFatigue = 100 + 2*p->ability[ABILITY_FORTITUDE] + 2*p->ability[ABILITY_WILL] + p->ability[ABILITY_AGILITY] + p->ability[ABILITY_STRENGTH] - p->weight/10;
	p->speed = (500 + 5*p->ability[ABILITY_AGILITY] + 2*p->ability[ABILITY_STRENGTH] + p->ability[ABILITY_FORTITUDE] +
	            p->ability[ABILITY_WILL] + p->maxFatigue - p->weight)/10;
	p->status = STATUS_OK;
	p->capacity = p->weight * p->ability[ABILITY_STRENGTH] * 10 / 32;
	p->capacity *= 2;
	p->carryLoad = 0;
	p->fatigue = 0;
	SetPCThHc(p);
	p->armor = 0;
	p->armorRating = 0;
	p->shield = 0;
	SetRampUp(p);
	ItemToInv(&p->inventory[SLOT_PUNCH], ITEMID_PUNCH, ITEMINIT_FULL);
	ItemToInv(&p->inventory[SLOT_KICK], ITEMID_KICK, ITEMINIT_FULL);
	ItemToInv(&p->inventory[SLOT_TAIL], ITEMID_TAIL, ITEMINIT_FULL);
	ItemToInv(&p->inventory[SLOT_BITE], ITEMID_BITE, ITEMINIT_FULL);
	ClearWeapons(p);
choose_spells:
	Card_SetTimerThread(CARDTIMER_STOP);
	if (!spellPageLoaded)
		LoadSpellPage();
	memset(p->known, 0, sizeof(p->known));
	memset(p->mana, 0, sizeof(p->mana));
	memset(p->maxMana, 0, sizeof(p->maxMana));
	memset(p->skills, 0, sizeof(p->skills));
	picks = 3;
	caster = 0;
	if (p->role == ROLE_WIZARD) {
		caster = 1;
		gPCSpellSelDef = -1;
		gPCSpellSelect = -1;
		nMouseFields = 0;
		PCCRDrawScreen(p, 0, 0);
		memset(caps, 0, sizeof(caps));
		caps[SCHOOL_SUN] = 1;
		caps[SCHOOL_STONE] = 1;
		gSpellBookUp = PCBOOK_SPELLBOOK;
		result = ChooseSpell(p, 1, 15, caps);
		if (result == -1)
			goto choose_abilities;
		if (!result)
			goto choose_spells;
		nMouseFields = 0;
		PCCRDrawScreen(p, 0, 0);
		result = ChooseSpell(p, 1, 16, caps);
		if (result == -1 || !result)
			goto choose_spells;
		picks -= InitSpellAvail(p, SCHOOL_SUN, SCHOOL_STONE, ABILITY_INTELLECT, ABILITY_SPIRITUALITY, ABILITY_WILL);
		nMouseFields = 0;
	} else if (p->role == ROLE_PRIEST) {
		caster = 1;
		gPCSpellSelDef = -1;
		gPCSpellSelect = -1;
		nMouseFields = 0;
		PCCRDrawScreen(p, 0, 0);
		memset(caps, 0, sizeof(caps));
		caps[SCHOOL_SPIRIT] = 1;
		caps[SCHOOL_VINE] = 1;
		gSpellBookUp = PCBOOK_SPELLBOOK;
		result = ChooseSpell(p, 1, 15, caps);
		if (result == -1)
			goto choose_abilities;
		if (!result)
			goto choose_spells;
		nMouseFields = 0;
		PCCRDrawScreen(p, 0, 0);
		result = ChooseSpell(p, 1, 16, caps);
		if (result == -1 || !result)
			goto choose_spells;
		picks -= InitSpellAvail(p, SCHOOL_SPIRIT, SCHOOL_VINE, ABILITY_SPIRITUALITY, ABILITY_SPIRITUALITY, ABILITY_WILL);
		nMouseFields = 0;
	} else if (p->role == ROLE_WARLOCK) {
		caster = 1;
		gPCSpellSelDef = -1;
		gPCSpellSelect = -1;
		nMouseFields = 0;
		PCCRDrawScreen(p, 0, 0);
		memset(caps, 0, sizeof(caps));
		caps[SCHOOL_MOON] = 1;
		caps[SCHOOL_FIEND] = 1;
		gSpellBookUp = PCBOOK_SPELLBOOK;
		result = ChooseSpell(p, 1, 15, caps);
		if (result == -1)
			goto choose_abilities;
		if (!result)
			goto choose_spells;
		nMouseFields = 0;
		PCCRDrawScreen(p, 0, 0);
		result = ChooseSpell(p, 1, 16, caps);
		if (result == -1 || !result)
			goto choose_spells;
		picks -= InitSpellAvail(p, SCHOOL_MOON, SCHOOL_FIEND, ABILITY_INTELLECT, ABILITY_SPIRITUALITY, ABILITY_WILL);
		nMouseFields = 0;
	}
	if (p->role == ROLE_WIZARD || p->role == ROLE_PRIEST || p->role == ROLE_WARLOCK) {
		p->skills[SKILL_SORCERY] = 100 + p->ability[ABILITY_WILL] + p->ability[ABILITY_SPIRITUALITY];
		--picks;
	}
	if (p->role == ROLE_SAMURAI) {
		p->skills[SKILL_SWORD] = 100 + p->ability[ABILITY_DEXTERITY] + 2*p->ability[ABILITY_AGILITY] + p->ability[ABILITY_WILL];
		--picks;
	}
	if (p->role == ROLE_RANGER) {
		p->skills[SKILL_BOW] = 100 + 2*p->ability[ABILITY_DEXTERITY] + p->ability[ABILITY_AGILITY] + p->ability[ABILITY_WILL];
		--picks;
		p->skills[SKILL_SCOUT] = 100 + p->ability[ABILITY_INTELLECT] + p->ability[ABILITY_SPIRITUALITY] + p->ability[ABILITY_WILL];
		--picks;
	}
	if (p->role == ROLE_ROGUE || p->role == ROLE_BARD) {
		p->skills[SKILL_TRAPS] = 100 + 2*p->ability[ABILITY_DEXTERITY] + p->ability[ABILITY_AGILITY] + p->ability[ABILITY_INTELLECT];
		--picks;
		p->skills[SKILL_PICKPOCKET] = 100 + 2*p->ability[ABILITY_DEXTERITY] + p->ability[ABILITY_AGILITY] + p->ability[ABILITY_PRESENCE];
		--picks;
	}
	if (p->role == ROLE_BARBARIAN) {
		p->skills[SKILL_AXE] = 100 + 2*p->ability[ABILITY_STRENGTH] + p->ability[ABILITY_DEXTERITY] + p->ability[ABILITY_AGILITY];
		--picks;
		p->skills[SKILL_TRAPS] = 100 + 2*p->ability[ABILITY_DEXTERITY] + p->ability[ABILITY_AGILITY] + p->ability[ABILITY_INTELLECT];
		--picks;
	}
	if (p->role == ROLE_MONK || p->role == ROLE_NINJA || p->role == ROLE_ASSASSIN || p->role == ROLE_ZENMASTER) {
		p->skills[SKILL_KUNGFU] = 100 + p->ability[ABILITY_DEXTERITY] + 2*p->ability[ABILITY_AGILITY] + p->ability[ABILITY_WILL];
		--picks;
	}
	total = picks;
	memcpy(saved_skills, p->skills, sizeof(saved_skills));
choose_skills:
	Card_SetTimerThread(CARDTIMER_STOP);
	picks = total;
	memcpy(p->skills, saved_skills, sizeof(saved_skills));
	if (total > 0) {
		while (picks > 0) {
			gSpellBookUp = PCBOOK_SKILLS;
			if (picks > 1)
				sprintf(prompt, pccrstr[18], picks);
			else
				sprintf(prompt, pccrstr[17], picks);
			result = ChooseSkill(p, 1, picks <= 1, prompt);
			if (result == -1) {
				if (picks != total)
					goto choose_skills;
				if (caster)
					goto choose_spells;
				goto choose_abilities;
			}
			if (!result)
				goto choose_skills;
			picks--;
		}
		nMouseFields = 0;
		PCCRDrawScreen(p, 0, 1);
	}
	memset(p->trait, 0, sizeof(p->trait));
	i = GetPCClanTrait(p);
	if (i != -1)
		GivePCTrait(p, i);
	p->luck = Random(90);
	SetClanResist(p);
	memcpy(p->adjustedResist, p->resist, sizeof(p->resist));
	p->count = 0;
	p->gold = 0;
	p->formDuration = 0;
	ResetLexicon(p);
	p->townNumber = gTownNumber;
	nMouseFields = 0;
	PCCRDrawScreen(p, 0, 1);
	p->name[0] = 0;
	strcpy(prompt, pccrstr[20]);
	result = GetNewPCName(p, prompt, pccrstr[55]);
	if (result == -1) {
		if (total > 0)
			goto choose_skills;
		if (caster)
			goto choose_spells;
		goto choose_abilities;
	}
	if (result == 1) {
		nMouseFields = 0;
		PCCRDrawScreen(p, 0, 0);
		GivePCGold(p, -1, 200);
		p->points = 0;
		p->unk_274E = 0;
		p->rosterSlot = slot;
		SavePC(slot, p, ROSTER_INN);
		gNumInRoster = LoadRoster();
	}
finish:
	Card_SetTimerThread(CARDTIMER_STOP);
	FreeRoleButts();
	if (spellPageLoaded) {
		UnloadSpellPage();
		spellPageLoaded = 0;
	}
	if (model_loaded)
		PCMUnloadModel();
	InitShopOp();
	if (g_CardFlag)
		g_CardOrderFlag = 1;
	InnBackdrop(BACKDROP_INN);
	Card_SetTimerThread(CARDTIMER_STOP);
}

void LoadRoleIcons(void)
{
	char path[256];
	int i;

	if (gRoleIconsLoaded)
		return;
	for (i = 0; i < ROLE_NUMOF; i++) {
		sprintf(path, "roleicon/ROLEBU%02d.BMP", i);
		roleIcon[i] = Bmp16_LoadFromBMP(path);
	}
	gRoleIconsLoaded = 1;
}

void FreeRoleIcons(void)
{
	int i;

	if (gRoleIconsLoaded)
		for (i = 0; i < ROLE_NUMOF; i++) {
			Bitmap_Free(roleIcon[i]);
			roleIcon[i] = NULL;
		}
	gRoleIconsLoaded = 0;
}

void LoadRoleButts(void)
{
	char path[256];
	int i;

	if (gRoleIconsLoaded)
		return;
	for (i = 0; i < ROLE_NUMOF; i++) {
		sprintf(path, "roleicon/ROLEBI%02d.BMP", i);
		roleIcon[i] = Bmp16_LoadFromBMP(path);
	}
	gRoleIconsLoaded = 1;
}

int pcSelect[MAX_ROSTER];

void FreeRoleButts(void)
{
	int i;

	if (gRoleIconsLoaded)
		for (i = 0; i < ROLE_NUMOF; i++) {
			Bitmap_Free(roleIcon[i]);
			roleIcon[i] = NULL;
		}
	gRoleIconsLoaded = 0;
}

void InitInn(int backdrop, int load_portraits)
{
	long i;

	for (i = 0; i < 5; i++)
		gBookPress[i] = 0;
	InnBackdrop(backdrop);
	if (!gInitInnFlag) {
		gPortraitsLoaded = 0;
		if (load_portraits) {
			for (i = 0; i < PORTRAIT_NUMOF; i++)
				rosterPicHead[i] = LoadPCPortrait(i);
			gPortraitsLoaded = 1;
		}
		gInitInnFlag = 1;
	}
}

void DoneInn(void)
{
	long i;

	for (i = 0; i < DEADPORTRAIT_NUMOF; i++)
		if (gDeadPortrait[i])
			gDeadPortrait[i] = FreePCPortrait(gDeadPortrait[i]);
	if (gInitInnFlag) {
		if (gPortraitsLoaded)
			for (i = 0; i < PORTRAIT_NUMOF; i++)
				rosterPicHead[i] = FreePCPortrait(rosterPicHead[i]);
		gPortraitsLoaded = 0;
		if (gBackdrop)
			Bitmap_Free(gBackdrop);
		gBackdrop = NULL;
		gCurrBackdrop = -1;
		if (gOvlydrop)
			Bitmap_Free(gOvlydrop);
		gOvlydrop = NULL;
		gCurrOvlydrop = -1;
		gInitInnFlag = 0;
	}
}

int LoadRoster(void)
{
	long slot;
	int count;

	_lseek(roster_fd, 0, SEEK_SET);
	read(roster_fd, &rosterHead, sizeof(rosterHead));
	for (slot = 0; slot < MAX_ROSTER; slot++)
		PCList[slot] = -1;
	count = 0;
	for (slot = 0; slot < MAX_ROSTER; slot++)
		if (rosterHead.offset[slot])
			PCList[count++] = slot;
	return count;
}

void DeletePCFromRoster(int slot)
{
	roster_fd = open("ROSTER.DAT", O_RDWR | O_BINARY);
	if (roster_fd == -1)
		D6Err("DEEP6: Can't Open ROSTER.DAT");
	_lseek(roster_fd, 0, SEEK_SET);
	read(roster_fd, &rosterHead, sizeof(rosterHead));
	rosterHead.offset[slot] = 0;
	rosterHead.status[slot] = ROSTER_INN;
	_lseek(roster_fd, 0, SEEK_SET);
	write(roster_fd, &rosterHead, sizeof(rosterHead));
	close(roster_fd);
}

int OpenRoster(void)
{
	roster_fd = open("ROSTER.DAT", O_RDWR | O_BINARY);
	if (roster_fd == -1) {
		roster_fd = open("ROSTER.DAT", O_WRONLY | O_CREAT | O_TRUNC | O_BINARY, 0777);
		if (roster_fd == -1) {
			D6Err("DEEP6: Can't Create ROSTER.DAT");
			return 0;
		}
		memset(&rosterHead, 0, sizeof(rosterHead));
		SaveRosterHead();
		close(roster_fd);
		roster_fd = open("ROSTER.DAT", O_RDWR | O_BINARY);
		if (roster_fd == -1) {
			D6Err("DEEP6: Can't Open ROSTER.DAT");
			return 0;
		}
	}
	return LoadRoster();
}

void CloseRoster(void)
{
	close(roster_fd);
}

void ResetPCCharacters(void)
{
	int i, j, id;

	gNumInRoster = OpenRoster();
	for (i = 0; i < gNumInRoster; i++) {
		LoadPC(PCList[i], &tempPC);
		if (PCList[i] != tempPC.rosterSlot) {
			D6Debug("DEEP6: PCList PC Slot Error!", 1);
			continue;
		}
		tempPC.townNumber = 0;
		for (j = 0; j < PACK_NUMOF; j++) {
			id = tempPC.inventory[j].id;
			if (id && (Item[id].flags & ITEM_QUEST))
				tempPC.inventory[j].id = 0;
		}
		for (j = SLOT_EQUIP; j < INVENTORY_NUMOF; j++) {
			id = tempPC.inventory[j].id;
			if (id && (Item[id].flags & ITEM_QUEST))
				tempPC.inventory[j].id = 0;
		}
		ReEquip(&tempPC);
		ItemToInv(&tempPC.inventory[SLOT_PUNCH], ITEMID_PUNCH, ITEMINIT_FULL);
		ItemToInv(&tempPC.inventory[SLOT_KICK], ITEMID_KICK, ITEMINIT_FULL);
		ItemToInv(&tempPC.inventory[SLOT_TAIL], ITEMID_TAIL, ITEMINIT_FULL);
		ItemToInv(&tempPC.inventory[SLOT_BITE], ITEMID_BITE, ITEMINIT_FULL);
		memset(tempPC.npcFlags, 0, sizeof(tempPC.npcFlags));
		memset(tempPC.questFlags, 0, sizeof(tempPC.questFlags));
		memset(tempPC.npcRating, 0, sizeof(tempPC.npcRating));
		memset(tempPC.roleProgress, 0, sizeof(tempPC.roleProgress));
		memset(tempPC.membership, 0, sizeof(tempPC.membership));
		memset(tempPC.roleLevel, 0, sizeof(tempPC.roleLevel));
		memset(tempPC.guildItems, 0, sizeof(tempPC.guildItems));
		SavePC(PCList[i], &tempPC, rosterHead.status[PCList[i]]);
	}
	close(roster_fd);
}

int pcTown[MAX_ROSTER];
char pcName[MAX_ROSTER][16];

int D6Roster(int field)
{
	int top, left, head, width, i, height;
	Point cell;
	char text[256];

	left = 120;
	top = 44;
	width = 85;
	height = 111;
	gRosterI = field;
	gRosterN = 0;
	memset(pcSelect, 0, sizeof(pcSelect));
	memset(pcStatus, 0, sizeof(pcStatus));
	memset(pcTown, 0, sizeof(pcTown));
	gPartyOut = 0;
	for (i = 0; i < gNumInRoster; i++)
		if (rosterHead.status[PCList[i]] == ROSTER_OUT)
			gPartyOut = 1;
	for (i = 0; i < gNumInRoster; i++) {
		LoadPC(PCList[i], &tempPC);
		cell.x = left + width * (i % 5);
		cell.y = top + height * (i / 5);
		buttX[field] = cell.x;
		buttY[field] = cell.y;
		buttVal[field] = PCList[i];
		SetMField(buttX[field], buttY[field], buttX[field] + gPicButt->size.width,
		          buttY[field] + gPicButt->size.height);
		if (tempPC.status >= STATUS_DEAD) {
			head = GetDeadPortraitNum(&tempPC);
			if (!gDeadPortrait[head])
				gDeadPortrait[head] = LoadDeadPortrait(head);
			DrawPCButt(gPicButt, gDeadPortrait[head], field, 0);
		} else
			DrawPCButt(gPicButt, rosterPicHead[MyPCPortrait(&tempPC)], field, 0);
		strcpy(pcName[PCList[i]], tempPC.name);
		UpperCaseName(pcName[PCList[i]]);
		pcSelect[PCList[i]] = 1;
		pcStatus[PCList[i]] = !tempPC.status ? PCSTAT_READY : tempPC.status == STATUS_STONE ? PCSTAT_STONE : PCSTAT_DEAD;
		if (rosterHead.status[PCList[i]] != ROSTER_OUT && tempPC.status)
			pcStatus[PCList[i]] = PCSTAT_MORGUE;
		if (tempPC.townNumber != gTownNumber) {
			pcStatus[PCList[i]] = PCSTAT_OTHERTOWN;
			pcTown[PCList[i]] = tempPC.townNumber;
		}
		if (rosterHead.status[PCList[i]] && pcStatus[PCList[i]] != PCSTAT_MORGUE)
			pcStatus[PCList[i]] = PCSTAT_ADVENTURE;
		if (rosterHead.status[PCList[i]] || tempPC.townNumber != gTownNumber) {
			pcSelect[PCList[i]] = 0;
			GhostPCButt(gPicButt, field);
		}
		field++;
		strcpy(text, tempPC.name);
		UpperAllName(text);
		Text_FGSGSTR(4, text, cell.x + 30 - Font_StrWidth(4, text) / 2, cell.y + 68, COLOR_GOLD, COLOR_BLACK);
		if (pcStatus[PCList[i]] == PCSTAT_ADVENTURE)
			strcpy(text, pccrstr[81]);
		else if (pcStatus[PCList[i]] == PCSTAT_MORGUE)
			strcpy(text, pccrstr[83]);
		else
			strcpy(text, clanstr[tempPC.clan]);
		UpperAllName(text);
		Text_FGSGSTR(4, text, cell.x + 30 - Font_StrWidth(4, text) / 2, cell.y + 79, COLOR_LIGHTGRAY, COLOR_BLACK);
		if (pcStatus[PCList[i]] == PCSTAT_ADVENTURE)
			strcpy(text, pccrstr[82]);
		else if (pcStatus[PCList[i]] == PCSTAT_MORGUE)
			strcpy(text, pccrstr[84]);
		else
			strcpy(text, rolestr[tempPC.role]);
		UpperAllName(text);
		Text_FGSGSTR(4, text, cell.x + 30 - Font_StrWidth(4, text) / 2, cell.y + 87, COLOR_LIGHTGRAY, COLOR_BLACK);
	}
	gRosterN = field - gRosterI;
	return field;
}

void RosterPCText(int slot, int present)
{
	char line[256];

	line[0] = 0;
	if (pcSelect[slot] < 0)
		strcpy(line, pccrstr[80]);
	else {
		switch (pcStatus[slot]) {
		case PCSTAT_READY: sprintf(line, pccrstr[59], pcName[slot]); break;
		case PCSTAT_DEAD: sprintf(line, pccrstr[23], pcName[slot]); break;
		case PCSTAT_STONE: sprintf(line, pccrstr[24], pcName[slot]); break;
		case PCSTAT_OTHERTOWN: sprintf(line, pccrstr[25], pcName[slot], townCall[pcTown[slot]]); break;
		case PCSTAT_MORGUE: sprintf(line, pccrstr[26], pcName[slot]); break;
		case PCSTAT_ADVENTURE: sprintf(line, pccrstr[27], pcName[slot]); break;
		}
	}
	if (line[0])
		DisplayInfoBarLine(line, present);
}

void LoadTINNButtons(void)
{
	int i;

	gShopBall[0][BALL_UP] = Bmp16_MaskLoadFromBMP("ICCREATU.BMP", BMP_COLORKEY);
	gShopBall[0][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICCREATO.BMP", BMP_COLORKEY);
	gShopBall[0][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICCREATD.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_UP] = Bmp16_MaskLoadFromBMP("ICDELPCU.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICDELPCO.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICDELPCD.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_UP] = Bmp16_MaskLoadFromBMP("ICPCINVU.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICPCINVO.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICPCINVD.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_UP] = Bmp16_MaskLoadFromBMP("ICPOOLU.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICPOOLO.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICPOOLD.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_UP] = Bmp16_MaskLoadFromBMP("ICEXITU.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICEXITO.BMP", BMP_COLORKEY);
	gShopBall[4][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICEXITD.BMP", BMP_COLORKEY);
	gShopBall[5][BALL_UP] = Bmp16_MaskLoadFromBMP("ICRARRWU.BMP", BMP_COLORKEY);
	gShopBall[5][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICRARRWO.BMP", BMP_COLORKEY);
	gShopBall[5][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICRARRWD.BMP", BMP_COLORKEY);
	i = 6;
	if (gInnRecallFlag) {
		gShopBall[6][BALL_UP] = Bmp16_MaskLoadFromBMP("ICSAVEU.BMP", BMP_COLORKEY);
		gShopBall[6][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICSAVEO.BMP", BMP_COLORKEY);
		gShopBall[6][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICSAVED.BMP", BMP_COLORKEY);
		i = 7;
	}
	for (; i < SHOPBALL_NUMOF; i++) {
		gShopBall[i][BALL_UP] = 0;
		gShopBall[i][BALL_OVER] = 0;
		gShopBall[i][BALL_DOWN] = 0;
	}
}

void DoneTInn(void)
{
	DoneTINNButtons();
}

void DoneTINNButtons(void)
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

void InitTInn(void)
{
	gInnRecallFlag = 0;
	strcpy(zStr, "D6ARCHIV.DAT");
	if (!access(zStr, 0))
		gInnRecallFlag = 1;
	gMyClipL = WORLDVIEW_X; gMyClipR = WORLDVIEW_RIGHT;
	gMyClipT = 0; gMyClipB = WORLDVIEW_BOTTOM;
	DrawBmp16(gBackdrop, WORLDVIEW_X, WORLDVIEW_Y);
	WipeUp(gWipeX, gWipeY, 18, 18);
	gMyClipL = 0; gMyClipR = SCREEN_WIDTH;
	gMyClipT = 0; gMyClipB = SCREEN_HEIGHT;
	LoadTINNButtons();
}

int SetTINNButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	if (gCreateFlag)
		field = SetSHOPOPField(0, SHOPOP_CREATEPC, bopstr[1], 7, 208, field);
	if (gLocalN > 0) {
		field = SetSHOPOPField(1, SHOPOP_REMOVEPC, bopstr[208], 52, 208, field);
		field = SetSHOPOPField(2, SHOPOP_REVIEW, bopstr[2], 67, 252, field);
		field = SetSHOPOPField(3, SHOPOP_POOLGOLD, bopstr[3], 35, 286, field);
	}
	field = SetSHOPOPField(4, SHOPOP_EXIT, bopstr[4], 67, 286, field);
	if (gInnRecallFlag)
		field = SetSHOPOPField(6, SHOPOP_REVERTGAME, bopstr[5], 3, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void TInnReq(int refresh)
{
	Point at;
	int field;

	gMyClipL = WORLDVIEW_X;
	gMyClipR = WORLDVIEW_RIGHT;
	gMyClipT = 0;
	gMyClipB = WORLDVIEW_BOTTOM;
	at.x = WORLDVIEW_X;
	at.y = WORLDVIEW_Y;
	D6_Bitmap_Draw16(gBackdrop, gCanvas, at);
	gMyClipL = 0;
	gMyClipR = SCREEN_WIDTH;
	gMyClipT = 0;
	gMyClipB = SCREEN_HEIGHT;
	DrawMainLip();
	nMouseFields = 0;
	ClearOps();
	field = PCTownUpdate(gConPC, 0);
	field = SetTINNButtons(field);
	field = D6Roster(field);
	field = SetPCNEXTButtons(field);
	if (gLocalN > 0) {
		DrawScrollGold(gConPC);
		if (!gLexiRefresh)
			gLexiRefresh = 1;
	}
	if (refresh)
		Screen_Update();
}

void InnPCReview(void)
{
	long i;

	if (gLocalN > 0) {
		if (SB_Tag.field)
			SB_FreeTag();
		ClearInfoBarLine(1);
		close(roster_fd);
		i = MyPCPortrait(&lpc[gConPC]);
		rosterPicHead[i] = FreePCPortrait(rosterPicHead[i]);
		gPCDeleteFlag = 1;
		PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
		gPCDeleteFlag = 0;
		for (i = 0; i < PORTRAIT_NUMOF; i++)
			if (!rosterPicHead[i])
				rosterPicHead[i] = LoadPCPortrait(i);
		InnBackdrop(BACKDROP_INN);
		gNumInRoster = OpenRoster();
	}
}

extern int gPCNextButtI;
extern int gPCNextButtN;
extern int gPCNextPress[];

void Deep6TownInn(void)
{
	long i;
	int previous, leave, restore_dialog, restore_info, head, selected;
	int item, j, handled, maximum, pressed, slot, redraw, local, action;
	char text[256], filename[80], archive[80];

	Card_SetTimerThread(CARDTIMER_START);
	UseMousePointer(mousePtr[MPTR_HOURGLASS]);
	gWVFlag = 0;
	gINVType = 0;
	gOpenPackSlot = -1;
	gSpellBookUp = PCBOOK_INVENTORY;
	pcDeleteFlag = 0;
	gPCCRJournalPCSlot = 0;
	gInnRecallFlag = 0;
	InitStatText();
	InitInn(BACKDROP_INN, 1);
	InitShopOp();
	InitTInn();
	gNumInRoster = OpenRoster();
	UseMousePointer(mousePtr[MPTR_POINT]);
	gCreateFlag = 1;
	if (gNumInRoster == MAX_ROSTER)
		gCreateFlag = 0;
	if (gTownNumber)
		gCreateFlag = 0;
	TInnReq(1);
	gJumpModule = -1;
	gJumpTime = 0;
	handled = 0;
	restore_info = 1;
	restore_dialog = 1;
	Card_SetTimerThread(CARDTIMER_STOP);
	previous = 0;
	while (gGameState == GS_INN) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		gTagFlag = 0;
		if (SB_Tag.field)
			SB_EraseTag(0);
		CheckPCNEXTFields();
		pressed = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		redraw = 0;
		if (gJumpModule == -1)
			handled = 0;
		if (gJumpModule != -1) {
			if (gJumpTime > g_frameMS) {
				if (SB_Tag.field)
					gTagFlag = 1;
				gJumpTime -= g_frameMS;
			} else {
				if (SB_Tag.field)
					SB_FreeTag();
				switch (gJumpModule) {
				case SHOPOP_CREATEPC:
					ClearInfoBarLine(1);
					CreateChar();
					gShopOpGlow[0] = 0;
					break;
				case SHOPOP_REMOVEPC:
					for (i = 0; i < gLocalN && gLocalI[i] != gConPC; i++)
						;
					if (i >= gLocalN)
						i = 0;
					SavePC(lpc[gLocalI[i]].rosterSlot, &lpc[gLocalI[i]], ROSTER_INN);
					gLocalS[gLocalI[i]] = 0;
					gLocalN--;
					for (j = i; j < gLocalN; j++)
						gLocalI[j] = gLocalI[j+1];
					gConPC = gLocalI[0];
					EraseShopBalls(0);
					break;
				case SHOPOP_REVERTGAME:
					if (gInnRecallFlag) {
						close(roster_fd);
						UseMousePointer(mousePtr[MPTR_HOURGLASS]);
						strcpy(archive, "D6ARCHIV.DAT");
						RestoreArchive(archive);
						UseMousePointer(mousePtr[MPTR_POINT]);
						gNumInRoster = OpenRoster();
						for (i = 0; i < MAX_ROSTER; i++)
							rosterHead.status[i] = ROSTER_INN;
						SaveRosterHead();
						gLocalN = 0;
						for (i = 0; i < MAX_PC; i++)
							gLocalS[i] = 0;
						gConPC = 0;
						for (i = 0; i < MAX_ROSTER; i++) {
							sprintf(filename, "PCSNAP.%03d", i);
							if (!access(filename, 0))
								unlink(filename);
						}
						gShopOpGlow[5] = 0;
					} else
						Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
					break;
				case SHOPOP_DONE: gGameState = GS_TOWN; gShopOpGlow[3] = 0; break;
				}
				handled = 0;
				restore_dialog = 1;
				gJumpModule = -1;
				gJumpTime = 0;
				TInnReq(1);
				previous = 0;
			}
		} else if (pressed) {
			if (BUTT_FIELD(pressed, gRosterI, gRosterN)) {
				handled = 1;
				if (pressed > 0) {
					slot = buttVal[abs(pressed) - 1];
					RosterPCText(slot, 1);
					restore_info = 1;
					maximum = gMultiPlayer ? 1 : 6;
					if (pcSelect[slot] > 0) {
						if (gLocalN < maximum) {
							Card_SetTimerThread(CARDTIMER_START);
							rosterHead.status[slot] = ROSTER_PARTY;
							SaveRosterHead();
							for (local = 0; local < MAX_PC && gLocalS[local]; local++)
								;
							gLocalI[gLocalN] = local;
							gLocalS[local] = 1;
							LoadPC(slot, &lpc[local]);
							ReadLPCPortrait(local);
							lpc[local].owner = gLocalPlayer;
							lpc[local].orderOps.banner = 0;
							if (lpc[local].status >= STATUS_DEAD) {
								head = GetDeadPortraitNum(&lpc[local]);
								if (!gDeadPortrait[head])
									gDeadPortrait[head] = LoadDeadPortrait(head);
								PressPCButt(gPicButt, gDeadPortrait[head], pressed - 1);
							} else {
								head = MyPCPortrait(&lpc[local]);
								PressPCButt(gPicButt, rosterPicHead[head], pressed - 1);
							}
							UseMousePointer(mousePtr[MPTR_HOURGLASS]);
							PCMSnapshot(&lpc[local], local, 0);
							UseMousePointer(mousePtr[MPTR_POINT]);
							if (++gLocalN == 1)
								gConPC = gLocalI[0];
							Card_SetTimerThread(CARDTIMER_STOP);
						} else
							Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
						EraseShopBalls(0);
						TInnReq(0);
						redraw = 1;
					} else if (pcSelect[slot] < 0) {
						if (SB_Tag.field)
							SB_FreeTag();
						D6Warn(pccrstr[77]);
						TInnReq(1);
						handled = 0;
					}
					previous = 0;
				} else {
					pressed = abs(pressed) - 1;
					if (previous != pressed + 1)
						RosterPCText(buttVal[pressed], 1);
					restore_info = 1;
					previous = pressed + 1;
				}
			} else if (BUTT_FIELD(pressed, gPartyButtI, gPartyButtN)) {
				handled = 1;
				if (pressed > 0) {
					if (gLocalN > 0) {
						item = buttVal[abs(pressed) - 1];
						Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
						if (gLocalI[item] != gConPC)
							gConPC = gLocalI[item];
						EraseShopBalls(0);
						TInnReq(0);
						redraw = 1;
					}
					previous = 0;
				} else {
					pressed = abs(pressed) - 1;
					if (gProcButtons & PROCBUTT_RIGHT) {
						gProcButtons &= ~PROCBUTT_RIGHT;
						if (gLocalN > 0) {
							item = buttVal[pressed];
							if (gLocalI[item] != gConPC) {
								gConPC = gLocalI[item];
								Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
							}
							InnPCReview();
							DrawMain();
						}
						EraseShopBalls(0);
						TInnReq(0);
						redraw = 1;
					}
					if (previous != pressed + 1) {
						strcpy(text, pccrstr[88]);
						DisplayInfoBarLine(text, 1);
					}
					restore_info = 1;
					previous = pressed + 1;
				}
			} else if (BUTT_FIELD(pressed, gPCNextButtI, gPCNextButtN)) {
				if (pressed > 0 && gLocalN > 0) {
					Audio__WavePlay(sfxHandle[SFX_PCNEXT], 0);
					pressed = abs(pressed) - 1;
					item = buttVal[pressed];
					gPCNextPress[item] = 200;
					UpdatePCPREVNEXT(item, buttX[pressed], buttY[pressed], 1);
					selected = item ? LPCSTATUSNextButton(gConPC) : LPCSTATUSPrevButton(gConPC);
					if (selected != gConPC) {
						gConPC = selected;
						Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
					}
					EraseShopBalls(0);
					TInnReq(0);
					redraw = restore_info = 1;
				}
			} else if (BUTT_FIELD(pressed, gShopOpButtI, gShopOpButtN)) {
				gTagFlag = 1;
				if (abs(pressed) != SB_Tag.field)
					ShopTag(abs(pressed) - 1, buttVal[abs(pressed) - 1]);
				handled = 1;
				if (pressed > 0) {
					pressed = abs(pressed) - 1;
					item = buttVal[pressed];
					action = gShopOpVal[item];
					if (action != SHOPOP_REVIEW && action != SHOPOP_POOLGOLD)
						ClearShopOpGlow();
					gShopOpGlow[item] = 1;
					gShopOpPress[item] = 200;
					UpdateShopBalls(gShopOpButtI, gShopOpButtN, 1);
					SB_DrawTag(1);
					UpdateRefList();
					SB_EraseTag(0);
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					switch (action) {
					case SHOPOP_CREATEPC:
						if (gCreateFlag) {
							gJumpModule = SHOPOP_CREATEPC;
							gJumpTime = 200;
						}
						break;
					case SHOPOP_REMOVEPC:
						if (gLocalN > 0) {
							gJumpModule = SHOPOP_REMOVEPC;
							gJumpTime = 200;
						}
						break;
					case SHOPOP_REVERTGAME:
						if (SB_Tag.field)
							SB_FreeTag();
						D6Warn(pccrstr[78]);
						if (YNReq(pccrstr[79])) {
							gJumpModule = SHOPOP_REVERTGAME;
							gJumpTime = 200;
						}
						TInnReq(1);
						handled = 0;
						break;
					case SHOPOP_REVIEW:
						InnPCReview();
						gShopOpGlow[item] = 0;
						DrawMain();
						TInnReq(0);
						redraw = 1;
						break;
					case SHOPOP_POOLGOLD:
						if (gLocalN > 0) {
							PoolPCGold(&lpc[gConPC], -1);
							gShopOpGlow[item] = 0;
						}
						break;
					case SHOPOP_EXIT:
						leave = 1;
						if (gPartyOut && gLocalN > 0)
							leave = 0;
						else for (i = 0; i < gLocalN; i++)
							if (lpc[gLocalI[i]].status)
								leave = -1;
						if (leave == 1) {
							gJumpModule = SHOPOP_DONE;
							gJumpTime = 200;
						} else {
							if (SB_Tag.field)
								SB_FreeTag();
							if (leave == -1)
								sprintf(text, pccrstr[87]);
							else if (!leave)
								sprintf(text, pccrstr[77]);
							D6Warn(text);
							TInnReq(1);
							handled = 0;
						}
						break;
					}
					previous = 0;
				} else {
					pressed = abs(pressed) - 1;
					action = gShopOpVal[buttVal[pressed]];
					switch (action) {
					case SHOPOP_CREATEPC:
						if (previous != pressed + 1) {
							strcpy(text, pccrstr[28]);
							DisplayInfoBarLine(text, 1);
						}
						restore_info = 1;
						break;
					case SHOPOP_REMOVEPC:
						if (previous != pressed + 1) {
							sprintf(text, pccrstr[60], lpc[gConPC].name);
							DisplayInfoBarLine(text, 1);
						}
						restore_info = 1;
						break;
					case SHOPOP_REVIEW:
						if (previous != pressed + 1) {
							strcpy(text, pccrstr[57]);
							DisplayInfoBarLine(text, 1);
						}
						restore_info = 1;
						break;
					case SHOPOP_POOLGOLD:
						if (previous != pressed + 1) {
							sprintf(text, pccrstr[61], lpc[gConPC].name);
							DisplayInfoBarLine(text, 1);
						}
						restore_info = 1;
						break;
					case SHOPOP_REVERTGAME:
						if (previous != pressed + 1) {
							strcpy(text, pccrstr[29]);
							DisplayInfoBarLine(text, 1);
						}
						restore_info = 1;
						break;
					case SHOPOP_EXIT:
						if (previous != pressed + 1) {
							strcpy(text, pccrstr[58]);
							DisplayInfoBarLine(text, 1);
						}
						restore_info = 1;
						break;
					}
					previous = pressed + 1;
				}
			}
		} else if (previous) {
			if (!redraw) {
				TInnReq(0);
				redraw = 1;
			}
			previous = 0;
		}
		if (!handled && restore_info) {
			ClearInfoBarLine(1);
			restore_info = 0;
		}
		if (restore_dialog) {
			restore_dialog = 0;
			strcpy(iMsg0, shopstr[7]);
			iMsg1[0] = 0;
			iMsg2[0] = 0;
			DisplayTextAlign3(iMsg0, iMsg1, iMsg2, 1);
		}
		UpdateShopBalls(gShopOpButtI, gShopOpButtN, 0);
		if (SB_Tag.field) {
			if (!gTagFlag) {
				SB_FreeTag();
				TInnReq(0);
				redraw = 1;
			} else
				SB_DrawTag(1);
		}
		UpdateRefList();
		if (redraw)
			Screen_Update();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	Card_SetTimerThread(CARDTIMER_START);
	if (SB_Tag.field)
		SB_FreeTag();
	ClearInfoBarLine(1);
	ClearTextWindow(1);
	DoneTInn();
	close(roster_fd);
	DoneInn();
	Card_SetTimerThread(CARDTIMER_STOP);
}

int SpellCount(const PC *p, int school, int limit, int available)
{
	unsigned bit;
	int rank, count;

	for (rank = count = 0; rank < SPELLRANK_NUMOF; rank++) {
		if (rank >= limit)
			continue;
		for (bit = 0; bit < MAX_RANKSPELL; bit++) {
			if (available) {
				if (gSpellIndex[school][rank][bit] != -1 &&
				    !(p->known[school][rank] & (1 << bit)))
					count++;
			} else if (p->known[school][rank] & (1 << bit))
				count++;
		}
	}
	return count;
}

int ChooseSpellReq(PC *p, int field, int school, int selected, int hover, int draw, const int *cap)
{
	int x, y, center, width, id, nameX, count;
	const char *name;
	Point at;
	unsigned bit;
	long level;

	if (draw) {
		DrawOvlydrop(OVLYDROP_SPELLBOOK);
		if (school == -1)
			DrawSpellMPage(p);
		else
			DrawSpellbookHead(school);
		if (hover >= 0 && hover < SCHOOL_NUMOF && school == -1)
			HiliteSpellName(hover);
	}
	DrawManaBall(p, school, draw);
	gPCSpellButtI = field;
	gPCSpellButtN = 0;
	if (school == -1) {
		if (draw)
			DrawGreySpellMaxA(p, cap);
		return field;
	}
	at.x = spellTypeButtonPos[school].x + OVLYDROP_X;
	at.y = spellTypeButtonPos[school].y + OVLYDROP_Y;
	if (draw) {
		if (cap[school] > 0)
			D6_Bitmap_Draw16(gSpellButton[school], gCanvas, at);
		DrawGreySpellMaxA(p, cap);
		if (cap[school] > 0)
			HiliteSpellName(school);
	}
	for (level = 0; level < SPELLRANK_NUMOF; level++) {
		if (level >= cap[school])
			continue;
		count = 0;
		for (bit = 0; bit < MAX_RANKSPELL; bit++) {
			if (gSpellIndex[school][level][bit] == -1)
				continue;
			if (gSpellIndex[school][level][bit] != selected && (p->known[school][level] & (1 << bit)))
				continue;
			id = gSpellIndex[school][level][bit];
			name = gSpellData[id].name;
			center = 386;
			if (level > 2)
				center = 480;
			y = 189 + count * 10;
			if (level < 3) { x = (level + 1) * 44; y += x; }
			else
				y += (level - 3) * 44;
			if (!count) {
				sprintf(zStr, pccrstr[107], level + 1);
				width = Font_StrWidth(9, zStr);
				x = center - width / 2;
				Text_FGSTR(9, zStr, x, y - 11, COLOR_BLACK);
			}
			width = Font_StrWidth(8, name);
			nameX = center - width / 2;
			if (draw) {
				if (gSpellIndex[school][level][bit] != selected)
					Text_FGSTR(8, name, nameX, y, COLOR_BLACK);
				else
					Text_FGSTR(10, name, nameX, y, COLOR_RED);
			}
			count++;
			if (!(p->known[school][level] & (1 << bit))) {
				buttX[field] = nameX - 1;
				buttY[field] = y;
				buttVal[field] = gSpellIndex[school][level][bit];
				SetMField(buttX[field], y, buttX[field] + width + 2, y + 10);
				field++;
			}
		}
	}
	gPCSpellButtN = field - gPCSpellButtI;
	sprintf(zStr, pccrstr[108]);
	width = Font_StrWidth(9, zStr);
	x = 386 - width / 2;
	Text_FGSTR(9, zStr, x, 188, COLOR_BLACK);
	sprintf(zStr, "%d/%d", p->mana[school], p->maxMana[school]);
	width = Font_StrWidth(8, zStr);
	x = 386 - width / 2;
	Text_FGSTR(8, zStr, x, 199, COLOR_BLACK);
	return field;
}

int ChooseSpell(PC *p, int creating, int prompt, const int *caps)
{
	char text[256];
	int mouseX, keep_realm, action, last_realm, realm, mask, learned;
	int done, school, previous, refresh, selected, result, idle, hover;
	int id, handled, field, mouseY, pressed, redraw;

	InitShopOp();
	selected = -1;
	last_realm = -1;
	realm = -1;
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	hover = -1;
	keep_realm = 0;
	gNewInfoReady = 1;
	redraw = 1;
	refresh = 1;
	handled = 0;
	idle = 1;
	gJumpTime = 0;
	previous = 0;
	result = -1;
	learned = 0;
	done = 0;
	gJumpModule = -1;
	do {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		gTagFlag = 0;
		if (SB_Tag.field)
			SB_EraseTag(0);
		if (redraw)
			DrawPCStatusHeader(p);
		if (!learned) {
			if (!handled) {
				if (selected != -1)
					gNewInfoReady = 1;
				selected = -1;
			}
			if (!keep_realm) {
				if (hover != -1)
					gNewInfoReady = 1;
				hover = -1;
			}
			keep_realm = 0;
		}
		if (PCMAnimCheck(1) || gNewInfoReady || g_CardFlag)
			PCMShowModel(1, 1);
		if (gWVFlag)
			ShowWorldView(0);
		redraw = gNewInfoReady;
		redraw |= UpdatePcstBookFields();
		ClearTarget();
		nMouseFields = 0;
		if (!gPCStatusFlag)
			PCTownUpdate(gStatusPCIdx, 0);
		else if (gPCStatusFlag == 1)
			PCUpdateCheck(gStatusPCIdx, 0);
		if (gPCStatusFlag == 1)
			DrawCompass(gMonster[gStatusPCIdx].rotation[1]);
		nMouseFields = 0;
		field = ChooseSpellReq(p, 0, realm, selected, hover, redraw, caps);
		field = SetPcstBookFields(field, gSpellBookUp, 1);
		if (creating)
			SetCREATEGOButtons(learned ? GOBUTT_DONE | GOBUTT_CONTINUE : GOBUTT_DONE, field);
		else
			SetSTATUSGOButtons(learned ? GOBUTT_CONTINUE : 0, field);
		pressed = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		mouseX = gMousepos.x;
		mouseY = gMousepos.y;
		mask = SpellMaskField(mouseX, mouseY);
		if (gJumpModule == -1)
			handled = 0;
		if (gJumpModule != -1) {
			if (gJumpTime > g_frameMS) {
				if (SB_Tag.field)
					gTagFlag = 1;
				gJumpTime -= g_frameMS;
			} else {
				if (SB_Tag.field)
					SB_FreeTag();
				pressed = gJumpModule;
				switch (pressed) {
				case SHOPOP_CONTINUE:
					gShopOpGlow[4] = 0;
					done = 1;
					result = 1;
					break;
				case SHOPOP_DONE:
					gShopOpGlow[3] = 0;
					done = 1;
					result = learned ? 0 : -1;
					break;
				}
				handled = 0;
				gJumpModule = -1;
				gJumpTime = 0;
				previous = 0;
			}
		} else if (mask != -1) {
			if (!learned && caps[mask] > 0) {
				handled = 1;
				if (gProcButtons & PROCBUTT_LEFT) {
					gProcButtons &= ~PROCBUTT_LEFT;
					Audio__WavePlay(sfxHandle[SFX_PCNEXT], 0);
					realm = mask;
					gNewInfoReady = 1;
				} else {
					if (hover != mask)
						gNewInfoReady = 1;
					hover = mask;
					keep_realm = 1;
					if (last_realm != mask || previous != -1000) {
						last_realm = mask;
						idle = gNewInfoReady = 1;
						sprintf(text, pccrstr[30], sptypestr[mask]);
						DisplayInfoBarLine(text, 1);
					}
					previous = -1000;
				}
			}
		} else if (pressed) {
			if (BUTT_FIELD(pressed, gShopOpButtI, gShopOpButtN)) {
				gTagFlag = 1;
				if (abs(pressed) != SB_Tag.field)
					ShopTag(abs(pressed) - 1, buttVal[abs(pressed) - 1]);
				handled = 1;
				if (pressed > 0) {
					pressed = abs(pressed) - 1;
					action = gShopOpVal[buttVal[pressed]];
					ClearShopOpGlow();
					gShopOpGlow[buttVal[pressed]] = 1;
					gShopOpPress[buttVal[pressed]] = 200;
					UpdateShopBalls(gShopOpButtI, gShopOpButtN, 1);
					SB_DrawTag(1);
					UpdateRefList();
					SB_EraseTag(0);
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					switch (action) {
					case SHOPOP_CONTINUE:
						gJumpModule = action;
						gJumpTime = 400;
						break;
					case SHOPOP_DONE:
						gJumpModule = action;
						gJumpTime = 400;
						break;
					}
					previous = 0;
				} else {
					pressed = abs(pressed) - 1;
					action = gShopOpVal[buttVal[pressed]];
					switch (action) {
					case SHOPOP_CONTINUE:
						if (previous != pressed + 1) {
							strcpy(text, pccrstr[72]);
							DisplayInfoBarLine(text, 1);
						}
						idle = 1;
						break;
					case SHOPOP_DONE:
						if (previous != pressed + 1) {
							strcpy(text, pccrstr[70]);
							DisplayInfoBarLine(text, 1);
						}
						idle = 1;
						break;
					}
					previous = pressed + 1;
				}
			} else if (BUTT_FIELD(pressed, gPCSpellButtI, gPCSpellButtN)) {
				if (!learned) {
					handled = 1;
					if (pressed > 0) {
						refresh = 2;
						id = buttVal[abs(pressed) - 1];
						selected = id;
						Audio__WavePlay(sfxHandle[SFX_GETSPELL], 0);
						LearnSpell(p, gSpellData[id].id);
						school = gSpellData[id].school;
						if (!p->maxMana[school]) {
							p->maxMana[school] = gSpellData[id].manaCost;
							if (p->maxMana[school] < MIN_SCHOOLMANA)
								p->maxMana[school] = MIN_SCHOOLMANA;
							if (!gPCStatusFlag)
								p->mana[school] = p->maxMana[school];
						} else {
							p->maxMana[school] += p->ability[ABILITY_SPIRITUALITY];
							if (p->maxMana[school] < gSpellData[id].manaCost)
								p->maxMana[school] = gSpellData[id].manaCost;
							if (!gPCStatusFlag)
								p->mana[school] = p->maxMana[school];
						}
						learned = gNewInfoReady = 1;
					} else {
						pressed = abs(pressed) - 1;
						if (selected != buttVal[pressed] || previous != pressed + 1) {
							selected = buttVal[pressed];
							gNewInfoReady = 1;
							sprintf(text, pccrstr[31], gSpellData[selected].name);
							DisplayInfoBarLine(text, 1);
						}
						idle = 1;
						previous = pressed + 1;
					}
				}
			} else if (BUTT_FIELD(pressed, gBookButtI, gBookButtN) && !learned && pressed > 0) {
				Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
				gBookPress[PCBOOK_SPELLBOOK] = 200;
				realm = -1;
				gNewInfoReady = 1;
			}
		} else if (previous) {
			idle = 1;
			previous = 0;
			handled = 0;
		}
		if (gProcButtons & PROCBUTT_RIGHT) {
			gProcButtons &= ~PROCBUTT_RIGHT;
			if (!learned && gMousepos.x >= OVLYDROP_X && gMousepos.x <= WORLDVIEW_RIGHT &&
			    gMousepos.y >= OVLYDROP_Y && gMousepos.y <= WORLDVIEW_BOTTOM) {
				realm = -1;
				previous = 0;
				gNewInfoReady = 1;
			}
		}
		if (!handled && idle) {
			if (learned)
				strcpy(text, pccrstr[74]);
			else if (realm == -1)
				strcpy(text, pccrstr[73]);
			else
				strcpy(text, pccrstr[prompt]);
			DisplayInfoBarLine(text, 1);
			idle = 0;
		}
		UpdateShopBalls(gShopOpButtI, gShopOpButtN, 0);
		if (refresh > 0) {
			RefreshShopBalls();
			refresh--;
		}
		if (SB_Tag.field) {
			if (!gTagFlag)
				SB_FreeTag();
			else
				SB_DrawTag(1);
		}
		UpdateRefList();
		if (redraw)
			D6StatusUpdateWorldView();
		else if (gWVFlag)
			UpdateWVWindow();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!done);
	if (SB_Tag.field)
		SB_FreeTag();
	ClearInfoBarLine(1);
	ClearTextWindow(1);
	return result;
}

int RequiredSkillForLevel(const PC *p, int level)
{
	int i = 0, total = 0, cost = 100;

	while (i < level) {
		total += cost;
		cost = cost * 3 / 2;
		i++;
	}
	return total;
}

int XSkillLevel(const PC *p, int skill)
{
	int cost = 100, level = 0;
	int points = p->skills[skill];

	while (points >= cost) {
		points -= cost;
		cost = cost * 3 / 2;
		level++;
	}
	return level;
}

int SkillLevel(const PC *p, int skill)
{
	int base = XSkillLevel(p, skill);
	int level = base;

	if (p->skills[skill] && HasPCTrait(p, TRAIT_ENLIGHTENMENT))
		level = base + 2;
	return level;
}

int SkillAtLevel(const PC *p, int skill, int level)
{
	int i = 0, total = 0, cost = 100;

	while (i < level) {
		total += cost;
		cost = cost * 3 / 2;
		i++;
	}
	return total;
}

int ChooseSkillReq(PC *p, int field, int selected, int draw)
{
	Point at;
	i16 shown[SKILL_NUMOF];
	int color = gRGBBitsType == RGB_555 ? 0x842 : 0x1082;
	int meter = gRGBBitsType == RGB_555 ? 0x2504 : 0x4a04;
	int i, count, row, col, x, y, width;

	if (draw)
		DrawOvlydrop(OVLYDROP_SKILLS);
	gSkillButtI = field;
	gSkillButtN = 0;
	memset(shown, 0, sizeof(shown));
	count = 0;
	for (i = 1; i < SKILL_NUMOF; i++)
		if (count < MAX_PCSKILL && p->skills[i] > 0) {
			shown[i] = 1;
			count++;
		}
	for (i = 32; i > 0; i--)
		if (count < MAX_PCSKILL && !shown[i] && skilltable[i][p->role]) {
			shown[i] = 1;
			count++;
		}
	row = 0;
	col = 0;
	for (i = 1; i < SKILL_NUMOF && col < 2; i++) {
		if (!shown[i])
			continue;
		x = 115 + col * 139;
		y = 182 + row * 17;
		buttX[field] = x;
		buttY[field] = y;
		buttVal[field] = i;
		SetMField(buttX[field], buttY[field], buttX[field] + 123, buttY[field] + 14);
		field++;
		if (draw) {
			if (selected == i)
				D6_Canvas_FillArea16(gCanvas, x + 1, y, 98, 15, color);
			Text_FGSTR(6, skillstr[i], x + 3, y + 1, COLOR_BLACK);
			at.x = x + 102;
			at.y = y;
			D6_Bitmap_Draw16(gSkillBox, gCanvas, at);
			if (p->skills[i] > 0) {
				sprintf(zStr, "%d", SkillLevel(p, i));
				width = gSkillMeter[i] * SKILLMETER_WIDTH / 100;
				if (width < 0)
					width = 0;
				else if (width > SKILLMETER_WIDTH)
					width = SKILLMETER_WIDTH;
				if (width > 0)
					D6_Canvas_FillArea16(gCanvas, x + 103, y + 1, width, 12, meter);
				width = Font_StrWidth(6, zStr);
				Text_FGSTR(6, zStr, x + 114 - width / 2, y + 1, COLOR_OFFWHITE);
			}
		}
		row++;
		if (row == MAX_SKILLROW) {
			col++;
			row = 0;
		}
	}
	gSkillButtN = field - gSkillButtI;
	return field;
}

int ChooseSkill(PC *p, int creating, int last, const char *prompt)
{
	int retain, action, id, field;
	int learned, result, level;
	int idle, selected, handled, refresh, done;
	char text[256];
	int previous, redraw, pressed;

	InitShopOp();
	selected = -1;
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	retain = 0;
	gNewInfoReady = 1;
	gJumpModule = -1;
	gJumpTime = 0;
	redraw = 1;
	refresh = 1;
	handled = 0;
	idle = 1;
	previous = 0;
	result = -1;
	learned = 0;
	done = 0;
	LoadSkillMeters(p);
	do {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		gTagFlag = 0;
		if (SB_Tag.field)
			SB_EraseTag(0);
		if (redraw)
			DrawPCStatusHeader(p);
		if (!retain) {
			if (selected != -1)
				gNewInfoReady = 1;
			selected = -1;
		}
		retain = 0;
		if (PCMAnimCheck(1) || gNewInfoReady || g_CardFlag)
			PCMShowModel(1, 1);
		if (gWVFlag)
			ShowWorldView(0);
		redraw = gNewInfoReady;
		redraw |= UpdatePcstBookFields();
		ClearTarget();
		nMouseFields = 0;
		if (!gPCStatusFlag)
			PCTownUpdate(gStatusPCIdx, 0);
		else if (gPCStatusFlag == 1)
			PCUpdateCheck(gStatusPCIdx, 0);
		if (gPCStatusFlag == 1)
			DrawCompass(gMonster[gStatusPCIdx].rotation[1]);
		SetPcstBookFields(0, gSpellBookUp, 1);
		nMouseFields = 0;
		field = ChooseSkillReq(p, 0, selected, redraw);
		if (creating)
			SetCREATEGOButtons(last && learned ? GOBUTT_DONE | GOBUTT_CONTINUE : GOBUTT_DONE, field);
		else
			SetSTATUSGOButtons(last && learned ? GOBUTT_CONTINUE : 0, field);
		pressed = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (gJumpModule == -1)
			handled = 0;
		if (gJumpModule != -1) {
			if (gJumpTime > g_frameMS) {
				if (SB_Tag.field)
					gTagFlag = 1;
				gJumpTime -= g_frameMS;
			} else {
				if (SB_Tag.field)
					SB_FreeTag();
				switch (gJumpModule) {
				case SHOPOP_CONTINUE:
					gShopOpGlow[4] = 0;
					done = 1;
					result = 1;
					break;
				case SHOPOP_DONE:
					gShopOpGlow[3] = 0;
					done = 1;
					result = learned ? 0 : -1;
					break;
				}
				handled = 0;
				gJumpModule = -1;
				gJumpTime = 0;
				previous = 0;
			}
		} else if (pressed) {
			if (BUTT_FIELD(pressed, gShopOpButtI, gShopOpButtN)) {
				gTagFlag = 1;
				if (abs(pressed) != SB_Tag.field)
					ShopTag(abs(pressed) - 1, buttVal[abs(pressed) - 1]);
				handled = 1;
				if (pressed > 0) {
					pressed = abs(pressed) - 1;
					action = gShopOpVal[buttVal[pressed]];
					ClearShopOpGlow();
					gShopOpGlow[buttVal[pressed]] = 1;
					gShopOpPress[buttVal[pressed]] = 200;
					UpdateShopBalls(gShopOpButtI, gShopOpButtN, 1);
					SB_DrawTag(1);
					UpdateRefList();
					SB_EraseTag(0);
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					switch (action) {
					case SHOPOP_CONTINUE:
						gJumpModule = action;
						gJumpTime = 400;
						break;
					case SHOPOP_DONE:
						gJumpModule = action;
						gJumpTime = 400;
						break;
					}
					previous = 0;
				} else {
					pressed = abs(pressed) - 1;
					action = gShopOpVal[buttVal[pressed]];
					switch (action) {
					case SHOPOP_CONTINUE:
						if (previous != pressed + 1) {
							strcpy(text, pccrstr[72]);
							DisplayInfoBarLine(text, 1);
						}
						idle = 1;
						break;
					case SHOPOP_DONE:
						if (previous != pressed + 1) {
							strcpy(text, pccrstr[70]);
							DisplayInfoBarLine(text, 1);
						}
						idle = 1;
						break;
					}
					previous = pressed + 1;
				}
			} else if (BUTT_FIELD(pressed, gSkillButtI, gSkillButtN) && !learned) {
				handled = 1;
				if (pressed > 0) {
					id = buttVal[abs(pressed) - 1];
					retain = 1;
					selected = id;
					if (id >= 0) {
						level = XSkillLevel(p, id);
						if (level < MAX_SKILLLEVEL) {
							Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
							learned = 1;
							refresh = 2;
							p->skills[id] += 100;
							if (HasPCTrait(p, TRAIT_QUICKLEARNER))
								p->skills[id] += 25;
							gSkillMeter[id] = SkillMeter(p, id);
							gNewInfoReady = 1;
							if (!last) {
								done = 1;
								result = 1;
							}
						} else
							Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
					}
				} else {
					pressed = abs(pressed) - 1;
					id = buttVal[pressed];
					retain = 1;
					if (selected != id || previous != pressed + 1) {
						int gain, percent, shown;
						selected = id;
						gNewInfoReady = 1;
						shown = SkillLevel(p, id);
						level = XSkillLevel(p, id);
						if (level < MAX_SKILLLEVEL) {
							int base, price;
							base = RequiredSkillForLevel(p, level);
							price = RequiredSkillForLevel(p, level + 1);
							percent = (p->skills[id] - base) * 100 / (price - base);
							if (HasPCTrait(p, TRAIT_QUICKLEARNER))
								gain = 12500 / (price - base);
							else
								gain = 10000 / (price - base);
							strcpy(zStr, skillstr[id]);
							UpperCaseName(zStr);
							if (gain + percent >= 100)
								sprintf(text, pccrstr[33], zStr, shown + 1);
							else
								sprintf(text, pccrstr[34], zStr, shown, gain + percent, '%');
							DisplayInfoBarLine(text, 1);
							strcpy(iMsg0, helpskilstr[id]);
							iMsg1[0] = 0;
							iMsg2[0] = 0;
							iMsg3[0] = 0;
							FixFormatTextWindow(iMsg0, iMsg1, iMsg2, iMsg3, 1);
						} else {
							strcpy(zStr, skillstr[id]);
							UpperCaseName(zStr);
							sprintf(text, pccrstr[123], zStr);
							DisplayInfoBarLine(text, 1);
							iMsg0[0] = 0;
							iMsg1[0] = 0;
							iMsg2[0] = 0;
							iMsg3[0] = 0;
							FixFormatTextWindow(iMsg0, iMsg1, iMsg2, iMsg3, 1);
						}
					}
					idle = 1;
					previous = pressed + 1;
				}
			}
		} else if (previous) {
			handled = 0;
			idle = 1;
			previous = 0;
		}
		if (!handled && idle) {
			if (learned)
				strcpy(text, pccrstr[74]);
			else
				strcpy(text, prompt);
			DisplayInfoBarLine(text, 1);
			ClearTextWindow(1);
			idle = 0;
		}
		UpdateShopBalls(gShopOpButtI, gShopOpButtN, 0);
		if (refresh > 0) {
			RefreshShopBalls();
			refresh--;
		}
		if (SB_Tag.field) {
			if (!gTagFlag)
				SB_FreeTag();
			else
				SB_DrawTag(1);
		}
		UpdateRefList();
		if (redraw)
			D6StatusUpdateWorldView();
		else if (gWVFlag)
			UpdateWVWindow();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!done);
	if (SB_Tag.field)
		SB_FreeTag();
	ClearInfoBarLine(1);
	ClearTextWindow(1);
	if (g_CardFlag) {
		if (g_CardOrderFlag > 0)
			Card_CompleteScene(SCENE_NOVIEW);
		else
			Card_InitScene();
	}
	return result;
}

void PCLevelUpDelay(PC *p, int remaining)
{
	while (remaining > 0) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		if (PCMAnimCheck(1) || gNewInfoReady || g_CardFlag)
			PCMShowModel(1, 1);
		if (gWVFlag)
			ShowWorldView(0);
		nMouseFields = 0;
		if (!gPCStatusFlag)
			PCTownUpdate(gStatusPCIdx, 0);
		else if (gPCStatusFlag == 1)
			PCUpdateCheck(gStatusPCIdx, 0);
		if (gPCStatusFlag == 1)
			DrawCompass(gMonster[gStatusPCIdx].rotation[1]);
		nMouseFields = 0;
		if (remaining > g_frameMS)
			remaining -= g_frameMS;
		else
			remaining = 0;
		if (gWVFlag)
			UpdateWVWindow();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
}

void PCNameSet(PC *p)
{
	char line[256];
	Point at;
	int portrait;

	at.x = 109; at.y = 3;
	if (p->portrait == -1)
		D6_Canvas_FillArea(gCanvas, at.x, at.y, 51, 56, COLOR_BLACK);
	else {
		portrait = MyPCPortrait(p);
		D6_Bitmap_Draw16(rosterPicHead[portrait], gCanvas, at);
	}
	if (p->gold != -1) {
		sprintf(line, "%d", p->gold);
		Text_FGSGSTR(2, line, 342 - Font_StrWidth(2, line) / 2, 49, COLOR_GOLD, COLOR_BROWN);
	}
	if (p->role != -1) {
		if (p->level > 0) {
			if (p->level < 10)
				sprintf(line, pccrstr[36], splvlstr[p->level], rolestr[p->role]);
			else
				sprintf(line, pccrstr[37], p->level, rolestr[p->role]);
		} else
			sprintf(line, pccrstr[38], rolestr[p->role]);
		Text_FGSTR(6, line, 167 + (line[0] == '1' ? -1 : 0), 4, COLOR_WHITE);
	}
	line[0] = 0;
	if (p->clan != -1) {
		strcat(line, clanstr[p->clan]);
		strcat(line, " ");
	}
	if (p->gender != -1) {
		strcat(line, gendstr[p->gender]);
		strcat(line, " ");
	}
	if (p->alignment != -1) {
		strcat(line, "- ");
		AlignString(p, zStr);
		strcat(line, zStr);
	}
	if (line[0])
		Text_FGSTR(6, line, 167, 18, COLOR_WHITE);
	line[0] = 0;
	if (p->weight > 0)
		sprintf(line, pccrstr[39], p->height / 100, p->height % 100, '"', p->weight);
	if (p->age > 0) {
		sprintf(zStr, pccrstr[40], p->age);
		strcat(line, zStr);
	}
	if (line[0])
		Text_FGSTR(6, line, 167, 32, COLOR_WHITE);
	if (p->maxHP > 0) {
		zStr[0] = 0;
		if (p->status != -1)
			StatusString(p, zStr);
		sprintf(line, pccrstr[41], p->currentHP, p->maxHP, zStr);
		Text_FGSTR(6, line, 110, 64, COLOR_WHITE);
	}
}

void PCDrawAbil(PC *p, int index, int refresh)
{
	char text[80];
	Size size;
	Point at;
	int y, x;
	int highlight = gRGBBitsType == RGB_555 ? 0x842 : 0x1082;

	size.width = 142;
	size.height = 16;
	at.x = 113;
	at.y = AbilY[index] - 5;
	D6_Bitmap_DrawArea16(gOvlydrop, at.x - OVLYDROP_X, at.y - OVLYDROP_Y, size.width, size.height, gCanvas, at.x, at.y);
	if (gAbilMarkerFlag && (AbilMarker[index] & ABILMARK_LIT))
		D6_Canvas_FillArea16(gCanvas, at.x, at.y, 142, 16, highlight);
	Text_FGSTR(6, abilstr[index], at.x + 1, at.y + 1, COLOR_WHITE);
	sprintf(text, "%d", p->ability[index]);
	x = AbilX[index] + OVLYDROP_X;
	x -= Font_StrWidth(6, text) / 2;
	Text_FGSTR(6, text, x - 3, AbilY[index] - 4, COLOR_WHITE);
	if (gAbilMarkerFlag) {
		if (AbilMarker[index] & ABILMARK_LIT) {
			if (AbilMarker[index] & ABILMARK_RAISED) {
				x = AbilX[index] + 79;
				y = AbilY[index] - 5;
				Text_FGSTR(6, "+", x, y, COLOR_WHITE);
			} else {
				x = AbilX[index] + 79;
				y = AbilY[index] - 3;
				Text_FGSTR(6, lptabil, x, y, COLOR_WHITE);
			}
			x = AbilX[index] + 109;
			y = AbilY[index] - 3;
			Text_FGSTR(6, rptabil, x, y, COLOR_WHITE);
		} else if (AbilMarker[index] & ABILMARK_RAISED) {
			x = AbilX[index] + 79;
			y = AbilY[index] - 5;
			Text_FGSTR(6, "+", x, y, COLOR_WHITE);
		}
	}
	if (refresh)
		Screen_UpdateArea(at, size);
}

void PCAbilSet(PC *p)
{
	int i;

	for (i = 0; i < ABILITY_NUMOF; i++)
		if (p->ability[i])
			PCDrawAbil(p, i, 0);
}

void PCLevelUpInventory(PC *p, int type, int field, int draw)
{
	MakeInventory(p, type, field, 273, 173, draw);
}

void PCLevelUpBuild(PC *p)
{
	int field;

	CheckW95Msg();
	DrawPCStatusHeader(p);
	if (PCMAnimCheck(1) || gNewInfoReady || g_CardFlag)
		PCMShowModel(1, 1);
	if (gWVFlag)
		ShowWorldView(0);
	nMouseFields = 0;
	if (!gPCStatusFlag)
		PCTownUpdate(gStatusPCIdx, 0);
	else if (gPCStatusFlag == 1)
		PCUpdateCheck(gStatusPCIdx, 0);
	if (gPCStatusFlag == 1)
		DrawCompass(gMonster[gStatusPCIdx].rotation[1]);
	nMouseFields = 0;
	UpdatePcstBookFields();
	field = SetPcstBookFields(0, gSpellBookUp, 1);
	switch (gSpellBookUp) {
	case -1: DrawOvlydrop(OVLYDROP_BLANK); break;
	case PCBOOK_STATS:
		DrawOvlydrop(OVLYDROP_STATS);
		PCAbilSet(p);
		PCStatDisplay(p);
		break;
	case PCBOOK_INVENTORY:
		DrawOvlydrop(OVLYDROP_INVENTORY);
		PCLevelUpInventory(p, gINVType, field, 1);
		break;
	case PCBOOK_SPELLBOOK: {
		int i, cap[SCHOOL_NUMOF];
		memset(cap, 0, sizeof(cap));
		for (i = 0; i < SCHOOL_NUMOF; i++)
			if (p->maxMana[i] > 0)
				cap[i] = SPELLRANK_NUMOF;
		ChooseSpellReq(p, field, -1, -1, -1, 1, cap);
		break;
	}
	case PCBOOK_SKILLS: ChooseSkillReq(p, field, -1, 1); break;
	}
	D6StatusUpdateWorldView();
}

int CurrentPCLevel(PC *p, int stop_at_current)
{
	int threshold = expBase[p->role].start;
	int xp = p->experience;
	int level = 1;
	int mul = expBase[p->role].multiplier;
	int div = expBase[p->role].divisor;
	int increment = threshold;

	while (xp >= threshold) {
		if (stop_at_current && level == p->level) {
			stop_at_current = p->level;
			p->nextLevelExp = threshold;
			return stop_at_current;
		}
		level++;
		increment = increment * mul / div;
		if (increment > 250000)
			increment = 250000;
		threshold += increment;
	}
	p->nextLevelExp = threshold;
	return level;
}

int RollHpMax(PC *p)
{
	int level, gain;
	int die = CharHD[p->role].die;
	int total = die / 2 + (Random(die - die / 2) + 1);

	total += 5;
	if (p->weight > 175)
		total += (p->weight - 175) / 40;
	else if (p->weight < 125)
		total -= (125 - p->weight) / 40;
	if (p->ability[ABILITY_FORTITUDE] > 6)
		total += p->ability[ABILITY_FORTITUDE] / CharHD[p->role].divisor;
	else if (p->ability[ABILITY_FORTITUDE] < 6)
		total -= (6 - p->ability[ABILITY_FORTITUDE]) / 2;
	if (p->clan == CLAN_ELF || p->clan == CLAN_PIXIE || p->clan == CLAN_RATLING)
		--total;
	if (total < 3)
		total = 3;
	for (level = 2; level <= p->level; level++) {
		gain = Random(CharHD[p->role].die) + 1;
		if (p->ability[ABILITY_FORTITUDE] < 6)
			gain -= Random(6 - p->ability[ABILITY_FORTITUDE]);
		else
			gain += Random(p->ability[ABILITY_FORTITUDE] / 6);
		if (p->clan == CLAN_ELF || p->clan == CLAN_PIXIE || p->clan == CLAN_RATLING)
			--gain;
		if (gain < 1)
			gain = 1;
		total += gain;
	}
	return total;
}

void GainHitPoints(PC *p, int slot)
{
	int maximum = RollHpMax(p);
	int gain = maximum - p->maxHP;

	if (gain < 1)
		gain = 1;
	if (gPCStatusFlag == 1) {
		gLocalAckno = ACKNO_WAIT;
		NetMsg_HPMAX(slot, gain);
		WaitForNetAckno();
	} else {
		p->maxHP += gain;
		if (p->currentHP > 0)
			p->currentHP += gain;
	}
	if (gain > 1)
		sprintf(iMsg1, pccrstr[43], gain);
	else
		sprintf(iMsg1, pccrstr[42], gain);
	DisplayTextAlign3(iMsg0, iMsg1, iMsg2, 1);
}

int SpellLevelTest(const PC *p, int school)
{
	int level = SkillLevel(p, school + SKILL_SPIRITCRAFT);

	if (p->role != ROLE_ZENMASTER && p->role != ROLE_WARLOCK) {
		switch (school) {
		case SCHOOL_SPIRIT: if (p->role != ROLE_VALKYRIE && p->role != ROLE_MONK && p->role != ROLE_PALADIN && p->role != ROLE_PRIEST) level = 0; break;
		case SCHOOL_SUN: if (p->role != ROLE_SAMURAI && p->role != ROLE_WIZARD) level = 0; break;
		case SCHOOL_MOON: if (p->role != ROLE_ASSASSIN && p->role != ROLE_NINJA && p->role != ROLE_BARD) level = 0; break;
		case SCHOOL_VINE: if (p->role != ROLE_RANGER && p->role != ROLE_PRIEST) level = 0; break;
		case SCHOOL_STONE: if (p->role != ROLE_VALKYRIE && p->role != ROLE_WIZARD) level = 0; break;
		case SCHOOL_FIEND: if (p->role != ROLE_ASSASSIN) level = 0; break;
		}
	}
	if (level > SPELLRANK_NUMOF)
		level = SPELLRANK_NUMOF;
	if (level > p->level)
		level = p->level;
	return level;
}

int SpellLevelGain(PC *p, int *cap)
{
	long school, i;
	int n, level, trained = 0, choices, known[SCHOOL_NUMOF];

	for (i = 1; i <= MAX_SKILL; i++)
		if (p->skills[i] > 0)
			++trained;
	choices = 0;
	for (school = 0; school < SCHOOL_NUMOF; school++) {
		level = SkillLevel(p, school + SKILL_SPIRITCRAFT);
		known[school] = SpellCount(p, school, SPELLRANK_NUMOF, 0);
		if (level > 0 || known[school]) {
			cap[school] = level;
			if (cap[school] < 1)
				cap[school] = 1;
			n = 1;
			if (p->role != ROLE_ZENMASTER && p->role != ROLE_WARLOCK) {
				switch (school) {
				case SCHOOL_SPIRIT:
					if (p->role != ROLE_VALKYRIE && p->role != ROLE_MONK && p->role != ROLE_PALADIN && p->role != ROLE_PRIEST) {
						n = 0;
						cap[school] /= 2;
					}
					break;
				case SCHOOL_SUN:
					if (p->role != ROLE_SAMURAI && p->role != ROLE_WIZARD) {
						n = 0;
						cap[school] /= 2;
					}
					break;
				case SCHOOL_MOON:
					if (p->role != ROLE_ASSASSIN && p->role != ROLE_NINJA && p->role != ROLE_BARD) {
						n = 0;
						cap[school] /= 2;
					}
					break;
				case SCHOOL_VINE:
					if (p->role != ROLE_RANGER && p->role != ROLE_PRIEST) {
						n = 0;
						cap[school] /= 2;
					}
					break;
				case SCHOOL_STONE:
					if (p->role != ROLE_VALKYRIE && p->role != ROLE_WIZARD) {
						n = 0;
						cap[school] /= 2;
					}
					break;
				case SCHOOL_FIEND:
					if (p->role != ROLE_ASSASSIN) {
						n = 0;
						cap[school] /= 2;
					}
					break;
				}
			}
			if (cap[school] > SPELLRANK_NUMOF)
				cap[school] = SPELLRANK_NUMOF;
			if (cap[school] > p->level)
				cap[school] = p->level;
			if (XSkillLevel(p, school + SKILL_SPIRITCRAFT) >= MAX_SKILLLEVEL)
				n = 0;
			if (n && level < known[school] &&
				(trained < MAX_PCSKILL || p->skills[school + SKILL_SPIRITCRAFT] > 0)) {
				if (!p->skills[school + SKILL_SPIRITCRAFT])
					++trained;
				n = SpellTypeAbil[school];
				p->skills[school + SKILL_SPIRITCRAFT] += p->ability[n] * p->level;
				if (HasPCTrait(p, TRAIT_QUICKLEARNER))
					p->skills[school + SKILL_SPIRITCRAFT] += p->ability[SpellTypeAbil[school]] * p->level / 4;
			}
			if (p->maxMana[school] > 0 &&
				p->maxMana[school] < 10 * (p->ability[ABILITY_SPIRITUALITY] + p->level)) {
				p->mana[school] += p->ability[ABILITY_SPIRITUALITY];
				p->maxMana[school] += p->ability[ABILITY_SPIRITUALITY];
			}
		}
		if (SpellCount(p, school, cap[school], 1) <= 0)
			cap[school] = 0;
		if (cap[school])
			++choices;
	}
	return choices;
}

void PCLevelUp(PC *p, int slot)
{
	int caps[SCHOOL_NUMOF], bonus, spells, picks, old_delete, own_page;
	int trained, skill;
	long i, amount;
	char level_message[256], prompt[256];

	struct {
		int transformed;
		int target;
		int class_level;
	} state;

	gStatusPCIdx = slot;
	if (p->status)
		return;
	state.target = CurrentPCLevel(p, 0);
	if (p->level >= state.target)
		return;
	own_page = 0;
	old_delete = pcDeleteFlag;
	pcDeleteFlag = 0;
	state.transformed = 0;
	if (p->form) {
		ReversePolymorph(p, p->form);
		state.transformed = 1;
	}
	UseMousePointer(mousePtr[MPTR_POINT]);
	gSpecialPointer = 1;
	state.class_level = ClassExpLevel(p, ROLE_WARRIOR);
	bonus = 10 * state.class_level;
	while (p->level < state.target) {
		ClearInfoBarLine(1);
		ClearTextWindow(1);
		PCLevelUpDelay(p, 200);
		gSpellBookUp = PCBOOK_STATS;
		++p->level;
		PCLevelUpBuild(p);
		if (p->level < 10)
			sprintf(iMsg0, pccrstr[44], splvlstr[p->level]);
		else
			sprintf(iMsg0, pccrstr[45], p->level);
		strcpy(level_message, iMsg0);
		iMsg1[0] = 0;
		iMsg2[0] = 0;
		iMsg3[0] = 0;
		DisplayTextAlign3(iMsg0, iMsg1, iMsg2, 1);
		Audio__WavePlay(sfxHandle[SFX_RQREADY], 0);
		PCLevelUpDelay(p, 1000);
		p->training = 0;
		GainHitPoints(p, gStatusPCIdx);
		PCLevelUpBuild(p);
		Audio__WavePlay(sfxHandle[SFX_RQREADY], 0);
		PCLevelUpDelay(p, 1000);
		gABPnts = 1;
		if (HasPCTrait(p, TRAIT_HEROICLEGACY))
			++gABPnts;
		else if (HasPCTrait(p, TRAIT_LUCKYCHARM))
			gABPnts += Random(2);
		if (Random(100) < p->luck + 25) {
			p->luck -= 10 + Random(10);
			if (p->luck < 0)
				p->luck = 0;
			++gABPnts;
		}
		if (Random(200) < p->luck) {
			p->luck -= 5 + Random(5);
			if (p->luck < 0)
				p->luck = 0;
			++gABPnts;
		}
		if (p->level < state.class_level) {
			gABPnts = 0;
			if (Random(100) < p->luck) {
				p->luck -= 10 + Random(10);
				if (p->luck < 0)
					p->luck = 0;
				++gABPnts;
			}
			if (HasPCTrait(p, TRAIT_HEROICLEGACY) && Random(100) < 25)
				++gABPnts;
		}
		amount = 0;
		for (i = 0; i < ABILITY_NUMOF; ++i)
			if (p->ability[i] < MAX_BONUSABILITY)
				amount += MAX_BONUSABILITY - p->ability[i];
		if (amount < gABPnts)
			gABPnts = amount;
		if (gABPnts > 0) {
			PCLevelUpBuild(p);
			if (gABPnts > 1)
				sprintf(iMsg2, pccrstr[46], gABPnts);
			else
				sprintf(iMsg2, pccrstr[75], gABPnts);
			DisplayTextAlign3(iMsg0, iMsg1, iMsg2, 1);
			Audio__WavePlay(sfxHandle[SFX_RQREADY], 0);
			PCLevelUpDelay(p, 1000);
			ButtABReq(p, 0);
			PCLevelUpBuild(p);
		}
		ClearTextWindow(1);
		picks = p->level - 1;
		if (picks > p->ability[ABILITY_INTELLECT] / 4)
			picks = p->ability[ABILITY_INTELLECT] / 4;
		if (picks < 1)
			picks = 1;
		if (p->level < state.class_level)
			picks = 1;
		if (picks > 0) {
			gSpellBookUp = PCBOOK_SKILLS;
			PCLevelUpBuild(p);
			for (; picks > 0; --picks) {
				Audio__WavePlay(sfxHandle[SFX_RQREADY], 0);
				gSpellBookUp = PCBOOK_SKILLS;
				if (picks > 1)
					sprintf(prompt, pccrstr[49], picks);
				else
					sprintf(prompt, pccrstr[48], picks);
				ChooseSkill(p, 0, picks <= 1, prompt);
				ClearTextWindow(1);
			}
		}
		memset(caps, 0, sizeof(caps));
		spells = SpellLevelGain(p, caps);
		trained = 0;
		for (i = 1; i <= MAX_SKILL; ++i)
			if (p->skills[i] > 0)
				++trained;
		if (SkillLevel(p, SKILL_SORCERY) < spells && (trained < MAX_PCSKILL || p->skills[SKILL_SORCERY] > 0)) {
			if (!p->skills[SKILL_SORCERY])
				++trained;
			p->skills[SKILL_SORCERY] += 4 * p->ability[ABILITY_WILL];
			if (HasPCTrait(p, TRAIT_QUICKLEARNER))
				p->skills[SKILL_SORCERY] += p->ability[ABILITY_WILL];
		}
		gSpellBookUp = PCBOOK_SPELLBOOK;
		if (spells) {
			if (!spellPageLoaded) {
				LoadSpellPage();
				own_page = 1;
			}
			PCLevelUpBuild(p);
			Audio__WavePlay(sfxHandle[SFX_RQREADY], 0);
			ChooseSpell(p, 0, 51, caps);
			ClearTextWindow(1);
		}
		gSpellBookUp = PCBOOK_STATS;
		SetPCThHc(p);
		SetRampUp(p);
		SetClanResist(p);
		p->maxFatigue = 100 + 2 * p->ability[ABILITY_FORTITUDE] + 2 * p->ability[ABILITY_WILL] + p->ability[ABILITY_AGILITY]
		    + p->ability[ABILITY_STRENGTH] - p->weight / 10 + bonus;
		p->speed = (500 + 5 * p->ability[ABILITY_AGILITY] + 2 * p->ability[ABILITY_STRENGTH] + p->ability[ABILITY_FORTITUDE]
		    + p->ability[ABILITY_WILL] + p->maxFatigue - p->weight) / 10;
		skill = p->skills[SKILL_ATHLETICS];
		amount = (skill > 3000 ? 3000 : skill) / 100;
		p->speed += amount;
		amount = p->ability[ABILITY_STRENGTH] * p->weight;
		i = amount * 10 / 32;
		p->capacity = i;
		p->capacity += i;
	}
	ClearTextWindow(1);
	if (state.transformed && p->form)
		ApplyPolymorph(p, p->form);
	if (own_page && spellPageLoaded) {
		UnloadSpellPage();
		spellPageLoaded = 0;
	}
	ReEquip(p);
	if (gPCStatusFlag == 1) {
		LoadPCToMonster(gStatusPCIdx);
		ChangeAirSupply(gStatusPCIdx, pc[gStatusPCIdx].ability[ABILITY_FORTITUDE]);
		if (gMultiPlayer) {
			NetMsg_PCUPDATE(gStatusPCIdx, gPlayerIds[controllerIDidx]);
		}
	}
	pcDeleteFlag = old_delete;
	InitShopOp();
	RefreshShopBalls();
}

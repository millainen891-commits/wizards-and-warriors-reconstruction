#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "soundfx.h"
#include "spells.h"
#include "audioc.h"
#include "bmp16.h"
#include "cardctrl.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "deep6.h"
#include "dialog.h"
#include "frate.h"
#include "globals.h"
#include "langutil.h"
#include "menu.h"
#include "pcmodel.h"
#include "screen.h"
#include "shopball.h"
#include "soundefx.h"
#include "d6pc.h"
#include "terrain.h"
#include "pccreate.h"

#define HPBAR_EMPTY (0)
#define HPBAR_FULL (1)
#define HPBAR_LOW (5)
#define HPBAR_FATIGUE (6)
#define HPBAR_NUMOF (7)
#define UNITMARK_NUMOF (2 * BANNER_NUMOF)
#define MAX_SPLATTER (4)
#define MAX_STATICON (9)

int gOpPress[OPBALL_NUMOF];

int gNewOpsReady = 0;
Bmp16 *gLevelUp = 0, *gSplatter = 0;
Bmp16 *gRoleIcon[ROLE_NUMOF];

int gSplatterD[MAX_SPLATTER][MAX_PC];
int gSplatterQ[MAX_PC];
int gSplatterT[MAX_PC];
Bmp16 *gEnchantIcon[ENCHANT_NUMOF];
Bmp16 *gUnitMark[UNITMARK_NUMOF];
Bmp16 *gAffliIcon[AFFLICT_NUMOF];
Bmp16 *gStatusIcon[STATUS_NUMOF];
Bmp16 *gHPBar[HPBAR_NUMOF];
int gOpGlow[OPBALL_NUMOF];
extern int gHPBarButtI, gHPBarButtN, gShieldButtI, gShieldButtN;
i16 AffliRank[] = { 3, 0, 13, 5, 11, 2, 4, 6, 9, 10, 12, 1, -1 };
extern int gDragButtI, gDragButtN;
extern int gBannerButtI, gBannerButtN;
extern int gPCNextPress[];
extern int gDragBox;
extern int gDragY;

void InitOps(void)
{
	int i;

	for (i = 0; i < OPBALL_NUMOF; i++) {
		gOpPress[i] = 0;
		gOpGlow[i] = 0;
	}
}

void ClearOps(void)
{
	long i;

	for (i = 0; i < OPBALL_NUMOF; i++) {
		if (gOpVal[i] != -1)
			gNewOpsReady = 1;
		gOpVal[i] = -1;
		gOpStr[i] = 0;
	}
}

void AddOp(int value, int slot, char *label)
{
	if (gOpVal[slot] != value)
		gNewOpsReady = 1;
	gOpVal[slot] = value;
	gOpStr[slot] = label;
}

void UpdateOps(void)
{
	int i;

	for (i = 0; i < OPBALL_NUMOF; i++) {
		if (gOpPress[i]) {
			if (gOpPress[i] > g_frameMS)
				gOpPress[i] -= g_frameMS;
			else {
				gOpPress[i] = 0;
				gNewOpsReady = 1;
			}
		}
	}
}

void DrawOp(int slot, int update)
{
	int state;
	Point pos;
	Size size;

	pos.x = 3 + 32 * slot;
	pos.y = 443;
	size.width = 29;
	size.height = 29;
	if (!update)
		return;
	if (gOpVal[slot] == -1)
		D6_Bitmap_DrawArea16(gMainLeft, pos.x, pos.y, size.width, size.height,
		    gCanvas, pos.x, pos.y);
	else {
		state = gOpGlow[slot] != 0;
		if (gOpPress[slot])
			state = 2;
		D6_Bitmap_XDraw16(gOpBall[slot][state], gCanvas, pos);
	}
	if (SB_Tag.field) {
		SB_DrawTag(1);
		UpdateRefList();
	}
	if (update == 2)
		Screen_UpdateArea(pos, size);
	if (SB_Tag.field)
		SB_EraseTag(0);
}

void PressOp(int index)
{
	Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
	gOpPress[index] = 200;
	DrawOp(index, 2);
	gNewOpsReady = 1;
}

int OptionMenu(int slot, int update)
{
	long i;

	for (i = 0; i < OPBALL_NUMOF; i++) {
		if (gOpVal[i] != -1) {
			buttX[slot] = 3 + 32 * i;
			buttY[slot] = 443;
			buttVal[slot] = gOpVal[i];
			SetMField(buttX[slot], buttY[slot], 32 + 32 * i, buttY[slot] + 29);
			slot++;
		}
		DrawOp(i, update);
	}
	gNewOpsReady = 0;
	return slot;
}

int GetDeadPortraitNum(const PC *player)
{
	if (player->form == FORM_OGRE)
		return 8;
	switch (player->clan) {
	case CLAN_HUMAN: case CLAN_ELF: return 0;
	case CLAN_DWARF: case CLAN_GNOME: return 1;
	case CLAN_PIXIE: return 2;
	case CLAN_OMPHAAZ: return 3;
	case CLAN_WHISKAH: return 4;
	case CLAN_GOURK: return 5;
	case CLAN_RATLING: return 6;
	case CLAN_LIZZORD: return 7;
	}
	return 0;
}

Bmp16 *LoadDeadPortrait(int index)
{
	char path[80];

	SetFileNum("PCDEAD00.BMP", zStr, index);
	sprintf(path, "portrait/%s", zStr);
	return Bmp16_LoadFromBMP(path);
}

void DrawPartyPortrait(const PC *player, int x, int y, Bmp16 *normal)
{
	Point at;
	int index;
	void *bitmap = normal;

	if (bitmap) {
		at.x = x + 17;
		at.y = y + 20;
		if (player->status >= STATUS_DEAD) {
			index = GetDeadPortraitNum(player);
			if (!gDeadPortrait[index])
				gDeadPortrait[index] = LoadDeadPortrait(index);
			bitmap = gDeadPortrait[index];
			D6_Bitmap_Draw16(bitmap, gCanvas, at);
		} else
			D6_Bitmap_Draw16(bitmap, gCanvas, at);
	}
}

void PopSplatter(int owner)
{
	int i;

	if (owner < 0 || owner >= MAX_PC || gSplatterQ[owner] <= 0)
		return;
	gSplatterQ[owner]--;
	for (i = 0; i < gSplatterQ[owner]; i++)
		gSplatterD[i][owner] = gSplatterD[i + 1][owner];
}

void AddSplatter(int owner, int damage)
{
	if (owner < 0 || owner >= MAX_PC)
		return;
	if (gSplatterQ[owner] >= MAX_SPLATTER)
		PopSplatter(owner);
	gSplatterD[gSplatterQ[owner]][owner] = damage;
	if (++gSplatterQ[owner] == 1)
		gSplatterT[owner] = 1000;
}

void CheckSplatter(int owner, PC *player, int x, int y, Bmp16 *portrait)
{
	Point pos;
	Size size;
	int width;

	if (owner < 0 || owner >= MAX_PC || gSplatterQ[owner] <= 0)
		return;
	if (gSplatterQ[owner] > 1)
		gSplatterT[owner] = 0;
	if (gSplatterT[owner] > g_frameMS)
		gSplatterT[owner] -= g_frameMS;
	else {
		PopSplatter(owner);
		if (gSplatterQ[owner] < 1) {
			gPartyU[owner] = 1;
			return;
		}
		gSplatterT[owner] = 1000;
	}
	pos.x = x + 21;
	pos.y = y + 35;
	D6_Bitmap_XDraw16(gSplatter, gCanvas, pos);
	sprintf(zStr, "%d", gSplatterD[0][owner]);
	width = Font_StrWidth(4, zStr);
	Text_FGSTR(4, zStr, x + 43 - width / 2, y + 44, COLOR_WHITE);
	pos.x = x + 17;
	pos.y = y + 20;
	size.width = PORTRAIT_WIDTH;
	size.height = PORTRAIT_HEIGHT;
	Screen_UpdateArea(pos, size);
}

void PCHead(const PC *player, int x, int y, int flags)
{
	char name[256];
	int tx, font, icon;
	Point at;

	if (flags & PCBOX_SELECTED)
		font = 5;
	else
		font = 5;
	strcpy(name, player->name);
	UpperAllName(name);
	name[Font_StrMax(font, name, 80)] = 0;
	tx = x + 6;
	Text_FGSTR(font, name, tx, y + 3, COLOR_WHITE);
	at.x = x + 88;
	at.y = y + 5;
	icon = player->orderOps.banner;
	if (flags & PCBOX_JEWEL)
		icon += BANNER_NUMOF;
	D6_Bitmap_XDraw16(gUnitMark[icon], gCanvas, at);
}

void DrawPartyShield(const PC *player, int row)
{
	Point at;
	int x;

	at.y = PARTYBOX_HEIGHT * row + 19;
	at.x = 611;
	D6_Bitmap_XDraw16(gRoleIcon[player->role], gCanvas, at);
	sprintf(zStr, "%d", player->armor);
	x = 625 - Font_StrWidth(6, zStr) / 2;
	Text_FGSTR(6, zStr, x + 1, PARTYBOX_HEIGHT * row + 55, COLOR_WHITE);
}

void REVIEWPlotStatIcon(Bmp16 *bitmap, int x, int y, int ordinal)
{
	Point at;

	if (ordinal < MAX_STATICON) {
		at.x = x + 17 * ordinal;
		at.y = y;
		D6_Bitmap_XDraw16(bitmap, gCanvas, at);
	}
}

void REVIEWPlotStatusIcons(const PC *player, int owner, int x, int y)
{
	int i, id, count = 0;
	int enchantment;
	i16 seen[ENCHANT_NUMOF];

	if (player->status > STATUS_OK && player->status < STATUS_LOST) {
		REVIEWPlotStatIcon(gStatusIcon[player->status], x, y, count);
		count++;
	}
	for (i = 0; AffliRank[i] != -1; i++) {
		id = AffliRank[i];
		if (owner == -1) {
			if (player->affliction[id] > 0) {
				REVIEWPlotStatIcon(gAffliIcon[id], x, y, count);
				count++;
			}
		} else if (gMonster[owner].affliction[id] > 0) {
			REVIEWPlotStatIcon(gAffliIcon[id], x, y, count);
			count++;
		}
	}
	memset(seen, 0, sizeof(seen));
	if (owner != -1) {
		if ((gMonster[owner].flags & MONF_HIDDEN) || (gMonster[owner].flags & MONF_HIDING)) {
			REVIEWPlotStatIcon(gEnchantIcon[ENCHANT_SHADOW], x, y, count);
			count++;
			seen[ENCHANT_SHADOW] = 1;
		}
		for (i = 0; i < gMonster[owner].count; i++) {
			enchantment = gMonster[owner].effect[i];
			if (!seen[enchantment]) {
				REVIEWPlotStatIcon(gEnchantIcon[enchantment], x, y, count);
				count++;
				seen[enchantment] = 1;
			}
		}
	}
}

void PlotStatIcon(Bmp16 *bitmap, int x, int y, int ordinal)
{
	Point at;

	if (ordinal < MAX_STATICON) {
		at.x = x + 16 * (ordinal % 3);
		at.y = y + 16 * (2 - ordinal / 3);
		D6_Bitmap_XDraw16(bitmap, gCanvas, at);
	}
}

int PlotStatusIcons(const PC *player, int owner, int slot, int adjust)
{
	int i, id, count;
	int x, y;
	int enchantment;
	i16 seen[ENCHANT_NUMOF];

	y = PARTYBOX_HEIGHT * slot;
	x = 559;
	y += 20;
	y += adjust;
	count = 0;
	if (player->status > STATUS_OK && player->status < STATUS_LOST) {
		PlotStatIcon(gStatusIcon[player->status], x, y, count);
		count++;
	}
	for (i = 0; AffliRank[i] != -1; i++) {
		id = AffliRank[i];
		if (owner == -1) {
			if (player->affliction[id] > 0) {
				PlotStatIcon(gAffliIcon[id], x, y, count);
				count++;
			}
		} else if (gMonster[owner].affliction[id] > 0) {
			PlotStatIcon(gAffliIcon[id], x, y, count);
			count++;
		}
	}
	memset(seen, 0, sizeof(seen));
	if (owner != -1) {
		if ((gMonster[owner].flags & MONF_HIDDEN) || (gMonster[owner].flags & MONF_HIDING)) {
			PlotStatIcon(gEnchantIcon[ENCHANT_SHADOW], x, y, count);
			count++;
			seen[ENCHANT_SHADOW] = 1;
		}
		for (i = 0; i < gMonster[owner].count; i++) {
			enchantment = gMonster[owner].effect[i];
			if (!seen[enchantment]) {
				PlotStatIcon(gEnchantIcon[enchantment], x, y, count);
				count++;
				seen[enchantment] = 1;
			}
		}
	}
	return count;
}

void DrawPCBoxOverlay(PC *player, int x, int y)
{
}

void PCPartyBox(PC *player, int owner, int slot, int update, Bmp16 *portrait, int flags)
{
	int x = WORLDVIEW_RIGHT, y = PARTYBOX_HEIGHT * slot;
	int height, portion, color;
	int current, school;
	Size size;
	Point at;

	at.y = y;
	size.width = PARTYBOX_WIDTH;
	size.height = PARTYBOX_HEIGHT;
	at.x = x;
	D6_Bitmap_DrawArea16(gMainRost, 0, y, PARTYBOX_WIDTH, PARTYBOX_HEIGHT, gCanvas, x, y);
	if (!player) {
		if (gDragFlag) {
			D6_Canvas_OutLArea(gCanvas, WORLDVIEW_RIGHT, PARTYBOX_HEIGHT * gDragBox, PARTYBOX_WIDTH, PARTYBOX_HEIGHT, COLOR_RED);
			D6_Canvas_OutLArea(gCanvas, WORLDVIEW_RIGHT, gDragY, PARTYBOX_WIDTH, PARTYBOX_HEIGHT, COLOR_WHITE);
		}
		if (update) {
			Screen_UpdateArea(at, size);
		}
		return;
	} else {
		PCHead(player, x, y, flags);
		height = 0;
		at.x = x + 4;
		at.y = y + 20;
		if (player->maxHP > 0)
			height = HPBAR_HEIGHT * player->currentHP / player->maxHP;
		if (player->currentHP > 0 && height < 1)
			height = 1;
		if (height >= HPBAR_HEIGHT)
			D6_Bitmap_Draw16(gHPBar[HPBAR_FULL], gCanvas, at);
		else if (height <= 0)
			D6_Bitmap_Draw16(gHPBar[HPBAR_EMPTY], gCanvas, at);
		else {
			color = HPBAR_LOW - (height - 6) / 11;
			if (color < HPBAR_FULL)
				color = HPBAR_FULL;
			else if (color > HPBAR_LOW)
				color = HPBAR_LOW;
			portion = HPBAR_HEIGHT - height;
			D6_Bitmap_DrawArea16(gHPBar[HPBAR_EMPTY], 0, 0, gHPBar[HPBAR_EMPTY]->size.width, portion,
			    gCanvas, at.x, at.y);
			D6_Bitmap_DrawArea16(gHPBar[color], 0, portion, gHPBar[color]->size.width,
			    gHPBar[color]->size.height - portion,
			    gCanvas, at.x, at.y + portion);
		}
		if (owner != -1) {
			current = -1;
			if (gPCStatusFlag == 1 && pc[owner].owner == gLocalPlayer &&
			    gPCReadyMode[owner] == ACTION_SPELL && gPCReadyData[owner] >= 0 && gPCReadyData[owner] < SPELL_NUMOF) {
				school = gSpellData[gPCReadyData[owner]].school;
				current = pc[owner].mana[school];
				if (pc[owner].maxMana[school] > 0)
					height = HPBAR_HEIGHT * current / pc[owner].maxMana[school];
				else
					height = 0;
			}
			if (current == -1) {
				current = pc[owner].maxFatigue - gMonster[owner].fatigue;
				if (current < 0)
					current = 0;
				height = HPBAR_HEIGHT * current / pc[owner].maxFatigue;
			}
			if (current > 0) {
				if (height < 1)
					height = 1;
			} else
				height = 0;
		} else
			height = HPBAR_HEIGHT;
		at.x = x + 10;
		at.y = y + 20;
		if (height >= HPBAR_HEIGHT)
			D6_Bitmap_DrawArea16(gHPBar[HPBAR_FATIGUE], 0, 0, gHPBar[HPBAR_EMPTY]->size.width, gHPBar[HPBAR_EMPTY]->size.height,
			    gCanvas, at.x, at.y);
		else if (height <= 0)
			D6_Bitmap_DrawArea16(gHPBar[HPBAR_EMPTY], 0, 0, gHPBar[HPBAR_EMPTY]->size.width, gHPBar[HPBAR_EMPTY]->size.height,
			    gCanvas, at.x, at.y);
		else {
			portion = HPBAR_HEIGHT - height;
			D6_Bitmap_DrawArea16(gHPBar[HPBAR_EMPTY], 0, 0, gHPBar[HPBAR_EMPTY]->size.width, portion,
			    gCanvas, at.x, at.y);
			D6_Bitmap_DrawArea16(gHPBar[HPBAR_FATIGUE], 0, portion, gHPBar[HPBAR_EMPTY]->size.width, gHPBar[HPBAR_EMPTY]->size.height - portion,
			    gCanvas, at.x, at.y + portion);
		}
		DrawPartyPortrait(player, x, y, portrait);
		DrawPartyShield(player, slot);
		PlotStatusIcons(player, owner, slot, 7);
		if (player->experience >= player->nextLevelExp) {
			at.x = x + 76;
			at.y = y + 30;
			D6_Bitmap_XDraw16(gLevelUp, gCanvas, at);
		}
		if ((flags & PCBOX_BUSY) && player->status < STATUS_DEAD) {
			D6_Canvas_WhiteArea16(gCanvas, x + 17, y + 20, PORTRAIT_WIDTH, PORTRAIT_HEIGHT);
			D6_Canvas_OutLArea(gCanvas, x + 17, y + 20, PORTRAIT_WIDTH, PORTRAIT_HEIGHT, COLOR_BLACK);
		}
		if (owner != -1) {
			height = PORTRAIT_HEIGHT * gMonster[owner].currentAir / gMonster[owner].maxAir;
			if (height < 0)
				height = 0;
			else if (height > PORTRAIT_HEIGHT)
				height = PORTRAIT_HEIGHT;
			height = PORTRAIT_HEIGHT - height;
			if (height > 0)
				D6_Canvas_ColorArea16(gCanvas, x + 17, y + 76 - height, PORTRAIT_WIDTH, height, 0x38a);
		}
		if (owner >= 0)
			CheckSplatter(owner, player, x, y, 0);
	}
	if (gDragFlag) {
		D6_Canvas_OutLArea(gCanvas, WORLDVIEW_RIGHT, PARTYBOX_HEIGHT * gDragBox, PARTYBOX_WIDTH, PARTYBOX_HEIGHT, COLOR_RED);
		D6_Canvas_OutLArea(gCanvas, WORLDVIEW_RIGHT, gDragY, PARTYBOX_WIDTH, PARTYBOX_HEIGHT, COLOR_WHITE);
	}
	if (update) {
		at.x = x;
		at.y = y;
		Screen_UpdateArea(at, size);
	}
}

void DrawPCShield(const PC *player)
{
	Point at;
	int x;

	at.x = 36;
	at.y = 174;
	D6_Bitmap_XDraw16(gRoleIcon[player->role], gCanvas, at);
	sprintf(zStr, "%d", player->armor);
	x = 86 - Font_StrWidth(6, zStr) / 2;
	Text_FGSTR(6, zStr, x + 1, 129, COLOR_WHITE);
}

void PCBox(PC *player, int owner, int update, Snapshot *snapshot, int flags)
{
	Bmp16 *image = 0;
	int school, portion, height, y, current, color, x;
	Point at;
	Size size;

	if (!g_CardFlag) {
		if (snapshot)
			image = &snapshot->image;
	} else
		g_PCSnapPTR = snapshot;
	if (gPCModel && gPCMModelInUse)
		return;
	y = x = 0;
	size.width = PCBOX_WIDTH;
	size.height = PCBOX_HEIGHT;
	D6_Bitmap_DrawArea16(gMainLeft, 0, 0, PCBOX_WIDTH, PCBOX_HEIGHT, gCanvas, x, y);
	if (gPCNextPress[0]) {
		at.x = 12;
		at.y = 176;
		D6_Bitmap_Draw16(gPCNextButt[1], gCanvas, at);
	}
	if (gPCNextPress[1]) {
		at.x = 64;
		at.y = 176;
		D6_Bitmap_Draw16(gPCNextButt[3], gCanvas, at);
	}
	if (SB_Tag.field) {
		SB_DrawTag(1);
		UpdateRefList();
		SB_EraseTag(0);
	}
	if (!player) {
		if (update) {
			at.x = x;
			at.y = y;
			Screen_UpdateArea(at, size);
		}
		return;
	} else {
		PCHead(player, x, y, flags);
		height = 0;
		at.x = x + 87;
		at.y = y + 59;
		if (player->maxHP > 0)
			height = HPBAR_HEIGHT * player->currentHP / player->maxHP;
		if (player->currentHP > 0 && height < 1)
			height = 1;
		if (height >= HPBAR_HEIGHT)
			D6_Bitmap_Draw16(gHPBar[HPBAR_FULL], gCanvas, at);
		else if (height <= 0)
			D6_Bitmap_Draw16(gHPBar[HPBAR_EMPTY], gCanvas, at);
		else {
			color = HPBAR_LOW - (height - 6) / 11;
			if (color < HPBAR_FULL)
				color = HPBAR_FULL;
			else if (color > HPBAR_LOW)
				color = HPBAR_LOW;
			portion = HPBAR_HEIGHT - height;
			D6_Bitmap_DrawArea16(gHPBar[HPBAR_EMPTY], 0, 0, gHPBar[HPBAR_EMPTY]->size.width, portion,
			    gCanvas, at.x, at.y);
			D6_Bitmap_DrawArea16(gHPBar[color], 0, portion, gHPBar[color]->size.width,
			    gHPBar[color]->size.height - portion,
			    gCanvas, at.x, at.y + portion);
		}
		if (owner != -1) {
			current = -1;
			if (gPCStatusFlag == 1 && pc[owner].owner == gLocalPlayer &&
			    gPCReadyMode[owner] == ACTION_SPELL && gPCReadyData[owner] >= 0 && gPCReadyData[owner] < SPELL_NUMOF) {
				school = gSpellData[gPCReadyData[owner]].school;
				current = pc[owner].mana[school];
				if (pc[owner].maxMana[school] > 0)
					height = HPBAR_HEIGHT * current / pc[owner].maxMana[school];
				else
					height = 0;
			}
			if (current == -1) {
				current = pc[owner].maxFatigue - gMonster[owner].fatigue;
				if (current < 0)
					current = 0;
				height = HPBAR_HEIGHT * current / pc[owner].maxFatigue;
			}
			if (current > 0) {
				if (height < 1)
					height = 1;
			} else
				height = 0;
		} else if (player->maxFatigue > 0)
			height = HPBAR_HEIGHT;
		else
			height = 0;
		at.x = x + 93;
		at.y = y + 59;
		if (height >= HPBAR_HEIGHT)
			D6_Bitmap_DrawArea16(gHPBar[HPBAR_FATIGUE], 0, 0, gHPBar[HPBAR_EMPTY]->size.width, gHPBar[HPBAR_EMPTY]->size.height,
			    gCanvas, at.x, at.y);
		else if (height <= 0)
			D6_Bitmap_DrawArea16(gHPBar[HPBAR_EMPTY], 0, 0, gHPBar[HPBAR_EMPTY]->size.width, gHPBar[HPBAR_EMPTY]->size.height,
			    gCanvas, at.x, at.y);
		else {
			portion = HPBAR_HEIGHT - height;
			D6_Bitmap_DrawArea16(gHPBar[HPBAR_EMPTY], 0, 0, gHPBar[HPBAR_EMPTY]->size.width, portion,
			    gCanvas, at.x, at.y);
			D6_Bitmap_DrawArea16(gHPBar[HPBAR_FATIGUE], 0, portion, gHPBar[HPBAR_EMPTY]->size.width, gHPBar[HPBAR_EMPTY]->size.height - portion,
			    gCanvas, at.x, at.y + portion);
		}
		if (image && image->surface) {
			at.x = x;
			at.y = y + PCMODEL_Y;
			if (flags & PCBOX_SELECTED) {
				if (flags & PCBOX_BUSY)
					PCMDrawMaskSnapGhost(image, at, 0x8410, GHOST_BLENDDITHER);
				else
					PCMDrawMaskSnap(image, at);
			} else if (flags & PCBOX_BUSY)
				PCMDrawMaskSnapGhost(image, at, 0x2084, GHOST_COLORDITHER);
			else
				PCMDrawMaskSnapGhost(image, at, 0, GHOST_BLEND);
		}
		DrawPCShield(player);
	}
	if (update) {
		at.x = x;
		at.y = y;
		Screen_UpdateArea(at, size);
	}
}

void InitPCDisplay(void)
{
	int i;
	char path[256];

	for (i = 0; i < HPBAR_NUMOF; i++) {
		SetFileNum("HP5BAR0.BMP", path, i);
		gHPBar[i] = Bmp16_LoadFromBMP(path);
	}
	for (i = 0; i < ROLE_NUMOF; i++) {
		sprintf(path, "roleicon/ROLE%02d.BMP", i);
		gRoleIcon[i] = Bmp16_MaskLoadFromBMP(path, BMP_COLORKEY);
	}
	for (i = 0; i < UNITMARK_NUMOF; i++) {
		SetFileNum("jewel00.bmp", path, i);
		gUnitMark[i] = Bmp16_MaskLoadFromBMP(path, BMP_COLORKEY);
	}
	gLevelUp = Bmp16_MaskLoadFromBMP("levelup.bmp", BMP_COLORKEY);
	gSplatter = Bmp16_MaskLoadFromBMP("splatter4.bmp", BMP_COLORKEY);
	memset(gSplatterQ, 0, sizeof(gSplatterQ));
	for (i = 0; i < AFFLICT_NUMOF; i++) {
		sprintf(path, "staticon/afflic%02d.bmp", i);
		gAffliIcon[i] = Bmp16_MaskLoadFromBMP(path, BMP_COLORKEY);
	}
	gEnchantIcon[0] = 0;
	for (i = 1; i < ENCHANT_NUMOF; i++) {
		sprintf(path, "staticon/enchic%02d.bmp", i);
		gEnchantIcon[i] = Bmp16_MaskLoadFromBMP(path, BMP_COLORKEY);
	}
	gStatusIcon[0] = 0;
	for (i = 1; i < STATUS_LOST; i++) {
		sprintf(path, "staticon/static%02d.bmp", i);
		gStatusIcon[i] = Bmp16_MaskLoadFromBMP(path, BMP_COLORKEY);
	}
}

void DonePCDisplay(void)
{
	int i;

	for (i = 1; i < STATUS_LOST; i++)
		Bitmap_Free(gStatusIcon[i]);
	for (i = 1; i < ENCHANT_NUMOF; i++)
		Bitmap_Free(gEnchantIcon[i]);
	for (i = 0; i < AFFLICT_NUMOF; i++)
		Bitmap_Free(gAffliIcon[i]);
	Bitmap_Free(gSplatter);
	Bitmap_Free(gLevelUp);
	for (i = 0; i < UNITMARK_NUMOF; i++)
		Bitmap_Free(gUnitMark[i]);
	for (i = 0; i < ROLE_NUMOF; i++)
		Bitmap_Free(gRoleIcon[i]);
	for (i = 0; i < HPBAR_NUMOF; i++)
		Bitmap_Free(gHPBar[i]);
}

int SetHPARBarFields(int slot)
{
	int i, member;

	gHPBarButtI = slot;
	gHPBarButtN = 0;
	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (gMonster[member].active) {
			buttX[slot] = 545;
			buttY[slot] = 20 + PARTYBOX_HEIGHT * i;
			buttVal[slot] = i;
			SetMField(buttX[slot], buttY[slot], buttX[slot] + gHPBar[0]->size.width,
			    buttY[slot] + gHPBar[0]->size.height);
			slot++;
		}
	}
	gHPBarButtN = slot - gHPBarButtI;
	gShieldButtI = slot;
	gShieldButtN = 0;
	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (gMonster[member].active) {
			buttX[slot] = 610;
			buttY[slot] = 48 + PARTYBOX_HEIGHT * i;
			buttVal[slot] = i;
			SetMField(buttX[slot], buttY[slot], buttX[slot] + 25, buttY[slot] + 30);
			slot++;
		}
	}
	gShieldButtN = slot - gShieldButtI;
	return slot;
}

int PCUpdateCheck(int selected, int slot)
{
	long i;
	int member;

	gShieldButtI = slot;
	gShieldButtN = 0;
	gBannerButtI = slot;
	gBannerButtN = 0;
	gDragButtI = slot;
	gDragButtN = 0;
	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (gMonster[member].active) {
			buttX[slot] = 543;
			buttY[slot] = PARTYBOX_HEIGHT * i + 2;
			buttVal[slot] = i;
			SetMField(buttX[slot], buttY[slot], buttX[slot] + 94, buttY[slot] + 14);
			slot++;
		}
	}
	gDragButtN = slot - gDragButtI;
	gPartyButtI = slot;
	gPartyButtN = 0;
	for (i = 0; i < MAX_PC; i++) {
		if (i < gPartyN) {
			member = gPartyI[i];
			if (gMonster[member].active) {
				if (gMonster[member].timer > 0 ||
				    (gMonster[member].mode != MODE_READY && gMonster[member].mode != MODE_MOVE && gMonster[member].mode != MODE_DISARM)) {
					if (!gPartyF[member])
						gPartyU[member] = 1;
					gPartyF[member] = 1;
				} else {
					if (gPartyF[member])
						gPartyU[member] = 1;
					gPartyF[member] = 0;
				}
				if (gPartyU[member] || gNewInfoReady) {
					if (member == selected)
						PCBox(&pc[member], member, 1, &gPCSnapPic[member],
						    (member == selected) + (gPartyF[member] ? PCBOX_BUSY : 0) + (gJewelFlag[member] ? PCBOX_JEWEL : 0));
					PCPartyBox(&pc[member], member, i, 1, gPCPortPic[member],
					    (member == selected) + (gPartyF[member] ? PCBOX_BUSY : 0));
					gPartyU[member] = 0;
				} else {
					if (member == selected && g_CardFlag)
						g_PCSnapPTR = &gPCSnapPic[member];
					CheckSplatter(member, &pc[member], WORLDVIEW_RIGHT, PARTYBOX_HEIGHT * i, gPCPortPic[member]);
				}
				buttX[slot] = WORLDVIEW_RIGHT;
				buttY[slot] = PARTYBOX_HEIGHT * i;
				buttVal[slot] = i;
				SetMField(buttX[slot], buttY[slot], buttX[slot] + PARTYBOX_WIDTH, buttY[slot] + PARTYBOX_HEIGHT);
				slot++;
			} else if (gPartyU[i] || gNewInfoReady) {
				PCPartyBox(0, -1, i, 1, 0, 0);
				gPartyU[i] = 0;
			}
		} else if (gNewInfoReady) {
			PCPartyBox(0, -1, i, 1, 0, 0);
			if (!i)
				PCBox(0, -1, 1, 0, 0);
		}
	}
	gPartyButtN = slot - gPartyButtI;
	gOpButtI = slot;
	slot = OptionMenu(slot, gNewInfoReady || gNewOpsReady ? 2 : 0);
	gOpButtN = slot - gOpButtI;
	if (gDialogYSizeIndex != DIALOGSIZE_TRAP)
		DisplayDialogText(gNewInfoReady);
	gNewInfoReady = 0;
	return slot;
}

int LPCStatusUpdate(int selected, int slot)
{
	long i;
	int refresh, member, y;

	refresh = gNewInfoReady;
	gDragButtI = slot;
	gDragButtN = 0;
	for (i = 0; i < gLocalN; i++) {
		buttX[slot] = 543;
		buttY[slot] = PARTYBOX_HEIGHT * i + 2;
		buttVal[slot] = i;
		SetMField(buttX[slot], buttY[slot], buttX[slot] + 94, buttY[slot] + 14);
		slot++;
	}
	y = 0;
	gDragButtN = slot - gDragButtI;
	gPartyButtI = slot;
	gPartyButtN = 0;
	for (i = 0; i < MAX_PC; i++, y += PARTYBOX_HEIGHT) {
		if (i < gLocalN) {
			member = gLocalI[i];
			if (member == selected)
				PCBox(&lpc[member], -1, refresh, &gPCSnapshot[member], member == selected);
			PCPartyBox(&lpc[member], -1, i, refresh, gLPCPortPic[member], member == selected);
			if (slot != -1) {
				buttVal[slot] = i;
				buttX[slot] = WORLDVIEW_RIGHT;
				buttY[slot] = y;
				SetMField(buttX[slot], buttY[slot], buttX[slot] + PARTYBOX_WIDTH, buttY[slot] + PARTYBOX_HEIGHT);
				slot++;
			}
		} else {
			PCPartyBox(0, -1, i, refresh, 0, 0);
			if (!i)
				PCBox(0, -1, 1, 0, 0);
		}
	}
	gPartyButtN = slot - gPartyButtI;
	gOpButtI = slot;
	slot = OptionMenu(slot, refresh || gNewOpsReady ? 2 : 1);
	gOpButtN = slot - gOpButtI;
	gNewInfoReady = 0;
	return slot;
}

int PCTownUpdate(int selected, int slot)
{
	return LPCStatusUpdate(selected, slot);
}

#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "graphobj.h"
#include "soundfx.h"
#include "pcstatus.h"
#include "anim.h"
#include "audioc.h"
#include "bmp16.h"
#include "cardctrl.h"
#include "checksum.h"
#include "d6glob.h"
#include "d6iosys.h"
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
#include "pcmodel.h"
#include "pcskill.h"
#include "screen.h"
#include "segwrite.h"
#include "shopball.h"
#include "soundefx.h"
#include "textmsg.h"
#include "townhall.h"
#include "townmage.h"
#include "towntmpl.h"
#include "winmain.h"
#include "townsmit.h"

extern Bmp16 *gArrowButt[ARROWBUTT_NUMOF][NUM_BUTTSTATES];
extern int Random(int);
extern int gProcButtons;
extern int gPCNextButtI, gPCNextButtN;

StockEntry gSmitInfo[SHOPLIST_NUMOF][MAX_SHOPITEM];
int correspondingPCSlot[MAX_SHOPITEM];
i16 gSmitIDENTIFY[SHOPLIST_NUMOF][MAX_SHOPITEM];
int gArrowButtN;

int itemEnchantType[];
extern void LoadSmitInventory(int), SaveSmitInventory(int);
extern void ConvertPCREPAIRInventoryToSmit(int, int);
extern StockEntry gSmitInitInv[];
void CreateSmitInventory(int);
void LowerAllName(char *);
void LoadSMITButtons(void), DoneSMITButtons(void);
void MarkGuildSpecial(int, int, int);
extern int CreateGuildSpecials(int, int, int);
extern struct CardRect *Card_OverlayArea(Point, Size);
extern GuildItem gGuildItemData[];
extern char smitInvFilNam[];
extern int gSmitNum, gSmitGM[], gPCNextPress[];

int GetRestictedItemPrice(PC *player, int slot)
{
	int id = player->inventory[slot].id, price;

	if (!id)
		return 0;
	if (Item[id].type == ITEMTYPE_GOLD)
		return 0;
	price = Item[id].price;
	if (slot != -1) {
		int maxCondition;
		if (Item[id].flags & ITEM_STACK)
			price *= player->inventory[slot].quantity;
		price += CalcEnchantItemValue(player, id, slot);
		maxCondition = Item[id].condition.bonus + Item[id].condition.count * Item[id].condition.sides;
		if (maxCondition > 0)
			price = player->inventory[slot].condition * price / maxCondition;
	}
	return price;
}

void RemoveRestrictedItem(PC *player, int pc, int slot)
{
	char name[80], text[256];
	int id, replacement, gold = 0;

	id = player->inventory[slot].id;
	if (!id)
		return;
	SmitItemName(pc, id, slot, name);
	replacement = GetNewInvSlot(player, id);
	if (replacement == -1)
		gold = GetRestictedItemPrice(player, slot);
	else {
		memcpy(&player->inventory[replacement], &player->inventory[slot], sizeof(ItemSlot));
		player->inventory[replacement].flags &= ~(INV_EQUIPPED | INV_CURSED);
	}
	player->inventory[slot].id = 0;
	ReEquip(player);
	player->carryLoad = CarryLoad(player);
	if (gold) {
		GivePCGold(player, -1, gold);
		sprintf(text, tguildstr[4], player->name, gold, name);
		QueueCombatMsg(text, 2000, COLOR_WHITE);
	} else {
		sprintf(text, tguildstr[5], player->name, name);
		QueueCombatMsg(text, 2000, COLOR_WHITE);
	}
}

void RemoveAllRestrictedItems(PC *player, int member)
{
	int i, id, removed = 0;

	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		id = player->inventory[i].id;
		if (id && !IsItemUsableByPC(player, id)) {
			RemoveRestrictedItem(player, member, i);
			removed = 1;
		}
	}
	if (removed) {
		FreePCSnapshot(member);
		PCMSnapshot(player, member, 1);
	}
}

void ShopScrollDialog(int pc, void (*redraw)(int))
{
	int position, top, offset, previous, down, limit, dirty, info;

	SetDialogWindow(DIALOGSIZE_LARGE);
	position = PCLexicon[pc].scroll;
	top = gDialogSkullY[gDialogYSizeIndex];
	offset = gMousepos.y - top - position;
	previous = -1;
	down = GetMouseButton(MOUSEBUTT_LEFT);
	limit = GetMaxDialogScroll();
	if (limit > maxDialogScroll[gDialogYSizeIndex])
		limit = maxDialogScroll[gDialogYSizeIndex];
	while (down) {
		if (g_CardFlag) {
			g_CardOrderFlag = -1;
			Card_InitScene();
		}
		CheckW95Msg();
		dirty = AnimCheck();
		if ((dirty || g_CardFlag) && redraw)
			redraw(0);
		GMUpdate();
		info = gNewInfoReady;
		gNewInfoReady = 0;
		nMouseFields = 0;
		if (GetMouseButton(MOUSEBUTT_LEFT))
			position = top - (gMousepos.y - offset);
		if (position < 0)
			position = 0;
		else if (position > maxDialogScroll[gDialogYSizeIndex])
			position = maxDialogScroll[gDialogYSizeIndex];
		PCLexicon[pc].scroll = position;
		if (position != previous) {
			SetDialogScroll(limit * position / maxDialogScroll[gDialogYSizeIndex]);
			previous = position;
		}
		if (PCReply[gConPC].active)
			GMDrawReplyWord(PCReply[gConPC].response, PCLexicon[gConPC].key, gConPC);
		CheckDialogQueue();
		CheckSFXQueue();
		CheckShopMsgQueue();
		DisplayDialogText(dirty | info);
		LexiRefresh();
		if (dirty || info)
			Screen_Update();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
		down = GetMouseButton(MOUSEBUTT_LEFT);
	}
	PCLexicon[pc].scroll = 0;
	SetDialogWindow(DIALOGSIZE_SMALL);
	if (redraw)
		redraw(0);
	DisplayDialogText(1);
	Screen_Update();
	nMouseFields = 0;
	ClearMouseButtons();
}

void Shop2ScrollDialog(int pc, void (*redraw)(int, int), int page)
{
	int position, top, offset, previous, down, limit, info;

	SetDialogWindow(DIALOGSIZE_LARGE);
	position = PCLexicon[pc].scroll;
	top = gDialogSkullY[gDialogYSizeIndex];
	offset = gMousepos.y - top - position;
	previous = -1;
	down = GetMouseButton(MOUSEBUTT_LEFT);
	limit = GetMaxDialogScroll();
	if (limit > maxDialogScroll[gDialogYSizeIndex])
		limit = maxDialogScroll[gDialogYSizeIndex];
	while (down) {
		int dirty;
		if (g_CardFlag) {
			g_CardOrderFlag = -1;
			Card_InitScene();
		}
		CheckW95Msg();
		dirty = AnimCheck();
		if ((dirty || g_CardFlag) && redraw)
			redraw(0, page);
		GMUpdate();
		info = gNewInfoReady;
		gNewInfoReady = 0;
		nMouseFields = 0;
		if (GetMouseButton(MOUSEBUTT_LEFT))
			position = top - (gMousepos.y - offset);
		if (position < 0)
			position = 0;
		else if (position > maxDialogScroll[gDialogYSizeIndex])
			position = maxDialogScroll[gDialogYSizeIndex];
		PCLexicon[pc].scroll = position;
		if (position != previous) {
			SetDialogScroll(limit * position / maxDialogScroll[gDialogYSizeIndex]);
			previous = position;
		}
		if (PCReply[gConPC].active)
			GMDrawReplyWord(PCReply[gConPC].response, PCLexicon[gConPC].key, gConPC);
		CheckDialogQueue();
		CheckSFXQueue();
		CheckShopMsgQueue();
		DisplayDialogText(dirty | info);
		LexiRefresh();
		if (dirty || info)
			Screen_Update();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
		down = GetMouseButton(MOUSEBUTT_LEFT);
	}
	PCLexicon[pc].scroll = 0;
	SetDialogWindow(DIALOGSIZE_SMALL);
	if (redraw)
		redraw(0, page);
	DisplayDialogText(1);
	Screen_Update();
	nMouseFields = 0;
	ClearMouseButtons();
}

void Shop3ScrollDialog(int pc, void (*redraw)(int, int, int), int page, int view)
{
	int info, dirty, top, down, limit, previous, offset, position;

	SetDialogWindow(DIALOGSIZE_LARGE);
	position = PCLexicon[pc].scroll;
	top = gDialogSkullY[gDialogYSizeIndex];
	offset = gMousepos.y - top - position;
	previous = -1;
	down = GetMouseButton(MOUSEBUTT_LEFT);
	limit = GetMaxDialogScroll();
	if (limit > maxDialogScroll[gDialogYSizeIndex])
		limit = maxDialogScroll[gDialogYSizeIndex];
	while (down) {
		if (g_CardFlag) {
			g_CardOrderFlag = -1;
			Card_InitScene();
		}
		CheckW95Msg();
		dirty = AnimCheck();
		if ((dirty || g_CardFlag) && redraw)
			redraw(view, 0, page);
		GMUpdate();
		info = gNewInfoReady;
		gNewInfoReady = 0;
		nMouseFields = 0;
		if (GetMouseButton(MOUSEBUTT_LEFT))
			position = top - (gMousepos.y - offset);
		if (position < 0)
			position = 0;
		else if (position > maxDialogScroll[gDialogYSizeIndex])
			position = maxDialogScroll[gDialogYSizeIndex];
		PCLexicon[pc].scroll = position;
		if (position != previous) {
			SetDialogScroll(limit * position / maxDialogScroll[gDialogYSizeIndex]);
			previous = position;
		}
		if (PCReply[gConPC].active)
			GMDrawReplyWord(PCReply[gConPC].response, PCLexicon[gConPC].key, gConPC);
		CheckDialogQueue();
		CheckSFXQueue();
		CheckShopMsgQueue();
		DisplayDialogText(dirty | info);
		LexiRefresh();
		if (dirty || info)
			Screen_Update();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
		down = GetMouseButton(MOUSEBUTT_LEFT);
	}
	PCLexicon[pc].scroll = 0;
	SetDialogWindow(DIALOGSIZE_SMALL);
	if (redraw)
		redraw(view, 0, page);
	DisplayDialogText(1);
	Screen_Update();
	nMouseFields = 0;
	ClearMouseButtons();
}

void DrawScrollGold(int pc)
{
	int width;

	DrawPCScroll();
	if (gLocalN < 1)
		return;
	strcpy(zStr, spokestr[4]);
	width = Font_StrWidth(8, zStr);
	Text_FGSTR(8, zStr, 50 - width / 2, 340, COLOR_RED);
	sprintf(zStr, "%d", lpc[pc].gold);
	DrawShadedItemIcon(101, 366);
	PlotScrollName(zStr, 352, 10);
}

void DrawITEMButt(Bmp16 *back, Bmp16 *icon, int index, int offset)
{
	Point at;

	at.x = buttX[index];
	at.y = buttY[index] + offset;
	D6_Bitmap_Draw16(back, gCanvas, at);
	at.x += 4;
	at.y += 5;
	D6_Bitmap_XDraw16(icon, gCanvas, at);
	D6_Canvas_OutLArea(gCanvas, buttX[index] - 1, buttY[index] - 1,
		back->size.width + 2, back->size.height + 2, COLOR_BLACK);
}

void UpdateITEMButt(Bmp16 *back, int index)
{
	Point pos;
	Size size;

	pos.x = buttX[index] - 1;
	pos.y = buttY[index] - 1;
	size.width = back->size.width + 2;
	size.height = back->size.height + 2;
	if (!g_CardFlag)
		Screen_UpdateArea(pos, size);
	else
		Card_OverlayArea(pos, size);
}

void PressITEMButt(Bmp16 *back, Bmp16 *icon, int index)
{
	Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
	DrawITEMButt(back, icon, index, 1);
	D6_Canvas_FillArea(gCanvas, buttX[index], buttY[index], back->size.width, 1, COLOR_BLACK);
	UpdateITEMButt(back, index);
	PCCRWait(300);
	DrawITEMButt(back, icon, index, 0);
	UpdateITEMButt(back, index);
}

void MakeITEMButt(int index, int value, Bmp16 *back, Bmp16 *icon, int x, int y, int offset)
{
	buttX[index] = x;
	buttY[index] = y;
	buttVal[index] = value;
	SetMField(buttX[index], buttY[index], buttX[index] + back->size.width, buttY[index] + back->size.height);
	DrawITEMButt(back, icon, index, offset);
}

void PressITEMREQButt(int id, int index)
{
	Point at;
	Size size;

	Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
	at.x = buttX[index];
	at.y = buttY[index];
	size.width = 48;
	size.height = 43;
	D6_Canvas_FillArea(gCanvas, at.x, at.y, 48, 43, COLOR_GRAY);
	D6_Bitmap_XDraw16(gItemIcon[Item[id].icon], gCanvas, at);
	Screen_UpdateArea(at, size);
	PCCRWait(200);
	D6_Canvas_FillArea(gCanvas, at.x, at.y, 48, 43, COLOR_BLACK);
	D6_Bitmap_XDraw16(gItemIcon[Item[id].icon], gCanvas, at);
	Screen_UpdateArea(at, size);
}

int NewITEMREQ(int view, int field, int page)
{
	Point at;
	char name[256];
	int count, id, nameY, nameX, start, baseX = WORLDVIEW_X, i, current, found, baseY = 296;

	at.x = baseX;
	at.y = baseY;
	D6_Bitmap_Draw16(gInvReqBack, gCanvas, at);
	if (g_CardFlag)
		Card_OverlayArea(at, gInvReqBack->size);

	current = 0;
	found = 0;
	start = 0;
	for (i = 0; i < MAX_SHOPITEM && current < page; i++) {
		if (gSmitInfo[view][i].item > 0)
			found++;
		if (found == MAX_SHOPROW) {
			current++;
			found = 0;
			start = i + 1;
		}
	}

	gShopButtI = field;
	gShopButtN = 0;
	count = 0;
	do {
		id = gSmitInfo[view][start].item;
		if (id > 0) {
			buttX[field] = baseX + 56 + count * 70;
			buttY[field] = baseY + 11;
			buttVal[field] = start;
			SetMField(buttX[field], buttY[field], buttX[field] + 48, buttY[field] + 43);
			at.x = buttX[field];
			at.y = buttY[field];
			D6_Bitmap_XDraw16(gItemIcon[Item[id].icon], gCanvas, at);
			if (g_CardFlag)
				Card_OverlayArea(at, gItemIcon[Item[id].icon]->size);

			nameX = buttX[field] + 24;
			nameY = baseY + 58;
			SmitItemName(gConPC, id, gSmitIDENTIFY[view][start], name);
			LowerAllName(name);
			name[Font_StrMax(2, name, 66)] = 0;
			Text_FGSGSTR(2, name, nameX - Font_StrWidth(2, name) / 2, nameY, COLOR_GOLD, COLOR_BROWN);
			field++;
			count++;
		}
		start++;
	} while (count < MAX_SHOPROW && start < MAX_SHOPITEM);

	gShopButtN = field - gShopButtI;
	gArrowButtI = field;
	MakeARROWButt(field, 0, gArrowButt[ARROWBUTT_LEFT][BUTT_UP], baseX + 16, baseY + 19);
	field++;
	MakeARROWButt(field, 1, gArrowButt[ARROWBUTT_RIGHT][BUTT_UP], baseX + 396, baseY + 19);
	field++;
	gArrowButtN = field - gArrowButtI;
	return field;
}

int RoleNumPages(void)
{
	int i, n = 0;

	for (i = 0; i < ROLE_NUMOF; i++) {
		if (roleok[i] > 0)
			n++;
	}
	return (n - 1) / MAX_SHOPROW;
}

void PressROLEREQButt(int id, int index)
{
	Point at;
	Size size;

	Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
	at.x = buttX[index];
	at.y = buttY[index];
	size.width = 48;
	size.height = 43;
	D6_Canvas_FillArea(gCanvas, at.x, at.y, 48, 43, COLOR_GRAY);
	D6_Bitmap_Draw16(roleIcon[id], gCanvas, at);
	Screen_UpdateArea(at, size);
	PCCRWait(200);
	D6_Canvas_FillArea(gCanvas, at.x, at.y, 48, 43, COLOR_BLACK);
	D6_Bitmap_Draw16(roleIcon[id], gCanvas, at);
	Screen_UpdateArea(at, size);
}

int NewROLEREQ(int field, int page)
{
	Point at;
	char name[256];
	int count, nameX, baseX = WORLDVIEW_X, start, found, nameY, i, current, baseY = 296;

	at.x = baseX;
	at.y = baseY;
	D6_Bitmap_Draw16(gInvReqBack, gCanvas, at);
	if (g_CardFlag)
		Card_OverlayArea(at, gInvReqBack->size);

	current = 0;
	found = 0;
	start = 0;
	for (i = 0; i < ROLE_NUMOF && current < page; i++) {
		if (roleok[i] > 0)
			found++;
		if (found == MAX_SHOPROW) {
			found = 0;
			current++;
			start = i + 1;
		}
	}

	gShopButtI = field;
	gShopButtN = 0;
	count = 0;
	if (start >= 0) {
		while (count < MAX_SHOPROW && start < ROLE_NUMOF) {
			if (roleok[start] > 0) {
				buttX[field] = baseX + 56 + count * 70;
				buttY[field] = baseY + 11;
				buttVal[field] = start;
				SetMField(buttX[field], buttY[field], buttX[field] + 48, buttY[field] + 43);
				at.x = buttX[field];
				at.y = buttY[field];
				D6_Bitmap_Draw16(roleIcon[start], gCanvas, at);
				if (g_CardFlag)
					Card_OverlayArea(at, roleIcon[start]->size);

				nameY = baseY + 58;
				nameX = buttX[field] + 24;
				strcpy(name, rolestr[start]);
				LowerAllName(name);
				name[Font_StrMax(2, name, 66)] = 0;
				Text_FGSGSTR(2, name, nameX - Font_StrWidth(2, name) / 2, nameY, COLOR_GOLD, COLOR_BROWN);
				field++;
				count++;
			}
			start++;
		}
	}

	gShopButtN = field - gShopButtI;
	gArrowButtI = field;
	MakeARROWButt(field, 0, gArrowButt[ARROWBUTT_LEFT][BUTT_UP], baseX + 16, baseY + 19);
	field++;
	MakeARROWButt(field, 1, gArrowButt[ARROWBUTT_RIGHT][BUTT_UP], baseX + 396, baseY + 19);
	field++;
	gArrowButtN = field - gArrowButtI;
	return field;
}

void LowerAllName(char *s)
{
	int i;

	for (i = 0; s[i]; i++)
		if (s[i] >= 'A' && s[i] <= 'Z')
			s[i] += 'a' - 'A';
}

int NewTRAINREQ(int field, int page)
{
	Point at;
	char name[256];
	int baseX = WORLDVIEW_X, baseY = 296, nameY, count, nameX, i;

	at.x = baseX;
	at.y = baseY;
	D6_Bitmap_Draw16(gInvReqBack, gCanvas, at);
	if (g_CardFlag)
		Card_OverlayArea(at, gInvReqBack->size);

	i = page * MAX_SHOPROW;
	if (i >= trainTypeN)
		i = trainTypeN - 1;

	gShopButtI = field;
	gShopButtN = 0;
	count = 0;
	if (i >= 0) {
		while (count < MAX_SHOPROW && i < trainTypeN) {
			buttX[field] = baseX + 56 + count * 70;
			buttY[field] = baseY + 11;
			buttVal[field] = i;
			SetMField(buttX[field], buttY[field], buttX[field] + 48, buttY[field] + 43);
			at.x = buttX[field];
			at.y = buttY[field];
			D6_Bitmap_Draw16(roleIcon[trainType[i].icon], gCanvas, at);
			if (g_CardFlag)
				Card_OverlayArea(at, roleIcon[trainType[i].icon]->size);

			nameY = baseY + 58;
			nameX = buttX[field] + 24;
			if (trainType[i].kind == TRAIN_ABILITY)
				strcpy(name, abilstr[trainType[i].id]);
			else if (trainType[i].kind == TRAIN_SKILL)
				strcpy(name, skillstr[trainType[i].id]);
			else if (trainType[i].kind == TRAIN_TRAIT)
				strcpy(name, epowerstr[trainType[i].id]);
			LowerAllName(name);
			name[Font_StrMax(2, name, 66)] = 0;
			Text_FGSGSTR(2, name, nameX - Font_StrWidth(2, name) / 2, nameY, COLOR_GOLD, COLOR_BROWN);
			field++;
			count++;
			i++;
		}
	}

	gShopButtN = field - gShopButtI;
	gArrowButtI = field;
	MakeARROWButt(field, 0, gArrowButt[ARROWBUTT_LEFT][BUTT_UP], baseX + 16, baseY + 19);
	field++;
	MakeARROWButt(field, 1, gArrowButt[ARROWBUTT_RIGHT][BUTT_UP], baseX + 396, baseY + 19);
	field++;
	gArrowButtN = field - gArrowButtI;
	return field;
}

int NewENCHANTREQ(int field, int id, int page)
{
	Point at;
	char name[256];
	int baseX = WORLDVIEW_X, baseY = 296, count, nameX, nameY, i;

	at.x = baseX;
	at.y = baseY;
	D6_Bitmap_Draw16(gInvReqBack, gCanvas, at);
	if (g_CardFlag)
		Card_OverlayArea(at, gInvReqBack->size);

	i = page * MAX_SHOPROW;
	if (i > itemEnchantN)
		i = itemEnchantN - 1;

	gShopButtI = field;
	gShopButtN = 0;
	count = 0;
	if (i >= 0) {
		while (count < MAX_SHOPROW && i < itemEnchantN) {
			buttX[field] = baseX + 56 + count * 70;
			buttY[field] = baseY + 11;
			buttVal[field] = i;
			SetMField(buttX[field], buttY[field], buttX[field] + 48, buttY[field] + 43);
			at.x = buttX[field];
			at.y = buttY[field];
			D6_Bitmap_XDraw16(gItemIcon[Item[id].icon], gCanvas, at);
			if (g_CardFlag)
				Card_OverlayArea(at, gItemIcon[Item[id].icon]->size);
			nameY = baseY + 58;
			nameX = buttX[field] + 24;
			strcpy(name, itemenchantstr[itemEnchantType[i]]);
			LowerAllName(name);
			name[Font_StrMax(2, name, 66)] = 0;
			Text_FGSGSTR(2, name, nameX - Font_StrWidth(2, name) / 2, nameY, COLOR_GOLD, COLOR_BROWN);
			field++;
			count++;
			i++;
		}
	}

	gShopButtN = field - gShopButtI;
	gArrowButtI = field;
	MakeARROWButt(field, 0, gArrowButt[ARROWBUTT_LEFT][BUTT_UP], baseX + 16, baseY + 19);
	field++;
	MakeARROWButt(field, 1, gArrowButt[ARROWBUTT_RIGHT][BUTT_UP], baseX + 396, baseY + 19);
	field++;
	gArrowButtN = field - gArrowButtI;
	return field;
}

void DrawARROWButt(Bmp16 *arrow, int index)
{
	Point pos;

	pos.x = buttX[index];
	pos.y = buttY[index];
	D6_Bitmap_Draw16(arrow, gCanvas, pos);
}

void UpdateARROWButt(Bmp16 *arrow, int index)
{
	Point pos;
	Size size;

	pos.x = buttX[index];
	pos.y = buttY[index];
	size.width = arrow->size.width;
	size.height = arrow->size.height;
	if (!g_CardFlag)
		Screen_UpdateArea(pos, size);
	else {
		Card_OverlayArea(pos, size);
		Card_CompleteScene(SCENE_NOVIEW);
	}
}

void PressARROWButt(Bmp16 *arrow, Bmp16 *pressed, int index)
{
	Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
	DrawARROWButt(pressed, index);
	UpdateARROWButt(pressed, index);
	PCCRWait(200);
	DrawARROWButt(arrow, index);
	UpdateARROWButt(arrow, index);
}

void MakeARROWButt(int index, int value, Bmp16 *arrow, int x, int y)
{
	buttX[index] = x;
	buttY[index] = y;
	buttVal[index] = value;
	SetMField(buttX[index], buttY[index], buttX[index] + arrow->size.width, buttY[index] + arrow->size.height);
	DrawARROWButt(arrow, index);
}

int GetNewInvSlot(PC *player, int item)
{
	int id, i, width, height;

	MakeInventoryGrid(player);
	width = icondata[Item[item].icon].width;
	height = icondata[Item[item].icon].height;
	for (i = 0; i < PACK_NUMOF; i++) {
		id = player->inventory[i].id;
		if (id)
			continue;
		if (!CheckInventoryGrid(i, width, height))
			return i;
	}
	return -1;
}

int GetItemCharges(int item, int mode, const ItemSlot *source)
{
	switch (mode) {
	case ITEMINIT_ROLL:
		if (Item[item].flags & ITEM_ROLLCHARGES)
			return 1;
		return DiceRoll(Item[item].charges);
	case ITEMINIT_FULL:
		return Item[item].charges.count * Item[item].charges.sides +
			Item[item].charges.bonus;
	case ITEMINIT_COPY:
		return source->quantity;
	}
	return 0;
}

void ItemToInv(ItemSlot *slot, int id, int mode)
{
	ItemSlot *inventory;

	if (mode == ITEMINIT_COPY)
		return;
	memset(slot, 0, sizeof(*slot));
	slot->id = id;
	slot->flags = 0;
	switch (mode) {
	case ITEMINIT_ROLL:
		if (Item[id].flags & ITEM_KNOWN)
			slot->flags = INV_IDENTIFIED;
		slot->condition = DiceRoll(Item[id].condition);
		break;
	case ITEMINIT_FULL:
	default:
		slot->condition = Item[id].condition.count * Item[id].condition.sides + Item[id].condition.bonus;
		slot->flags = INV_IDENTIFIED;
		break;
	}
	slot->quantity += GetItemCharges(id, mode, NULL);
	strcpy(slot->enchant.name, Item[id].name);
	inventory = slot;
	inventory->enchant.spell = Item[id].spell;
	memcpy(&inventory->enchant.damage.count, &Item[id].damage.count, sizeof(Dice));
	inventory->enchant.penetration = Item[id].penetration;
	inventory->enchant.unk_0026 = Item[id].unk_00BE;
	memcpy(&inventory->enchant.resist[RESIST_MAGIC], Item[id].resist, sizeof(Item[id].resist));
	inventory->enchant.enchantLevel = Item[id].enchantLevel;
	inventory->enchant.hitBonus = Item[id].hitBonus;
	inventory->enchant.parry = Item[id].parry;
	inventory->enchant.armor = Item[id].armor;
	inventory->enchant.regen = Item[id].regen;
	inventory->enchant.toughness = Item[id].toughness;
	inventory->enchant.special = 0;
}

int GiveItemToInv(PC *player, int id)
{
	int i, slot;

	for (i = 0; i < PACK_NUMOF; i++)
		if (player->inventory[i].id == id)
			return -1;
	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++)
		if (player->inventory[i].id == id)
			return -1;
	slot = GetNewInvSlot(player, id);
	if (slot != -1)
		ItemToInv(&player->inventory[slot], id, ITEMINIT_FULL);
	return slot;
}

void DupItemToInv(PC *player, int id, int quantity)
{
	int i, slot, count = 0;

	for (i = 0; i < PACK_NUMOF; i++)
		if (player->inventory[i].id == id)
			count++;
	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++)
		if (player->inventory[i].id == id)
			count++;
	while (count < quantity) {
		slot = GetNewInvSlot(player, id);
		if (slot == -1)
			break;
		ItemToInv(&player->inventory[slot], id, ITEMINIT_FULL);
		count++;
	}
}

int MergeItem(PC *player, int network, int index, int *amount)
{
	int quantity;

	if (player->inventory[index].quantity < MAX_GOLD) {
		quantity = player->inventory[index].quantity + *amount;
		if (quantity > MAX_GOLD) {
			*amount = quantity - MAX_GOLD;
			player->inventory[index].quantity = MAX_GOLD;
		} else {
			player->inventory[index].quantity = quantity;
			*amount = 0;
		}
		if (network != -1)
			NetMsg_PCITEM(gPlayerIds[controllerIDidx], network, index,
				&player->inventory[index]);
	}
	return *amount;
}

int GiveItemToPC(PC *player, int network, int id, int mode, ItemSlot *source, int *gold)
{
	int amount, slotIndex, newSlot;
	ItemSlot item, *slot;
	vec3_t position;

	*gold = 0;
	amount = GetItemCharges(id, mode, source);
	if (Item[id].type == ITEMTYPE_GOLD) {
		long i;

		if (mode == ITEMINIT_ROLL && HasPCTrait(player, TRAIT_GOLDDIGGER))
			amount += Random(amount / 4);
		*gold = amount;
		for (i = 0; i < PACK_NUMOF; i++)
			if (player->inventory[i].id == ITEMID_GOLD && !(amount = MergeItem(player, network, i, &amount))) {
				player->gold += *gold;
				return i;
			}
		do {
			slotIndex = GetNewInvSlot(player, 50);
			if (slotIndex == -1) {
				*gold -= amount;
				player->gold += *gold;
				ItemToInv(&item, ITEMID_GOLD, ITEMINIT_FULL);
				item.quantity = amount;
				if (network != -1) {
					VectorCopy(gMonster[network].position, position);
					position[1] += gMonster[network].object->model->height;
					NetMsg_DROPITEM(id, position, &item);
				}
				return -1;
			}
			ItemToInv(&player->inventory[slotIndex], ITEMID_GOLD, ITEMINIT_FULL);
			player->inventory[slotIndex].quantity = 0;
			amount = MergeItem(player, network, slotIndex, &amount);
		} while (amount > 0);
		player->gold += *gold;
		return slotIndex;
	}
	if (Item[id].flags & ITEM_STACK) {
		long i;

		for (slotIndex = SLOT_EQUIP; slotIndex < INVENTORY_NUMOF; slotIndex++) {
			if (player->inventory[slotIndex].id != id)
				continue;
			if (player->inventory[slotIndex].flags & INV_ENCHANTED) {
				if (!source || !(source->flags & INV_ENCHANTED) ||
				    memcmp(&player->inventory[slotIndex].enchant, &source->enchant, sizeof(ItemEnchantment)))
					continue;
			} else if (source && (source->flags & INV_ENCHANTED))
				continue;
			amount = MergeItem(player, network, slotIndex, &amount);
			player->carryLoad = CarryLoad(player);
			if (!amount)
				return slotIndex;
		}
		for (i = 0; i < PACK_NUMOF; i++) {
			if (player->inventory[i].id != id)
				continue;
			if (player->inventory[i].flags & INV_ENCHANTED) {
				if (!source || !(source->flags & INV_ENCHANTED) ||
				    memcmp(&player->inventory[i].enchant, &source->enchant, sizeof(ItemEnchantment)))
					continue;
			} else if (source && (source->flags & INV_ENCHANTED))
				continue;
			amount = MergeItem(player, network, i, &amount);
			player->carryLoad = CarryLoad(player);
			if (!amount)
				return i;
		}
	}
	do {
		if (Item[id].type == ITEMTYPE_STORAGE) {
			for (newSlot = 0; newSlot < PACK_NUMOF; newSlot++)
				;
		} else
			newSlot = GetNewInvSlot(player, id);
		if (newSlot == -1) {
			if (mode == ITEMINIT_COPY) {
				source->quantity = amount;
				if (network != -1) {
					VectorCopy(gMonster[network].position, position);
					position[1] += gMonster[network].object->model->height;
					NetMsg_DROPITEM(id, gMonster[network].position, source);
				}
				return -1;
			} else {
				ItemToInv(&item, id, mode);
				item.quantity = amount;
				if (network != -1) {
					VectorCopy(gMonster[network].position, position);
					position[1] += gMonster[network].object->model->height;
					NetMsg_DROPITEM(id, gMonster[network].position, &item);
				}
				return -1;
			}
		}
		slot = &player->inventory[newSlot];
		if (mode == ITEMINIT_COPY) {
			source->flags &= ~(INV_EQUIPPED | INV_CURSED);
			source->quantity = amount;
			memcpy(slot, source, sizeof(*slot));
			player->carryLoad = CarryLoad(player);
			if (network != -1)
				NetMsg_PCITEM(gPlayerIds[controllerIDidx], network, newSlot, slot);
			return newSlot;
		}
		ItemToInv(slot, id, mode);
		player->inventory[newSlot].quantity = 0;
		amount = MergeItem(player, network, newSlot, &amount);
		player->carryLoad = CarryLoad(player);
	} while (amount > 0);
	return newSlot;
}

int TakeItemFromPC(PC *player, int network, int id)
{
	int i;

	for (i = 0; i < PACK_NUMOF; i++)
		if (player->inventory[i].id == id) {
			if (network != -1)
				NetMsg_ZEROINVITEM(network, i);
			else if (Item[id].type == ITEMTYPE_GOLD && i == 0)
				player->inventory[i].quantity = 0;
			else
				player->inventory[i].id = 0;
			player->carryLoad = CarryLoad(player);
			return i;
		}
	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++)
		if (player->inventory[i].id == id) {
			if (network != -1)
				NetMsg_ZEROINVITEM(network, i);
			else
				player->inventory[i].id = 0;
			player->carryLoad = CarryLoad(player);
			return i;
		}
	return -1;
}

int PCHaveItem(PC *player, int item)
{
	int i;

	for (i = 0; i < PACK_NUMOF; i++) {
		if (player->inventory[i].id == item)
			return i;
	}
	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		if (player->inventory[i].id == item)
			return i;
	}
	return -1;
}

int PCHaveEquipped(PC *player, int item)
{
	int i;

	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		if (player->inventory[i].id == item &&
		    (player->inventory[i].flags & INV_EQUIPPED))
			return i;
	}
	return -1;
}

void TakeQTYFromPC(PC *player, int id, int amount)
{
	int i, held;

	for (i = 0; i < PACK_NUMOF; i++)
		if (player->inventory[i].id == id) {
			if (Item[id].flags & ITEM_STACK) {
				held = player->inventory[i].quantity;
				if (held < amount) {
					if (Item[id].type == ITEMTYPE_GOLD && i == 0)
						player->inventory[i].quantity = 0;
					else
						player->inventory[i].id = 0;
					amount -= held;
				} else {
					player->inventory[i].quantity -= amount;
					if (player->inventory[i].quantity <= 0) {
						if (Item[id].type == ITEMTYPE_GOLD && i == 0)
							player->inventory[i].quantity = 0;
						else
							player->inventory[i].id = 0;
					}
					player->carryLoad = CarryLoad(player);
					return;
				}
				player->carryLoad = CarryLoad(player);
			} else {
				player->inventory[i].id = 0;
				player->carryLoad = CarryLoad(player);
				if (--amount < 1)
					return;
			}
		}
	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++)
		if (player->inventory[i].id == id) {
			if (Item[id].flags & ITEM_STACK) {
				held = player->inventory[i].quantity;
				if (held >= amount) {
					player->inventory[i].quantity -= amount;
					if (player->inventory[i].quantity <= 0)
						player->inventory[i].id = 0;
					player->carryLoad = CarryLoad(player);
					return;
				}
				amount -= held;
				player->inventory[i].id = 0;
				player->carryLoad = CarryLoad(player);
			} else {
				player->inventory[i].id = 0;
				player->carryLoad = CarryLoad(player);
				if (--amount < 1)
					return;
			}
		}
}

int PCHaveQTY(PC *player, int item)
{
	int i, total = 0;

	for (i = 0; i < PACK_NUMOF; i++) {
		if (player->inventory[i].id == item) {
			if (Item[item].flags & ITEM_STACK)
				total += player->inventory[i].quantity;
			else
				total++;
		}
	}
	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		if (player->inventory[i].id == item) {
			if (Item[item].flags & ITEM_STACK)
				total += player->inventory[i].quantity;
			else
				total++;
		}
	}
	return total;
}

int CountPCGold(PC *player)
{
	int i, total = 0;

	for (i = 0; i < PACK_NUMOF; i++) {
		if (player->inventory[i].id == ITEMID_GOLD)
			total += player->inventory[i].quantity;
	}
	return total;
}

int RemovePCGold(PC *player, int network, int index, int amount)
{
	if (amount > player->inventory[index].quantity) {
		amount -= player->inventory[index].quantity;
		player->gold -= player->inventory[index].quantity;
		player->inventory[index].quantity = 0;
		if (network != -1)
			NetMsg_ZEROINVITEM(network, index);
		else if (index == 0)
			player->inventory[index].quantity = 0;
		else
			player->inventory[index].id = 0;
	} else {
		player->inventory[index].quantity -= amount;
		player->gold -= amount;
		amount = 0;
		if (network != -1)
			NetMsg_PCITEM(gPlayerIds[controllerIDidx], network, index,
				&player->inventory[index]);
	}
	if (player->gold < 0)
		player->gold = 0;
	return amount;
}

int TakePCGold(PC *player, int network, int amount)
{
	int i;

	for (i = 0; i < PACK_NUMOF; i++) {
		if (player->inventory[i].id == ITEMID_GOLD) {
			amount = RemovePCGold(player, network, i, amount);
			if (!amount)
				return i;
		}
	}
	player->gold = 0;
	return -1;
}

int GivePCGold(PC *player, int network, int amount)
{
	ItemSlot gold;
	int id = ITEMID_GOLD;
	int granted, slot;

	ItemToInv(&gold, id, ITEMINIT_FULL);
	gold.quantity = amount;
	slot = GiveItemToPC(player, network, id, ITEMINIT_COPY, &gold, &granted);
	return slot;
}

void RemoveAllPCGold(PC *player, int network)
{
	int i;

	for (i = 0; i < PACK_NUMOF; i++) {
		if (player->inventory[i].id != ITEMID_GOLD)
			continue;
		player->inventory[i].quantity = 0;
		if (network != -1)
			NetMsg_ZEROINVITEM(network, i);
		else if (i == 0)
			player->inventory[i].quantity = 0;
		else
			player->inventory[i].id = 0;
	}
	player->gold = 0;
}

void PoolPCGold(PC *player, int network)
{
	int i;
	int total = 0;
	int pc;
	PC *member;

	if (network == -1) {
		for (i = 0; i < gLocalN; i++) {
			pc = gLocalI[i];
			member = &lpc[pc];
			total += CountPCGold(member);
			RemoveAllPCGold(member, -1);
		}
		GivePCGold(player, -1, total);
	} else {
		D6Debug("ERROR: WORLD PARTY Pool Gold Not Supported", 1);
	}
}

int IsItemUsableByPC(PC *player, int id)
{
	int value = player->alignment / 33;
	int alignment = value < 0 ? 0 : (value > 2 ? 2 : value);

	if ((Item[id].restrictions & (1 << player->clan)) ||
	    (Item[id].restrictions & (1 << (10 + player->role))) ||
	    (Item[id].restrictions & (1 << (25 + player->gender))) ||
	    (Item[id].restrictions & (1 << (27 + alignment))))
		return 0;
	if (Item[id].type == ITEMTYPE_INSTRUMENT && player->skills[SKILL_MUSIC] <= 0 && !HasPCTrait(player, TRAIT_MUSICIAN))
		return 0;
	return 1;
}

int GetSaleItemPrice(PC *player, int id, int slot, int action)
{
	int price = Item[id].price, maxCondition, quantity;
	int condition;

	switch (action) {
	case SHOPMODE_BUY:
		quantity = Item[id].charges.count * Item[id].charges.sides + Item[id].charges.bonus;
		if (Item[id].type == ITEMTYPE_GOLD)
			price = quantity;
		else if (Item[id].flags & ITEM_STACK)
			price *= quantity;
		if (HasPCTrait(player, TRAIT_MERCHANT))
			price = (95 - player->ability[ABILITY_WILL]) * price / 100;
		if (price < 1)
			price = 1;
		break;
	case SHOPMODE_SELL:
		if (slot != -1) {
			quantity = player->inventory[slot].quantity;
			if (Item[id].type == ITEMTYPE_GOLD)
				price = quantity;
			else {
				if (Item[id].flags & ITEM_STACK)
					price *= quantity;
				price += CalcEnchantItemValue(player, id, slot);
				maxCondition = Item[id].condition.count * Item[id].condition.sides + Item[id].condition.bonus;
				if (maxCondition > 0)
					price = player->inventory[slot].condition * price / maxCondition;
				if (!(player->inventory[slot].flags & INV_IDENTIFIED))
					price /= 2;
			}
		}
		price /= 2;
		if (HasPCTrait(player, TRAIT_MERCHANT))
			price = (105 + player->ability[ABILITY_WILL]) * price / 100;
		break;
	case SHOPMODE_REPAIR:
		if (slot != -1) {
			price += CalcEnchantItemValue(player, id, slot);
			maxCondition = Item[id].condition.count * Item[id].condition.sides + Item[id].condition.bonus;
			condition = player->inventory[slot].condition;
			if (maxCondition > 0) {
				price -= (condition * price) / maxCondition;
				price = (int)(price * 1.25);
				if (HasPCTrait(player, TRAIT_MERCHANT))
					price = (95 - player->ability[ABILITY_WILL]) * price / 100;
			} else
				price = 0;
		}
		break;
	case SHOPMODE_IDENTIFY:
		price /= 4;
		if (HasPCTrait(player, TRAIT_MERCHANT))
			price = (95 - player->ability[ABILITY_WILL]) * price / 100;
		break;
	case SHOPMODE_ENCHANT: case SHOPMODE_BLESS: case SHOPMODE_UNCURSE:
		break;
	}
	return price;
}

int SetGUILDBUYSELLButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(7, SHOPOP_BUY, bopstr[189], 7, 208, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[190], 67, 252, field);
	field = SetSHOPOPField(5, SHOPOP_POOLGOLD, bopstr[191], 35, 286, field);
	field = SetSHOPOPField(6, SHOPOP_DONE, bopstr[192], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void BuySellGuildReq(int refresh, int page)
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
	field = NewITEMREQ(3, field, page);
	field = SetGUILDBUYSELLButtons(field);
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

void Deep6BuySellGuild(int guild)
{
	char text[256];
	int dirty, field, last, info, context, selected, op;
	int page, done, result, pages, shop, slot, item;

	CreateGuildSpecials(guild, gTownNumber, lpc[gConPC].membership[guild]);
	InitShopOp();
	InitShopBoxDisplay();
	gShopOpGlow[0] = 1;
	gSellFlag = SHOPMODE_BUY;
	page = 0;
	BuySellGuildReq(1, page);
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
			BuySellGuildReq(0, page);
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
					selected = buttVal[field];
					result = 0;
					switch (gSellFlag) {
					case SHOPMODE_BUY:
						item = gSmitInfo[SHOPLIST_PC][selected].item;
						slot = -1;
						result = BuyItem(3, gConPC, selected);
						pages = SmitNumPages(SHOPLIST_PC);
						break;
					}
					if (result) {
						MarkGuildSpecial(guild, gTownNumber, item);
						PressITEMREQButt(item, field);
						if (page > pages && --page < 0)
							page = 0;
						CreateGuildSpecials(guild, gTownNumber, lpc[gConPC].membership[guild]);
					}
					last = 0;
					BuySellGuildReq(0, page);
					PCShopBoxDisplay(&lpc[gConPC], item, slot, gSellFlag);
					gShopBoxRec.timer = SHOPBOX_TIME;
					ItemText(&lpc[gConPC], item, 1, slot);
					info = 1;
					dirty = 1;
				} else {
					field = abs(field) - 1;
					selected = buttVal[field];
					item = gSmitInfo[SHOPLIST_PC][selected].item;
					slot = -1;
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
						pages = SmitNumPages(SHOPLIST_PC);
						if (page < pages) {
							page++;
							PressARROWButt(gArrowButt[ARROWBUTT_RIGHT][BUTT_UP], gArrowButt[ARROWBUTT_RIGHT][BUTT_DOWN], field);
							BuySellGuildReq(0, page);
							dirty = 1;
						}
					} else if (page > 0) {
						page--;
						PressARROWButt(gArrowButt[ARROWBUTT_LEFT][BUTT_UP], gArrowButt[ARROWBUTT_LEFT][BUTT_DOWN], field);
						BuySellGuildReq(0, page);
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
					shop = buttVal[field];
					op = gShopOpVal[shop];
					if (op != SHOPOP_REVIEW && op != SHOPOP_POOLGOLD)
						ClearShopOpGlow();
					gShopOpGlow[shop] = 1;
					gShopOpPress[shop] = 200;
					UpdateShopBalls(gShopOpButtI, gShopOpButtN, 1);
					SB_DrawTag(1);
					UpdateRefList();
					SB_EraseTag(0);
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					switch (op) {
					case SHOPOP_BUY: break;
					case SHOPOP_REVIEW:
						if (SB_Tag.field)
							SB_FreeTag();
						ClearInfoBarLine(1);
						PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
						gShopOpGlow[shop] = 0;
						DrawMain();
						BuySellGuildReq(0, page);
						gNewInfoReady = dirty = 1;
						break;
					case SHOPOP_POOLGOLD:
						PoolPCGold(&lpc[gConPC], -1);
						gShopOpGlow[shop] = 0;
						break;
					case SHOPOP_DONE:
						gJumpModule = op;
						gJumpTime = 200;
						break;
					}
					last = 0;
				} else {
					field = abs(field) - 1;
					shop = buttVal[field];
					op = gShopOpVal[shop];
					switch (op) {
					case SHOPOP_BUY:
						if (last != field + 1)
							BuyText(gConPC, 1);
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
				Shop2ScrollDialog(gConPC, BuySellGuildReq, page);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				BuySellGuildReq(0, page);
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

int SetSMITGUILDTrainButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(1, SHOPOP_TRAINING, bopstr[108], 52, 208, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[109], 67, 252, field);
	field = SetSHOPOPField(5, SHOPOP_POOLGOLD, bopstr[119], 35, 286, field);
	field = SetSHOPOPField(6, SHOPOP_DONE, bopstr[110], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void SMITGUILDTrainReq(int refresh, int page)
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
	GetTrainFlags(gConPC, GUILD_WARRIOR);
	field = NewTRAINREQ(field, page);
	field = SetSMITGUILDTrainButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6SMITGUILDTrain(void)
{
	char text[256];
	int dirty, field, last, info, context, op, selected, page, done;

	InitShopOp();
	page = 0;
	gShopOpGlow[1] = 1;
	last = 0;
	SMITGUILDTrainReq(1, page);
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
			SMITGUILDTrainReq(0, page);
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
					if (GUILDTrain(gConPC, op, GUILD_WARRIOR))
						PressROLEREQButt(trainType[op].icon, field);
					SMITGUILDTrainReq(0, page);
					last = 0;
					dirty = 1;
				} else {
					field = abs(field) - 1;
					op = buttVal[field];
					if (last != field + 1)
						GUILDTrainText(gConPC, op, GUILD_WARRIOR, 1);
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
							SMITGUILDTrainReq(0, page);
							dirty = 1;
						}
					} else if (page > 0) {
						page--;
						PressARROWButt(gArrowButt[ARROWBUTT_LEFT][BUTT_UP], gArrowButt[ARROWBUTT_LEFT][BUTT_DOWN], field);
						SMITGUILDTrainReq(0, page);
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
						SMITGUILDTrainReq(0, page);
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
				Shop2ScrollDialog(gConPC, SMITGUILDTrainReq, page);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				SMITGUILDTrainReq(0, page);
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

void SMITGUILDRoleAscension(int pc)
{
	long i;
	int pending;

	memset(XAbil, 0, sizeof(XAbil));
	memset(roleok, 0, sizeof(roleok));
	roleok[ROLE_RANGER] = ROLEOK_YES;
	roleok[ROLE_SAMURAI] = ROLEOK_YES;
	roleok[ROLE_PALADIN] = ROLEOK_YES;
	roleok[ROLE_BARBARIAN] = ROLEOK_YES;
	roleok[ROLE_NINJA] = ROLEOK_YES;
	RoleQualify(&lpc[pc], roleok, XAbil);
	pending = -1;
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

int SMITGUILDNewRole(int pc, int role)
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

int SetSMITGUILDRoleButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(0, SHOPOP_ROLE, bopstr[111], 7, 208, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[112], 67, 252, field);
	field = SetSHOPOPField(5, SHOPOP_POOLGOLD, bopstr[119], 35, 286, field);
	field = SetSHOPOPField(6, SHOPOP_DONE, bopstr[113], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void SMITGUILDRoleReq(int refresh, int page)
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
	field = SetSMITGUILDRoleButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6SMITGUILDRole(void)
{
	char text[256];
	int dirty, field, last, info, context, op, selected, role, page, done, refresh;

	InitShopOp();
	gShopOpGlow[0] = 1;
	SMITGUILDRoleAscension(gConPC);
	page = 0;
	last = 0;
	context = 0;
	done = refresh = 0;
	SMITGUILDRoleReq(1, page);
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
			SMITGUILDRoleReq(0, page);
		GMUpdate();
		if (refresh) {
			SMITGUILDRoleAscension(gConPC);
			SMITGUILDRoleReq(1, page);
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
					role = buttVal[field];
					if (SMITGUILDNewRole(gConPC, role)) {
						refresh = 1;
						PressROLEREQButt(role, field);
					}
					SMITGUILDRoleAscension(gConPC);
					SMITGUILDRoleReq(1, page);
					last = 0;
					dirty = 1;
				} else {
					field = abs(field) - 1;
					role = buttVal[field];
					if (last != field + 1)
						GUILDRoleText(gConPC, role, 1);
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
							SMITGUILDRoleReq(0, page);
							dirty = 1;
						}
					} else if (page > 0) {
						PressARROWButt(gArrowButt[ARROWBUTT_LEFT][BUTT_UP], gArrowButt[ARROWBUTT_LEFT][BUTT_DOWN], field);
						page--;
						SMITGUILDRoleReq(0, page);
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
						SMITGUILDRoleReq(0, page);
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
				Shop2ScrollDialog(gConPC, SMITGUILDRoleReq, page);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				SMITGUILDRoleReq(0, page);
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

void Deep6SMITGUILDQuest(void)
{
	gBlockInput = 500;
	GMProcessButton(gConPC, GMBUTT_QUESTS);
}

void Deep6GUILDSpecial(int guild)
{
	if (CreateGuildSpecials(guild, gTownNumber, lpc[gConPC].membership[guild]) > 0) {
		GMProcessButton(gConPC, GMBUTT_SPECIALS);
		Deep6BuySellGuild(guild);
	} else
		GMProcessButton(gConPC, GMBUTT_NOSPECIALS);
}

void LoadSMITGUILDButtons(void)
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

int SetSMITGUILDButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(0, SHOPOP_ROLE, bopstr[114], 7, 208, field);
	field = SetSHOPOPField(1, SHOPOP_TRAINING, bopstr[115], 52, 208, field);
	field = SetSHOPOPField(2, SHOPOP_QUESTS, bopstr[116], 3, 252, field);
	field = SetSHOPOPField(3, SHOPOP_SPECIALS, bopstr[117], 35, 252, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[118], 67, 252, field);
	field = SetSHOPOPField(5, SHOPOP_POOLGOLD, bopstr[119], 35, 286, field);
	field = SetSHOPOPField(6, SHOPOP_DONE, bopstr[120], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void SMITGUILDReq(int refresh)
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
	field = SetSMITGUILDButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6SMITGUILD(void)
{
	char text[256];
	int dirty, field, last, info, context, selected, op;
	int done;

	DoneSMITButtons();
	LoadSMITGUILDButtons();
	InitShopOp();
	SMITGUILDReq(1);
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
			SMITGUILDReq(0);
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
				case SHOPOP_ROLE: Deep6SMITGUILDRole(); break;
				case SHOPOP_TRAINING: Deep6SMITGUILDTrain(); break;
				case SHOPOP_QUESTS: Deep6SMITGUILDQuest(); break;
				case SHOPOP_SPECIALS: Deep6GUILDSpecial(GUILD_WARRIOR); break;
				case SHOPOP_DONE: done = 1; break;
				}
				context = 0;
				last = 0;
				gJumpModule = -1;
				gJumpTime = 0;
				SMITGUILDReq(1);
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
						SMITGUILDReq(0);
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
							strcpy(text, tshopstr[136]);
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
				ShopScrollDialog(gConPC, SMITGUILDReq);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				SMITGUILDReq(0);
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
	DoneSMITButtons();
	InitShopOp();
	LoadSMITButtons();
}

int BuyItem(int view, int pc, int row)
{
	int id = gSmitInfo[view][row].item, amount;
	int price = GetSaleItemPrice(&lpc[pc], id, -1, SHOPMODE_BUY);

	if (lpc[pc].gold < price) {
		GMProcessButton(pc, GMBUTT_NOGOLD);
		return 0;
	}
	if (!IsItemUsableByPC(&lpc[pc], id)) {
		GMProcessButton(pc, GMBUTT_CANTUSE);
		return 0;
	}
	if (Item[id].type == ITEMTYPE_GOLD) {
		gSmitInfo[view][row].quantity = 0;
		gSmitInfo[view][row].item = 0;
		return 0;
	}
	if (GiveItemToPC(&lpc[pc], -1, id, ITEMINIT_FULL, NULL, &amount) <= -1) {
		GMProcessButton(pc, GMBUTT_NOROOM);
		return 0;
	}
	TakePCGold(&lpc[pc], -1, price);
	if (gSmitInfo[view][row].quantity > 0 && !--gSmitInfo[view][row].quantity)
		gSmitInfo[view][row].item = 0;
	GMProcessItemButton(pc, GMBUTT_BOUGHT, id);
	return 1;
}

int SellItem(int view, int pc, int row)
{
	int slot = correspondingPCSlot[row], id = gSmitInfo[SHOPLIST_PC][row].item;
	int price, unique;

	if (Item[id].type == ITEMTYPE_GOLD) {
		gSmitInfo[SHOPLIST_PC][row].item = 0;
		gSmitInfo[SHOPLIST_PC][row].quantity = 0;
		return 0;
	}
	price = GetSaleItemPrice(&lpc[pc], id, slot, SHOPMODE_SELL);
	unique = 0;
	if (lpc[pc].inventory[slot].flags & INV_ENCHANTED)
		unique = 1;
	lpc[pc].inventory[slot].id = 0;
	lpc[pc].inventory[slot].flags &= ~INV_EQUIPPED;
	if (lpc[pc].equipment[EQUIP_PRIMARY] == slot)
		lpc[pc].equipment[EQUIP_PRIMARY] = SLOT_PUNCH;
	if (lpc[pc].equipment[EQUIP_SECONDARY] == slot)
		lpc[pc].equipment[EQUIP_SECONDARY] = -1;
	if (lpc[pc].quiver == slot)
		lpc[pc].quiver = -1;
	GivePCGold(&lpc[pc], -1, price);
	if (!unique)
		AddItemToSmitInventory(gTownNumber, id);
	GMProcessItemButton(pc, GMBUTT_SOLD, id);
	return 1;
}

int RepairItem(int view, int pc, int row)
{
	int id, slot, max, price;

	slot = correspondingPCSlot[row];
	id = gSmitInfo[SHOPLIST_PC][row].item;
	price = GetSaleItemPrice(&lpc[pc], id, slot, SHOPMODE_REPAIR);
	if (price > lpc[pc].gold) {
		GMProcessButton(pc, GMBUTT_NOGOLD);
		return 0;
	}
	max = Item[id].condition.count * Item[id].condition.sides + Item[id].condition.bonus;
	if (!max || lpc[pc].inventory[slot].condition >= max) {
		GMProcessButton(pc, GMBUTT_NOREPAIR);
		return 0;
	}
	TakePCGold(&lpc[pc], -1, price);
	lpc[pc].inventory[slot].condition = max;
	GMProcessItemButton(pc, GMBUTT_REPAIRED, id);
	return 1;
}

int IdentifyItem(int view, int pc, int row)
{
	int slot = correspondingPCSlot[row], id = gSmitInfo[SHOPLIST_PC][row].item;
	int price = GetSaleItemPrice(&lpc[pc], id, slot, SHOPMODE_IDENTIFY);

	if (price > lpc[pc].gold) {
		GMProcessButton(pc, GMBUTT_NOGOLD);
		return 0;
	}
	if (lpc[pc].inventory[slot].flags & INV_IDENTIFIED) {
		GMProcessButton(pc, GMBUTT_NOIDENTIFY);
		return 0;
	}
	TakePCGold(&lpc[pc], -1, price);
	lpc[pc].inventory[slot].flags |= INV_IDENTIFIED;
	IDAllOfAKind(&lpc[pc], id);
	GMProcessItemButton(pc, GMBUTT_IDENTIFIED, id);
	return 1;
}

char *SmitItemName(int pc, int id, int slot, char *name)
{
	if (slot == -1)
		strcpy(name, Item[id].name);
	else if ((lpc[pc].inventory[slot].flags & INV_IDENTIFIED) || (lpc[pc].inventory[slot].flags & INV_ENCHANTED)) {
		strcpy(name, lpc[pc].inventory[slot].enchant.name);
		UpperCaseName(name);
	} else
		strcpy(name, Item[id].alternateName);
	return name;
}

void ItemText(PC *customer, int id, int update, int slot)
{
	int mode;
	char text[256];
	int percent, price, quantity, enchantCount, value;
	char name[80], detail[256], itemName[80];
	int plural;
	PC *player;

	strcpy(name, customer->name);
	UpperCaseName(name);
	strcpy(itemName, Item[id].name);
	quantity = Item[id].charges.count * Item[id].charges.sides + Item[id].charges.bonus;

	if (gSellFlag) {
		player = customer;

		if (slot == -1)
			return;
		quantity = player->inventory[slot].quantity;
		if (player->inventory[slot].flags & INV_ENCHANTED) {
			strcpy(itemName, player->inventory[slot].enchant.name);
			UpperCaseName(itemName);
		} else if (!(player->inventory[slot].flags & INV_IDENTIFIED))
			strcpy(itemName, Item[id].alternateName);
	}

	if (Item[id].type == ITEMTYPE_GOLD) {
		sprintf(text, tshopstr[37], quantity);
		DisplayInfoBarLine(text, update);
		return;
	}

	mode = gSellFlag;
	price = GetSaleItemPrice(customer, id, slot, mode);
	text[0] = 0;
	mode = gSellFlag;
	switch (mode) {
	case SHOPMODE_BUY:
		if (IsItemUsableByPC(customer, id)) {
			if (Item[id].flags & ITEM_STACK)
				sprintf(text, tshopstr[130], quantity, itemName, price);
			else
				sprintf(text, tshopstr[129], itemName, price);
		} else if (Item[id].type == ITEMTYPE_ARMOR) {
			if (Item[id].subtype == ARMORTYPE_HELM)
				sprintf(text, tshopstr[132], name, PrefixString(itemName), itemName);
			else
				sprintf(text, tshopstr[133], name, itemName);
		} else
			sprintf(text, tshopstr[131], name, PrefixString(itemName), itemName);
		break;

	case SHOPMODE_SELL:
		if (Item[id].flags & ITEM_STACK)
			sprintf(text, tshopstr[135], quantity, itemName, price);
		else
			sprintf(text, tshopstr[134], itemName, price);
		break;

	case SHOPMODE_REPAIR:
		value = Item[id].condition.count * Item[id].condition.sides + Item[id].condition.bonus;
		if (customer->inventory[slot].condition >= value || value <= 0)
			sprintf(text, tshopstr[41], itemName, '%');
		else {
			percent = 100 - customer->inventory[slot].condition * 100 / value;
			if (percent < 1)
				percent = 1;
			else if (percent > 99)
				percent = 99;
			sprintf(text, tshopstr[42], itemName, price, percent, '%');
		}
		break;

	case SHOPMODE_IDENTIFY:
		if (customer->inventory[slot].flags & INV_IDENTIFIED)
			sprintf(text, tshopstr[44], itemName);
		else
			sprintf(text, tshopstr[43], itemName, price);
		break;

	case SHOPMODE_ENCHANT:
	case SHOPMODE_BLESS:
		detail[0] = 0;
		mode = gSellFlag;
		enchantCount = ICanEnchant(gConPC, id, slot, mode);
		if (enchantCount > 0) {
			plural = enchantCount != 1;
			sprintf(detail, tshopstr[gSellFlag == SHOPMODE_ENCHANT ? 163 + plural : 165 + plural], enchantCount);
			if (Item[id].flags & ITEM_STACK)
				sprintf(text, tshopstr[47], itemName, quantity, detail);
			else
				sprintf(text, tshopstr[48], itemName, detail);
		} else if (enchantCount == 0) {
			value = 167 + (gSellFlag != SHOPMODE_ENCHANT);
			strcpy(text, tshopstr[value]);
		} else if (enchantCount < 0) {
			value = 169 + (gSellFlag != SHOPMODE_ENCHANT);
			strcpy(text, tshopstr[value]);
		}
		text[Font_StrMax(3, text, 323)] = 0;
		break;

	case SHOPMODE_UNCURSE:
		if (!(customer->inventory[slot].flags & INV_CURSED))
			sprintf(text, tshopstr[160], itemName);
		else
			sprintf(text, tshopstr[161], itemName, price);
		break;
	}

	if (text[0])
		DisplayInfoBarLine(text, update);
}

int SmitNumPages(int town)
{
	int i, n = 0;

	for (i = 0; i < MAX_SHOPITEM; i++) {
		if (gSmitInfo[town][i].item > 0)
			n++;
	}
	return (n - 1) / MAX_SHOPROW;
}

int SetSMITBUYSELLButtons(int field, int mode)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	switch (mode) {
	case SHOPMODE_BUY:
		field = SetSHOPOPField(0, SHOPOP_BUY, bopstr[121], 7, 208, field);
		break;
	case SHOPMODE_SELL:
		field = SetSHOPOPField(1, SHOPOP_SELL, bopstr[122], 52, 208, field);
		break;
	case SHOPMODE_REPAIR:
		field = SetSHOPOPField(2, SHOPOP_REPAIR, bopstr[123], 3, 252, field);
		break;
	case SHOPMODE_IDENTIFY:
		field = SetSHOPOPField(3, SHOPOP_IDENTIFY, bopstr[124], 35, 252, field);
		break;
	}
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[125], 67, 252, field);
	field = SetSHOPOPField(6, SHOPOP_POOLGOLD, bopstr[126], 35, 286, field);
	field = SetSHOPOPField(7, SHOPOP_DONE, bopstr[127], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void BuySellText(int mode, int update)
{
	char text[256], name[80];

	strcpy(name, lpc[gConPC].name);
	UpperCaseName(name);
	text[0] = 0;
	switch (mode) {
	case SHOPMODE_BUY:
		if (!gShopButtN)
			strcpy(text, tshopstr[53]);
		else
			sprintf(text, tshopstr[54], name, lpc[gConPC].gold);
		break;
	case SHOPMODE_SELL:
		if (!gShopButtN)
			sprintf(text, tshopstr[55], name);
		else
			sprintf(text, tshopstr[56], name, lpc[gConPC].gold);
		break;
	case SHOPMODE_REPAIR:
		if (!gShopButtN)
			sprintf(text, tshopstr[57], name);
		else
			sprintf(text, tshopstr[58], name, lpc[gConPC].gold);
		break;
	case SHOPMODE_IDENTIFY:
		if (!gShopButtN)
			sprintf(text, tshopstr[59], name);
		else
			sprintf(text, tshopstr[60], name, lpc[gConPC].gold);
		break;
	case SHOPMODE_ENCHANT:
		if (!gShopButtN)
			sprintf(text, tshopstr[61], name);
		else
			sprintf(text, tshopstr[62], name, lpc[gConPC].gold);
		break;
	case SHOPMODE_BLESS:
		if (!gShopButtN)
			sprintf(text, tshopstr[63], name);
		else
			sprintf(text, tshopstr[64], name, lpc[gConPC].gold);
		break;
	}
	if (text[0])
		DisplayInfoBarLine(text, update);
}

void BuySellSmitReq(int view, int refresh, int page)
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
	field = SetSMITBUYSELLButtons(field, gSellFlag);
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

int SmitFetchPCInventory(int view)
{
	if (gSellFlag) {
		view = SHOPLIST_PC;
		switch (gSellFlag) {
		case SHOPMODE_SELL: ConvertPCInventoryToSmit(gConPC, view); break;
		case SHOPMODE_REPAIR: ConvertPCREPAIRInventoryToSmit(gConPC, view); break;
		case SHOPMODE_IDENTIFY: ConvertPCIDInventoryToSmit(gConPC, view); break;
		}
	}
	return view;
}

void Deep6BuySellSmit(int view, int mode)
{
	char text[256];
	int dirty, field, last, info, context, op, selected, row, party, page, done, result, pages, slot, item;

	InitShopOp();
	InitShopBoxDisplay();
	switch (mode) {
	case SHOPMODE_BUY: gShopOpGlow[0] = 1; break;
	case SHOPMODE_SELL: gShopOpGlow[1] = 1; break;
	case SHOPMODE_REPAIR: gShopOpGlow[2] = 1; break;
	case SHOPMODE_IDENTIFY: gShopOpGlow[3] = 1; break;
	}
	gSellFlag = mode;
	view = SmitFetchPCInventory(view);
	page = 0;
	BuySellSmitReq(view, 1, page);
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
			BuySellSmitReq(view, 0, page);
		CheckPCNEXTFields();
		GMUpdate();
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
						view = SmitFetchPCInventory(view);
					}
					BuySellSmitReq(view, 0, page);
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
						view = SmitFetchPCInventory(view);
						BuySellSmitReq(view, 0, page);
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
						view = SmitFetchPCInventory(view);
					}
					BuySellSmitReq(view, 0, page);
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
						view = SmitFetchPCInventory(view);
						pages = SmitNumPages(SHOPLIST_PC);
						break;
					case SHOPMODE_REPAIR:
						item = gSmitInfo[SHOPLIST_PC][selected].item;
						slot = correspondingPCSlot[selected];
						result = RepairItem(view, gConPC, selected);
						pages = SmitNumPages(SHOPLIST_PC);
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
					BuySellSmitReq(view, 0, page);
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
							BuySellSmitReq(view, 0, page);
							dirty = 1;
						}
					} else if (page > 0) {
						page--;
						PressARROWButt(gArrowButt[ARROWBUTT_LEFT][BUTT_UP], gArrowButt[ARROWBUTT_LEFT][BUTT_DOWN], field);
						BuySellSmitReq(view, 0, page);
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
						view = SmitFetchPCInventory(view);
						BuySellSmitReq(view, 0, page);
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
							strcpy(text, tshopstr[136]);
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
				Shop3ScrollDialog(gConPC, BuySellSmitReq, page, view);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				BuySellSmitReq(view, 0, page);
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

void LoadSMITButtons(void)
{
	gShopBall[0][BALL_UP] = Bmp16_MaskLoadFromBMP("ICLBUYU.BMP", BMP_COLORKEY);
	gShopBall[0][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICLBUYO.BMP", BMP_COLORKEY);
	gShopBall[0][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICLBUYD.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_UP] = Bmp16_MaskLoadFromBMP("ICLSELLU.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICLSELLO.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICLSELLD.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_UP] = Bmp16_MaskLoadFromBMP("ICREPARU.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICREPARO.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICREPARD.BMP", BMP_COLORKEY);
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

void DoneSMITButtons(void)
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

void InitSmit(void)
{
	InitI99Icons();
	gShopBack = Bmp16_LoadFromBMP("SHOPWEAP.BMP");
	InitDialogWindow();
	LoadAnim(KEEPER_WEAPON01 + gTownNumber);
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
	LoadSMITButtons();
	LoadLPCJournals();
	LoadWorldGameData();
	Audio__WavePlay(sfxHandle[SFX_BLACKSMITH2], 0);
}

void DoneSmit(void)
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
	DoneSMITButtons();
	Bitmap_Free(gShopBack);
}

int SmitGuildJoin(int pc)
{
	if (lpc[pc].gold < GUILDJOIN_FEE) {
		GMProcessButton(pc, GMBUTT_NOGOLD);
		return 0;
	}
	TakePCGold(&lpc[pc], -1, GUILDJOIN_FEE);
	lpc[pc].membership[GUILD_WARRIOR] = 1;
	return 1;
}

int SmitGuildEligible(int pc)
{
	i16 role;

	if (lpc[pc].membership[GUILD_WARRIOR] > 0)
		return 1;
	role = lpc[pc].role;
	return role == ROLE_WARRIOR || role == ROLE_RANGER || role == ROLE_SAMURAI || role == ROLE_PALADIN || role == ROLE_BARBARIAN || role == ROLE_NINJA || role == ROLE_ASSASSIN || role == ROLE_ZENMASTER || role == ROLE_VALKYRIE ||
	    lpc[pc].roleProgress[ROLE_RANGER] ||
	    lpc[pc].roleProgress[ROLE_SAMURAI] ||
	    lpc[pc].roleProgress[ROLE_PALADIN] ||
	    lpc[pc].roleProgress[ROLE_BARBARIAN] ||
	    lpc[pc].roleProgress[ROLE_NINJA] ||
	    lpc[pc].roleProgress[ROLE_ASSASSIN] ||
	    lpc[pc].roleProgress[ROLE_ZENMASTER] ||
	    lpc[pc].roleProgress[ROLE_VALKYRIE];
}

void SmitGuildText(int pc, int update)
{
	char name[80], text[256];
	int rank;

	strcpy(name, lpc[pc].name);
	UpperCaseName(name);
	rank = lpc[pc].membership[GUILD_WARRIOR];
	text[0] = 0;
	if (rank > 0)
		sprintf(text, tshopstr[65], name, rank);
	else if (rank < 0)
		sprintf(text, tshopstr[66], name);
	else if (SmitGuildEligible(pc))
		sprintf(text, tshopstr[67], name, GUILDJOIN_FEE);
	else
		sprintf(text, tshopstr[68], name);
	if (text[0])
		DisplayInfoBarLine(text, update);
}

void GuildOptionText(int pc, int option, int update)
{
	char name[80], text[256];

	strcpy(name, lpc[pc].name);
	UpperCaseName(name);
	text[0] = 0;
	switch (option) {
	case SHOPOP_ROLE: sprintf(text, tshopstr[145], name); break;
	case SHOPOP_TRAINING: sprintf(text, tshopstr[146], name); break;
	case SHOPOP_QUESTS: strcpy(text, tshopstr[147]); break;
	case SHOPOP_SPECIALS: strcpy(text, tshopstr[148]); break;
	}
	if (text[0])
		DisplayInfoBarLine(text, update);
}

void BuyText(int pc, int update)
{
	char name[80], text[256];
	int i, count, id;
	PC *player = &lpc[pc];

	strcpy(name, player->name);
	UpperCaseName(name);
	count = 0;
	for (i = 0; i < PACK_NUMOF; i++) {
		id = player->inventory[i].id;
		if (!id)
			count++;
	}
	if (!count)
		sprintf(text, tshopstr[115], name);
	else
		sprintf(text, tshopstr[116], name);
	DisplayInfoBarLine(text, update);
}

void SellText(int pc, int update)
{
	char name[80], text[256];
	int i;
	int count = 0;
	int id;
	PC *player = &lpc[pc];

	strcpy(name, player->name);
	UpperCaseName(name);
	for (i = 0; i < PACK_NUMOF; i++) {
		id = player->inventory[i].id;
		if (id &&
		    Item[id].type != ITEMTYPE_STORAGE &&
		    Item[id].type != ITEMTYPE_GOLD &&
		    !(Item[id].flags & ITEM_QUEST) &&
		    !(Item[id].flags & ITEM_NOSELL) &&
		    !(player->inventory[i].flags & INV_EQUIPPED))
			count++;
	}
	if (!count)
		sprintf(text, tshopstr[69], name);
	else if (count > 1)
		sprintf(text, tshopstr[71], name, count);
	else
		sprintf(text, tshopstr[70], name, count);
	DisplayInfoBarLine(text, update);
}

void RepairText(int pc, int update)
{
	char name[80], text[256];
	int i, count, id, limit;
	PC *player;

	strcpy(name, lpc[pc].name);
	UpperCaseName(name);
	count = 0;
	player = &lpc[pc];
	for (i = 0; i < PACK_NUMOF; i++) {
		id = player->inventory[i].id;
		if (id && Item[id].type != ITEMTYPE_STORAGE) {
			limit = Item[id].condition.count * Item[id].condition.sides + Item[id].condition.bonus;
			if (Item[id].type != ITEMTYPE_GOLD && !(Item[id].flags & ITEM_STACK) &&
			    player->inventory[i].condition < limit)
				count++;
		}
	}
	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		id = player->inventory[i].id;
		if (id) {
			limit = Item[id].condition.count * Item[id].condition.sides + Item[id].condition.bonus;
			if (Item[id].type != ITEMTYPE_GOLD && !(Item[id].flags & ITEM_STACK) &&
			    player->inventory[i].condition < limit)
				count++;
		}
	}
	if (!count)
		sprintf(text, tshopstr[72], name);
	else if (count > 1)
		sprintf(text, tshopstr[74], name, count);
	else
		sprintf(text, tshopstr[73], name, count);
	DisplayInfoBarLine(text, update);
}

void IdentifyText(int pc, int update)
{
	char name[80], text[256];
	long i;
	int count, id;
	PC *player;

	strcpy(name, lpc[pc].name);
	UpperCaseName(name);
	count = 0;
	player = &lpc[pc];
	for (i = 0; i < PACK_NUMOF; i++) {
		id = player->inventory[i].id;
		if (id &&
		    Item[id].type != ITEMTYPE_STORAGE &&
		    Item[id].type != ITEMTYPE_GOLD &&
		    !(player->inventory[i].flags & INV_IDENTIFIED))
			count++;
	}
	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		id = player->inventory[i].id;
		if (id &&
		    Item[id].type != ITEMTYPE_GOLD &&
		    !(player->inventory[i].flags & INV_IDENTIFIED))
			count++;
	}
	if (!count)
		sprintf(text, tshopstr[75], name);
	else if (count > 1)
		sprintf(text, tshopstr[77], name, count);
	else
		sprintf(text, tshopstr[76], name, count);
	DisplayInfoBarLine(text, update);
}

int SetSMITButtons(int field)
{
	int label;

	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(0, SHOPOP_BUY, bopstr[128], 7, 208, field);
	field = SetSHOPOPField(1, SHOPOP_SELL, bopstr[129], 52, 208, field);
	field = SetSHOPOPField(2, SHOPOP_REPAIR, bopstr[130], 3, 252, field);
	field = SetSHOPOPField(3, SHOPOP_IDENTIFY, bopstr[131], 35, 252, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[132], 67, 252, field);
	label = 178;
	if (lpc[gConPC].membership[GUILD_WARRIOR] > 0)
		label = 177;
	else if (SmitGuildEligible(gConPC))
		label = 133;
	field = SetSHOPOPField(5, SHOPOP_GUILD, bopstr[label], 3, 286, field);
	field = SetSHOPOPField(6, SHOPOP_POOLGOLD, bopstr[134], 35, 286, field);
	field = SetSHOPOPField(7, SHOPOP_EXIT, bopstr[135], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void SmitReq(int refresh)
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
	field = SetSMITButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

int CheckBlockInput(int field)
{
	if (PCReply[gConPC].active) {
		if (BUTT_FIELD(field, gLexiButtI, gLexiButtN))
			gBlockInput = 0;
		else
			gBlockInput = 500;
	} else if (npcMsgIDX <= 0) {
		if (gBlockInput > g_frameMS)
			gBlockInput -= g_frameMS;
		else
			gBlockInput = 0;
	}
	return gBlockInput;
}

void Deep6Smit(void)
{
	char text[256];
	int dirty, field, last, info, context, selected, op;

	Card_SetTimerThread(CARDTIMER_START);
	UseMousePointer(mousePtr[MPTR_HOURGLASS]);
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	gSmitNum = gTownNumber;
	InitShopOp();
	InitSmit();
	gBlockInput = 500;
	GMInitSpoke();
	GMInitGM(gSmitGM[gTownNumber]);
	LoadSmitInventory(gSmitNum);
	UseMousePointer(mousePtr[MPTR_POINT]);
	GMGreet(gConPC);
	SmitReq(1);
	Card_SetTimerThread(CARDTIMER_STOP);
	gJumpModule = -1;
	gJumpTime = context = 0;
	last = 0;
	info = 1;
	while (gGameState == GS_SMIT) {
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
			SmitReq(0);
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
				case SHOPOP_BUY: Deep6BuySellSmit(gSmitNum, SHOPMODE_BUY); break;
				case SHOPOP_SELL: Deep6BuySellSmit(gSmitNum, SHOPMODE_SELL); break;
				case SHOPOP_REPAIR: Deep6BuySellSmit(gSmitNum, SHOPMODE_REPAIR); break;
				case SHOPOP_IDENTIFY: Deep6BuySellSmit(gSmitNum, SHOPMODE_IDENTIFY); break;
				case SHOPOP_GUILD: Deep6SMITGUILD(); break;
				}
				context = 0;
				last = 0;
				gJumpModule = -1;
				gJumpTime = 0;
				SmitReq(1);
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
					SmitReq(0);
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
						SmitReq(0);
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
					SmitReq(0);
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
					if (op == SHOPOP_GUILD && !SmitGuildEligible(gConPC))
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
					case SHOPOP_REPAIR:
						GMProcessButton(gConPC, 2);
						gJumpModule = SHOPOP_REPAIR;
						gJumpTime = 200;
						break;
					case SHOPOP_IDENTIFY:
						GMProcessButton(gConPC, 3);
						gJumpModule = SHOPOP_IDENTIFY;
						gJumpTime = 200;
						break;
					case SHOPOP_GUILD:
						if (SmitGuildEligible(gConPC)) {
							if (!lpc[gConPC].membership[GUILD_WARRIOR] && !SmitGuildJoin(gConPC))
								GMProcessButton(gConPC, GMBUTT_NOGOLD);
							if (lpc[gConPC].membership[GUILD_WARRIOR] > 0) {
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
						SmitReq(0);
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
					case SHOPOP_GUILD:
						if (last != field + 1)
							SmitGuildText(gConPC, 1);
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
							strcpy(text, tshopstr[117]);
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
				ShopScrollDialog(gConPC, SmitReq);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				SmitReq(0);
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
	SaveSmitInventory(gSmitNum);
	GMDoneGM();
	DoneGM();
	DoneSmit();
}

void MakeSmitInventoryFileName(char *filename, int town)
{
	sprintf(filename, "D6SMIT%02d.DAT", town);
}

void LoadSmitInventory(int town)
{
	FILE *file;
	int i;
	unsigned checksum;

	CreateSmitInventory(town);
	for (i = 0; i < MAX_SHOPITEM; i++)
		gSmitIDENTIFY[town][i] = -1;
	MakeSmitInventoryFileName(smitInvFilNam, town);
	file = fopen(smitInvFilNam, "rb");
	if (!file) {
		SaveSmitInventory(town);
		file = fopen(smitInvFilNam, "rb");
	}
	if (!file) {
		sprintf(zStr, "TOWNSMIT: Error opening input file %s", smitInvFilNam);
		D6Err(zStr);
		return;
	}
	if (fread(gSmitInfo[town], sizeof(gSmitInfo[town]), 1, file) != 1) {
		sprintf(zStr, "TOWNSMIT: Error reading file %s", smitInvFilNam);
		D6Err(zStr);
		return;
	}
	if (fread(&checksum, sizeof(checksum), 1, file) != 1) {
		sprintf(zStr, "TOWNSMIT: Error reading file %s checksum", smitInvFilNam);
		D6Err(zStr);
		return;
	}
	if (CheckSum(gSmitInfo[town], sizeof(gSmitInfo[town])) != checksum) {
		sprintf(zStr, "TOWNSMIT: Checksum Error in file %s", smitInvFilNam);
		D6Err(zStr);
		return;
	}
	fclose(file);
}

void SaveSmitInventory(int town)
{
	FILE *file;
	unsigned checksum;

	MakeSmitInventoryFileName(smitInvFilNam, town);
	file = fopen(smitInvFilNam, "wb");
	if (!file) {
		sprintf(zStr, "TOWNSMIT: Error opening output file %s", smitInvFilNam);
		D6Err(zStr);
		return;
	}
	if (fwrite(gSmitInfo[town], sizeof(gSmitInfo[town]), 1, file) != 1) {
		sprintf(zStr, "TOWNSMIT: Error writing file %s", smitInvFilNam);
		D6Err(zStr);
		return;
	}
	checksum = CheckSum(gSmitInfo[town], sizeof(gSmitInfo[town]));
	if (fwrite(&checksum, sizeof(checksum), 1, file) != 1) {
		sprintf(zStr, "TOWNSMIT: Error writing file %s checksum", smitInvFilNam);
		D6Err(zStr);
		return;
	}
	fclose(file);
}

void CreateSmitInventory(int town)
{
	int i;

	memset(gSmitInfo[town], 0, sizeof(gSmitInfo[town]));
	for (i = 0; gSmitInitInv[i].item > 0; i++) {
		gSmitInfo[town][i].item = gSmitInitInv[i].item;
		gSmitInfo[town][i].quantity = gSmitInitInv[i].quantity;
		gSmitIDENTIFY[town][i] = -1;
	}
}

void MarkGuildSpecial(int guild, int town, int id)
{
	int i;

	for (i = 0; gGuildItemData[i].item; i++)
		if (id == gGuildItemData[i].item && guild == gGuildItemData[i].guild &&
		    (town == gGuildItemData[i].town || gGuildItemData[i].town == -1)) {
			if (gGuildItemData[i].bit > 0)
				lpc[gConPC].guildItems[guild] |= 1 << gGuildItemData[i].bit;
			return;
		}
}

int CreateGuildSpecials(int guild, int town, int rank)
{
	int level, i, count;
	int view = SHOPLIST_PC;

	memset(gSmitInfo[view], 0, sizeof(gSmitInfo[view]));
	count = 0;
	for (i = 0; gGuildItemData[i].item; i++) {
		if (gGuildItemData[i].bit > 0 &&
		    (lpc[gConPC].guildItems[guild] & (1 << gGuildItemData[i].bit)))
			continue;
		if (guild == gGuildItemData[i].guild) {
			if (gGuildItemData[i].town == town || gGuildItemData[i].town == -1) {
				level = lpc[gConPC].membership[guild];
				if (level >= rank &&
				    !ItemIsRestricted(&lpc[gConPC], gGuildItemData[i].item)) {
					gSmitInfo[view][count].item = gGuildItemData[i].item;
					gSmitIDENTIFY[view][count] = -1;
					gSmitInfo[view][count].quantity = 1;
					count++;
				}
			}
		}
	}
	return count;
}

void ConvertPCInventoryToSmit(int pc, int view)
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
		if (count >= MAX_SHOPITEM)
			return;
		if (Item[id].type == ITEMTYPE_GOLD || (Item[id].flags & ITEM_QUEST) || (Item[id].flags & ITEM_NOSELL) ||
		    (player->inventory[i].flags & INV_EQUIPPED))
			continue;
		gSmitInfo[view][count].item = id;
		gSmitInfo[view][count].quantity = 1;
		gSmitIDENTIFY[view][count] = i;
		correspondingPCSlot[count] = i;
		count++;
	}
}

void ConvertPCIDInventoryToSmit(int pc, int view)
{
	int i, id, count;
	PC *player = &lpc[pc];

	memset(gSmitInfo[view], 0, sizeof(gSmitInfo[view]));
	memset(correspondingPCSlot, 0, sizeof(correspondingPCSlot));
	count = 0;
	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		id = player->inventory[i].id;
		if (!id || Item[id].type == ITEMTYPE_STORAGE)
			continue;
		if (count >= MAX_SHOPITEM)
			return;
		if (Item[id].type == ITEMTYPE_GOLD || (player->inventory[i].flags & INV_IDENTIFIED))
			continue;
		gSmitInfo[view][count].item = id;
		gSmitInfo[view][count].quantity = 1;
		gSmitIDENTIFY[view][count] = i;
		correspondingPCSlot[count] = i;
		count++;
	}
	for (i = 0; i < PACK_NUMOF; i++) {
		id = player->inventory[i].id;
		if (!id || Item[id].type == ITEMTYPE_STORAGE)
			continue;
		if (count >= MAX_SHOPITEM)
			return;
		if (Item[id].type == ITEMTYPE_GOLD || (player->inventory[i].flags & INV_IDENTIFIED))
			continue;
		gSmitInfo[view][count].item = id;
		gSmitInfo[view][count].quantity = 1;
		gSmitIDENTIFY[view][count] = i;
		correspondingPCSlot[count] = i;
		count++;
	}
}

void ConvertPCREPAIRInventoryToSmit(int pc, int view)
{
	int i, id, count = 0, maxCondition;
	PC *player = &lpc[pc];

	memset(gSmitInfo[view], 0, sizeof(gSmitInfo[view]));
	memset(correspondingPCSlot, 0, sizeof(correspondingPCSlot));
	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		id = player->inventory[i].id;
		if (id && Item[id].type != ITEMTYPE_STORAGE) {
			if (count >= MAX_SHOPITEM)
				return;
			maxCondition = Item[id].condition.count * Item[id].condition.sides + Item[id].condition.bonus;
			if (Item[id].type == ITEMTYPE_GOLD || (Item[id].flags & ITEM_STACK) || player->inventory[i].condition >= maxCondition)
				continue;
			gSmitInfo[view][count].item = id;
			gSmitInfo[view][count].quantity = 1;
			gSmitIDENTIFY[view][count] = i;
			correspondingPCSlot[count] = i;
			count++;
		}
	}
	for (i = 0; i < PACK_NUMOF; i++) {
		id = player->inventory[i].id;
		if (id && Item[id].type != ITEMTYPE_STORAGE) {
			if (count >= MAX_SHOPITEM)
				return;
			maxCondition = Item[id].condition.count * Item[id].condition.sides + Item[id].condition.bonus;
			if (Item[id].type == ITEMTYPE_GOLD || (Item[id].flags & ITEM_STACK) || player->inventory[i].condition >= maxCondition)
				continue;
			gSmitInfo[view][count].item = id;
			gSmitInfo[view][count].quantity = 1;
			gSmitIDENTIFY[view][count] = i;
			correspondingPCSlot[count] = i;
			count++;
		}
	}
}

void AddItemToSmitInventory(int town, int item)
{
	int i;

	for (i = 0; i < MAX_SHOPITEM; i++) {
		if (gSmitInfo[town][i].item == item) {
			gSmitInfo[town][i].quantity++;
			return;
		}
		if (!gSmitInfo[town][i].item) {
			gSmitInfo[town][i].item = item;
			gSmitInfo[town][i].quantity = 1;
			gSmitIDENTIFY[town][i] = -1;
			return;
		}
	}
}

void PutItemInSmitInventory(ItemSlot *slot)
{
	int id = slot->id;

	if (id && !(slot->flags & INV_ENCHANTED) && Item[id].price > 0 && Item[id].type != ITEMTYPE_GOLD) {
		LoadSmitInventory(gTownNumber);
		AddItemToSmitInventory(gTownNumber, id);
		SaveSmitInventory(gTownNumber);
	}
}

void ReplenishSmitInventory(void)
{
}

char smitInvFilNam[32];

TrainType trainType[ABILITY_NUMOF + PCSKILL_NUMOF + TRAIT_NUMOF];
int gSmitNum;
int gArrowButtI;
int gSellFlag;
Bmp16 *gShopBack;

int gSmitGM[TOWN_NUMOF] = { GM_SMITTY, GM_DAMOSH, GM_STRUMBOLD };
StockEntry gSmitInitInv[MAX_SHOPITEM] = {
	{ 679, 15 }, { 24, 3 }, { 10, 7 }, { 92, 1 },
	{ 25, 2 }, { 11, 3 }, { 26, 4 }, { 107, 2 },
	{ 16, 3 }, { 425, 5 }, { 27, 4 }, { 558, 1 },
	{ 5, 10 }, { 557, 5 }, { 41, 99 }, { 42, 99 },
	{ 43, 99 }, { 598, 12 }, { 28, 3 }, { 29, 3 },
	{ 30, 3 }, { 31, 2 }, { 32, 2 }, { 36, 1 },
	{ 39, 1 }, { 150, 6 }, { 62, 3 }, { 63, 1 },
	{ 152, 1 }, { 537, 2 }, { 175, 4 }, { 97, 1 },
	{ 316, 99 }, { 780, 2 }
};

GuildItem gGuildItemData[118] = {
	{ 17, GUILD_WARRIOR, -1, 0, 0 }, { 562, GUILD_WARRIOR, -1, 1, 0 }, { 566, GUILD_WARRIOR, -1, 1, 0 },
	{ 563, GUILD_WARRIOR, -1, 2, 0 }, { 91, GUILD_WARRIOR, -1, 2, 0 }, { 567, GUILD_WARRIOR, -1, 2, 0 },
	{ 46, GUILD_WARRIOR, -1, 2, 0 }, { 126, GUILD_WARRIOR, -1, 3, 0 }, { 89, GUILD_WARRIOR, -1, 3, 0 },
	{ 125, GUILD_WARRIOR, -1, 4, 0 }, { 724, GUILD_WARRIOR, -1, 4, 0 }, { 131, GUILD_WARRIOR, -1, 3, 0 },
	{ 132, GUILD_WARRIOR, -1, 3, 0 }, { 134, GUILD_WARRIOR, -1, 4, 0 }, { 60, GUILD_WARRIOR, -1, 3, 0 },
	{ 130, GUILD_WARRIOR, -1, 3, 0 }, { 93, GUILD_WARRIOR, -1, 4, 0 }, { 590, GUILD_WARRIOR, -1, 5, 0 },
	{ 561, GUILD_WIZARD, -1, 2, 0 }, { 591, GUILD_WIZARD, -1, 5, 0 }, { 744, GUILD_WIZARD, -1, 2, 0 },
	{ 741, GUILD_WIZARD, -1, 3, 0 }, { 751, GUILD_WIZARD, -1, 3, 0 }, { 762, GUILD_WIZARD, -1, 1, 0 },
	{ 628, GUILD_WIZARD, -1, 4, 0 }, { 540, GUILD_WIZARD, -1, 2, 0 }, { 151, GUILD_WIZARD, -1, 4, 0 },
	{ 335, GUILD_WIZARD, -1, 1, 0 }, { 336, GUILD_WIZARD, -1, 1, 0 }, { 337, GUILD_WIZARD, -1, 2, 0 },
	{ 338, GUILD_WIZARD, -1, 2, 0 }, { 341, GUILD_WIZARD, -1, 4, 0 }, { 342, GUILD_WIZARD, -1, 6, 0 },
	{ 343, GUILD_WIZARD, -1, 3, 0 }, { 344, GUILD_WIZARD, -1, 4, 0 }, { 345, GUILD_WIZARD, -1, 5, 0 },
	{ 351, GUILD_WIZARD, -1, 1, 0 }, { 353, GUILD_WIZARD, -1, 2, 0 }, { 357, GUILD_WIZARD, -1, 4, 0 },
	{ 359, GUILD_WIZARD, -1, 5, 0 }, { 386, GUILD_WIZARD, -1, 1, 0 }, { 387, GUILD_WIZARD, -1, 1, 0 },
	{ 388, GUILD_WIZARD, -1, 2, 0 }, { 390, GUILD_WIZARD, -1, 2, 0 }, { 393, GUILD_WIZARD, -1, 3, 0 },
	{ 395, GUILD_WIZARD, -1, 4, 0 }, { 399, GUILD_WIZARD, -1, 6, 0 }, { 408, GUILD_WIZARD, -1, 4, 0 },
	{ 599, GUILD_PRIEST, -1, 3, 0 }, { 127, GUILD_PRIEST, -1, 4, 0 }, { 678, GUILD_PRIEST, -1, 2, 0 },
	{ 575, GUILD_PRIEST, -1, 2, 0 }, { 593, GUILD_PRIEST, -1, 5, 0 }, { 745, GUILD_PRIEST, -1, 3, 0 },
	{ 756, GUILD_PRIEST, -1, 4, 0 }, { 749, GUILD_PRIEST, -1, 5, 0 }, { 318, GUILD_PRIEST, -1, 1, 0 },
	{ 319, GUILD_PRIEST, -1, 1, 0 }, { 320, GUILD_PRIEST, -1, 1, 0 }, { 321, GUILD_PRIEST, -1, 2, 0 },
	{ 322, GUILD_PRIEST, -1, 2, 0 }, { 324, GUILD_PRIEST, -1, 4, 0 }, { 330, GUILD_PRIEST, -1, 5, 0 },
	{ 354, GUILD_PRIEST, -1, 1, 0 }, { 364, GUILD_PRIEST, -1, 6, 0 }, { 362, GUILD_PRIEST, -1, 6, 0 },
	{ 365, GUILD_PRIEST, -1, 6, 0 }, { 420, GUILD_PRIEST, -1, 1, 0 }, { 368, GUILD_PRIEST, -1, 1, 0 },
	{ 371, GUILD_PRIEST, -1, 1, 0 }, { 369, GUILD_PRIEST, -1, 2, 0 }, { 370, GUILD_PRIEST, -1, 2, 0 },
	{ 372, GUILD_PRIEST, -1, 3, 0 }, { 374, GUILD_PRIEST, -1, 4, 0 }, { 378, GUILD_PRIEST, -1, 4, 0 },
	{ 381, GUILD_PRIEST, -1, 6, 0 }, { 383, GUILD_PRIEST, -1, 6, 0 }, { 405, GUILD_PRIEST, -1, 1, 0 },
	{ 414, GUILD_PRIEST, -1, 6, 0 }, { 780, GUILD_THIEF, -1, 1, 0 }, { 781, GUILD_THIEF, -1, 2, 0 },
	{ 782, GUILD_THIEF, -1, 3, 0 }, { 716, GUILD_THIEF, -1, 4, 0 }, { 783, GUILD_THIEF, -1, 4, 0 },
	{ 784, GUILD_THIEF, -1, 5, 0 }, { 562, GUILD_THIEF, -1, 1, 0 }, { 680, GUILD_THIEF, -1, 2, 0 },
	{ 448, GUILD_THIEF, -1, 3, 0 }, { 509, GUILD_THIEF, -1, 3, 0 }, { 714, GUILD_THIEF, -1, 1, 0 },
	{ 124, GUILD_THIEF, -1, 2, 0 }, { 713, GUILD_THIEF, -1, 3, 0 }, { 712, GUILD_THIEF, -1, 4, 0 },
	{ 715, GUILD_THIEF, -1, 5, 0 }, { 592, GUILD_THIEF, -1, 6, 0 }, { 786, GUILD_THIEF, -1, 1, 0 },
	{ 787, GUILD_THIEF, -1, 3, 0 }, { 789, GUILD_THIEF, -1, 2, 0 }, { 791, GUILD_THIEF, -1, 1, 0 },
	{ 793, GUILD_THIEF, -1, 4, 0 }, { 794, GUILD_THIEF, -1, 4, 0 }, { 796, GUILD_THIEF, -1, 5, 0 },
	{ 797, GUILD_THIEF, -1, 6, 0 }, { 352, GUILD_THIEF, -1, 2, 0 }, { 403, GUILD_THIEF, -1, 2, 0 },
	{ 404, GUILD_THIEF, -1, 2, 0 }, { 409, GUILD_THIEF, -1, 5, 0 }, { 455, GUILD_BUSHI, -1, 1, 0 },
	{ 262, GUILD_BUSHI, -1, 2, 0 }, { 523, GUILD_BUSHI, -1, 3, 0 }, { 457, GUILD_BUSHI, -1, 4, 0 },
	{ 600, GUILD_BUSHI, -1, 3, 0 }, { 717, GUILD_BUSHI, -1, 3, 0 }, { 547, GUILD_BUSHI, -1, 4, 0 },
	{ 548, GUILD_BUSHI, -1, 4, 0 }, { 549, GUILD_BUSHI, -1, 4, 0 }, { 550, GUILD_BUSHI, -1, 4, 0 }
};

int trainTypeN = 0;
int itemEnchantN = 0;
int gBlockInput = 0;

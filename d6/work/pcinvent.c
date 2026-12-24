#include <stddef.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "graphobj.h"
#include "soundfx.h"
#include "spells.h"
#include "pcstatus.h"
#include "audioc.h"
#include "bmp16.h"
#include "cardctrl.h"
#include "combat.h"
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
#include "lmouse.h"
#include "menu.h"
#include "mousetim.h"
#include "msgreq.h"
#include "pccreate.h"
#include "pcmodel.h"
#include "pcskill.h"
#include "pcsttext.h"
#include "screen.h"
#include "shopball.h"
#include "soundefx.h"
#include "textmsg.h"
#include "townsmit.h"
#include "mouse.h"
#include "camera.h"
#include "window.h"
#include "terrain.h"
#include "pcinvent.h"

int gPCInvButtI, gPCInvButtN;
ShopBoxRec gShopBoxRec;
u8 itemPointerSURFACE[2 * ITEMCELL_SIZE * 4 * ITEMCELL_SIZE * 2];
Size itemPointerDELTA;
Point itemPointerPOS;

int gINVType = 0, gOpenPackSlot = -1, selectInvSlot = -1;
ItemSlot selectInvItem;
i16 gInventoryGrid[PACK_COLS][PACK_ROWS];
int gNewEquipmentFlag = 0, gNewPCInRobesFlag = 0;
Bmp16 itemPointerSAVEAREA;
int itemPointerMX, itemPointerMY;
Area EqSlotData[EQUIPSLOT_NUMOF] = {
	{ { 297, 18 }, { 26, 26 } },
	{ { 267, 18 }, { 26, 26 } },
	{ { 284, 48 }, { 53, 53 } },
	{ { 284, 108 }, { 53, 53 } },
	{ { 284, 168 }, { 53, 53 } },
	{ { 341, 78 }, { 26, 53 } },
	{ { 254, 48 }, { 26, 173 } },
	{ { 371, 48 }, { 53, 83 } },
	{ { 371, 135 }, { 53, 26 } },
	{ { 371, 165 }, { 53, 26 } },
	{ { 371, 195 }, { 53, 26 } },
	{ { 327, 18 }, { 26, 26 } },
	{ { 357, 18 }, { 26, 26 } },
	{ { 387, 18 }, { 26, 26 } },
	{ { 341, 48 }, { 26, 26 } },
	{ { 341, 135 }, { 26, 26 } },
	{ { 341, 165 }, { 26, 26 } },
	{ { 341, 195 }, { 26, 26 } }
};

int gEqSlotButtI, gEqSlotButtN;
Point savePointerPOS;
Size savePointerDELTA;
Bmp16 *gItemBox = NULL;
int gItemButtI, gItemButtN;
void LoadInv99Icon(int icon);
extern void D6_Bitmap_XDrawArea16(Bmp16 *, int, int, int, int, Canvas *, int, int);
extern void RedrawEquipSlot(PC *, int);
void DivvyItem(PC *pc, int slot, int x, int y);
void GroupAllItem(PC *pc, int slot);
extern int gWVFlag, gStatusPCIdx;
extern Bmp16 *gItemBoxIcon[ITEMBOX_NUMOF][NUM_BUTTSTATES];
extern struct CardRect *Card_OverlayArea(Point, Size);
extern int gStatusPCCameraIdx;
extern int gPCNextButtI, gPCNextButtN;
extern int gPCNextPress[];
extern Model *gModelPtr[MAX_MONMODEL + MAX_PC];
extern int gProcButtons;
char *PCItemName(PC *pc, int item, int slot, char *name);
extern Bmp16 *gParchTurn[NUM_BUTTSTATES];
char gItemBoxMessage[2][256];
int gItemOpPress[ITEMOP_NUMOF];
int gShopBoxOptionFlag = 0;
Bmp16 *gDivvyBack = NULL;
Bmp16 *gDivvyButt[2][NUM_BUTTSTATES];
int gItemBoxMessageTimer = 0;

Bmp16 *gIBorder[IBORDER_NUMOF];

void ItemBoxMessage(const char *first, const char *second, int timer)
{
	strcpy(gItemBoxMessage[0], first);
	strcpy(gItemBoxMessage[1], second);
	gItemBoxMessageTimer = timer;
}

int GetIDLevel(int item)
{
	int price = Item[item].price;

	if (price <= 0)
		return 0;
	if (price <= 100)
		return 1;
	if (price <= 250)
		return 2;
	if (price <= 500)
		return 3;
	if (price <= 1000)
		return 4;
	if (price <= 2500)
		return 5;
	if (price <= 5000)
		return 6;
	if (price <= 10000)
		return 7;
	if (price <= 15000)
		return 8;
	if (price <= 20000)
		return 9;
	if (price <= 25000)
		return 10;
	if (price <= 50000)
		return 11;
	return 12;
}

void IDAllOfAKind(PC *pc, int id)
{
	int i;

	for (i = 0; i < PACK_NUMOF; i++)
		if (pc->inventory[i].id == id)
			pc->inventory[i].flags |= INV_IDENTIFIED;
	for (i = 0; i < EQUIPSLOT_NUMOF; i++)
		if (pc->inventory[SLOT_EQUIP + i].id == id)
			pc->inventory[SLOT_EQUIP + i].flags |= INV_IDENTIFIED;
}

int gDivvyPress[4];

void TryToIDItem(PC *pc, int slot)
{
	int id = pc->inventory[slot].id;

	if (!id)
		return;
	if (pc->inventory[slot].flags & INV_IDENTIFIED) {
		ItemBoxMessage(pccrstr[89], "", 2000);
		return;
	}
	if (SkillLevel(pc, SKILL_ARTIFACTS) < GetIDLevel(id)) {
		ItemBoxMessage(pccrstr[90], "", 2000);
		return;
	}
	pc->inventory[slot].flags |= INV_IDENTIFIED;
	IDAllOfAKind(pc, id);
	ItemBoxMessage(pccrstr[89], "", 2000);
}

void TryToRepairItem(PC *pc, int slot)
{
	int id = pc->inventory[slot].id;
	int maximum, missing;

	if (!id)
		return;
	maximum = Item[id].condition.count * Item[id].condition.sides + Item[id].condition.bonus;
	if (maximum <= 0)
		return;
	missing = maximum - pc->inventory[slot].condition;
	if (missing <= 0) {
		ItemBoxMessage(pccrstr[89], "", 2000);
		return;
	}
	if (SkillLevel(pc, SKILL_FORGE) < GetIDLevel(id)) {
		ItemBoxMessage(pccrstr[90], "", 2000);
		return;
	}
	pc->inventory[slot].condition = maximum;
	ItemBoxMessage(pccrstr[89], "", 2000);
}

void UpperLowerCaseName(char *name)
{
	int i, length, capitalize = 1;

	length = strlen(name);
	for (i = 0; i < length; i++) {
		if (capitalize) {
			capitalize = 0;
			if (name[i] >= 'a' && name[i] <= 'z')
				name[i] -= 'a' - 'A';
		} else if ((name[i] < 'A' || name[i] > 'Z') &&
			(name[i] < 'a' || name[i] > 'z') && name[i] != '\'') {
			capitalize = 1;
		} else if (name[i] >= 'A' && name[i] <= 'Z') {
			name[i] += 'a' - 'A';
		}
	}
}

void InvokeTheItem(PC *pc, int slot)
{
	char title[256], detail[256];
	int id = pc->inventory[slot].id, value, school;
	int spell;

	if (!id)
		return;
	if (pc->inventory[slot].flags & INV_INVOKED) {
		ItemBoxMessage(pccrstr[90], "", 2000);
		return;
	}
	value = Item[id].invokeValue;
	detail[0] = title[0] = 0;
	switch (Item[id].invokeEffect) {
	case INVOKE_ABILITY:
		if (value >= 0 && value < ABILITY_NUMOF && pc->ability[value] < MAX_ABILITY) {
			pc->ability[value]++;
			sprintf(title, "*%s*", abilstr[value]);
			strcpy(detail, pccrstr[91]);
		}
		break;
	case INVOKE_SKILL:
		if (value > 0 && value < SKILL_NUMOF && XSkillLevel(pc, value) < MAX_SKILLLEVEL) {
			strcpy(detail, skillstr[value]);
			UpperLowerCaseName(detail);
			sprintf(title, "*%s*", detail);
			if (pc->skills[value] > 0)
				strcpy(detail, pccrstr[91]);
			else
				strcpy(detail, pccrstr[92]);
			pc->skills[value] += 100;
		}
		break;
	case INVOKE_TRAIT:
		if (value >= 0 && value < TRAIT_NUMOF) {
			GivePCTrait(pc, value);
			strcpy(detail, epowerstr[value]);
			UpperLowerCaseName(detail);
			sprintf(title, "*%s*", detail);
			strcpy(detail, pccrstr[92]);
		}
		break;
	case INVOKE_SPELL:
		if (value > 0 && value <= SPELL_NUMOF) {
			LearnSpell(pc, value);
			spell = ItemSpell(value);
			school = gSpellData[spell].school;
			sprintf(title, "*%s*", gSpellData[spell].name);
			sprintf(zStr, pccrstr[19], sptypestr[school]);
			sprintf(detail, "%s %s", zStr, pccrstr[92]);
			if (!pc->maxMana[school]) {
				pc->maxMana[school] = gSpellData[spell].manaCost;
				if (pc->maxMana[school] < MIN_SCHOOLMANA)
					pc->maxMana[school] = MIN_SCHOOLMANA;
				if (!gPCStatusFlag)
					pc->mana[school] = pc->maxMana[school];
			} else {
				pc->maxMana[school] += 10;
				if (pc->maxMana[school] < gSpellData[spell].manaCost)
					pc->maxMana[school] = gSpellData[spell].manaCost;
				if (!gPCStatusFlag)
					pc->mana[school] = pc->maxMana[school];
			}
		}
		break;
	}
	pc->inventory[slot].flags |= INV_INVOKED;
	if (Item[id].consume) {
		pc->inventory[slot].id = 0;
		gNewEquipmentFlag = 1;
		gNewPCInRobesFlag = PCInRobes(pc);
		ReEquip(pc);
		if (slot >= SLOT_EQUIP && slot <= INVENTORY_NUMOF)
			RedrawEquipSlot(pc, slot);
	}
	if (title[0])
		ItemBoxMessage(title, detail, 4000);
	else
		ItemBoxMessage(pccrstr[90], "", 2000);
}

char xMsg0[80], xMsg1[80], xMsg2[80], xMsg3[80], xMsg4[80], xMsg5[80], xMsg6[80];
char xMsg7[80], xMsg8[80], xMsg9[80], xMsg10[80];
Bmp16 *gDivvySkull;
int gDivvyButtI, gDivvyButtN;

void ItemIcon_ScaleXDraw16(Bmp16 *bitmap, Canvas *canvas, int x, int y, int cols, int rows, int save)
{
	int bottom, miny, column, used_width, last_x, used_height, width;
	int last_y, height, line, minx;
	float source_x, step_x, source_y, step_y;
	u8 *dest;
	u16 *row;

	if (cols < 1 || rows < 1)
		return;
	if (cols * rows > 2 * 4) {
		D6Debug("ERROR - Maximum ItemPointer Size (2x4) Exceeded!", 1);
		return;
	}
	minx = last_x = bitmap->size.width - 1;
	miny = last_y = bitmap->size.height - 1;
	bottom = column = 0;
	row = (u16 *)bitmap->surface;
	for (line = 0; line <= last_y; line++) {
		for (height = 0; height <= last_x; height++) {
			if (row[height]) {
				if (height < minx)
					minx = height;
				if (height > column)
					column = height;
				if (line < miny)
					miny = line;
				if (line > bottom)
					bottom = line;
			}
		}
		row += bitmap->size.width;
	}
	used_width = column - minx + 1;
	used_height = bottom - miny + 1;
	width = cols * ITEMCELL_SIZE - 1;
	height = rows * ITEMCELL_SIZE - 1;
	step_x = (float)used_width / width;
	step_y = (float)used_height / height;
	if (x < 0) {
		minx -= x * step_x;
		width += x;
		x = 0;
	} else if (x + width > SCREEN_WIDTH) {
		width = SCREEN_WIDTH - x;
		if (width < 1)
			return;
	}
	if (y < 0) {
		miny -= y * step_y;
		height += y;
		y = 0;
	} else if (y + height > SCREEN_HEIGHT) {
		height = SCREEN_HEIGHT - y;
		if (height < 1)
			return;
	}
	if (save) {
		itemPointerPOS.x = x;
		itemPointerPOS.y = y;
		itemPointerDELTA.width = width;
		itemPointerDELTA.height = height;
		itemPointerSAVEAREA.size.width = width;
		itemPointerSAVEAREA.size.height = height;
		itemPointerSAVEAREA.surface = itemPointerSURFACE;
		D6_Canvas_SaveArea(gCanvas, x, y, width, height, itemPointerSURFACE);
	}
	dest = canvas->surface + y * canvas->pitch + x * 2;
	source_y = (float)miny;
	for (; height > 0; height--) {
		row = (u16 *)(bitmap->surface + (int)source_y * (bitmap->size.width * 2)) + minx;
		source_x = 0;
		for (column = 0; column < width; column++) {
			if (row[(int)source_x])
				*(u16 *)(dest + column * 2) = row[(int)source_x];
			source_x += step_x;
		}
		source_y += step_y;
		dest += canvas->pitch;
	}
}

void ItemIcon_SplitDrawInv99(int icon, Canvas *canvas, int x, int y, int cols, int rows, int lower)
{
	Point at;
	int width, height, top, split;

	if (gI99Icon[icon]) {
		at.y = y;
		at.x = x;
		top = 0;
		width = gI99Icon[icon]->size.width;
		height = gI99Icon[icon]->size.height;
		split = rows * ITEMCELL_SIZE - 1;
		if (lower) {
			height -= split;
			if (height < 1)
				return;
			top = split;
		} else if (height > split)
			height = split;
		D6_Bitmap_XDrawArea16(gI99Icon[icon], 0, top, width, height, gCanvas, at.x, at.y);
	}
}

void ItemIcon_DrawInv99(int icon, Canvas *canvas, int x, int y, int cols, int rows, int save)
{
	Point at;
	int width, height;

	if (gI99Icon[icon]) {
		at.x = x;
		at.y = y;
		if (save) {
			width = gI99Icon[icon]->size.width;
			height = gI99Icon[icon]->size.height;
			if (x < 0) { width -= abs(x); x = 0; }
			else if (x + width > SCREEN_WIDTH)
				width = SCREEN_WIDTH - x;
			if (width < 1)
				return;
			if (y < 0) { height -= abs(y); y = 0; }
			else if (y + height > SCREEN_HEIGHT)
				height = SCREEN_HEIGHT - y;
			if (height < 1)
				return;
			itemPointerPOS.x = x;
			itemPointerPOS.y = y;
			itemPointerDELTA.width = width;
			itemPointerDELTA.height = height;
			itemPointerSAVEAREA.size.width = width;
			itemPointerSAVEAREA.size.height = height;
			itemPointerSAVEAREA.surface = itemPointerSURFACE;
			D6_Canvas_SaveArea(gCanvas, x, y, width, height, itemPointerSURFACE);
		}
		D6_Bitmap_XDraw16(gI99Icon[icon], gCanvas, at);
	} else
		ItemIcon_ScaleXDraw16(gItemIcon[icon], gCanvas, x, y, cols, rows, save);
}

void InvItemText(PC *pc, ItemSlot *slot, int line)
{
	char text[256];
	int item = slot->id;

	strcpy(text, InvName(slot));
	if (slot->flags & INV_CURSED) {
		strcat(text, " ");
		strcat(text, pccrstr[1]);
	}
	if (!IsItemUsableByPC(pc, item)) {
		strcat(text, " ");
		strcat(text, pccrstr[0]);
	}
	if (Item[item].flags & ITEM_STACK) {
		sprintf(zStr, pccrstr[5], slot->quantity);
		strcat(text, " - ");
		strcat(text, zStr);
	}
	DisplayInfoBarLine(text, line);
}

void LoadItemBox(void)
{
	gItemBox = Bmp16_LoadFromBMP("IBOX00.BMP");
	gIBorder[IBORDER_LEFT] = Bmp16_LoadFromBMP("IBORDERL.BMP");
	gIBorder[IBORDER_TOP] = Bmp16_LoadFromBMP("IBORDERT.BMP");
	gIBorder[IBORDER_RIGHT] = Bmp16_MaskLoadFromBMP("IBORDERR.BMP", BMP_COLORKEY);
	gIBorder[IBORDER_BOTTOM] = Bmp16_MaskLoadFromBMP("IBORDERB.BMP", BMP_COLORKEY);
}

void DoneItemBox(void)
{
	int i;

	if (gItemBox) {
		for (i = 0; i < IBORDER_NUMOF; i++) {
			Bitmap_Free(gIBorder[i]);
		}
		Bitmap_Free(gItemBox);
		gItemBox = NULL;
	}
}

int UpdateItemOp(void)
{
	int i, expired = 0;

	for (i = ITEMOP_CANCEL; i < ITEMOP_NUMOF; i++) {
		if (gItemOpPress[i] > 0) {
			if (gItemOpPress[i] > g_frameMS)
				gItemOpPress[i] -= g_frameMS;
			else {
				gItemOpPress[i] = 0;
				expired = 1;
			}
		}
	}
	return expired;
}

int ItemBoxOpList(PC *pc, int item, int slot, int op)
{
	int value = 0;
	int maximum;

	switch (op) {
	case ITEMOP_CANCEL:
		value = 1;
		break;
	case ITEMOP_INVOKE:
		if (!ItemIsRestricted(pc, item) && Item[item].invokeEffect > 0 &&
		    !(pc->inventory[slot].flags & INV_INVOKED))
			value = 1;
		if (pc->status)
			value = 0;
		break;
	case ITEMOP_DROP:
		if (gPCStatusFlag == 1)
			value = !(pc->inventory[slot].flags & INV_EQUIPPED);
		else {
			value = !(pc->inventory[slot].flags & INV_EQUIPPED);
			if (pc->inventory[slot].flags & INV_ENCHANTED)
				value = 0;
			if ((Item[item].flags & ITEM_QUEST) || (Item[item].flags & ITEM_NOSELL))
				value = 0;
		}
		break;
	case ITEMOP_READ:
		value = Item[item].textMsg > 0;
		break;
	case ITEMOP_IDENTIFY:
		value = !(pc->inventory[slot].flags & INV_IDENTIFIED) && pc->skills[SKILL_ARTIFACTS] > 0;
		if (pc->status)
			value = 0;
		break;
	case ITEMOP_REPAIR:
		value = Item[item].condition.count * Item[item].condition.sides;
		maximum = value + Item[item].condition.bonus;
		value = maximum - pc->inventory[slot].condition;
		if (value > 0 && pc->skills[SKILL_FORGE] > 0)
			value = 1;
		else
			value = 0;
		if (pc->status)
			value = 0;
		break;
	case ITEMOP_GROUP:
		value = 1;
		if (!(Item[item].flags & ITEM_STACK))
			value = 0;
		break;
	case ITEMOP_DIVVY:
		value = 1;
		if (!(Item[item].flags & ITEM_STACK) || pc->inventory[slot].quantity < 2)
			value = 0;
		break;
	}

	if (value == 1 && op && Item[item].type == ITEMTYPE_GOLD && !pc->inventory[slot].quantity)
		value = 0;
	return value;
}

void MakeEnchantStr(char *text, const char *name)
{
	if (text[0])
		strcat(text, " ");
	strcat(text, name);
}

int OutputItemText(char *text, int x, int y, int foreground, int shadow)
{
	if (text[0]) {
		Text_FGSGSTR(2, text, x, y, foreground, shadow);
		return y + 10;
	}
	return y;
}

char xMsg11[80], xMsg12[80];
char protectStr[RESIST_NUMOF][32];

int ItemBoxText(PC *pc, int x, int y, ItemSlot *held)
{
	int count, maximum, armor, resistance;
	int id = held->id;
	int minimum, part, weight, i, spell, value, attack;
	char *protection;

	if (!id)
		return y;
	xMsg0[0] = 0;
	xMsg1[0] = 0;
	xMsg2[0] = 0;
	xMsg3[0] = 0;
	xMsg4[0] = 0;
	xMsg5[0] = 0;
	xMsg6[0] = 0;
	xMsg7[0] = 0;
	xMsg8[0] = 0;
	xMsg9[0] = 0;
	xMsg10[0] = 0;
	xMsg11[0] = 0;
	xMsg12[0] = 0;
	if (held->flags & INV_CURSED)
		strcat(xMsg0, pccrstr[1]);
	if (!IsItemUsableByPC(pc, id)) {
		if (xMsg0[0])
			strcat(xMsg0, " ");
		strcat(xMsg0, pccrstr[0]);
	}
	switch (Item[id].type) {
	case ITEMTYPE_WEAPON:
		if (Item[id].flags & ITEM_2HANDED)
			strcpy(xMsg1, pccrstr[93]);
		else if (Item[id].flags & ITEM_2NDHAND)
			strcpy(xMsg1, pccrstr[94]);
		else
			sprintf(xMsg1, "%s %s", weaptypestr[Item[id].subtype], itemtypestr[Item[id].type]);
		if (Item[id].subtype != WEAPONTYPE_RANGE) {
			minimum = held->enchant.damage.count + held->enchant.damage.bonus;
			maximum = held->enchant.damage.count * held->enchant.damage.sides + held->enchant.damage.bonus;
			sprintf(xMsg2, pccrstr[2], minimum, maximum);
		}
		sprintf(xMsg3, pccrstr[95], skillstr[Item[id].skill]);
		sprintf(xMsg4, pccrstr[96], Item[id].minStrength);
		xMsg8[0] = 0;
		for (i = 0; i < MAX_ITEMEFFECT; i++) {
			if (Item[id].effects[i].kind) {
				if (!xMsg8[0])
					strcpy(xMsg8, pccrstr[97]);
				strcat(xMsg8, " ");
				attack = Item[id].effects[i].kind;
				strcat(xMsg8, satkstr[attack]);
			}
		}
		break;
	case ITEMTYPE_AMMO:
		minimum = held->enchant.damage.count + held->enchant.damage.bonus;
		maximum = held->enchant.damage.count * held->enchant.damage.sides + held->enchant.damage.bonus;
		sprintf(xMsg1, "%s %s", ammotypestr[Item[id].subtype], itemtypestr[Item[id].type]);
		sprintf(xMsg2, pccrstr[2], minimum, maximum);
		xMsg8[0] = 0;
		for (i = 0; i < MAX_ITEMEFFECT; i++) {
			if (Item[id].effects[i].kind) {
				if (!xMsg8[0])
					strcpy(xMsg8, pccrstr[97]);
				strcat(xMsg8, " ");
				attack = Item[id].effects[i].kind;
				strcat(xMsg8, satkstr[attack]);
			}
		}
		break;
	case ITEMTYPE_ARMOR:
		value = 0;
		if (Item[id].subtype >= 0 && Item[id].subtype < ARMORTYPE_NUMOF) {
			part = Item[id].subtype;
			if (part == ARMORTYPE_HELM)
				part = ARMORTYPE_HEAD;
			value = held->enchant.armor * ACBodyPart[part];
		}
		sprintf(xMsg1, "%s %s", amortypestr[Item[id].subtype], itemtypestr[Item[id].type]);
		sprintf(xMsg2, pccrstr[3], value / 100, value % 100);
		break;
	case ITEMTYPE_SHIELD:
		value = held->enchant.armor;
		sprintf(xMsg1, pccrstr[7], itemtypestr[Item[id].type], value >= 0 ? '+' : '-', abs(value));
		break;
	case ITEMTYPE_JEWELRY:
		strcpy(xMsg1, itemtypestr[Item[id].type]);
		armor = held->enchant.armor;
		xMsg2[0] = 0;
		if (armor)
			sprintf(xMsg2, pccrstr[8], armor >= 0 ? '+' : '-', abs(armor));
		break;
	case ITEMTYPE_GOLD:
		sprintf(xMsg1, pccrstr[4], held->quantity);
		break;
	case ITEMTYPE_SPECIAL:
	case ITEMTYPE_SCROLL:
	case ITEMTYPE_POTION:
	case ITEMTYPE_POWDER:
	case ITEMTYPE_KEY:
	case ITEMTYPE_BOOK:
	case ITEMTYPE_FOOD:
	case ITEMTYPE_STORAGE:
	case ITEMTYPE_LIGHT:
	case ITEMTYPE_INSTRUMENT:
	default:
		strcpy(xMsg1, itemtypestr[Item[id].type]);
		break;
	}
	if (Item[id].type != ITEMTYPE_GOLD) {
		if (Item[id].flags & ITEM_STACK) {
			weight = Item[id].weight * held->quantity;
			sprintf(xMsg5, pccrstr[6], weight / 10, weight % 10);
			sprintf(xMsg6, pccrstr[5], held->quantity);
		} else {
			weight = Item[id].weight;
			sprintf(xMsg5, pccrstr[6], weight / 10, weight % 10);
			if (held->enchant.spell && !(Item[id].attackKind & WEAPON_BOMB)) {
				spell = ItemSpell(held->enchant.spell);
				if (spell < SPELL_SPECIAL)
					sprintf(xMsg7, pccrstr[19], gSpellData[spell].name);
				else if (held->enchant.spell == SPELL_MAVINSWORD)
					strcpy(xMsg7, pccrstr[112]);
				else
					strcpy(xMsg7, pccrstr[113]);
				if (held->quantity > 0) {
					if (held->quantity == 1)
						sprintf(xMsg6, pccrstr[105], held->quantity);
					else
						sprintf(xMsg6, pccrstr[9], held->quantity);
				}
			}
		}
	}
	for (i = count = 0; i < RESIST_NUMOF; i++) {
		if (i == RESIST_PETRIFICATION || i == RESIST_EARTH || i == RESIST_WIND || i == RESIST_DISPEL || i == RESIST_CHARM)
			continue;
		resistance = held->enchant.resist[i];
		if (i == RESIST_ELEMENTS) {
			resistance += held->enchant.resist[RESIST_PETRIFICATION];
			resistance += held->enchant.resist[RESIST_EARTH];
			resistance += held->enchant.resist[RESIST_WIND];
			resistance /= 4;
		}
		if (resistance > 0) {
			protection = protectStr[count];
			strcpy(protection, pccrstr[98]);
			strcat(protection, " ");
			sprintf(zStr, "%s:%d%c", resiststr[i], resistance, '%');
			strcat(protection, zStr);
			count++;
		}
	}
	value = 100;
	maximum = Item[id].condition.count * Item[id].condition.sides + Item[id].condition.bonus;
	if (maximum)
		value = 100 * held->condition / maximum;
	if (value < 100)
		sprintf(xMsg10, pccrstr[99], 100 - value, '%');
	value = held->enchant.enchantLevel;
	if (value) {
		sprintf(zStr, pccrstr[10], value >= 0 ? '+' : '-', abs(value));
		MakeEnchantStr(xMsg11, zStr);
	}
	value = held->enchant.hitBonus;
	if (value) {
		sprintf(zStr, pccrstr[101], value >= 0 ? '+' : '-', abs(value));
		MakeEnchantStr(xMsg11, zStr);
	}
	value = held->enchant.damage.bonus;
	value -= Item[id].damage.bonus;
	if (value) {
		sprintf(zStr, pccrstr[100], value >= 0 ? '+' : '-', abs(value));
		MakeEnchantStr(xMsg11, zStr);
	}
	value = held->enchant.toughness;
	if (value) {
		sprintf(zStr, pccrstr[102], value, '%');
		MakeEnchantStr(xMsg9, zStr);
	}
	value = held->enchant.armor;
	value -= Item[id].armor;
	if (value) {
		sprintf(zStr, pccrstr[104], value >= 0 ? '+' : '-', abs(value));
		MakeEnchantStr(xMsg9, zStr);
	}
	value = held->enchant.regen;
	if (value) {
		sprintf(zStr, pccrstr[103], value >= 0 ? '+' : '-', abs(value));
		MakeEnchantStr(xMsg9, zStr);
	}
	if (!(held->flags & INV_IDENTIFIED)) {
		strcpy(xMsg2, pccrstr[106]);
		xMsg3[0] = 0;
		xMsg4[0] = 0;
		if (!(Item[id].flags & ITEM_STACK))
			xMsg6[0] = 0;
		xMsg7[0] = 0;
		xMsg8[0] = 0;
		for (i = 0; i < count; i++)
			protectStr[i][0] = 0;
		xMsg11[0] = 0;
		xMsg9[0] = 0;
	}
	y = OutputItemText(xMsg0, x, y, 39, COLOR_DARKRED);
	y = OutputItemText(xMsg1, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	y = OutputItemText(xMsg3, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	y = OutputItemText(xMsg4, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	y = OutputItemText(xMsg2, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	y = OutputItemText(xMsg8, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	protection = protectStr[0];
	for (i = 0; i < count; i++) {
		y = OutputItemText(protection, x, y, COLOR_GRAY, COLOR_DARKGRAY);
		protection += sizeof(protectStr[0]);
	}
	y = OutputItemText(xMsg11, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	y = OutputItemText(xMsg9, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	y = OutputItemText(xMsg7, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	y = OutputItemText(xMsg6, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	y = OutputItemText(xMsg10, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	y = OutputItemText(xMsg5, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	return y;
}

int ItemBoxReq(PC *pc, int field, int item, int slot, int draw)
{
	int center, y, borderWidth, count, originX, i, cols, height, rows;
	int originY, width, borderHeight;
	Point pos;
	char name[256];

	gItemButtI = field;
	originX = 205;
	gItemButtN = 0;
	originY = 160;
	if (gItemBoxMessageTimer > 0) {
		if (gItemBoxMessageTimer > g_frameMS)
			gItemBoxMessageTimer -= g_frameMS;
		else {
			gItemBoxMessageTimer = 0;
			gNewInfoReady = 1;
			draw = 1;
		}
	}
	if (draw) {
		pos.x = originX;
		pos.y = originY;
		D6_Bitmap_Draw16(gItemBox, gCanvas, pos);
		cols = icondata[Item[item].icon].width;
		rows = icondata[Item[item].icon].height;
		pos.x = originX + 14;
		pos.y = originY + 14;
		width = cols * ITEMCELL_SIZE;
		borderWidth = width + 13;
		height = rows * ITEMCELL_SIZE;
		borderHeight = height + 12;
		D6_Bitmap_DrawArea16(gIBorder[IBORDER_LEFT], 0, 0, 6, borderHeight, gCanvas, pos.x, pos.y);
		D6_Bitmap_DrawArea16(gIBorder[IBORDER_TOP], 0, 0, borderWidth, 6, gCanvas, pos.x, pos.y);
		pos.x = originX + 20 + width;
		D6_Bitmap_XDrawArea16(gIBorder[IBORDER_RIGHT], 0, 0, 7, borderHeight, gCanvas, pos.x, pos.y);
		pos.x = originX + 14;
		pos.y = originY + 20 + height;
		D6_Bitmap_XDrawArea16(gIBorder[IBORDER_BOTTOM], 0, 0, borderWidth - 7, 6, gCanvas, pos.x, pos.y);
		pos.x = originX + 20 + width;
		D6_Bitmap_XDrawArea16(gIBorder[IBORDER_BOTTOM], 223, 0, 7, 6, gCanvas, pos.x, pos.y);
		pos.x = originX + 20;
		pos.y = originY + 20;
		D6_Canvas_ShadeArea16(gCanvas, pos.x, pos.y, width, height);
		ItemIcon_DrawInv99(Item[item].icon, gCanvas, pos.x + 1, pos.y, cols, rows, 0);
		center = originX + 115 + (width + 21) / 2;
		SetDialogFontColor(FONT_DIALOG, DIALOGCOLOR_TAN);
		PCItemName(pc, item, slot, name);
		pos.x = center - Font_StrWidth(FONT_DIALOG, name) / 2;
		pos.y = originY + 18;
		Text_FGSTR(FONT_DIALOG, name, pos.x, pos.y, COLOR_GOLD);
		SetDialogFontColor(FONT_DIALOG, DIALOGCOLOR_WHITE);
		y = pos.y + 18;
		if (gItemBoxMessageTimer) {
			pos.y = y;
			if (gItemBoxMessage[0][0]) {
				pos.x = center - Font_StrWidth(2, gItemBoxMessage[0]) / 2 - 1;
				pos.y = OutputItemText(gItemBoxMessage[0], pos.x, pos.y, COLOR_GRAY, COLOR_DARKGRAY);
			}
			if (gItemBoxMessage[1][0]) {
				pos.x = center - Font_StrWidth(2, gItemBoxMessage[1]) / 2 - 1;
				pos.y = OutputItemText(gItemBoxMessage[1], pos.x, pos.y, COLOR_GRAY, COLOR_DARKGRAY);
			}
		} else
			ItemBoxText(pc, originX + 21 + width + 15, y, &pc->inventory[slot]);
	}
	item = pc->inventory[slot].id;
	if (!item) {
		gItemButtN = field - gItemButtI;
		return field;
	}
	for (i = count = 0; i < ITEMOP_NUMOF; i++) {
		if (!ItemBoxOpList(pc, item, slot, i))
			continue;
		pos.x = originX + 185 - 37 * (count % 4);
		pos.y = originY + 159 - 37 * (count / 4);
		if (draw)
			D6_Bitmap_Draw16(gItemBoxIcon[i][gItemOpPress[i] != 0], gCanvas, pos);
		buttX[field] = pos.x;
		buttY[field] = pos.y;
		buttVal[field] = i;
		SetMField(buttX[field], buttY[field], buttX[field] + gItemBoxIcon[0][BUTT_UP]->size.width,
			buttY[field] + gItemBoxIcon[0][BUTT_UP]->size.height);
		field++;
		count++;
	}
	gItemButtN = field - gItemButtI;
	return field;
}

void PCItemBox(PC *pc, int slot, int id)
{
	Point pos;
	float drop[3];
	int done, ownsText, requestUpdate, dirty;
	int field, header, hit, button, hoverOp, equipped;
	long i;

	if (!id)
		return;
	if (!gItemBox)
		LoadItemBox();
	for (i = 0; i < ITEMOP_NUMOF; i++)
		gItemOpPress[i] = 0;
	PCMShowModel(1, 1);
	InitStatText();
	ownsText = 0;
	gItemBoxMessageTimer = 0;
	nMouseFields = 0;
	gNewInfoReady = 1;
	dirty = 1;
	ClearKeyStates();
	ClearMouseButtons();
	requestUpdate = 0;
	gJumpModule = -1;
	gJumpTime = 0;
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
		header = 0;
		if (dirty) {
			DrawPCStatusHeader(pc);
			header = 1;
		}
		if (PCMAnimCheck(1) || gNewInfoReady || g_CardFlag)
			PCMShowModel(1, 1);
		if (gWVFlag)
			ShowWorldView(0);
		else {
			if (gTHWVFlag)
				DrawTownThumb(gTownThumb);
			CheckTextQueue();
		}
		if (CheckTextQuStatTxt()) {
			gNewInfoReady = 1;
			requestUpdate = 1;
		}
		dirty = gNewInfoReady;
		dirty |= UpdatePcstBookFields();
		dirty |= UpdateItemOp();
		ClearTarget();
		nMouseFields = 0;
		DisplayScribe(gNewInfoReady);
		if (!gPCStatusFlag) {
			DrawScrollGold(gStatusPCIdx);
			if (!gLexiRefresh)
				gLexiRefresh = gNewInfoReady;
			field = PCTownUpdate(gStatusPCIdx, 0);
		} else if (gPCStatusFlag == 1)
			field = PCUpdateCheck(gStatusPCIdx, 0);
		if (requestUpdate) {
			field = UseRequest(pc, 1, field);
			dirty = 1;
			requestUpdate = 0;
		}
		gMoveArrowButtN = gMoveArrowButtI = 0;
		DrawTextLip();
		if (!g_CardFlag)
			SetPcstBookFields(field, PCBOOK_INVENTORY, header | dirty);
		else
			SetPcstBookFields(field, PCBOOK_INVENTORY, 1);
		nMouseFields = 0;
		field = 0;
		gParchButtI = field;
		gParchButtN = 0;
		if (stattextFlag) {
			gItemButtI = 0;
			gItemButtN = 0;
			if (dirty) {
				DrawOvlydrop(OVLYDROP_PARCHMENT);
				DisplayStatText();
			}
			buttX[field] = 502;
			buttY[field] = 328;
			buttVal[field] = 0;
			pos.x = buttX[field];
			pos.y = buttY[field];
			if (dirty)
				D6_Bitmap_Draw16(gParchTurn[gParchPress != 0], gCanvas, pos);
			SetMField(buttX[field], buttY[field], buttX[field] + gParchTurn[BUTT_UP]->size.width,
				buttY[field] + gParchTurn[BUTT_UP]->size.height);
			field++;
			gParchButtN = field - gParchButtI;
		} else
			field = ItemBoxReq(pc, field, id, slot, dirty);
		hit = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);

		if (gJumpModule != -1) {
			if (gJumpTime > g_frameMS) {
				if (SB_Tag.field)
					gTagFlag = 1;
				gJumpTime -= g_frameMS;
			} else {
				if (SB_Tag.field)
					SB_FreeTag();
				switch (gJumpModule) {
				case ITEMOP_CANCEL:
					done = 1;
					break;
				case ITEMOP_DROP:
					equipped = (pc->inventory[slot].flags & INV_EQUIPPED) != 0;
					if (!equipped) {
						if (gPCStatusFlag == 1) {
							VectorCopy(gMonster[gStatusPCIdx].position, drop);
							drop[1] += gMonster[gStatusPCIdx].object->model->height;
							NetMsg_DROPITEM(pc->inventory[slot].id, drop,
								&pc->inventory[slot]);
						} else
							PutItemInSmitInventory(&pc->inventory[slot]);
						if (Item[id].type == ITEMTYPE_GOLD && slot == 0)
							pc->inventory[slot].quantity = 0;
						else
							pc->inventory[slot].id = 0;
						pc->gold = CountPCGold(pc);
						pc->carryLoad = CarryLoad(pc);
					}
					done = 1;
					break;
				case ITEMOP_READ:
					if (Item[id].textMsg) {
						if (!gTextMsgOpenFlag) {
							InitTextMessages();
							ownsText = 1;
						}
						QueueStatTextMsg(Item[id].textMsg, COLOR_WHITE);
					}
					requestUpdate = 1;
					break;
				case ITEMOP_DIVVY:
					DivvyItem(pc, slot, 205, 160);
					requestUpdate = 1;
					break;
				case ITEMOP_GROUP:
					GroupAllItem(pc, slot);
					requestUpdate = 1;
					break;
				case ITEMOP_IDENTIFY:
					TryToIDItem(pc, slot);
					break;
				case ITEMOP_REPAIR:
					TryToRepairItem(pc, slot);
					break;
				case ITEMOP_INVOKE:
					InvokeTheItem(pc, slot);
					requestUpdate = 1;
					break;
				}
				gJumpModule = -1;
				gJumpTime = 0;
				if (!pc->inventory[slot].id) {
					gJumpModule = ITEMOP_CANCEL;
					gJumpTime = 2000;
				}
				gNewInfoReady = 1;
			}
		} else if (hit) {
			if (BUTT_FIELD(hit, gParchButtI, gParchButtN)) {
				if (hit > 0) {
					gParchPress = 300;
					gNewInfoReady = 1;
				}
			} else if (BUTT_FIELD(hit, gItemButtI, gItemButtN)) {
				gTagFlag = 1;
				if (abs(hit) != SB_Tag.field) {
					button = abs(hit) - 1;
					hoverOp = buttVal[button];
					strcpy(gTagStr, bopstr[209 + hoverOp]);
					ButtonTag(button, gItemBoxIcon[0][BUTT_UP]->size.width / 2, 5, gTagStr);
				}
				if (hit > 0) {
					button = buttVal[abs(hit) - 1];
					switch (button) {
					case ITEMOP_CANCEL:
						Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
						gItemOpPress[button] = 200;
						gJumpModule = ITEMOP_CANCEL;
						gJumpTime = 300;
						break;
					case ITEMOP_DROP:
						Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
						gItemOpPress[button] = 200;
						gJumpModule = ITEMOP_DROP;
						gJumpTime = 300;
						break;
					case ITEMOP_INVOKE:
					case ITEMOP_IDENTIFY:
					case ITEMOP_REPAIR:
						if (pc->status) {
							Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
							break;
						}
					case ITEMOP_READ:
					case ITEMOP_DIVVY:
					case ITEMOP_GROUP:
						Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
						gItemOpPress[button] = 200;
						gJumpModule = button;
						gJumpTime = 300;
						break;
					}
					gNewInfoReady = 1;
					dirty = 0;
				} else
					hit = abs(hit);
			}
		}
		if (SB_Tag.field) {
			if (!gTagFlag)
				SB_FreeTag();
			else
				SB_DrawTag(1);
		}
		LexiRefresh();
		UpdateRefList();
		if (dirty)
			D6StatusUpdateWorldView();
		else if (gWVFlag || gTHWVFlag)
			UpdateWVWindow();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!done);

	g_CardOrderFlag = 1;
	if (SB_Tag.field)
		SB_FreeTag();
	if (ownsText)
		DoneTextMessages();
	ClearTarget();
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	gProcButtons = 0;
	gNewInfoReady = 1;
	gItemBoxMessageTimer = 0;
	ClearInfoBarLine(1);
}

void ShopBoxText(PC *pc, int x, int y, int id, int slot, int mode)
{
	int low, high, weight, count, spell, value, type;
	int minimum, maximum;
	int n, number, i;
	char *protection;

	xMsg0[0] = 0;
	xMsg1[0] = 0;
	xMsg2[0] = 0;
	xMsg3[0] = 0;
	xMsg4[0] = 0;
	xMsg5[0] = 0;
	xMsg6[0] = 0;
	xMsg7[0] = 0;
	xMsg8[0] = 0;
	xMsg9[0] = 0;
	xMsg10[0] = 0;
	xMsg11[0] = 0;
	xMsg12[0] = 0;
	if (!IsItemUsableByPC(pc, id))
		strcat(xMsg0, pccrstr[0]);
	switch (Item[id].type) {
	case ITEMTYPE_WEAPON:
		if (Item[id].flags & ITEM_2HANDED)
			strcpy(xMsg1, pccrstr[93]);
		else if (Item[id].flags & ITEM_2NDHAND)
			strcpy(xMsg1, pccrstr[94]);
		else
			sprintf(xMsg1, "%s %s", weaptypestr[Item[id].subtype], itemtypestr[Item[id].type]);
		if (Item[id].subtype != WEAPONTYPE_RANGE) {
			minimum = Item[id].damage.count + Item[id].damage.bonus;
			maximum = Item[id].damage.count * Item[id].damage.sides + Item[id].damage.bonus;
			sprintf(xMsg2, pccrstr[2], minimum, maximum);
		}
		sprintf(xMsg3, pccrstr[95], skillstr[Item[id].skill]);
		sprintf(xMsg4, pccrstr[96], Item[id].minStrength);
		xMsg8[0] = 0;
		for (i = 0; i < MAX_ITEMEFFECT; i++) {
			if (Item[id].effects[i].kind) {
				if (!xMsg8[0])
					strcpy(xMsg8, pccrstr[97]);
				strcat(xMsg8, " ");
				type = Item[id].effects[i].kind;
				strcat(xMsg8, satkstr[type]);
			}
		}
		break;
	case ITEMTYPE_AMMO:
		low = Item[id].damage.count + Item[id].damage.bonus;
		high = Item[id].damage.count * Item[id].damage.sides + Item[id].damage.bonus;
		sprintf(xMsg1, "%s %s", ammotypestr[Item[id].subtype], itemtypestr[Item[id].type]);
		sprintf(xMsg2, pccrstr[2], low, high);
		xMsg8[0] = 0;
		for (i = 0; i < MAX_ITEMEFFECT; i++) {
			if (Item[id].effects[i].kind) {
				if (!xMsg8[0])
					strcpy(xMsg8, pccrstr[97]);
				strcat(xMsg8, " ");
				number = Item[id].effects[i].kind;
				strcat(xMsg8, satkstr[number]);
			}
		}
		break;
	case ITEMTYPE_ARMOR:
		value = 0;
		if (Item[id].subtype >= 0 && Item[id].subtype < ARMORTYPE_NUMOF) {
			type = Item[id].subtype;
			if (type == ARMORTYPE_HELM)
				type = ARMORTYPE_HEAD;
			value = Item[id].armor * ACBodyPart[type];
		}
		sprintf(xMsg1, "%s %s", amortypestr[Item[id].subtype], itemtypestr[Item[id].type]);
		sprintf(xMsg2, pccrstr[3], value / 100, value % 100);
		break;
	case ITEMTYPE_SHIELD:
		value = Item[id].armor;
		sprintf(xMsg1, pccrstr[7], itemtypestr[Item[id].type], value >= 0 ? '+' : '-', abs(value));
		break;
	case ITEMTYPE_JEWELRY:
		strcpy(xMsg1, itemtypestr[Item[id].type]);
		xMsg2[0] = 0;
		value = Item[id].armor;
		if (value)
			sprintf(xMsg2, pccrstr[8], value >= 0 ? '+' : '-', abs(value));
		break;
	case ITEMTYPE_SPECIAL: case ITEMTYPE_SCROLL: case ITEMTYPE_POTION: case ITEMTYPE_POWDER: case ITEMTYPE_KEY: case ITEMTYPE_BOOK:
	case ITEMTYPE_STORAGE: case ITEMTYPE_LIGHT: case ITEMTYPE_INSTRUMENT:
		strcpy(xMsg1, itemtypestr[Item[id].type]);
		break;
	case ITEMTYPE_GOLD:
		break;
	case ITEMTYPE_FOOD:
	default:
		strcpy(xMsg1, itemtypestr[Item[id].type]);
		break;
	}
	if (Item[id].type != ITEMTYPE_GOLD) {
		if (Item[id].flags & ITEM_STACK) {
			n = Item[id].charges.count * Item[id].charges.sides + Item[id].charges.bonus;
			weight = Item[id].weight * n;
			sprintf(xMsg5, pccrstr[6], weight / 10, weight % 10);
			sprintf(xMsg6, pccrstr[5], n);
		} else {
			weight = Item[id].weight;
			sprintf(xMsg5, pccrstr[6], weight / 10, weight % 10);
			if (Item[id].spell && !(Item[id].attackKind & WEAPON_BOMB)) {
				spell = ItemSpell(Item[id].spell);
				if (spell < SPELL_SPECIAL)
					sprintf(xMsg7, pccrstr[19], gSpellData[spell].name);
				else if (Item[id].spell == SPELL_MAVINSWORD)
					strcpy(xMsg7, pccrstr[112]);
				else
					strcpy(xMsg7, pccrstr[113]);
				n = Item[id].charges.count * Item[id].charges.sides + Item[id].charges.bonus;
				if (n > 0) {
					if (n == 1)
						sprintf(xMsg6, pccrstr[105], n);
					else
						sprintf(xMsg6, pccrstr[9], n);
				}
			}
		}
	}
	for (i = count = 0; i < RESIST_NUMOF; i++) {
		if (i == RESIST_PETRIFICATION || i == RESIST_EARTH || i == RESIST_WIND || i == RESIST_DISPEL || i == RESIST_CHARM)
			continue;
		value = Item[id].resist[i];
		if (i == RESIST_ELEMENTS) {
			value += Item[id].resist[RESIST_PETRIFICATION];
			value += Item[id].resist[RESIST_EARTH];
			value += Item[id].resist[RESIST_WIND];
			value /= 4;
		}
		if (value > 0) {
			protection = protectStr[count];
			strcpy(protection, pccrstr[98]);
			strcat(protection, " ");
			sprintf(zStr, "%s:%d%c", resiststr[i], value, '%');
			strcat(protection, zStr);
			count++;
		}
	}
	value = Item[id].enchantLevel;
	if (value) {
		sprintf(zStr, pccrstr[10], value >= 0 ? '+' : '-', abs(value));
		MakeEnchantStr(xMsg11, zStr);
	}
	value = Item[id].hitBonus;
	if (value) {
		sprintf(zStr, pccrstr[101], value >= 0 ? '+' : '-', abs(value));
		MakeEnchantStr(xMsg11, zStr);
	}
	value = Item[id].toughness;
	if (value) {
		sprintf(zStr, pccrstr[102], value, '%');
		MakeEnchantStr(xMsg9, zStr);
	}
	value = Item[id].regen;
	if (value) {
		sprintf(zStr, pccrstr[103], value >= 0 ? '+' : '-', abs(value));
		MakeEnchantStr(xMsg9, zStr);
	}
	number = GetSaleItemPrice(pc, id, slot, mode);
	sprintf(xMsg10, pccrstr[109], number);
	y = OutputItemText(xMsg0, x, y, 39, COLOR_DARKRED);
	y = OutputItemText(xMsg1, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	y = OutputItemText(xMsg3, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	y = OutputItemText(xMsg4, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	y = OutputItemText(xMsg2, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	y = OutputItemText(xMsg8, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	protection = protectStr[0];
	for (n = 0; n < count; n++) {
		y = OutputItemText(protection, x, y, COLOR_GRAY, COLOR_DARKGRAY);
		protection += sizeof(protectStr[0]);
	}
	y = OutputItemText(xMsg11, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	y = OutputItemText(xMsg9, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	y = OutputItemText(xMsg7, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	y = OutputItemText(xMsg6, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	y = OutputItemText(xMsg5, x, y, COLOR_GRAY, COLOR_DARKGRAY);
	OutputItemText(xMsg10, x, y + 10, COLOR_GOLD, COLOR_BROWN);
}

int ShopBoxReq(PC *player, int field, int item, int slot, int draw, int mode)
{
	int width, originY;
	Point pos;
	int rows, count, cols, height, i;
	int borderWidth, bottom, borderHeight;
	char name[256];
	Size size;
	int icon;
	char text[256];
	int y, center, originX, price, x;

	gItemButtI = field;
	gItemButtN = 0;
	originX = 205;
	originY = 99;
	if (gShopBoxOptionFlag) {
		if (gItemBoxMessageTimer > 0) {
			if (gItemBoxMessageTimer > g_frameMS)
				gItemBoxMessageTimer -= g_frameMS;
			else {
				gItemBoxMessageTimer = 0;
				gNewInfoReady = 1;
				draw = 1;
			}
		}
	} else
		gItemBoxMessageTimer = 0;
	if (draw) {
		pos.x = originX;
		pos.y = originY;
		D6_Bitmap_Draw16(gItemBox, gCanvas, pos);
		icon = Item[item].icon;
		cols = icondata[icon].width;
		rows = icondata[icon].height;
		pos.x = originX + 14;
		pos.y = originY + 14;
		width = cols * ITEMCELL_SIZE;
		borderWidth = width + 13;
		height = rows * ITEMCELL_SIZE;
		borderHeight = height + 12;
		D6_Bitmap_DrawArea16(gIBorder[IBORDER_LEFT], 0, 0, 6, borderHeight, gCanvas, pos.x, pos.y);
		D6_Bitmap_DrawArea16(gIBorder[IBORDER_TOP], 0, 0, borderWidth, 6, gCanvas, pos.x, pos.y);
		pos.x = originX + 20 + width;
		D6_Bitmap_XDrawArea16(gIBorder[IBORDER_RIGHT], 0, 0, 7, borderHeight, gCanvas, pos.x, pos.y);
		pos.x = originX + 14;
		pos.y = originY + 20 + height;
		D6_Bitmap_XDrawArea16(gIBorder[IBORDER_BOTTOM], 0, 0, borderWidth - 7, 6, gCanvas, pos.x, pos.y);
		pos.x = originX + 20 + width;
		D6_Bitmap_XDrawArea16(gIBorder[IBORDER_BOTTOM], 223, 0, 7, 6, gCanvas, pos.x, pos.y);
		pos.x = originX + 20;
		pos.y = originY + 20;
		D6_Canvas_ShadeArea16(gCanvas, pos.x, pos.y, width, height);
		ItemIcon_DrawInv99(Item[item].icon, gCanvas, pos.x + 1, pos.y, cols, rows, 0);
		center = originX + 115 + (width + 21) / 2;
		SetDialogFontColor(FONT_DIALOG, DIALOGCOLOR_TAN);
		if (!mode)
			PCItemName(NULL, item, 0, name);
		else
			PCItemName(player, item, slot, name);
		pos.x = center - Font_StrWidth(FONT_DIALOG, name) / 2;
		pos.y = originY + 18;
		Text_FGSTR(FONT_DIALOG, name, pos.x, pos.y, COLOR_GOLD);
		SetDialogFontColor(FONT_DIALOG, DIALOGCOLOR_WHITE);
		y = pos.y + 18;
		if (gItemBoxMessageTimer) {
			pos.y = y;
			if (gItemBoxMessage[0][0]) {
				pos.x = center - Font_StrWidth(2, gItemBoxMessage[0]) / 2 - 1;
				pos.y = OutputItemText(gItemBoxMessage[0], pos.x, pos.y, COLOR_GRAY, COLOR_DARKGRAY);
			}
			if (gItemBoxMessage[1][0]) {
				pos.x = center - Font_StrWidth(2, gItemBoxMessage[1]) / 2 - 1;
				pos.y = OutputItemText(gItemBoxMessage[1], pos.x, pos.y, COLOR_GRAY, COLOR_DARKGRAY);
			}
		} else {
			x = originX + 21;
			if (!mode)
				ShopBoxText(player, x + cols * ITEMCELL_SIZE + 15, y, item, slot, mode);
			else {
				bottom = ItemBoxText(player, x + cols * ITEMCELL_SIZE + 15, y, &player->inventory[slot]);
				text[0] = 0;
				price = GetSaleItemPrice(player, item, slot, mode);
				switch (mode) {
				case SHOPMODE_IDENTIFY: sprintf(text, pccrstr[114], price); break;
				case SHOPMODE_REPAIR: sprintf(text, pccrstr[115], price); break;
				case SHOPMODE_SELL: sprintf(text, pccrstr[110], price); break;
				case SHOPMODE_ENCHANT:
				case SHOPMODE_BLESS: text[0] = 0; break;
				}
				if (*text) {
					x = originX + 21 + cols * ITEMCELL_SIZE + 15;
					OutputItemText(text, x, bottom + 10, COLOR_GOLD, COLOR_BROWN);
				}
			}
		}
	}
	if (gShopBoxOptionFlag) {
		for (i = count = 0; i < ITEMOP_NUMOF; i++) {
			if (i != 0 && i != mode + 1)
				continue;
			pos.x = originX + 185 - 37 * (count % 4);
			pos.y = originY + 159 - 37 * (count / 4);
			if (draw) {
				if (i == 0)
					D6_Bitmap_Draw16(gItemBoxIcon[i][gItemOpPress[i] != 0], gCanvas, pos);
				else
					D6_Bitmap_Draw16(gSqButt[gItemOpPress[i] != 0], gCanvas, pos);
			}
			buttX[field] = pos.x;
			buttY[field] = pos.y;
			buttVal[field] = i;
			SetMField(buttX[field], buttY[field], buttX[field] + gItemBoxIcon[0][BUTT_UP]->size.width,
				buttY[field] + gItemBoxIcon[0][BUTT_UP]->size.height);
			field++;
			count++;
		}
	}
	gItemButtN = field - gItemButtI;
	if (g_CardFlag) {
		pos.x = originX;
		pos.y = originY;
		size.width = gItemBox->size.width;
		size.height = gItemBox->size.height;
		Card_OverlayArea(pos, size);
	}
	return field;
}

void PCShopBoxDisplay(PC *pc, int item, int slot, int mode)
{
	int icon;

	if (item) {
		if (!gItemBox)
			LoadItemBox();
		gShopBoxRec.item = item;
		gShopBoxRec.pc = pc;
		gShopBoxRec.slot = slot;
		gShopBoxRec.mode = mode;
		gShopBoxOptionFlag = 0;
		icon = Item[item].icon;
		if (!gI99Icon[icon])
			LoadInv99Icon(icon);
		ShopBoxReq(pc, 0, item, slot, 1, mode);
	}
}

void InitShopBoxDisplay(void)
{
	gShopBoxRec.timer = 0;
	gShopBoxRec.pc = NULL;
	gShopBoxRec.item = 0;
}

void CheckShopBoxDisplay(void)
{
	if (gShopBoxRec.timer > g_frameMS)
		gShopBoxRec.timer -= g_frameMS;
	else
		InitShopBoxDisplay();
}

void DrawShopBoxDisplay(void)
{
	if (gShopBoxRec.timer > 0 && gShopBoxRec.pc && gShopBoxRec.item > 0)
		PCShopBoxDisplay(gShopBoxRec.pc, gShopBoxRec.item, gShopBoxRec.slot, gShopBoxRec.mode);
}

void PCShopBox(PC *pc, int slot, int id, int mode)
{
	long i;
	int icon, dirty, hit, button, done;

	if (!id)
		return;
	if (!gItemBox)
		LoadItemBox();
	icon = Item[id].icon;
	if (!gI99Icon[icon])
		LoadInv99Icon(icon);
	gShopBoxOptionFlag = 1;
	for (i = 0; i < ITEMOP_NUMOF; i++)
		gItemOpPress[i] = 0;
	gItemBoxMessageTimer = 0;
	gNewInfoReady = 1;
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	gJumpModule = -1;
	gJumpTime = 0;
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
		dirty = gNewInfoReady;
		gNewInfoReady = 0;
		dirty |= UpdateItemOp();
		nMouseFields = 0;
		ShopBoxReq(pc, 0, id, slot, dirty, mode);
		hit = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);

		if (gJumpModule != -1) {
			if (gJumpTime > g_frameMS) {
				if (SB_Tag.field)
					gTagFlag = 1;
				gJumpTime -= g_frameMS;
			} else {
				if (SB_Tag.field)
					SB_FreeTag();
				switch (gJumpModule) {
				case SHOPBOX_CANCEL:
					done = 1;
					break;
				default:
					done = 1;
					break;
				}
				gJumpModule = -1;
				gJumpTime = 0;
				gNewInfoReady = 1;
			}
		} else if (hit && BUTT_FIELD(hit, gItemButtI, gItemButtN)) {
			gTagFlag = 1;
			if (abs(hit) != SB_Tag.field) {
				button = abs(hit) - 1;
				strcpy(gTagStr, bopstr[218 + buttVal[button]]);
				ButtonTag(button, gItemBoxIcon[0][BUTT_UP]->size.width / 2, 5, gTagStr);
			}
			if (hit > 0) {
				button = buttVal[abs(hit) - 1];
				switch (button) {
				case SHOPBOX_CANCEL:
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					gItemOpPress[button] = 200;
					gJumpModule = SHOPBOX_CANCEL;
					gJumpTime = 200;
					break;
				default:
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					gItemOpPress[button] = 200;
					gJumpModule = button;
					gJumpTime = 200;
					break;
				}
				gNewInfoReady = 1;
				dirty = 0;
			} else
				button = abs(hit);
		}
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
	ClearTarget();
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	gProcButtons = 0;
	gNewInfoReady = 1;
	ClearInfoBarLine(1);
}

void DoneDivvyBack(void)
{
	int i;

	if (gDivvyBack) {
		for (i = 0; i < 2; i++) {
			Bitmap_Free(gDivvyButt[i][BUTT_UP]);
			Bitmap_Free(gDivvyButt[i][BUTT_DOWN]);
		}
		Bitmap_Free(gDivvySkull);
		Bitmap_Free(gDivvyBack);
		gDivvyBack = NULL;
	}
}

void LoadDivvyBack(void)
{
	gDivvyBack = Bmp16_LoadFromBMP("DIVVYER3.BMP");
	gDivvyButt[DIVVY_LEFT][BUTT_UP] = Bmp16_LoadFromBMP("LEFTSMALLUP.BMP");
	gDivvyButt[DIVVY_LEFT][BUTT_DOWN] = Bmp16_LoadFromBMP("LEFTSMALLDP.BMP");
	gDivvyButt[DIVVY_RIGHT][BUTT_UP] = Bmp16_LoadFromBMP("RIGHTSMALLUP.BMP");
	gDivvyButt[DIVVY_RIGHT][BUTT_DOWN] = Bmp16_LoadFromBMP("RIGHTSMALLDP.BMP");
	gDivvySkull = Bmp16_MaskLoadFromBMP("DIVSKULL.BMP", BMP_COLORKEY);
}

void DrawDivvyButt(int type, int column, int x, int y, int state, int update)
{
	Point pos;
	Size size;

	pos.x = x + 148 + column * 37;
	pos.y = y + 159;
	size.width = gMsgButt[MSGBUTT_YES][BUTT_UP]->size.width;
	size.height = gMsgButt[MSGBUTT_YES][BUTT_UP]->size.height;
	D6_Bitmap_Draw16(gMsgButt[type][state], gCanvas, pos);
	if (update)
		Screen_UpdateArea(pos, size);
}

int UpdateDivvy(void)
{
	int i, expired = 0;

	for (i = 0; i < 4; i++) {
		if (gDivvyPress[i]) {
			if (gDivvyPress[i] > g_frameMS)
				gDivvyPress[i] -= g_frameMS;
			else {
				gDivvyPress[i] = 0;
				expired = 1;
			}
		}
	}
	return expired;
}

int DivvyItemReq(PC *pc, int x, int y, int field, char *title,
	int slider, int left, int right, int draw)
{
	Point pos;
	int middle;
	int leftX, topY, pressed;
	Bmp16 *button;

	gDivvyButtI = field;
	gDivvyButtN = 0;
	leftX = x + 6;
	topY = y + 129;
	if (draw) {
		pos.x = leftX;
		pos.y = topY;
		D6_Bitmap_Draw16(gDivvyBack, gCanvas, pos);
		middle = x + 76;
		pos.y += 4;
		pos.x = middle - Font_StrWidth(7, title) / 2 + 1;
		Text_FGSTR(7, title, pos.x, pos.y, COLOR_GOLD);
		sprintf(zStr, "%d", left);
		Text_FGSTR(FONT_SCRIBE, zStr, x + 34 - Font_StrWidth(FONT_SCRIBE, zStr) / 2, y + 151, COLOR_WHITE);
		sprintf(zStr, "%d", right);
		Text_FGSTR(FONT_SCRIBE, zStr, x + 119 - Font_StrWidth(FONT_SCRIBE, zStr) / 2, y + 151, COLOR_WHITE);
	}
	pos.x = x + 12;
	pos.y = y + 172;
	if (draw) {
		pressed = gDivvyPress[0] != 0;
		D6_Bitmap_Draw16(gDivvyButt[DIVVY_LEFT][pressed], gCanvas, pos);
	}
	buttX[field] = pos.x;
	buttY[field] = pos.y;
	buttVal[field] = DIVVY_LEFT;
	SetMField(buttX[field], buttY[field], buttX[field] + gDivvyButt[DIVVY_LEFT][BUTT_UP]->size.width,
		buttY[field] + gDivvyButt[DIVVY_LEFT][BUTT_UP]->size.height);
	field++;
	pos.x = x + 123;
	pos.y = y + 172;
	if (draw) {
		pressed = gDivvyPress[1] != 0;
		D6_Bitmap_Draw16(gDivvyButt[DIVVY_RIGHT][pressed], gCanvas, pos);
	}
	buttX[field] = pos.x;
	buttY[field] = pos.y;
	buttVal[field] = DIVVY_RIGHT;
	SetMField(buttX[field], buttY[field], buttX[field] + gDivvyButt[DIVVY_RIGHT][BUTT_UP]->size.width,
		buttY[field] + gDivvyButt[DIVVY_RIGHT][BUTT_UP]->size.height);
	field++;
	pos.x = x + 32 + slider;
	pos.y = y + 171;
	if (draw)
		D6_Bitmap_XDraw16(gDivvySkull, gCanvas, pos);
	buttX[field] = pos.x;
	buttY[field] = pos.y;
	buttVal[field] = DIVVY_SKULL;
	SetMField(buttX[field], buttY[field], buttX[field] + gDivvySkull->size.width,
		buttY[field] + gDivvySkull->size.height);
	field++;
	if (draw)
		DrawDivvyButt(2, 0, x, y, gDivvyPress[2] != 0, 0);
	buttX[field] = x + 148;
	buttY[field] = y + 159;
	buttVal[field] = DIVVY_YES;
	SetMField(buttX[field], buttY[field], buttX[field] + gMsgButt[MSGBUTT_YES][BUTT_UP]->size.width,
		buttY[field] + gMsgButt[MSGBUTT_YES][BUTT_UP]->size.height);
	field++;
	if (draw)
		DrawDivvyButt(3, 1, x, y, gDivvyPress[3] != 0, 0);
	button = gMsgButt[MSGBUTT_YES][BUTT_UP];
	buttX[field] = x + 185;
	buttY[field] = y + 159;
	buttVal[field] = DIVVY_NO;
	SetMField(buttX[field], buttY[field], buttX[field] + button->size.width,
		buttY[field] + button->size.height);
	field++;
	gDivvyButtN = field - gDivvyButtI;
	return field;
}

int DragDivvySkull(PC *pc, int x, int y, char *title, int slider, int left, int right, int total)
{
	int delta, redraw, field, last, down, cursor;

	delta = x + 32 + slider - gMousepos.x;
	PCMShowModel(1, 1);
	redraw = gNewInfoReady = 1;
	down = GetMouseButton(MOUSEBUTT_LEFT);
	while (down) {
		if (g_CardFlag) {
			g_CardOrderFlag = -1;
			Card_InitScene();
		}
		CheckW95Msg();
		if (redraw)
			DrawPCStatusHeader(pc);
		if (PCMAnimCheck(1) || gNewInfoReady || g_CardFlag)
			PCMShowModel(1, 1);
		if (gWVFlag)
			ShowWorldView(0);
		else if (gTHWVFlag)
			DrawTownThumb(gTownThumb);
		redraw = gNewInfoReady;
		redraw |= UpdatePcstBookFields();
		ClearTarget();
		nMouseFields = 0;
		if (!gPCStatusFlag) {
			DrawScrollGold(gStatusPCIdx);
			if (!gLexiRefresh)
				gLexiRefresh = gNewInfoReady;
			field = PCTownUpdate(gStatusPCIdx, 0);
		} else if (gPCStatusFlag == 1)
			field = PCUpdateCheck(gStatusPCIdx, 0);
		gMoveArrowButtN = gMoveArrowButtI = 0;
		DrawTextLip();
		SetPcstBookFields(field, PCBOOK_INVENTORY, redraw);
		nMouseFields = 0;
		field = DivvyItemReq(pc, x, y, 0, title, slider, left, right, redraw);
		nMouseFields = 0;
		if (GetMouseButton(MOUSEBUTT_LEFT)) {
			cursor = gMousepos.x;
			slider = cursor + delta - x - 32;
			if (slider < 0)
				slider = 0;
			else if (slider > MAX_DIVVYSLIDER)
				slider = MAX_DIVVYSLIDER;
			if (slider != last)
				gNewInfoReady = 1;
			last = slider;
		}
		left = total - (total + 1) * slider / MAX_DIVVYSLIDER;
		if (left < 0)
			left = 0;
		else if (left > total)
			left = total;
		right = total - left;
		LexiRefresh();
		down = GetMouseButton(MOUSEBUTT_LEFT);
		if (redraw)
			D6StatusUpdateWorldView();
		else if (gWVFlag || gTHWVFlag)
			UpdateWVWindow();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	g_CardOrderFlag = 1;
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	return slider;
}

void DivvyItem(PC *pc, int slot, int x, int y)
{
	int slider, field, newSlot, dirty, hit, amount[2], painted, total;
	int done, id, delay;
	char title[256];
	ItemSlot *source, *copy;

	source = &pc->inventory[slot];
	id = source->id;
	if (!id || !(Item[id].flags & ITEM_STACK) || source->quantity < 2)
		return;
	newSlot = GetNewInvSlot(pc, id);
	if (newSlot == -1) {
		D6WarnSpoke(spokestr[62], gStatusPCIdx, MSGREQ_STATUS);
		return;
	}
	if (!gDivvyBack)
		LoadDivvyBack();
	total = source->quantity;
	slider = 35;
	amount[0] = total - (total + 1) * slider / MAX_DIVVYSLIDER;
	if (amount[0] < 0)
		amount[0] = 0;
	else if (amount[0] > total)
		amount[0] = total;
	amount[1] = total - amount[0];
	copy = &pc->inventory[newSlot];
	memcpy(copy, source, sizeof(*copy));
	copy->flags &= ~INV_EQUIPPED;
	strcpy(title, pccrstr[111]);
	source->quantity = amount[0];
	copy->quantity = amount[1];
	gDivvyPress[3] = gDivvyPress[2] = gDivvyPress[1] = gDivvyPress[0] = 0;
	sprintf(zStr, spokestr[63], InvName(source));
	DisplayInfoBarLine(zStr, 1);
	PCMShowModel(1, 1);
	dirty = gNewInfoReady = 1;
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	delay = 0;
	done = 0;
	do {
		if (g_CardFlag) {
			g_CardOrderFlag = -1;
			Card_InitScene();
		}
		CheckW95Msg();
		painted = 0;
		if (dirty) {
			DrawPCStatusHeader(pc);
			painted = 1;
		}
		if (PCMAnimCheck(1) || gNewInfoReady || g_CardFlag)
			PCMShowModel(1, 1);
		if (gWVFlag)
			ShowWorldView(0);
		else if (gTHWVFlag)
			DrawTownThumb(gTownThumb);
		dirty = gNewInfoReady;
		dirty |= UpdatePcstBookFields();
		dirty |= UpdateDivvy();
		ClearTarget();
		nMouseFields = 0;
		if (!gPCStatusFlag) {
			DrawScrollGold(gStatusPCIdx);
			if (!gLexiRefresh)
				gLexiRefresh = gNewInfoReady;
			field = PCTownUpdate(gStatusPCIdx, 0);
		} else if (gPCStatusFlag == 1)
			field = PCUpdateCheck(gStatusPCIdx, 0);
		gMoveArrowButtN = gMoveArrowButtI = 0;
		DrawTextLip();
		SetPcstBookFields(field, PCBOOK_INVENTORY, dirty | painted);
		nMouseFields = 0;
		field = DivvyItemReq(pc, x, y, 0, title, slider, amount[0], amount[1], dirty);
		hit = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (delay) {
			if (delay > g_frameMS)
				delay -= g_frameMS;
			else { done = 1; delay = 0; }
		} else if (hit && BUTT_FIELD(hit, gDivvyButtI, gDivvyButtN) && hit > 0) {
			switch (buttVal[abs(hit) - 1]) {
			case DIVVY_LEFT:
				if (amount[1] > 0) {
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					amount[0]++;
					amount[1]--;
					slider = MAX_DIVVYSLIDER - amount[0] * MAX_DIVVYSLIDER / total;
					gDivvyPress[0] = 300;
				}
				break;
			case DIVVY_RIGHT:
				if (amount[0] > 0) {
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					amount[1]++;
					amount[0]--;
					slider = MAX_DIVVYSLIDER - amount[0] * MAX_DIVVYSLIDER / total;
					gDivvyPress[1] = 300;
				}
				break;
			case DIVVY_SKULL:
				slider = DragDivvySkull(pc, x, y, title, slider, amount[0], amount[1], total);
				amount[0] = total - (total + 1) * slider / MAX_DIVVYSLIDER;
				if (amount[0] < 0)
					amount[0] = 0;
				else if (amount[0] > total)
					amount[0] = total;
				amount[1] = total - amount[0];
				break;
			case DIVVY_YES:
				Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
				gDivvyPress[2] = 1000;
				source->quantity = amount[0];
				copy->quantity = amount[1];
				delay = 300;
				if (!source->quantity || !copy->quantity) {
					source->quantity = amount[0] + amount[1];
					copy->id = 0;
				}
				break;
			case DIVVY_NO:
				Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
				delay = 300;
				gDivvyPress[3] = 1000;
				source->quantity = amount[0] + amount[1];
				copy->id = 0;
				break;
			}
			gNewInfoReady = 1;
			dirty = 0;
		}
		LexiRefresh();
		if (dirty)
			D6StatusUpdateWorldView();
		else if (gWVFlag || gTHWVFlag)
			UpdateWVWindow();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!done);
	g_CardOrderFlag = 1;
	ClearTarget();
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	gProcButtons = 0;
	gNewInfoReady = 1;
	ClearInfoBarLine(1);
}

char *PCItemName(PC *pc, int item, int slot, char *name)
{
	ItemRec *def = Item;

	def += item;
	if (pc) {
		if ((pc->inventory[slot].flags & INV_IDENTIFIED) || (pc->inventory[slot].flags & INV_ENCHANTED))
			strcpy(name, pc->inventory[slot].enchant.name);
		else
			strcpy(name, def->alternateName);
	} else {
		strcpy(name, def->name);
	}
	return name;
}

int ItemIsRestricted(PC *pc, int item)
{
	int spell, school, rank, ordinal;

	if (!IsItemUsableByPC(pc, item))
		return 1;
	if (Item[item].type == ITEMTYPE_BOOK && Item[item].invokeEffect == INVOKE_SPELL) {
		spell = ItemSpell(Item[item].invokeValue);
		school = gSpellData[spell].school;
		rank = gSpellData[spell].rank;
		ordinal = gSpellData[spell].ordinal;
		if (pc->known[school][rank - 1] &
		    (1U << (ordinal - 1)))
			return -1;
		if (rank > SpellLevelTest(pc, school))
			return 1;
	}
	return 0;
}

int ItemIsUsable(PC *pc, int item, int slot)
{
	int usable;

	if (Item[item].attackKind & WEAPON_BOMB)
		return 0;
	usable = Item[item].usable > 0 || pc->inventory[slot].enchant.spell > 0;
	if (ItemIsRestricted(pc, item) > 0)
		usable = 0;
	return usable;
}

int ItemIsResource(PC *pc, int slot)
{
	int item = pc->inventory[slot].id;

	if (item && Item[item].type == ITEMTYPE_STORAGE) {
		if (gINVType == 0)
			return Item[item].subtype + 1;
		return -(Item[item].subtype + 1);
	}
	return 0;
}

int ItemIsEquipable(PC *pc, int slot)
{
	int item = pc->inventory[slot].id;

	if (ItemIsRestricted(pc, item) > 0)
		return 0;
	switch (Item[item].type) {
	case ITEMTYPE_WEAPON:
	case ITEMTYPE_AMMO:
	case ITEMTYPE_ARMOR:
	case ITEMTYPE_SHIELD:
	case ITEMTYPE_JEWELRY:
	case ITEMTYPE_LIGHT:
		return 1;
	}
	return 0;
}

int EncumberClass(PC *pc)
{
	if (pc->carryLoad <= pc->capacity)
		return 0;
	if (pc->carryLoad < pc->capacity * 1.33)
		return 1;
	return 2;
}

int CheckEquipItem(PC *pc, int slot)
{
	int item, other, icon;

	if (selectInvSlot == -1)
		return 0;
	item = selectInvItem.id;
	if (!item)
		return 0;
	if (!IsItemUsableByPC(pc, item))
		return -1;
	switch (Item[item].type) {
	case ITEMTYPE_WEAPON:
		if ((Item[item].flags & ITEM_2NDHAND) || (Item[item].flags & ITEM_WIDE)) {
			if (slot != SLOT_SHIELD)
				return -1;
			other = SLOT_WEAPON;
		} else if (Item[item].subtype == WEAPONTYPE_HAND) {
			if (slot != SLOT_WEAPON)
				return -1;
			other = SLOT_SHIELD;
		} else if (Item[item].subtype == WEAPONTYPE_THROWING) {
			if (slot != SLOT_SHIELD && slot != SLOT_QUIVER && slot != SLOT_QUIVER + 1 && slot != SLOT_QUIVER + 2)
				return -1;
			if (slot != SLOT_SHIELD)
				return 0;
			other = SLOT_WEAPON;
		} else {
			if (slot != SLOT_SHIELD)
				return -1;
			other = SLOT_WEAPON;
		}
		if (pc->inventory[other].id) {
			if (Item[item].flags & ITEM_2HANDED)
				return -1;
			if (Item[pc->inventory[other].id].flags & ITEM_2HANDED)
				return -1;
		}
		break;
	case ITEMTYPE_ARMOR:
		switch (Item[item].subtype) {
		case ARMORTYPE_BODY: if (slot != SLOT_BODY) return -1; break;
		case ARMORTYPE_LEG: if (slot != SLOT_LEGS) return -1; break;
		case ARMORTYPE_HEAD: if (slot != SLOT_COIF) return -1; break;
		case ARMORTYPE_HAND: if (slot != SLOT_HANDS) return -1; break;
		case ARMORTYPE_FOOT: if (slot != SLOT_FEET) return -1; break;
		case ARMORTYPE_HELM: if (slot != SLOT_HELM) return -1; break;
		}
		if ((Item[item].flags & ITEM_FULLSUIT) && pc->inventory[SLOT_LEGS].id)
			return -1;
		break;
	case ITEMTYPE_JEWELRY:
		switch (Item[item].subtype) {
		case JEWELTYPE_RING: if (slot != SLOT_RING && slot != SLOT_RING + 1) return -1; break;
		case JEWELTYPE_AMULET: if (slot != SLOT_AMULET) return -1; break;
		case JEWELTYPE_BRACELET: if (slot != SLOT_BRACELET) return -1; break;
		case JEWELTYPE_HELD: if (slot != SLOT_SHIELD) return -1; break;
		}
		break;
	case ITEMTYPE_AMMO:
		if (slot != SLOT_QUIVER && slot != SLOT_QUIVER + 1 && slot != SLOT_QUIVER + 2)
			return -1;
		break;
	case ITEMTYPE_SHIELD:
		if (slot != SLOT_SHIELD)
			return -1;
		other = SLOT_WEAPON;
		if (pc->inventory[other].id) {
			if (Item[item].flags & ITEM_2HANDED)
				return -1;
			if (Item[pc->inventory[other].id].flags & ITEM_2HANDED)
				return -1;
		}
		break;
	case ITEMTYPE_SPECIAL: case ITEMTYPE_SCROLL: case ITEMTYPE_POTION: case ITEMTYPE_POWDER: case ITEMTYPE_KEY: case ITEMTYPE_BOOK: case ITEMTYPE_FOOD:
		if (slot != SLOT_BELT && slot != SLOT_BELT + 1 && slot != SLOT_BELT + 2)
			return -1;
		icon = Item[item].icon;
		if (icondata[icon].width > 1 || icondata[icon].height > 1)
			return -1;
		break;
	case ITEMTYPE_LIGHT:
		if (slot != SLOT_SHIELD)
			return -1;
		other = SLOT_WEAPON;
		if (pc->inventory[other].id) {
			if (Item[item].flags & ITEM_2HANDED)
				return -1;
			if (Item[pc->inventory[other].id].flags & ITEM_2HANDED)
				return -1;
		}
		break;
	case ITEMTYPE_INSTRUMENT:
	default:
		return -1;
	}
	return 0;
}

unsigned GetValidEquipSlots(PC *pc, int item)
{
	int icon;
	unsigned mask;

	if (!item)
		return 0;
	if (!IsItemUsableByPC(pc, item))
		return 0;
	mask = 0;
	switch (Item[item].type) {
	case ITEMTYPE_WEAPON:
		if ((Item[item].flags & ITEM_2NDHAND) || (Item[item].flags & ITEM_WIDE))
			mask |= SLOTBIT_SHIELD;
		else if (Item[item].subtype == WEAPONTYPE_HAND)
			mask = SLOTBIT_WEAPON;
		else if (Item[item].subtype == WEAPONTYPE_THROWING)
			mask = SLOTBIT_SHIELD | SLOTBIT_QUIVER;
		else
			mask = SLOTBIT_SHIELD;
		break;
	case ITEMTYPE_ARMOR:
		switch (Item[item].subtype) {
		case ARMORTYPE_BODY: mask = SLOTBIT_BODY; break;
		case ARMORTYPE_LEG: mask = SLOTBIT_LEGS; break;
		case ARMORTYPE_HEAD: mask = SLOTBIT_COIF; break;
		case ARMORTYPE_HAND: mask = SLOTBIT_HANDS; break;
		case ARMORTYPE_FOOT: mask = SLOTBIT_FEET; break;
		case ARMORTYPE_HELM: mask = SLOTBIT_HELM; break;
		}
		break;
	case ITEMTYPE_JEWELRY:
		switch (Item[item].subtype) {
		case JEWELTYPE_RING: mask = SLOTBIT_RING; break;
		case JEWELTYPE_AMULET: mask = SLOTBIT_AMULET; break;
		case JEWELTYPE_BRACELET: mask = SLOTBIT_BRACELET; break;
		case JEWELTYPE_HELD: mask = SLOTBIT_SHIELD; break;
		}
		break;
	case ITEMTYPE_AMMO: mask = SLOTBIT_QUIVER; break;
	case ITEMTYPE_SHIELD: case ITEMTYPE_LIGHT: mask = SLOTBIT_SHIELD; break;
	case ITEMTYPE_SPECIAL: case ITEMTYPE_SCROLL: case ITEMTYPE_POTION: case ITEMTYPE_POWDER: case ITEMTYPE_KEY: case ITEMTYPE_BOOK: case ITEMTYPE_FOOD:
		icon = Item[item].icon;
		if (icondata[icon].width > 1 || icondata[icon].height > 1)
			return 0;
		mask |= SLOTBIT_BELT;
		break;
	case ITEMTYPE_INSTRUMENT:
		break;
	default:
		return 0;
	}
	return mask;
}

int CheckInventoryGrid(int origin, int width, int height)
{
	int x, y;

	for (y = 0; y < height; y++)
		for (x = 0; x < width; x++) {
			if (origin % PACK_COLS + x >= PACK_COLS || origin / PACK_COLS + y >= PACK_ROWS)
				return -1;
			if (gInventoryGrid[origin % PACK_COLS + x][origin / PACK_COLS + y] != -1)
				return -1;
		}
	return 0;
}

void FillInventoryGrid(int origin, int width, int height)
{
	int x, y;

	for (y = 0; y < height; y++)
		for (x = 0; x < width; x++)
			gInventoryGrid[origin % PACK_COLS + x][origin / PACK_COLS + y] = origin;
}

void ClearInventoryGrid(void)
{
	int x, y;

	for (y = 0; y < PACK_ROWS; y++)
		for (x = 0; x < PACK_COLS; x++)
			gInventoryGrid[x][y] = -1;
}

void MakeInventoryGrid(PC *pc)
{
	int i, item, icon, width, height;

	ClearInventoryGrid();
	for (i = 0; i < PACK_NUMOF; i++) {
		item = pc->inventory[i].id;
		if (item) {
			icon = Item[item].icon;
			width = icondata[icon].width;
			height = icondata[icon].height;
			FillInventoryGrid(i, width, height);
		}
	}
}

int MakeInventory(PC *pc, int type, int field, int first, int top, int draw)
{
	int id, n, left, itemId, baseY, i, limit, index, icon, slot, cols;
	int rows, condition, maximum, boxWidth, color, burden;
	Size size;
	unsigned valid = 0;
	Point at, pos;

	if (selectInvSlot != -1)
		valid = GetValidEquipSlots(pc, selectInvItem.id);
	gPCInvButtI = field;
	gPCInvButtN = 0;
	n = 0;
	ClearInventoryGrid();
	left = OVLYDROP_X;
	baseY = OVLYDROP_Y;
	if (!type) {
		first = 0;
		limit = PACK_NUMOF;
	}
	for (i = first; i < limit; i++, n++) {
		pos.x = left + 16 + n % PACK_COLS * ITEMCELL_SIZE;
		pos.y = baseY + 33 + n / PACK_COLS * ITEMCELL_SIZE;
		buttX[field] = pos.x;
		buttY[field] = pos.y;
		buttVal[field] = i;
		itemId = pc->inventory[i].id;
		if (itemId) {
			icon = Item[itemId].icon;
			size.width = icondata[icon].width;
			size.height = icondata[icon].height;
			FillInventoryGrid(i, size.width, size.height);
			if (draw)
				ItemIcon_DrawInv99(Item[itemId].icon, gCanvas, pos.x, pos.y, size.width, size.height, 0);
		}
		SetMField(buttX[field], buttY[field], buttX[field] + ITEMCELL_SIZE, buttY[field] + ITEMCELL_SIZE);
		field++;
	}

	gPCInvButtN = field - gPCInvButtI;
	gEqSlotButtI = field;
	gEqSlotButtN = 0;
	for (index = n = 0; index < EQUIPSLOT_NUMOF; index++, n++) {
		pos.x = left + EqSlotData[n].pos.x;
		pos.y = baseY + EqSlotData[n].pos.y;
		buttX[field] = pos.x;
		buttY[field] = pos.y;
		buttVal[field] = index;
		slot = index + SLOT_EQUIP;
		id = pc->inventory[slot].id;
		if (id) {
			icon = Item[id].icon;
			if (icon == ITEMICON_TORCH2)
				icon = ITEMICON_TORCH;
			cols = icondata[icon].width;
			rows = icondata[icon].height;
			at.y = pos.y;
			if (index == SLOT_SHIELD - SLOT_EQUIP)
				at.y += (3 - rows) * ITEMCELL_SIZE;
			if (draw) {
				D6_Canvas_ShadeArea16(gCanvas, pos.x, pos.y, EqSlotData[n].size.width, EqSlotData[n].size.height);
				if (slot == SLOT_BODY)
					ItemIcon_SplitDrawInv99(icon, gCanvas, pos.x, at.y, cols, 2, 0);
				else
					ItemIcon_DrawInv99(icon, gCanvas, pos.x, at.y, cols, rows, 0);
				condition = 100;
				maximum = Item[id].condition.count * Item[id].condition.sides + Item[id].condition.bonus;
				if (maximum)
					condition = pc->inventory[slot].condition * 100 / maximum;
				if (condition < 90)
					D6_Canvas_OutLArea(gCanvas, pos.x - 1, pos.y - 1, EqSlotData[n].size.width + 2,
						EqSlotData[n].size.height + 2, COLOR_RED);
			}
		}
		if (slot == SLOT_LEGS && (id = pc->inventory[SLOT_BODY].id)) {
			icon = Item[id].icon;
			ItemIcon_SplitDrawInv99(icon, gCanvas, pos.x, pos.y, icondata[icon].width, 2, 1);
		}
		if (valid & (1U << index))
			D6_Canvas_OutLArea(gCanvas, pos.x - 1, pos.y - 1, EqSlotData[n].size.width + 2,
				EqSlotData[n].size.height + 2, COLOR_GREEN);
		boxWidth = EqSlotData[n].size.width;
		SetMField(buttX[field], buttY[field], boxWidth + buttX[field], EqSlotData[n].size.height + buttY[field]);
		field++;
	}

	gEqSlotButtN = field - gEqSlotButtI;
	pc->carryLoad = CarryLoad(pc);
	if (draw) {
		color = COLOR_MIDGRAY;
		burden = EncumberClass(pc);
		if (burden > 1)
			color = COLOR_RED;
		else if (burden > 0)
			color = COLOR_YELLOW;
		sprintf(zStr, spokestr[64], pc->carryLoad / 10, pc->capacity / 10);
		Text_FGSTR(3, zStr, 528 - Font_StrWidth(3, zStr), 365, color);
	}
	return field;
}

void MakeItemPointer(int slot, int item)
{
	int icon;

	if (item) {
		icon = Item[item].icon;
		itemPointerMX = icondata[icon].width * ITEMCELL_SIZE / 2;
		itemPointerMY = icondata[icon].height * ITEMCELL_SIZE / 2;
	}
}

void RestorePointer(void)
{
	UseMousePointer(mousePtr[MPTR_POINT]);
	gMouseNoDraw = 0;
	itemPointerMX = 0;
	itemPointerMY = 0;
}

void GiveTheItem(PC *source, PC *target, int player)
{
	int item = selectInvItem.id, accepted, slot, amount, cursed;

	if (!item)
		return;
	if (source == target) {
		Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
		return;
	}
	cursed = (selectInvItem.flags & INV_EQUIPPED) != 0;
	if (cursed) {
		Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
		sprintf(zStr, spokestr[90], InvName(&selectInvItem));
		CombatMessage(0, zStr, 1000, COLOR_WHITE);
		return;
	}
	if (Item[item].type == ITEMTYPE_STORAGE) {
		Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
		return;
	}
	if (selectInvSlot == -1)
		return;
	accepted = 0;
	if (!gPCStatusFlag) {
		slot = GiveItemToPC(target, -1, item, ITEMINIT_COPY, &selectInvItem, &amount);
		if (slot >= 0)
			accepted = 1;
	} else {
		slot = GiveItemToPC(target, player, item, ITEMINIT_COPY, &selectInvItem, &amount);
		accepted = 1;
	}
	if (slot <= -1) {
		Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
		sprintf(zStr, spokestr[91], target->name);
		CombatMessage(0, zStr, 1000, COLOR_WHITE);
	} else {
		sprintf(zStr, spokestr[92], target->name, InvName(&selectInvItem));
		CombatMessage(0, zStr, 1000, COLOR_WHITE);
	}
	if (accepted) {
		selectInvSlot = -1;
		selectInvItem.id = 0;
		RestorePointer();
		source->gold = CountPCGold(source);
		source->carryLoad = CarryLoad(source);
		gNewInfoReady = 1;
	}
}

void RedrawEquipSlot(PC *pc, int slot)
{
	Point at, lower;
	int cols, id, maximum, x, percent, rows, y, icon, valid;
	Size size;

	valid = 0;
	if (selectInvSlot != -1)
		valid = GetValidEquipSlots(pc, selectInvItem.id);
	slot -= SLOT_EQUIP;
	x = EqSlotData[slot].pos.x + OVLYDROP_X;
	y = EqSlotData[slot].pos.y + OVLYDROP_Y;
	D6_Bitmap_DrawArea16(gOvlydrop, EqSlotData[slot].pos.x - 1, EqSlotData[slot].pos.y - 1,
		EqSlotData[slot].size.width + 2, EqSlotData[slot].size.height + 2, gCanvas, x - 1, y - 1);
	lower.x = OVLYDROP_X + EqSlotData[3].pos.x;
	lower.y = OVLYDROP_Y + EqSlotData[3].pos.y;
	slot += SLOT_EQUIP;
	if (slot == SLOT_BODY) {
		id = pc->inventory[SLOT_LEGS].id;
		if (id) {
			size.width = icondata[Item[id].icon].width;
			size.height = icondata[Item[id].icon].height;
			ItemIcon_DrawInv99(Item[id].icon, gCanvas, lower.x, lower.y, size.width, size.height, 0);
		}
	}
	id = pc->inventory[slot].id;
	if (id) {
		icon = Item[id].icon;
		if (icon == ITEMICON_TORCH2)
			icon = ITEMICON_TORCH;
		cols = icondata[icon].width;
		rows = icondata[icon].height;
		at.y = y;
		if (slot == SLOT_SHIELD)
			at.y += (3 - rows) * ITEMCELL_SIZE;
		D6_Canvas_ShadeArea16(gCanvas, x, y, EqSlotData[slot - SLOT_EQUIP].size.width, EqSlotData[slot - SLOT_EQUIP].size.height);
		if (slot == SLOT_BODY) {
			ItemIcon_SplitDrawInv99(icon, gCanvas, x, y, cols, 2, 0);
			ItemIcon_SplitDrawInv99(icon, gCanvas, lower.x, lower.y, cols, 2, 1);
		} else
			ItemIcon_DrawInv99(icon, gCanvas, x, at.y, cols, rows, 0);
		percent = 100;
		maximum = Item[id].condition.count * Item[id].condition.sides + Item[id].condition.bonus;
		if (maximum)
			percent = 100 * pc->inventory[slot].condition / maximum;
		if (percent < 90)
			D6_Canvas_OutLArea(gCanvas, x - 1, y - 1, EqSlotData[slot - SLOT_EQUIP].size.width + 2,
				EqSlotData[slot - SLOT_EQUIP].size.height + 2, COLOR_RED);
	}
	if (slot == SLOT_LEGS && (id = pc->inventory[SLOT_BODY].id)) {
		ItemIcon_SplitDrawInv99(Item[id].icon, gCanvas, x, y, icondata[Item[id].icon].width, 2, 1);
	}
	if (selectInvSlot != -1) {
		if (valid & (1 << (slot - SLOT_EQUIP)))
			D6_Canvas_OutLArea(gCanvas, x - 1, y - 1, EqSlotData[slot - SLOT_EQUIP].size.width + 2,
				EqSlotData[slot - SLOT_EQUIP].size.height + 2, COLOR_GREEN);
		InvItemText(pc, &selectInvItem, 1);
		ItemIcon_DrawInv99(Item[selectInvItem.id].icon, gCanvas, gMousepos.x - itemPointerMX,
			gMousepos.y - itemPointerMY, icondata[Item[selectInvItem.id].icon].width,
			icondata[Item[selectInvItem.id].icon].height, 1);
	}
	Screen_Update();
	if (itemPointerPOS.x != -1) {
		D6_Bitmap_Draw16(&itemPointerSAVEAREA, gCanvas, itemPointerPOS);
		savePointerPOS = itemPointerPOS;
		itemPointerPOS.y = itemPointerPOS.x = -1;
		savePointerDELTA = itemPointerDELTA;
	}
}

void PickUpItem(PC *pc, int slot)
{
	int item = pc->inventory[slot].id;

	if (!item || (Item[item].type == ITEMTYPE_GOLD && !slot && !pc->inventory[slot].quantity))
		return;
	memcpy(&selectInvItem, &pc->inventory[slot], sizeof(ItemSlot));
	selectInvItem.flags &= ~INV_EQUIPPED;
	if (Item[item].type == ITEMTYPE_GOLD && !slot)
		pc->inventory[slot].quantity = 0;
	else
		pc->inventory[slot].id = 0;
	selectInvSlot = slot;
	MakeItemPointer(slot, item);
}

int PickUpPutDownItem(PC *pc, int slot)
{
	int icon, width, height;

	if (selectInvSlot != -1) {
		icon = Item[selectInvItem.id].icon;
		width = icondata[icon].width;
		height = icondata[icon].height;
		if (CheckInventoryGrid(slot, width, height) == -1) {
			Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
			return -1;
		}
		memcpy(&pc->inventory[slot], &selectInvItem, sizeof(ItemSlot));
		selectInvSlot = -1;
		selectInvItem.id = 0;
		RestorePointer();
	}
	return 0;
}

int EquipPutDownItem(PC *pc, int slot)
{
	if (selectInvSlot != -1) {
		memcpy(&pc->inventory[slot], &selectInvItem, sizeof(ItemSlot));
		selectInvSlot = -1;
		selectInvItem.id = 0;
		RestorePointer();
	}
	return 0;
}

void PickUpSlotSelect(PC *pc, int slot)
{
	int item = pc->inventory[slot].id, x, y;

	if (selectInvSlot == -1) {
		if (item) {
			if (Item[item].type == ITEMTYPE_STORAGE) {
				if (!gINVType) {
					gOpenPackSlot = slot;
					gINVType = 1;
				} else {
					gINVType = 0;
					gOpenPackSlot = -1;
				}
			} else
				PickUpItem(pc, slot);
		}
	} else if (!item) {
		x = gMousepos.x - itemPointerMX + 14;
		y = gMousepos.y - itemPointerMY + 14;
		slot = (x - 116) / ITEMCELL_SIZE + (y - 169) / ITEMCELL_SIZE * PACK_COLS;
		if (slot < 0 || slot >= PACK_NUMOF)
			Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
		else
			PickUpPutDownItem(pc, slot);
	} else if (!TryToGroupItem(pc, slot))
		Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
}

void EquipSlotSelect(PC *pc, int slot)
{
	int item;
	ItemSlot previous;
	ItemSlot *current;

	gNewEquipmentFlag = 0;
	gNewPCInRobesFlag = PCInRobes(pc);
	item = pc->inventory[slot].id;
	if (selectInvSlot == -1) {
		if (item) {
			if (pc->inventory[slot].flags & INV_CURSED)
				Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
			else {
				PickUpItem(pc, slot);
				gNewEquipmentFlag = 1;
				ReEquip(pc);
				RedrawEquipSlot(pc, slot);
			}
		}
	} else {
		current = &pc->inventory[slot];

		if (!item) {
			if (!CheckEquipItem(pc, slot)) {
				EquipPutDownItem(pc, slot);
				gNewEquipmentFlag = 1;
				ReEquip(pc);
				RedrawEquipSlot(pc, slot);
				if (pc->inventory[slot].flags & INV_CURSED)
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
			} else
				Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
		} else if (!TryToGroupItem(pc, slot)) {
			if (!(pc->inventory[slot].flags & INV_CURSED) && !CheckEquipItem(pc, slot)) {
				memcpy(&previous, current, sizeof(ItemSlot));
				memcpy(current, &selectInvItem, sizeof(ItemSlot));
				memcpy(&selectInvItem, &previous, sizeof(ItemSlot));
				selectInvItem.flags &= ~INV_EQUIPPED;
				MakeItemPointer(slot, item);
				gNewEquipmentFlag = 1;
				ReEquip(pc);
				RedrawEquipSlot(pc, slot);
				if (pc->inventory[slot].flags & INV_CURSED)
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
			} else
				Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
		}
	}
}

void GroupAllItem(PC *pc, int slot)
{
	int i, item = pc->inventory[slot].id;

	if (!item || !(Item[item].flags & ITEM_STACK))
		return;
	for (i = 1; i < PACK_NUMOF; i++) {
		if (i == slot || pc->inventory[i].id != item)
			continue;
		if (pc->inventory[slot].flags & INV_ENCHANTED) {
			if (!(pc->inventory[i].flags & INV_ENCHANTED) ||
			    memcmp(&pc->inventory[slot].enchant, &pc->inventory[i].enchant, sizeof(ItemEnchantment)))
				continue;
		} else if (pc->inventory[i].flags & INV_ENCHANTED) {
			continue;
		}
		if (pc->inventory[i].flags & INV_IDENTIFIED)
			pc->inventory[slot].flags |= INV_IDENTIFIED;
		pc->inventory[slot].quantity += pc->inventory[i].quantity;
		pc->inventory[i].id = 0;
	}
}

int TryToGroupItem(PC *pc, int slot)
{
	int id;

	if (slot == -1)
		return 0;
	id = pc->inventory[slot].id;
	if (!id)
		return 0;
	if (selectInvSlot == -1)
		return 0;
	if (selectInvItem.id != id)
		return 0;
	if (!(Item[id].flags & ITEM_STACK))
		return 0;
	if (pc->inventory[slot].flags & INV_ENCHANTED) {
		if (!(selectInvItem.flags & INV_ENCHANTED))
			return 0;
		if (memcmp(&pc->inventory[slot].enchant, &selectInvItem.enchant, sizeof(ItemEnchantment)))
			return 0;
	} else if (selectInvItem.flags & INV_ENCHANTED) {
		return 0;
	}
	if (selectInvItem.flags & INV_IDENTIFIED)
		pc->inventory[slot].flags |= INV_IDENTIFIED;
	pc->inventory[slot].quantity += selectInvItem.quantity;
	selectInvSlot = -1;
	selectInvItem.id = 0;
	RestorePointer();
	ReEquip(pc);
	return 1;
}

int UseRequest(PC *pc, int redraw, int field)
{
	gPCInvButtI = field;
	gParchButtI = field;
	gPCInvButtN = 0;
	gParchButtN = 0;
	if (!stattextFlag) {
		if (redraw)
			DrawOvlydrop(OVLYDROP_INVENTORY);
		field = MakeInventory(pc, gINVType, field, 273, 173, redraw);
	}
	return field;
}

int LPCSTATUSPrevButton(int member)
{
	int i;

	for (i = 0; i < gLocalN && gLocalI[i] != member; i++)
		;
	i--;
	return gLocalI[(i + gLocalN) % gLocalN];
}

int LPCSTATUSNextButton(int member)
{
	int i;

	for (i = 0; i < gLocalN && gLocalI[i] != member; i++)
		;
	i = (i + 1) % gLocalN;
	return gLocalI[i];
}

int PCOKToSelect(int member)
{
	if (!gMonster[member].active)
		return 0;
	if (pc[member].owner != gLocalPlayer)
		return 0;
	if (gMonster[member].affliction[AFFLICT_POSSESSED] || gMonster[member].affliction[AFFLICT_INSANE])
		return 0;
	return 1;
}

int PCSTATUSPrevButton(int member)
{
	int i;

	for (i = 0; i < gPartyN && gPartyI[i] != member; i++)
		;
	i--;
	for (i = (i + gPartyN) % gPartyN; gPartyI[i] != member; i = (i - 1 + gPartyN) % gPartyN) {
		if (PCOKToSelect(gPartyI[i]))
			return gPartyI[i];
	}
	return member;
}

int PCSTATUSNextButton(int member)
{
	int i;

	for (i = 0; i < gPartyN && gPartyI[i] != member; i++)
		;
	for (i = (i + 1) % gPartyN; gPartyI[i] != member; i = (i + 1) % gPartyN) {
		if (PCOKToSelect(gPartyI[i]))
			return gPartyI[i];
	}
	return member;
}

void LoadInv99Icon(int icon)
{
	char filename[256];

	if (!gI99Icon[icon]) {
		sprintf(filename, "I99Icon/%s.bmp", icondata[icon].name);
		if (_access(filename, 0) == 0)
			gI99Icon[icon] = Bmp16_MaskLoadFromBMP(filename, BMP_COLORKEY);
	}
}

void LoadPCInv99Icons(PC *pc)
{
	int i, id;

	LoadInv99Icon(47);
	for (i = 0; i < PACK_NUMOF; i++) {
		id = pc->inventory[i].id;
		if (id)
			LoadInv99Icon(Item[id].icon);
	}
	for (i = 0; i < EQUIPSLOT_NUMOF; i++) {
		id = pc->inventory[SLOT_EQUIP + i].id;
		if (id)
			LoadInv99Icon(Item[id].icon);
	}
}

int PCInventory(PC *pcRecord, int index, int context)
{
	Point pos;
	int slot, value, lastField, header, modelIndex, info, item, over;
	int ownsText, button, rename, field, lastItem, op, edge, result;
	int changed, done, hit, dirty, model, lastSlot;
	ItemSlot *slots;
	char text[256];
	Size size;

	if (gPCStatusFlag) {
		g_CardDupBackBuffer = 1;
		Card_SetTimerThread(CARDTIMER_START);
	}
	gNewEquipmentFlag = 0;
	gNewPCInRobesFlag = PCInRobes(pcRecord);
	UseMousePointer(mousePtr[MPTR_HOURGLASS]);
	gStatusPCIdx = index;
	ClearKeyStates();
	ClearMouseButtons();
	pcRecord->gold = CountPCGold(pcRecord);
	changed = 0;
	InitPCStatusHeader(pcRecord);
	InitStatText();
	gWVFlag = 0;
	gTHWVFlag = 0;
	gDivvyBack = NULL;
	gItemBox = NULL;
	LoadPCInv99Icons(pcRecord);
	model = 0;
	modelIndex = gStatusPCIdx + MAX_MONMODEL;
	if (gPCStatusFlag == 1) {
		gWVFlag = 1;
		gStatusPCCameraIdx = context;
		InitWVCamera(context);
		EFX_Camera = &WVCamera;
		if (gPCModel)
			model = gPCMModelInUse = 1;
	} else {
		if (gTownThumb)
			gTHWVFlag = 1;
		model = 1;
		if (!gPCModel) {
			PCMInit(pcRecord, 0, 0, PCMODEL_Y, 0, PCMODEL_LIGHT);
			PCMGetModel(gStatusPCIdx);
		}
		gPCMModelInUse = 1;
	}
	ReEquip(pcRecord);
	gPCModelATime = 0;
	gSpecialPointer = -1;
	ownsText = 0;
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	lastField = 0;
	gINVType = 0;
	selectInvSlot = -1;
	gJumpModule = -1;
	gJumpTime = 0;
	lastSlot = -1;
	lastItem = -1;
	gNewInfoReady = 1;
	itemPointerPOS.y = itemPointerPOS.x = -1;
	dirty = 1;
	savePointerPOS.x = -1;
	savePointerPOS.y = -1;
	info = 1;
	result = 1;
	selectInvItem.id = 0;
	Card_SetTimerThread(CARDTIMER_STOP);
	rename = 0;
	done = 0;
	slots = pcRecord->inventory;
	do {
		if (g_CardFlag) {
			g_CardOrderFlag = -1;
			Card_InitScene();
		}
		CheckW95Msg();
		gTagFlag = 0;
		if (SB_Tag.field)
			SB_EraseTag(0);
		if (itemPointerPOS.x != -1) {
			D6_Bitmap_Draw16(&itemPointerSAVEAREA, gCanvas, itemPointerPOS);
			savePointerPOS = itemPointerPOS;
			itemPointerPOS.y = itemPointerPOS.x = -1;
			savePointerDELTA = itemPointerDELTA;
		}
		header = 0;
		if (dirty) {
			header = 1;
			DrawPCStatusHeader(pcRecord);
		}
		if (PCMAnimCheck(1) || gNewInfoReady || g_CardFlag)
			PCMShowModel(1, 1);
		if (gWVFlag)
			ShowWorldView(0);
		else {
			if (gTHWVFlag)
				DrawTownThumb(gTownThumb);
			CheckTextQueue();
		}
		dirty = gNewInfoReady;
		if (dirty)
			lastItem = lastSlot = -1;
		dirty |= UpdatePcstBookFields();
		ClearTarget();
		nMouseFields = 0;
		DisplayScribe(gNewInfoReady);
		if (!gPCStatusFlag) {
			DrawScrollGold(gStatusPCIdx);
			if (!gLexiRefresh)
				gLexiRefresh = gNewInfoReady;
			field = LPCStatusUpdate(gStatusPCIdx, 0);
		} else if (gPCStatusFlag == 1)
			field = PCUpdateCheck(gStatusPCIdx, 0);
		if (rename) {
			rename = 0;
			pos.x = 0;
			pos.y = 0;
			size.width = 100;
			size.height = 18;
			Screen_UpdateArea(pos, size);
		}
		gMoveArrowButtN = gMoveArrowButtI = 0;
		DrawMainLip();
		field = SetPcstBookFields(field, PCBOOK_INVENTORY, header | dirty);
		field = SetSTATButtons(pcRecord, field);
		field = SetPCNEXTButtons(field);
		field = UseRequest(pcRecord, dirty, field);
		hit = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		over = 0;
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
						GetPCName(pcRecord, text);
						rename = 1;
					}
					gShopOpGlow[0] = 0;
					break;
				case SHOPOP_DELETEPC:
					if (gPCDeleteFlag && DeletePC(pcRecord, gStatusPCIdx))
						done = result = 1;
					gShopOpGlow[1] = 0;
					break;
				case SHOPOP_LEVELUP:
					PCLevelUp(pcRecord, gStatusPCIdx);
					gShopOpGlow[2] = 0;
					break;
				case SHOPOP_DONE:
					done = result = info = 1;
					gShopOpGlow[4] = 0;
					break;
				}
				gJumpModule = -1;
				gJumpTime = 0;
				gNewInfoReady = 1;
				gShopOpButtN = 0;
			}
		} else if (hit) {
			if (selectInvSlot != -1) {
				if (BUTT_FIELD(hit, gPartyButtI, gPartyButtN)) {
					if (hit > 0) {
						int recipient;

						button = abs(hit) - 1;
						if (!gPCStatusFlag) {
							recipient = gLocalI[buttVal[button]];
							GiveTheItem(pcRecord, &lpc[recipient], recipient);
							gNewInfoReady = 1;
						} else {
							recipient = gPartyI[buttVal[button]];
							if (pc[recipient].orderOps.banner == pcRecord->orderOps.banner) {
								GiveTheItem(pcRecord, &pc[recipient], recipient);
								gNewInfoReady = 1;
							} else
								Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
						}
					}
				} else if (BUTT_FIELD(hit, gPCInvButtI, gPCInvButtN)) {
					item = 0;
					field = abs(hit) - 1;
					slot = buttVal[field];
					if (slot != -1) {
						value = gInventoryGrid[slot % PACK_COLS][slot / PACK_COLS];
						if (value != -1) {
							slot = value;
							item = pcRecord->inventory[slot].id;
						}
					}
					over = 1;
					if (hit > 0) {
						PickUpSlotSelect(pcRecord, slot);
						gNewInfoReady = 1;
					} else if (gProcButtons & PROCBUTT_RIGHT) {
						gProcButtons &= ~PROCBUTT_RIGHT;
						PickUpSlotSelect(pcRecord, slot);
						gNewInfoReady = 1;
					}
				} else if (BUTT_FIELD(hit, gEqSlotButtI, gEqSlotButtN)) {
					item = 0;
					field = abs(hit) - 1;
					slot = buttVal[field] + SLOT_EQUIP;
					item = pcRecord->inventory[slot].id;
					over = 1;
					if (hit > 0) {
						EquipSlotSelect(pcRecord, slot);
						gNewInfoReady = 1;
						lastItem = lastSlot = -1;
						InvItemText(pcRecord, &slots[slot], 1);
						info = 1;
					} else if (gProcButtons & PROCBUTT_RIGHT) {
						gProcButtons &= ~PROCBUTT_RIGHT;
						EquipSlotSelect(pcRecord, slot);
						gNewInfoReady = 1;
						lastItem = lastSlot = -1;
						InvItemText(pcRecord, &slots[slot], 1);
						info = 1;
					}
				}
			} else {
				if (BUTT_FIELD(hit, gPartyButtI, gPartyButtN)) {
					over = 1;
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
						} else if (!gPCStatusFlag) {
							gStatusJumpPC = gLocalI[value];
							if (gStatusJumpPC == gStatusPCIdx)
								Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
						}
						if (gStatusJumpPC != gStatusPCIdx) {
							result = PCPAGE_NEWPC | PCPAGE_INVENTORY;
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
							} else if (!gPCStatusFlag) {
								gStatusJumpPC = gLocalI[value];
							}
							if (gStatusJumpPC != gStatusPCIdx) {
								result = PCPAGE_NEWPC | PCPAGE_INVENTORY;
								done = 1;
							}
						}
						if (button + 1 != lastField) {
							if (gPCStatusFlag == 1)
								sprintf(text, tshopstr[110], pc[gPartyI[value]].name);
							else if (!gPCStatusFlag)
								sprintf(text, tshopstr[110], lpc[gLocalI[value]].name);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						lastField = button + 1;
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
								result = PCPAGE_NEWPC | PCPAGE_INVENTORY;
								done = 1;
							}
						} else if (!gPCStatusFlag) {
							if (value)
								gStatusJumpPC = LPCSTATUSNextButton(gStatusPCIdx);
							else
								gStatusJumpPC = LPCSTATUSPrevButton(gStatusPCIdx);
							if (gStatusJumpPC != gStatusPCIdx) {
								result = PCPAGE_NEWPC | PCPAGE_INVENTORY;
								done = 1;
							}
						}
					}
				} else if (BUTT_FIELD(hit, gBookButtI, gBookButtN)) {
					gTagFlag = 1;
					if (abs(hit) != SB_Tag.field) {
						button = abs(hit) - 1;
						strcpy(gTagStr, bopstr[193 + buttVal[button]]);
						ButtonTag(button, gPcstIcon[buttVal[button]][0]->size.width / 2, 5, gTagStr);
					}
					if (hit > 0) {
						Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
						value = buttVal[abs(hit) - 1];
						gBookPress[value] = 200;
						switch (value) {
						case PCBOOK_STATS: result = PCPAGE_SWITCH | PCPAGE_STATS; done = 1; break;
						case PCBOOK_INVENTORY: result = PCPAGE_SWITCH | PCPAGE_INVENTORY; done = 1; break;
						case PCBOOK_SPELLBOOK: result = PCPAGE_SWITCH | PCPAGE_SPELLBOOK; done = 1; break;
						case PCBOOK_SKILLS: result = PCPAGE_SWITCH | PCPAGE_SKILLS; done = 1; break;
						case PCBOOK_JOURNAL: result = PCPAGE_SWITCH | PCPAGE_JOURNAL; done = 1; break;
						case PCBOOK_AUTOMAP: result = PCPAGE_SWITCH | PCPAGE_AUTOMAP; done = 1; break;
						}
					}
				} else if (BUTT_FIELD(hit, gPCInvButtI, gPCInvButtN)) {
					item = 0;
					field = abs(hit) - 1;
					slot = buttVal[field];
					if (slot != -1) {
						value = gInventoryGrid[slot % PACK_COLS][slot / PACK_COLS];
						if (value != -1) {
							slot = value;
							item = pcRecord->inventory[slot].id;
						}
					}
					over = 1;
					if (hit > 0) {
						PickUpSlotSelect(pcRecord, slot);
						gNewInfoReady = 1;
					} else if (gProcButtons & PROCBUTT_RIGHT) {
						gProcButtons &= ~PROCBUTT_RIGHT;
						if (item) {
							PCItemBox(pcRecord, slot, item);
							gNewInfoReady = 1;
							gShopOpButtN = 0;
						}
					}
					if (item) {
						if (slot != lastSlot) {
							lastSlot = slot;
							lastItem = -1;
							InvItemText(pcRecord, &slots[slot], 1);
							info = 1;
						}
					} else if (info) {
						ClearInfoBarLine(1);
						lastSlot = lastItem = -1;
						info = 0;
					}
				} else if (BUTT_FIELD(hit, gEqSlotButtI, gEqSlotButtN)) {
					item = 0;
					field = abs(hit) - 1;
					slot = buttVal[field] + SLOT_EQUIP;
					if (slot != -1)
						item = pcRecord->inventory[slot].id;
					over = 1;
					if (hit > 0) {
						EquipSlotSelect(pcRecord, slot);
						gNewInfoReady = 1;
						lastItem = lastSlot = -1;
						InvItemText(pcRecord, &slots[slot], 1);
						info = 1;
					} else if (gProcButtons & PROCBUTT_RIGHT) {
						gProcButtons &= ~PROCBUTT_RIGHT;
						if (item) {
							PCItemBox(pcRecord, slot, item);
							gNewInfoReady = 1;
							gShopOpButtN = 0;
						}
					}
					if (item) {
						if (slot != lastSlot) {
							lastSlot = slot;
							lastItem = -1;
							InvItemText(pcRecord, &slots[slot], 1);
							info = 1;
						}
					} else if (info) {
						ClearInfoBarLine(1);
						lastSlot = lastItem = -1;
						info = 0;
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
		}
		if (gProcButtons & PROCBUTT_RIGHT)
			gProcButtons &= ~PROCBUTT_RIGHT;
		if (selectInvSlot != -1 && selectInvItem.id)
			ItemIcon_DrawInv99(Item[selectInvItem.id].icon, gCanvas, gMousepos.x - itemPointerMX, gMousepos.y - itemPointerMY,
				icondata[Item[selectInvItem.id].icon].width, icondata[Item[selectInvItem.id].icon].height, 1);
		if (itemPointerPOS.x != -1) {
			if (savePointerPOS.x != -1) {
				edge = savePointerPOS.x + savePointerDELTA.width;
				value = itemPointerPOS.x + itemPointerDELTA.width;
				if (edge < value)
					edge = value;
				if (savePointerPOS.x > itemPointerPOS.x)
					savePointerPOS.x = itemPointerPOS.x;
				savePointerDELTA.width = edge - savePointerPOS.x;
				edge = savePointerPOS.y + savePointerDELTA.height;
				value = itemPointerPOS.y + itemPointerDELTA.height;
				if (edge < value)
					edge = value;
				if (savePointerPOS.y > itemPointerPOS.y)
					savePointerPOS.y = itemPointerPOS.y;
				savePointerDELTA.height = edge - savePointerPOS.y;
				Screen_UpdateArea(savePointerPOS, savePointerDELTA);
				savePointerPOS.y = savePointerPOS.x = -1;
			} else
				Screen_UpdateArea(itemPointerPOS, itemPointerDELTA);
		} else if (savePointerPOS.x != -1) {
			Screen_UpdateArea(savePointerPOS, savePointerDELTA);
			savePointerPOS.y = savePointerPOS.x = -1;
		}
		if (gNewEquipmentFlag)
			lastItem = -1;
		if (selectInvSlot != -1) {
			item = selectInvItem.id;
			if (item != lastItem) {
				lastItem = item;
				InvItemText(pcRecord, &selectInvItem, 1);
				info = 1;
			}
		} else if (!over && info) {
			ClearInfoBarLine(1);
			info = 0;
			lastField = 0;
			lastItem = lastSlot = -1;
		}
		if (gSpecialPointer == -1) {
			RestorePointer();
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
		if (gNewEquipmentFlag) {
			gNewEquipmentFlag = 0;
			if (!model)
				model = 1;
			if (!gPCModel) {
				PCMInit(pcRecord, 0, 0, PCMODEL_Y, 0, PCMODEL_LIGHT);
				PCMGetModel(gStatusPCIdx);
				if (!gModelPtr[gStatusPCIdx + MAX_MONMODEL])
					gNewPCInRobesFlag = PCInRobes(pcRecord);
				gPCMModelInUse = 1;
			}
			if (PCInRobes(pcRecord) != gNewPCInRobesFlag) {
				PCMChangeModel(gStatusPCIdx);
				gNewPCInRobesFlag = PCInRobes(pcRecord);
			}
			PCMSetCostume();
			changed = 1;
		}
	} while (!done);
	if (SB_Tag.field)
		SB_FreeTag();
	gPCMModelInUse = 0;
	if (gPCStatusFlag || gLocalS[gStatusPCIdx]) {
		pcRecord->carryLoad = CarryLoad(pcRecord);
		ReEquip(pcRecord);
		if (model) {
			if (gPCStatusFlag == 1) {
				FreePCSnapPic(gStatusPCIdx);
				PCMMakeSnapPic(pcRecord, gStatusPCIdx);
			} else {
				FreePCSnapshot(gStatusPCIdx);
				PCMMakeSnapshot(pcRecord, gStatusPCIdx);
			}
		}
		Card_SetTimerThread(CARDTIMER_START);
		Card_SetTimerThread(CARDTIMER_STOP);
		if (g_CardFlag) {
			scr_ForceClip = 1;
			Card_InitScene();
			g_CardOrderFlag = 1;
			Card_CompleteScene(SCENE_NOVIEW);
		}
		if (gPCStatusFlag == 1) {
			LoadPCToMonster(gStatusPCIdx);
			ReadPCPortrait(gStatusPCIdx);
			if (changed && gModelPtr[modelIndex])
				SetPCCostume(gStatusPCIdx, modelIndex);
			ChangeAirSupply(gStatusPCIdx, pc[gStatusPCIdx].ability[ABILITY_FORTITUDE]);
			if (gMultiPlayer)
				NetMsg_PCUPDATE(gStatusPCIdx, gPlayerIds[controllerIDidx]);
		}
	}
	if (ownsText)
		DoneTextMessages();
	DoneItemBox();
	DoneDivvyBack();
	nMouseFields = 0;
	SetPcstBookFields(0, PCBOOK_INVENTORY, 1);
	DonePCStatusHeader(pcRecord);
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

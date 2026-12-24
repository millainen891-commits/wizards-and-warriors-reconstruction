#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "segwrite.h"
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
#include "pccreate.h"
#include "pcinvent.h"
#include "pcskill.h"
#include "screen.h"
#include "shopball.h"
#include "soundefx.h"
#include "textmsg.h"
#include "townhall.h"
#include "townmage.h"
#include "townsmit.h"
#include "winmain.h"
#include "towntmpl.h"

int gTempleNum;

extern Bmp16 *gArrowButt[ARROWBUTT_NUMOF][NUM_BUTTSTATES];
extern int Random(int);
extern int gProcButtons;
extern int gPCNextButtI, gPCNextButtN;

int gTempleGM[TOWN_NUMOF] = { GM_ONABE, GM_MUNSEY, GM_MALAKAI };
int epowerPrice[TRAIT_NUMOF] = {
	500, 10000, 2500, 2500,
	10000, 10000, 500, 5000,
	5000, 5000, 5000, 10000,
	5000, 10000, 10000, 5000,
	50000, 25000, 10000, 10000,
	5000, 10000, 10000, 2500,
	5000, 2500, 5000, 2500,
	500, 500, 1000, 1000,
	5000, 5000, 500, 10000,
	50000, 5000, 50000, 10000,
	5000, 25000, 50000, 50000,
	5000, 5000, 5000, 25000,
	10000, 25000, 50000, 10000,
	10000, 10000, 5000, 5000,
	1000, 25000, 50000, 25000,
	50000, 5000, 50000, 10000,
	10000, 1000
};

void LoadTEMPLEButtons(void), DoneTEMPLEButtons(void);

extern void ConvertPCUNCURSEInventoryToSmit(int, int);
char gRitesName[MAX_ROSTER][16];
extern Bmp16 *gPicButt;

int gRitesFlag[MAX_ROSTER];
Bmp16 *gRitesPort[MAX_ROSTER];
int gRitesPrice[MAX_ROSTER];
int gRitesStatus[MAX_ROSTER];
extern PC tempPC;
extern int roster_fd;
extern RosterHeader rosterHead;
extern struct CardRect *Card_OverlayArea(Point, Size);

extern int itemEnchantType[];

extern int gPCNextPress[];

void Deep6TEMPLEUNCURSEItem(int pc, int slot);

void MakePCButt(int field, Bmp16 *back, int value, Bmp16 *pic,
				int x, int y, char *name, int unused)
{
	Size size;
	Point pos;
	int cx, ty, width;

	buttX[field] = x;
	buttY[field] = y;
	buttVal[field] = value;
	buttText[field] = name;
	DrawPCButt(back, pic, field, 0);
	if (g_CardFlag) {
		pos.x = x - 1;
		pos.y = y - 1;
		size.width = back->size.width + 2;
		size.height = back->size.height + 2;
		Card_OverlayArea(pos, size);
	}

	cx = buttX[field] + back->size.width / 2;
	ty = buttY[field] + (back->size.height + 4);
	if (g_CardFlag) {
		width = Font_StrWidth(6, buttText[field]);

		pos.x = cx - width / 2;
		pos.y = ty;
		size.width = width;
		size.height = Font_Height(6);
	}

	Text_FGSTR(6, buttText[field], cx - Font_StrWidth(6, buttText[field]) / 2, ty, COLOR_WHITE);
	if (g_CardFlag)
		Card_OverlayArea(pos, size);
	SetMField(buttX[field], buttY[field], buttX[field] + back->size.width,
	          buttY[field] + back->size.height);
}

void SetTrainType(int pc, unsigned kind, int id, int icon)
{
	switch (kind) {
	case TRAIN_ABILITY:
		if (lpc[pc].ability[id] >= MAX_TRAINABILITY)
			return;
		break;
	case TRAIN_SKILL:
		if (XSkillLevel(&lpc[pc], id) >= MAX_SKILLLEVEL)
			return;
		break;
	}
	trainType[trainTypeN].id = id;
	trainType[trainTypeN].kind = kind;
	trainType[trainTypeN].icon = icon;
	trainTypeN++;
}

void GetTrainFlags(int pc, int guild)
{
	int rank;

	trainTypeN = 0;
	rank = lpc[pc].membership[guild];
	switch (guild) {
	case GUILD_WARRIOR:
		SetTrainType(pc, TRAIN_ABILITY, ABILITY_STRENGTH, ROLE_WARRIOR);
		if (rank > 5 && !HasPCTrait(&lpc[pc], TRAIT_OATHOFSWORDS))
			SetTrainType(pc, TRAIN_TRAIT, TRAIT_OATHOFSWORDS, ROLE_WARRIOR);
		if (rank > 4) {
			if (!HasPCTrait(&lpc[pc], TRAIT_IRONMIGHT))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_IRONMIGHT, ROLE_WARRIOR);
			if (lpc[pc].role == ROLE_BARBARIAN && !HasPCTrait(&lpc[pc], TRAIT_STUNNINGBLOW))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_STUNNINGBLOW, ROLE_BARBARIAN);
			if (lpc[pc].role == ROLE_RANGER && !HasPCTrait(&lpc[pc], TRAIT_FLETCHERY))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_FLETCHERY, ROLE_RANGER);
		}
		if (rank > 3) {
			if (!HasPCTrait(&lpc[pc], TRAIT_DOUBLESTRIKE))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_DOUBLESTRIKE, ROLE_WARRIOR);
			else
				SetTrainType(pc, TRAIN_SKILL, SKILL_2NDWEAPON, ROLE_WARRIOR);
		}
		if (rank > 2) {
			if (!HasPCTrait(&lpc[pc], TRAIT_BLACKSMITH))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_BLACKSMITH, ROLE_WARRIOR);
			else
				SetTrainType(pc, TRAIN_SKILL, SKILL_FORGE, ROLE_WARRIOR);
			SetTrainType(pc, TRAIN_SKILL, SKILL_THROWING, ROLE_RANGER);
			SetTrainType(pc, TRAIN_SKILL, SKILL_SCOUT, ROLE_RANGER);
		}
		if (rank > 1) {
			SetTrainType(pc, TRAIN_SKILL, SKILL_BOW, ROLE_RANGER);
			SetTrainType(pc, TRAIN_SKILL, SKILL_SHIELD, ROLE_WARRIOR);
			SetTrainType(pc, TRAIN_SKILL, SKILL_ATHLETICS, ROLE_RANGER);
		}
		SetTrainType(pc, TRAIN_SKILL, SKILL_SWORD, ROLE_WARRIOR);
		SetTrainType(pc, TRAIN_SKILL, SKILL_AXE, ROLE_BARBARIAN);
		SetTrainType(pc, TRAIN_SKILL, SKILL_MACE, ROLE_WARRIOR);
		SetTrainType(pc, TRAIN_SKILL, SKILL_POLE, ROLE_WARRIOR);
		SetTrainType(pc, TRAIN_SKILL, SKILL_DAGGER, ROLE_WARRIOR);
		break;
	case GUILD_WIZARD:
		SetTrainType(pc, TRAIN_ABILITY, ABILITY_INTELLECT, ROLE_WIZARD);
		if (rank > 5 && !HasPCTrait(&lpc[pc], TRAIT_OATHOFSCROLLS))
			SetTrainType(pc, TRAIN_TRAIT, TRAIT_OATHOFSCROLLS, ROLE_WIZARD);
		if (rank > 4) {
			if (!HasPCTrait(&lpc[pc], TRAIT_QUICKSPEAK))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_QUICKSPEAK, ROLE_WIZARD);
			if (!HasPCTrait(&lpc[pc], TRAIT_SCROLLLORE))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_SCROLLLORE, ROLE_WIZARD);
		}
		if (rank > 3) {
			if (!HasPCTrait(&lpc[pc], TRAIT_OCCULTIST))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_OCCULTIST, ROLE_WIZARD);
			else
				SetTrainType(pc, TRAIN_SKILL, SKILL_ENCHANTS, ROLE_WIZARD);
		}
		if (rank > 2) {
			if (!HasPCTrait(&lpc[pc], TRAIT_ANCIENTLORE))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_ANCIENTLORE, ROLE_WIZARD);
			else
				SetTrainType(pc, TRAIN_SKILL, SKILL_ARTIFACTS, ROLE_WIZARD);
		}
		if (rank > 1) {
			if (lpc[pc].maxMana[SCHOOL_MOON] > 0)
				SetTrainType(pc, TRAIN_SKILL, SKILL_MOONCRAFT, ROLE_WARLOCK);
			if (lpc[pc].maxMana[SCHOOL_FIEND] > 0)
				SetTrainType(pc, TRAIN_SKILL, SKILL_FIENDCRAFT, ROLE_WARLOCK);
		}
		if (lpc[pc].maxMana[SCHOOL_SUN] > 0)
			SetTrainType(pc, TRAIN_SKILL, SKILL_SUNCRAFT, ROLE_WIZARD);
		if (lpc[pc].maxMana[SCHOOL_STONE] > 0)
			SetTrainType(pc, TRAIN_SKILL, SKILL_STONECRAFT, ROLE_WIZARD);
		break;
	case GUILD_PRIEST:
		SetTrainType(pc, TRAIN_ABILITY, ABILITY_SPIRITUALITY, ROLE_PRIEST);
		if (rank > 5 && !HasPCTrait(&lpc[pc], TRAIT_OATHOFSCROLLS))
			SetTrainType(pc, TRAIN_TRAIT, TRAIT_OATHOFSCROLLS, ROLE_PRIEST);
		if (rank > 4) {
			if (lpc[pc].role == ROLE_PALADIN && !HasPCTrait(&lpc[pc], TRAIT_CRUSADE))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_CRUSADE, ROLE_PALADIN);
			if (lpc[pc].role == ROLE_VALKYRIE && !HasPCTrait(&lpc[pc], TRAIT_CRUSADE))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_CRUSADE, ROLE_VALKYRIE);
			if (!HasPCTrait(&lpc[pc], TRAIT_QUICKSPEAK))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_QUICKSPEAK, ROLE_PRIEST);
			if (!HasPCTrait(&lpc[pc], TRAIT_HEALER))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_HEALER, ROLE_PRIEST);
		}
		if (rank > 3) {
			if (!HasPCTrait(&lpc[pc], TRAIT_CABALIST))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_CABALIST, ROLE_PRIEST);
			else
				SetTrainType(pc, TRAIN_SKILL, SKILL_BLESSINGS, ROLE_PRIEST);
		}
		if (rank > 2) {
			if (!HasPCTrait(&lpc[pc], TRAIT_ANCIENTLORE))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_ANCIENTLORE, ROLE_PRIEST);
			else
				SetTrainType(pc, TRAIN_SKILL, SKILL_ARTIFACTS, ROLE_PRIEST);
		}
		if (rank > 1) {
			if (lpc[pc].maxMana[SCHOOL_MOON] > 0)
				SetTrainType(pc, TRAIN_SKILL, SKILL_MOONCRAFT, ROLE_WARLOCK);
			if (lpc[pc].maxMana[SCHOOL_FIEND] > 0)
				SetTrainType(pc, TRAIN_SKILL, SKILL_FIENDCRAFT, ROLE_WARLOCK);
		}
		if (lpc[pc].maxMana[SCHOOL_SPIRIT] > 0)
			SetTrainType(pc, TRAIN_SKILL, SKILL_SPIRITCRAFT, ROLE_PRIEST);
		if (lpc[pc].maxMana[SCHOOL_VINE] > 0)
			SetTrainType(pc, TRAIN_SKILL, SKILL_VINECRAFT, ROLE_PRIEST);
		break;
	case GUILD_THIEF:
		SetTrainType(pc, TRAIN_ABILITY, ABILITY_DEXTERITY, ROLE_ROGUE);
		if (rank > 5 && !HasPCTrait(&lpc[pc], TRAIT_BACKSTAB))
			SetTrainType(pc, TRAIN_TRAIT, TRAIT_BACKSTAB, ROLE_ROGUE);
		if (rank > 4) {
			if ((lpc[pc].role == ROLE_BARD || lpc[pc].role == ROLE_ROGUE || lpc[pc].role == ROLE_BARBARIAN) && !HasPCTrait(&lpc[pc], TRAIT_IRONLUNG))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_IRONLUNG, ROLE_BARD);
			if (!HasPCTrait(&lpc[pc], TRAIT_CLOAKOFNIGHT))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_CLOAKOFNIGHT, lpc[pc].role);
			else
				SetTrainType(pc, TRAIN_SKILL, SKILL_STEALTH, lpc[pc].role);
		}
		if (rank > 3) {
			if ((lpc[pc].role == ROLE_BARD || lpc[pc].role == ROLE_ROGUE) && !HasPCTrait(&lpc[pc], TRAIT_TRICKERY))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_TRICKERY, ROLE_BARD);
			if (!HasPCTrait(&lpc[pc], TRAIT_DEADFALL))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_DEADFALL, lpc[pc].role);
		}
		if (rank > 2) {
			if (lpc[pc].role == ROLE_BARD || lpc[pc].role == ROLE_ROGUE || lpc[pc].role == ROLE_BARBARIAN) {
				if (!HasPCTrait(&lpc[pc], TRAIT_ANCIENTLORE))
					SetTrainType(pc, TRAIN_TRAIT, TRAIT_ANCIENTLORE, ROLE_ROGUE);
				else
					SetTrainType(pc, TRAIN_SKILL, SKILL_ARTIFACTS, ROLE_ROGUE);
			}
			if (!HasPCTrait(&lpc[pc], TRAIT_MERCHANT))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_MERCHANT, ROLE_ROGUE);
			SetTrainType(pc, TRAIN_SKILL, SKILL_SCOUT, ROLE_ROGUE);
		}
		if (rank > 1) {
			if (!HasPCTrait(&lpc[pc], TRAIT_SNEAK))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_SNEAK, lpc[pc].role);
			SetTrainType(pc, TRAIN_SKILL, SKILL_TRAPS, ROLE_ROGUE);
		}
		if (lpc[pc].role == ROLE_BARD) {
			if (!HasPCTrait(&lpc[pc], TRAIT_MUSICIAN))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_MUSICIAN, ROLE_BARD);
			else
				SetTrainType(pc, TRAIN_SKILL, SKILL_MUSIC, ROLE_BARD);
		}
		SetTrainType(pc, TRAIN_SKILL, SKILL_DAGGER, ROLE_ROGUE);
		SetTrainType(pc, TRAIN_SKILL, SKILL_BOW, ROLE_ROGUE);
		SetTrainType(pc, TRAIN_SKILL, SKILL_THROWING, ROLE_ROGUE);
		SetTrainType(pc, TRAIN_SKILL, SKILL_PICKPOCKET, ROLE_ROGUE);
		break;
	case GUILD_BUSHI:
		SetTrainType(pc, TRAIN_ABILITY, ABILITY_AGILITY, lpc[pc].role);
		if (rank > 5) {
			if (lpc[pc].role == ROLE_ZENMASTER && lpc[pc].level > 17 && !HasPCTrait(&lpc[pc], TRAIT_ENLIGHTENMENT))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_ENLIGHTENMENT, ROLE_ZENMASTER);
			SetTrainType(pc, TRAIN_SKILL, SKILL_DEATHSTRIKE, lpc[pc].role);
		}
		if (rank > 4) {
			if (lpc[pc].role == ROLE_NINJA && !HasPCTrait(&lpc[pc], TRAIT_BACKSTAB))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_BACKSTAB, ROLE_NINJA);
			if (lpc[pc].role == ROLE_ZENMASTER && lpc[pc].level > 11 && !HasPCTrait(&lpc[pc], TRAIT_CHIMASTER))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_CHIMASTER, ROLE_ZENMASTER);
			if (lpc[pc].role == ROLE_MONK && !HasPCTrait(&lpc[pc], TRAIT_LETHALFIST))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_LETHALFIST, ROLE_MONK);
		}
		if (rank > 3) {
			if (!HasPCTrait(&lpc[pc], TRAIT_DOUBLESTRIKE))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_DOUBLESTRIKE, lpc[pc].role);
			else
				SetTrainType(pc, TRAIN_SKILL, SKILL_2NDWEAPON, lpc[pc].role);
			if (lpc[pc].role == ROLE_MONK && !HasPCTrait(&lpc[pc], TRAIT_TIGERSTRIKE))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_TIGERSTRIKE, lpc[pc].role);
			if (lpc[pc].role == ROLE_NINJA && !HasPCTrait(&lpc[pc], TRAIT_LETHALFIST))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_LETHALFIST, ROLE_NINJA);
		}
		if (rank > 2) {
			if (HasPCTrait(&lpc[pc], TRAIT_CLOAKOFNIGHT))
				SetTrainType(pc, TRAIN_SKILL, SKILL_STEALTH, lpc[pc].role);
			if (lpc[pc].role != ROLE_SAMURAI && !HasPCTrait(&lpc[pc], TRAIT_DEADFALL))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_DEADFALL, lpc[pc].role);
			if ((lpc[pc].role == ROLE_SAMURAI || lpc[pc].role == ROLE_ZENMASTER) && !HasPCTrait(&lpc[pc], TRAIT_TIGERSTRIKE))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_TIGERSTRIKE, lpc[pc].role);
			if ((lpc[pc].role == ROLE_MONK || lpc[pc].role == ROLE_ZENMASTER) && !HasPCTrait(&lpc[pc], TRAIT_SPIRITSHIELD))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_SPIRITSHIELD, lpc[pc].role);
			if (lpc[pc].role == ROLE_ZENMASTER && !HasPCTrait(&lpc[pc], TRAIT_LETHALFIST))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_LETHALFIST, ROLE_ZENMASTER);
			if (lpc[pc].role == ROLE_ASSASSIN && !HasPCTrait(&lpc[pc], TRAIT_LETHALFIST))
				SetTrainType(pc, TRAIN_TRAIT, TRAIT_LETHALFIST, ROLE_ASSASSIN);
		}
		if (rank > 1 && lpc[pc].role != ROLE_SAMURAI)
			SetTrainType(pc, TRAIN_SKILL, SKILL_KUNGFU, lpc[pc].role);
		if (lpc[pc].role == ROLE_ASSASSIN && !HasPCTrait(&lpc[pc], TRAIT_CLOAKOFNIGHT))
			SetTrainType(pc, TRAIN_TRAIT, TRAIT_CLOAKOFNIGHT, ROLE_ASSASSIN);
		if (lpc[pc].role != ROLE_MONK)
			SetTrainType(pc, TRAIN_SKILL, SKILL_SWORD, lpc[pc].role);
		SetTrainType(pc, TRAIN_SKILL, SKILL_POLE, lpc[pc].role);
		SetTrainType(pc, TRAIN_SKILL, SKILL_BOW, lpc[pc].role);
		SetTrainType(pc, TRAIN_SKILL, SKILL_ATHLETICS, lpc[pc].role);
		break;
	}
}

int GetTrainAbilPrice(int pc, int ability)
{
	int level = lpc[pc].ability[ability] + 1;

	if (level <= 10)
		return 100 * level;
	if (level == 11)
		return 1500;
	return 1000 * (level - 10);
}

int GetTrainSkillPrice(int pc, int skill)
{
	int price;
	int level = XSkillLevel(&lpc[pc], skill) + 1;
	int difference = RequiredSkillForLevel(&lpc[pc], level);

	difference -= lpc[pc].skills[skill];

	if (difference <= 0)
		return 0;
	price = difference * (level + 4);
	return price;
}

int GetTrainTraitPrice(int pc, int trait)
{
	return epowerPrice[trait];
}

int GUILDTrainAbil(int pc, int ability, int guild)
{
	int price;

	if (lpc[pc].training & (1U << guild))
		return 0;
	if (lpc[pc].ability[ability] >= MAX_TRAINABILITY)
		return 0;
	price = GetTrainAbilPrice(pc, ability);
	if (price > lpc[pc].gold) {
		GMProcessButton(pc, GMBUTT_NOGOLD);
		return 0;
	}
	TakePCGold(&lpc[pc], -1, price);
	lpc[pc].training |= 1U << guild;
	lpc[pc].ability[ability]++;
	GMProcessButton(pc, GMBUTT_ABILITY + ability);
	return 1;
}

int GUILDTrainSkill(int pc, int skill, int guild)
{
	int price, level;

	if (lpc[pc].training & (1U << guild))
		return 0;
	if (XSkillLevel(&lpc[pc], skill) >= MAX_SKILLLEVEL)
		return 0;
	price = GetTrainSkillPrice(pc, skill);
	if (price > lpc[pc].gold) {
		GMProcessButton(pc, GMBUTT_NOGOLD);
		return 0;
	}
	TakePCGold(&lpc[pc], -1, price);
	lpc[pc].training |= 1U << guild;
	level = XSkillLevel(&lpc[pc], skill);
	level = RequiredSkillForLevel(&lpc[pc], level + 1);
	lpc[pc].skills[skill] = level;
	GMProcessButton(pc, GMBUTT_TRAINED);
	return 1;
}

int GUILDTrainTrait(int pc, int trait, int guild)
{
	int price;

	if (lpc[pc].training & (1U << guild))
		return 0;
	price = GetTrainTraitPrice(pc, trait);
	if (price > lpc[pc].gold) {
		GMProcessButton(pc, GMBUTT_NOGOLD);
		return 0;
	}
	TakePCGold(&lpc[pc], -1, price);
	lpc[pc].training |= 1U << guild;
	GivePCTrait(&lpc[pc], trait);
	GMProcessButton(pc, GMBUTT_TRAINED);
	return 1;
}

int GUILDTrain(int pc, int option, int guild)
{
	int result;

	if (option < 0 || option >= trainTypeN)
		return 0;
	if (lpc[pc].training & (1U << guild))
		return 0;
	result = 0;
	switch (trainType[option].kind) {
	case TRAIN_ABILITY:
		result = GUILDTrainAbil(pc, trainType[option].id, guild);
		break;
	case TRAIN_SKILL:
		result = GUILDTrainSkill(pc, trainType[option].id, guild);
		break;
	case TRAIN_TRAIT:
		result = GUILDTrainTrait(pc, trainType[option].id, guild);
		break;
	}
	return result;
}

void GUILDTrainText(int pc, int option, int guild, int update)
{
	int trait, level, price, id;
	char name[80], text[256];

	if (option < 0 || option >= trainTypeN)
		return;

	strcpy(name, lpc[pc].name);
	UpperCaseName(name);
	if (lpc[pc].training & (1 << guild)) {
		sprintf(text, tshopstr[78], name);
		DisplayInfoBarLine(text, update);
		return;
	}

	text[0] = 0;
	switch (trainType[option].kind) {
	case TRAIN_ABILITY:
		id = trainType[option].id;
		level = lpc[pc].ability[id];
		if (level > 17)
			sprintf(text, tshopstr[79], name, abilstr[id]);
		else
			sprintf(text, tshopstr[80], level + 1, abilstr[id], GetTrainAbilPrice(pc, id));
		break;

	case TRAIN_SKILL:
		id = trainType[option].id;
		level = XSkillLevel(&lpc[pc], id);
		if (level > 17)
			sprintf(text, tshopstr[79], name, skillstr[id]);
		else
			sprintf(text, tshopstr[80], level + 1, skillstr[id], GetTrainSkillPrice(pc, id));
		break;

	case TRAIN_TRAIT:
		trait = trainType[option].id;
		if (HasPCTrait(&lpc[pc], trait))
			sprintf(text, tshopstr[81], name, epowerstr[trait]);
		else {
			price = epowerPrice[trait];
			sprintf(text, tshopstr[162], epowerstr[trait], price);
		}
		break;
	}

	if (text[0])
		DisplayInfoBarLine(text, update);
}

int SetTEMPLEGUILDTrainButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(1, SHOPOP_TRAINING, bopstr[136], 52, 208, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[137], 67, 252, field);
	field = SetSHOPOPField(5, SHOPOP_POOLGOLD, bopstr[119], 35, 286, field);
	field = SetSHOPOPField(6, SHOPOP_DONE, bopstr[138], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void TEMPLEGUILDTrainReq(int refresh, int page)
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
	GetTrainFlags(gConPC, GUILD_PRIEST);
	field = NewTRAINREQ(field, page);
	field = SetTEMPLEGUILDTrainButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6TEMPLEGUILDTrain(void)
{
	char text[256];
	int dirty, field, last, info, context, op, training, selected, page, done;

	InitShopOp();
	page = 0;
	gShopOpGlow[1] = 1;
	last = 0;
	TEMPLEGUILDTrainReq(1, page);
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
			TEMPLEGUILDTrainReq(0, page);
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
					if (GUILDTrain(gConPC, training, GUILD_PRIEST))
						PressROLEREQButt(trainType[training].icon, field);
					TEMPLEGUILDTrainReq(0, page);
					last = 0;
					dirty = 1;
				} else {
					field = abs(field) - 1;
					training = buttVal[field];
					if (last != field + 1)
						GUILDTrainText(gConPC, training, GUILD_PRIEST, 1);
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
							TEMPLEGUILDTrainReq(0, page);
							dirty = 1;
						}
					} else if (page > 0) {
						page--;
						PressARROWButt(gArrowButt[ARROWBUTT_LEFT][BUTT_UP], gArrowButt[ARROWBUTT_LEFT][BUTT_DOWN], field);
						TEMPLEGUILDTrainReq(0, page);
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
						TEMPLEGUILDTrainReq(0, page);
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
				Shop2ScrollDialog(gConPC, TEMPLEGUILDTrainReq, page);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				TEMPLEGUILDTrainReq(0, page);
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

void TEMPLEGUILDRoleAscension(int pc)
{
	long i;
	int pending;

	memset(XAbil, 0, sizeof(XAbil));
	memset(roleok, 0, sizeof(roleok));
	roleok[ROLE_PALADIN] = ROLEOK_YES;
	roleok[ROLE_WARLOCK] = ROLEOK_YES;
	roleok[ROLE_MONK] = ROLEOK_YES;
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

int GetGUILDRolePrice(int pc, int role)
{
	int progress = lpc[pc].roleProgress[role];
	int price = 250;

	switch (role) {
	case ROLE_RANGER:
	case ROLE_BARBARIAN:
		price = 500;
		break;
	case ROLE_BARD:
	case ROLE_SAMURAI:
	case ROLE_PALADIN:
		price = 750 + progress * 750;
		break;
	case ROLE_MONK:
		price = 500 + progress * 500;
		break;
	case ROLE_NINJA:
	case ROLE_WARLOCK:
		price = 1000 + progress * 1000;
		break;
	case ROLE_ASSASSIN:
	case ROLE_ZENMASTER:
	case ROLE_VALKYRIE:
		price = 25000;
		break;
	}
	return price;
}

void GuildTrainRole(int pc, int role)
{
	gBlockInput = 500;
	GMProcessButton(pc, GMBUTT_ROLE + role);
}

int TEMPLEGUILDNewRole(int pc, int role)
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

void GUILDRoleText(int pc, int role, int update)
{
	char name[80], text[256];
	int status, i, hasAbility, pending;

	strcpy(name, lpc[pc].name);
	UpperCaseName(name);
	status = lpc[pc].roleProgress[role];
	text[0] = 0;

	if (lpc[pc].role == role || lpc[pc].roleLevel[role] > 0 || roleok[role] == ROLEOK_COMPLETED)
		sprintf(text, tshopstr[81], name, rolestr[role]);
	else if (lpc[pc].roleProgress[role] < 0 || roleok[role] == ROLEOK_INTRAINING)
		sprintf(text, tshopstr[82], name, rolestr[role]);
	else if (roleok[role] == ROLEOK_YES)
		sprintf(text, tshopstr[83], rolestr[role], status + 1, GetGUILDRolePrice(pc, role));
	else if (roleok[role] == ROLEOK_IMPROVE) {
		hasAbility = 0;
		for (i = 0; i < ABILITY_NUMOF; i++) {
			if (XAbil[role][i] > 0) {
				if (hasAbility)
					strcat(text, " ");
				else {
					sprintf(text, tshopstr[84], name);
					hasAbility = 1;
				}
				sprintf(zStr, "%s+%d", abilshortstr[i], XAbil[role][i]);
				strcat(text, zStr);
			}
		}
	} else if (roleok[role] == ROLEOK_OTHERQUEST) {
		for (i = 0, pending = -1; i < ROLE_NUMOF; i++)
			if (lpc[pc].roleProgress[i] < 0 || roleok[i] == ROLEOK_INTRAINING)
				pending = i;
		if (pending >= 0)
			sprintf(text, tshopstr[85], name, rolestr[pending]);
	}

	if (text[0])
		DisplayInfoBarLine(text, update);
}

int SetTEMPLEGUILDRoleButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(0, SHOPOP_ROLE, bopstr[139], 7, 208, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[140], 67, 252, field);
	field = SetSHOPOPField(5, SHOPOP_POOLGOLD, bopstr[119], 35, 286, field);
	field = SetSHOPOPField(6, SHOPOP_DONE, bopstr[141], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void TEMPLEGUILDRoleReq(int refresh, int page)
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
	field = SetTEMPLEGUILDRoleButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6TEMPLEGUILDRole(void)
{
	char text[256];
	int dirty, field, last, info, context, op, selected, page, done, refresh;

	InitShopOp();
	gShopOpGlow[0] = 1;
	TEMPLEGUILDRoleAscension(gConPC);
	page = 0;
	last = 0;
	context = 0;
	done = refresh = 0;
	TEMPLEGUILDRoleReq(1, page);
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
			TEMPLEGUILDRoleReq(0, page);
		GMUpdate();
		if (refresh) {
			TEMPLEGUILDRoleAscension(gConPC);
			TEMPLEGUILDRoleReq(1, page);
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
					if (TEMPLEGUILDNewRole(gConPC, selected)) {
						refresh = 1;
						PressROLEREQButt(selected, field);
					}
					TEMPLEGUILDRoleAscension(gConPC);
					TEMPLEGUILDRoleReq(1, page);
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
							TEMPLEGUILDRoleReq(0, page);
							dirty = 1;
						}
					} else if (page > 0) {
						PressARROWButt(gArrowButt[ARROWBUTT_LEFT][BUTT_UP], gArrowButt[ARROWBUTT_LEFT][BUTT_DOWN], field);
						page--;
						TEMPLEGUILDRoleReq(0, page);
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
						TEMPLEGUILDRoleReq(0, page);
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
				Shop2ScrollDialog(gConPC, TEMPLEGUILDRoleReq, page);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				TEMPLEGUILDRoleReq(0, page);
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

void Deep6TEMPLEGUILDQuest(void)
{
	gBlockInput = 500;
	GMProcessButton(gConPC, GMBUTT_QUESTS);
}

void LoadTEMPLEGUILDButtons(void)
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

int SetTEMPLEGUILDButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(0, SHOPOP_ROLE, bopstr[142], 7, 208, field);
	field = SetSHOPOPField(1, SHOPOP_TRAINING, bopstr[143], 52, 208, field);
	field = SetSHOPOPField(2, SHOPOP_QUESTS, bopstr[144], 3, 252, field);
	field = SetSHOPOPField(3, SHOPOP_SPECIALS, bopstr[145], 35, 252, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[146], 67, 252, field);
	field = SetSHOPOPField(5, SHOPOP_POOLGOLD, bopstr[147], 35, 286, field);
	field = SetSHOPOPField(6, SHOPOP_DONE, bopstr[148], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void TEMPLEGUILDReq(int refresh)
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
	field = SetTEMPLEGUILDButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6TEMPLEGUILD(void)
{
	char text[256];
	int dirty, field, last, info, context, selected, op;
	int done;

	DoneTEMPLEButtons();
	LoadTEMPLEGUILDButtons();
	InitShopOp();
	TEMPLEGUILDReq(1);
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
			TEMPLEGUILDReq(0);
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
				case SHOPOP_ROLE: Deep6TEMPLEGUILDRole(); break;
				case SHOPOP_TRAINING: Deep6TEMPLEGUILDTrain(); break;
				case SHOPOP_QUESTS: Deep6TEMPLEGUILDQuest(); break;
				case SHOPOP_SPECIALS: Deep6GUILDSpecial(GUILD_PRIEST); break;
				case SHOPOP_DONE: done = 1; break;
				}
				context = 0;
				last = 0;
				gJumpModule = -1;
				gJumpTime = 0;
				TEMPLEGUILDReq(1);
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
						TEMPLEGUILDReq(0);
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
							strcpy(text, tshopstr[138]);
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
				ShopScrollDialog(gConPC, TEMPLEGUILDReq);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				TEMPLEGUILDReq(0);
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
	DoneTEMPLEButtons();
	InitShopOp();
	LoadTEMPLEButtons();
}

void BuyBlessText(int update)
{
	char name[80], text[256];

	strcpy(name, lpc[gConPC].name);
	UpperCaseName(name);
	text[0] = 0;
	if (!gShopButtN)
		sprintf(text, tshopstr[86], name);
	else
		sprintf(text, tshopstr[87], name, lpc[gConPC].gold);
	if (text[0])
		DisplayInfoBarLine(text, update);
}

int SetTEMPLEBLESSITEMButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(1, SHOPOP_BLESS, bopstr[149], 52, 208, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[150], 67, 252, field);
	field = SetSHOPOPField(6, SHOPOP_POOLGOLD, bopstr[154], 35, 286, field);
	field = SetSHOPOPField(7, SHOPOP_DONE, bopstr[151], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void TEMPLEBLESSITEMReq(int refresh, int page)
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
	GetItemEnchantFlags(gConPC, gEnchantItem, gEnchantItemSlot, SHOPMODE_BLESS);
	field = NewENCHANTREQ(field, gEnchantItem, page);
	field = SetTEMPLEBLESSITEMButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6TEMPLEBLESSItem(void)
{
	int page, last, context, info, done, field, dirty, op, over, selected;
	char text[256];

	InitShopOp();
	page = 0;
	gShopOpGlow[1] = 1;
	last = 0;
	TEMPLEBLESSITEMReq(1, page);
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
			TEMPLEBLESSITEMReq(0, page);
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
					if (BlessEnchantItem(gConPC, itemEnchantType[op], SHOPMODE_BLESS)) {
						PressITEMREQButt(gEnchantItem, field);
						strcpy(text, tshopstr[88]);
						GetEnchantItemName(&lpc[gConPC], text, &lpc[gConPC].inventory[gEnchantItemSlot]);
					}
					TEMPLEBLESSITEMReq(0, page);
					last = 0;
					if (itemEnchantN <= 0 || ICanEnchant(gConPC, gEnchantItem, gEnchantItemSlot, SHOPMODE_BLESS) <= 0) {
						gJumpModule = SHOPOP_DONE;
						gJumpTime = 200;
					}
					dirty = 1;
				} else {
					field = abs(field) - 1;
					over = buttVal[field];
					if (last != field + 1)
						EnchantItemText(gConPC, itemEnchantType[over], 1, SHOPMODE_BLESS);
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
							TEMPLEBLESSITEMReq(0, page);
							dirty = 1;
						}
					} else if (page > 0) {
						page--;
						PressARROWButt(gArrowButt[ARROWBUTT_LEFT][BUTT_UP], gArrowButt[ARROWBUTT_LEFT][BUTT_DOWN], field);
						TEMPLEBLESSITEMReq(0, page);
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
						TEMPLEBLESSITEMReq(0, page);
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
							strcpy(text, tshopstr[152]);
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
				Shop2ScrollDialog(gConPC, TEMPLEBLESSITEMReq, page);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				TEMPLEBLESSITEMReq(0, page);
				dirty = 1;
			}
			last = 0;
		}
		if (PCReply[gConPC].active)
			GMDrawReplyWord(PCReply[gConPC].response, PCLexicon[gConPC].key, gConPC);
		else if (!context && info) {
			ClearInfoBarLine(1);
			BuyBlessText(1);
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

int SetTEMPLEBUYSELLButtons(int field, int mode)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	switch (mode) {
	case SHOPMODE_BLESS:
		field = SetSHOPOPField(1, SHOPOP_BLESS, bopstr[152], 52, 208, field);
		break;
	case SHOPMODE_UNCURSE:
		field = SetSHOPOPField(3, SHOPOP_UNCURSE, bopstr[217], 35, 252, field);
		break;
	}
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[153], 67, 252, field);
	field = SetSHOPOPField(6, SHOPOP_POOLGOLD, bopstr[154], 35, 286, field);
	field = SetSHOPOPField(7, SHOPOP_DONE, bopstr[155], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void BuySellTempleReq(int view, int refresh, int page)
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
	field = SetTEMPLEBUYSELLButtons(field, gSellFlag);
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

int TempleFetchPCInventory(int view)
{
	if (gSellFlag) {
		view = SHOPLIST_PC;
		switch (gSellFlag) {
		case SHOPMODE_BLESS: ConvertPCENCHANTInventoryToSmit(gConPC, view); break;
		case SHOPMODE_UNCURSE: ConvertPCUNCURSEInventoryToSmit(gConPC, view); break;
		}
	}
	return view;
}

void Deep6BuySellTemple(int view, int mode)
{
	char text[256];
	int dirty, field, last, info, context, selected, op, row, party, page, done, result, pages, slot, item;

	InitShopOp();
	InitShopBoxDisplay();
	switch (mode) {
	case SHOPMODE_BLESS: gShopOpGlow[1] = 1; break;
	case SHOPMODE_UNCURSE: gShopOpGlow[3] = 1; break;
	}
	gSellFlag = mode;
	view = TempleFetchPCInventory(view);
	page = 0;
	BuySellTempleReq(view, 1, page);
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
			BuySellTempleReq(view, 0, page);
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
						Deep6TEMPLEBLESSItem();
						gEnchantItemSlot = -1;
						gEnchantItem = 0;
					}
					pages = SmitNumPages(SHOPLIST_PC);
					gShopBoxRec.timer = 0;
					BuySellTempleReq(view, 0, page);
					dirty = 1;
					if (page > pages && --page < 0)
						page = 0;
					break;
				case SHOPOP_UNCURSE:
					if (gEnchantItemSlot != -1 && gEnchantItem > 0) {
						Deep6TEMPLEUNCURSEItem(gConPC, gEnchantItemSlot);
						gEnchantItemSlot = -1;
						gEnchantItem = 0;
					}
					pages = SmitNumPages(SHOPLIST_PC);
					BuySellTempleReq(view, 0, page);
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
						view = TempleFetchPCInventory(view);
					}
					BuySellTempleReq(view, 0, page);
					dirty = 1;
				} else {
					field = abs(field) - 1;
					party = buttVal[field];
					if (gProcButtons & PROCBUTT_RIGHT) {
						gProcButtons &= ~PROCBUTT_RIGHT;
						if (gLocalI[party] != gConPC) {
							SwapLocalReplyLock(gConPC, gLocalI[party]);
							gConPC = gLocalI[party];
							GMGreet(gConPC);
						}
						ClearInfoBarLine(1);
						PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
						DrawMain();
						view = TempleFetchPCInventory(view);
						BuySellTempleReq(view, 0, page);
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
						view = TempleFetchPCInventory(view);
					}
					BuySellTempleReq(view, 0, page);
					dirty = info = 1;
				}
			} else if (BUTT_FIELD(field, gShopButtI, gShopButtN)) {
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					selected = buttVal[field];
					switch (gSellFlag) {
					case SHOPMODE_BLESS:
						item = gSmitInfo[SHOPLIST_PC][selected].item;
						slot = correspondingPCSlot[selected];
						if (slot != -1 && item > 0 && ICanEnchant(gConPC, item, slot, gSellFlag) > 0) {
							gEnchantItemSlot = slot;
							gEnchantItem = item;
							result = 0;
							PressITEMREQButt(item, field);
							gJumpModule = SHOPOP_ENCHANTITEM;
							gJumpTime = 200;
						}
						break;
					case SHOPMODE_UNCURSE:
						item = gSmitInfo[SHOPLIST_PC][selected].item;
						slot = correspondingPCSlot[selected];
						if (slot != -1 && item > 0 && (lpc[gConPC].inventory[slot].flags & INV_CURSED)) {
							gEnchantItem = item;
							gEnchantItemSlot = slot;
							result = 0;
							PressITEMREQButt(item, field);
							gJumpModule = SHOPOP_UNCURSE;
							gJumpTime = 200;
						}
						break;
					}
					if (result) {
						PressITEMREQButt(item, field);
						if (page > pages && --page < 0)
							page = 0;
					}
					BuySellTempleReq(view, 0, page);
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
							BuySellTempleReq(view, 0, page);
							dirty = 1;
						}
					} else if (page > 0) {
						page--;
						PressARROWButt(gArrowButt[ARROWBUTT_LEFT][BUTT_UP], gArrowButt[ARROWBUTT_LEFT][BUTT_DOWN], field);
						BuySellTempleReq(view, 0, page);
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
						view = TempleFetchPCInventory(view);
						BuySellTempleReq(view, 0, page);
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
							strcpy(text, tshopstr[138]);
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
				Shop3ScrollDialog(gConPC, BuySellTempleReq, page, view);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				BuySellTempleReq(view, 0, page);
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

int MorgueResurrectPrice(PC *pc)
{
	int price = 25;
	int level = ClassExpLevel(pc, 0);
	int increment = 0;
	int i;

	for (i = 0; i < level; i++) {
		increment += 25;
		price += increment;
	}
	return price;
}

int GetMorgueRitesPrice(PC *patient)
{
	int level = ClassExpLevel(patient, 0);
	int price = 0;
	int charge, cost, duration;

	if (patient->currentHP < patient->maxHP)
		price = patient->maxHP - patient->currentHP;
	if (patient->affliction[AFFLICT_POISONED]) {
		cost = patient->affliction[AFFLICT_POISONED] * 50;
		if (cost < 50)
			cost = 50;
		duration = patient->affliction[AFFLICT_POISONINTERVAL] / 1000;
		if (duration <= 10)
			cost *= 4;
		else if (duration <= 20)
			cost *= 3;
		else if (duration <= 40)
			cost *= 2;
		price += cost + 50;
	}
	if (patient->affliction[AFFLICT_INSANE]) {
		charge = 0;
		charge += patient->affliction[AFFLICT_INSANE] ? level * 100 : 0;
		price += charge;
	}
	if (patient->affliction[AFFLICT_DISEASED]) {
		charge = 0;
		charge += patient->affliction[AFFLICT_DISEASED] ? level * 100 : 0;
		price += charge;
	}
	if (patient->affliction[AFFLICT_CURSED]) {
		cost = MorgueResurrectPrice(patient) / 2;
		if (cost < 100)
			cost = 100;
		price += cost;
	}
	if (patient->status == STATUS_STONE || patient->status == STATUS_INANIMATE)
		price += 500 + level * 100;
	if (patient->status >= STATUS_DEAD) {
		cost = MorgueResurrectPrice(patient);
		if (patient->status > STATUS_DEAD)
			cost *= 2;
		price += cost;
	}
	return price;
}

void CreateMorgueList(void)
{
	int price, pc;
	long i;

	for (i = 0; i < MAX_ROSTER; i++) {
		gRitesFlag[i] = 0;
		if (gRitesPort[i])
			gRitesPort[i] = FreePCPortrait(gRitesPort[i]);
	}
	roster_fd = open("ROSTER.DAT", O_RDWR | O_BINARY);
	if (roster_fd == -1)
		D6Err("DEEP6: Can't Open ROSTER.DAT");
	_lseek(roster_fd, 0, SEEK_SET);
	read(roster_fd, &rosterHead, sizeof(rosterHead));
	for (i = 0; i < MAX_ROSTER; i++) {
		gRitesFlag[i] = 0;
		if (rosterHead.offset[i] && !rosterHead.status[i]) {
			LoadPC(i, &tempPC);
			if (tempPC.status) {
				gRitesFlag[i] = -1;
				gRitesStatus[i] = tempPC.status;
				gRitesPort[i] = LoadPCPortrait(MyPCPortrait(&tempPC));
				strcpy(gRitesName[i], tempPC.name);
				gRitesPrice[i] = GetMorgueRitesPrice(&tempPC);
			}
		}
	}
	close(roster_fd);
	for (i = 0; i < gLocalN; i++) {
		pc = gLocalI[i];
		price = GetMorgueRitesPrice(&lpc[pc]);
		if (price > 0) {
			gRitesFlag[lpc[pc].rosterSlot] = pc + 1;
			gRitesStatus[lpc[pc].rosterSlot] = lpc[pc].status;
			if (!gRitesPort[lpc[pc].rosterSlot])
				gRitesPort[lpc[pc].rosterSlot] = LoadPCPortrait(MyPCPortrait(&lpc[pc]));
			strcpy(gRitesName[lpc[pc].rosterSlot], lpc[pc].name);
			gRitesPrice[lpc[pc].rosterSlot] = price;
		}
	}
}

void InitMorgue(void)
{
	int i;

	for (i = 0; i < MAX_ROSTER; i++) {
		gRitesFlag[i] = 0;
		gRitesPort[i] = NULL;
	}
	CreateMorgueList();
}

void MorgueRitesText(int pc, int slot, int update)
{
	char name[80], text[256];
	int price = gRitesPrice[slot];

	strcpy(name, gRitesName[slot]);
	UpperCaseName(name);
	if (!price)
		sprintf(text, tshopstr[89], name);
	else if (gRitesStatus[slot] > STATUS_DEAD)
		sprintf(text, tshopstr[155], name, price);
	else if (gRitesStatus[slot] == STATUS_DEAD)
		sprintf(text, tshopstr[90], name, price);
	else if (gRitesStatus[slot] == STATUS_STONE || gRitesStatus[slot] == STATUS_INANIMATE)
		sprintf(text, tshopstr[91], name, price);
	else
		sprintf(text, tshopstr[92], name, price);
	DisplayInfoBarLine(text, update);
}

void PerformRosterRite(PC *patient)
{
	char text[256];
	int ability, loss;

	patient->currentHP = patient->maxHP;
	patient->affliction[AFFLICT_ASLEEP] = 0;
	patient->affliction[AFFLICT_AFRAID] = 0;
	patient->affliction[AFFLICT_SILENCED] = 0;
	patient->affliction[AFFLICT_PARALYZED] = 0;
	patient->affliction[AFFLICT_BLIND] = 0;
	patient->affliction[AFFLICT_INSANE] = 0;
	patient->affliction[AFFLICT_POISONED] = 0;
	patient->affliction[AFFLICT_POISONINTERVAL] = 0;
	patient->affliction[AFFLICT_POISONTIMER] = 0;
	patient->affliction[AFFLICT_ILL] = 0;
	patient->affliction[AFFLICT_DISEASED] = 0;
	patient->affliction[AFFLICT_CHARMED] = 0;
	patient->affliction[AFFLICT_CURSED] = 0;
	patient->affliction[AFFLICT_POSSESSED] = 0;

	sprintf(text, tshopstr[171], patient->name);
	if (patient->status == STATUS_STONE || patient->status == STATUS_INANIMATE)
		sprintf(text, tshopstr[172], patient->name);
	if (patient->status >= STATUS_DEAD)
		sprintf(text, tshopstr[173], patient->name);
	if (patient->status > STATUS_DEAD) {
		if (Random(100) > patient->luck) {
			do {
				ability = Random(8);
			} while (ability == ABILITY_FORTITUDE);
			if (patient->ability[ability] > 1) {
				patient->ability[ability]--;
				GMMessage(text);
				sprintf(text, tshopstr[174], patient->name, abilstr[ability]);
			}
		}

		if (patient->ability[ABILITY_FORTITUDE] > 1) {
			patient->ability[ABILITY_FORTITUDE]--;
			GMMessage(text);
			sprintf(text, tshopstr[174], patient->name, abilstr[5]);
		}

		if (patient->maxHP > 10) {
			loss = Random(3) + 1;
			if (loss > 0) {
				patient->maxHP -= loss;
				patient->currentHP = patient->maxHP;
				GMMessage(text);
				if (loss > 1)
					sprintf(text, tshopstr[176], patient->name, loss);
				else
					sprintf(text, tshopstr[175], patient->name, loss);
			}
		}
	}

	GMMessage(text);
	patient->status = STATUS_OK;
	patient->fatigue = 0;
}

void DoTheRosterRite(int slot)
{
	roster_fd = open("ROSTER.DAT", O_RDWR | O_BINARY);
	if (roster_fd == -1)
		D6Err("DEEP6: Can't Open ROSTER.DAT");
	_lseek(roster_fd, 0, SEEK_SET);
	read(roster_fd, &rosterHead, sizeof(rosterHead));
	LoadPC(slot, &tempPC);
	PerformRosterRite(&tempPC);
	SavePC(slot, &tempPC, rosterHead.status[slot]);
	close(roster_fd);
}

void PerformMorgueRites(int slot)
{
	if (gRitesFlag[slot] < 0)
		DoTheRosterRite(slot);
	else if (gRitesFlag[slot] > 0)
		PerformRosterRite(&lpc[gRitesFlag[slot] - 1]);
	GMProcessButton(gConPC, 0);
	gRitesFlag[slot] = 0;
	gRitesPrice[slot] = 0;
}

int MorgueRites(int pc, int slot)
{
	int price = gRitesPrice[slot];

	if (!price) {
		GMProcessButton(gConPC, GMBUTT_NORITES);
		return 0;
	}
	if (price > lpc[pc].gold) {
		GMProcessButton(pc, GMBUTT_NOGOLD);
		return 0;
	}
	TakePCGold(&lpc[pc], -1, price);
	PerformMorgueRites(slot);
	return 1;
}

int SetMORGUEButtons(int field)
{
	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(0, SHOPOP_RITES, bopstr[204], 7, 208, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[205], 67, 252, field);
	field = SetSHOPOPField(6, SHOPOP_POOLGOLD, bopstr[206], 35, 286, field);
	field = SetSHOPOPField(7, SHOPOP_DONE, bopstr[207], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void TEMPLEMorgueReq(int refresh)
{
	Point at;
	int field, visible, height;
	long slot;
	const int rowGap = 20;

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
	visible = 0;
	gShopButtN = 0;
	for (slot = 0; slot < MAX_ROSTER; slot++)
		if (gRitesFlag[slot]) {
			height = gPicButt->size.height;

			MakePCButt(field, gPicButt, slot, gRitesPort[slot],
			            115 + (visible % 6) * (gPicButt->size.width + 10),
			            260 - (visible / 6) * (height + rowGap), gRitesName[slot], 0);
			field++;
			visible++;
		}
	gShopButtN = field - gShopButtI;
	field = SetMORGUEButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6TEMPLEMorgue(void)
{
	char text[256];
	int dirty, field, last, info, context, selected, op;
	int done;

	InitShopOp();
	InitMorgue();
	gShopOpGlow[0] = 1;
	TEMPLEMorgueReq(1);
	info = 1;
	last = 0;
	gJumpModule = -1;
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
			TEMPLEMorgueReq(0);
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
					TEMPLEMorgueReq(0);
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
						TEMPLEMorgueReq(0);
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
					TEMPLEMorgueReq(0);
					dirty = info = 1;
				}
			} else if (BUTT_FIELD(field, gShopButtI, gShopButtN)) {
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					selected = buttVal[field];
					if (MorgueRites(gConPC, selected))
						PressPCButt(gPicButt, gRitesPort[selected], field);
					TEMPLEMorgueReq(0);
					last = 0;
					dirty = 1;
				} else {
					field = abs(field) - 1;
					selected = buttVal[field];
					if (last != field + 1)
						MorgueRitesText(gConPC, selected, 1);
					info = 1;
					last = field + 1;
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
					case SHOPOP_RITES: break;
					case SHOPOP_REVIEW:
						if (SB_Tag.field)
							SB_FreeTag();
						ClearInfoBarLine(1);
						PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
						gShopOpGlow[selected] = 0;
						DrawMain();
						TEMPLEMorgueReq(0);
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
					case SHOPOP_RITES:
						if (last != field + 1) {
							strcpy(text, tshopstr[154]);
							DisplayInfoBarLine(text, 1);
						}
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
				ShopScrollDialog(gConPC, TEMPLEMorgueReq);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				TEMPLEMorgueReq(0);
				dirty = 1;
			}
			last = 0;
		}
		if (PCReply[gConPC].active)
			GMDrawReplyWord(PCReply[gConPC].response, PCLexicon[gConPC].key, gConPC);
		else if (!context && info) {
			ClearInfoBarLine(1);
			sprintf(text, tshopstr[153], lpc[gConPC].name, lpc[gConPC].gold);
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

int GetDonatePrice(int pc)
{
	int level = ClassExpLevel(&lpc[pc], 0);
	int price = GetTrainAbilPrice(pc, 7);

	return price + lpc[pc].luck * level * 10;
}

void Deep6TEMPLEUNCURSEItem(int pc, int slot)
{
	int id = lpc[pc].inventory[slot].id, price, amount;
	ItemSlot item;

	if (!id)
		return;
	price = GetSaleItemPrice(&lpc[pc], id, slot, SHOPMODE_UNCURSE);
	if (price > lpc[pc].gold) {
		GMProcessButton(pc, GMBUTT_NOGOLD);
		return;
	}
	TakePCGold(&lpc[pc], -1, price);
	lpc[pc].inventory[slot].flags &= ~INV_CURSED;
	memcpy(&item, &lpc[pc].inventory[slot], sizeof(item));
	if (GiveItemToPC(&lpc[pc], -1, id, ITEMINIT_COPY, &item, &amount) != -1)
		lpc[pc].inventory[slot].id = 0;
	lpc[pc].carryLoad = CarryLoad(&lpc[pc]);
	ReEquip(&lpc[pc]);
	GMProcessButton(gConPC, 5);
}

int TempleDonate(int pc)
{
	int price;

	if (lpc[pc].training & TRAINING_DONATED) {
		GMProcessButton(gConPC, GMBUTT_DONATED);
		return 0;
	}
	price = GetDonatePrice(pc);
	if (price > lpc[pc].gold) {
		GMProcessButton(pc, GMBUTT_NOGOLD);
		return 0;
	}
	TakePCGold(&lpc[pc], -1, price);
	if (lpc[pc].ability[ABILITY_PRESENCE] < MAX_BONUSABILITY)
		lpc[pc].ability[ABILITY_PRESENCE]++;
	lpc[pc].luck += 10;
	if (lpc[pc].luck > MAX_LUCK)
		lpc[pc].luck = MAX_LUCK;
	lpc[pc].training |= TRAINING_DONATED;
	GMProcessButton(gConPC, 2);
	return 1;
}

void DonateText(int pc, int update)
{
	char name[80], text[256];
	int price = GetDonatePrice(pc);

	strcpy(name, lpc[pc].name);
	UpperCaseName(name);
	if (lpc[pc].training & TRAINING_DONATED)
		sprintf(text, tshopstr[93], name);
	else
		sprintf(text, tshopstr[94], name, price);
	DisplayInfoBarLine(text, update);
}

void LoadTEMPLEButtons(void)
{
	gShopBall[0][BALL_UP] = Bmp16_MaskLoadFromBMP("ICBLESSU.BMP", BMP_COLORKEY);
	gShopBall[0][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICBLESSO.BMP", BMP_COLORKEY);
	gShopBall[0][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICBLESSD.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_UP] = Bmp16_MaskLoadFromBMP("ICRITESU.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICRITESO.BMP", BMP_COLORKEY);
	gShopBall[1][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICRITESD.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_UP] = Bmp16_MaskLoadFromBMP("ICDONATU.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICDONATO.BMP", BMP_COLORKEY);
	gShopBall[2][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICDONATD.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_UP] = Bmp16_MaskLoadFromBMP("ICSPECU.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_OVER] = Bmp16_MaskLoadFromBMP("ICSPECO.BMP", BMP_COLORKEY);
	gShopBall[3][BALL_DOWN] = Bmp16_MaskLoadFromBMP("ICSPECD.BMP", BMP_COLORKEY);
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

void DoneTEMPLEButtons(void)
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

void InitTemple(void)
{
	InitI99Icons();
	gShopBack = Bmp16_LoadFromBMP("SHOPTMPL.BMP");
	InitDialogWindow();
	LoadAnim(KEEPER_TEMPLE01 + gTownNumber);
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
	LoadTEMPLEButtons();
	LoadLPCJournals();
	LoadWorldGameData();
	Audio__WavePlay(sfxHandle[SFX_CHURCH1], 0);
}

void DoneTemple(void)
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
	DoneTEMPLEButtons();
	Bitmap_Free(gShopBack);
}

int TempleGuildJoin(int pc)
{
	if (lpc[pc].gold < GUILDJOIN_FEE) {
		GMProcessButton(pc, GMBUTT_NOGOLD);
		return 0;
	}
	TakePCGold(&lpc[pc], -1, GUILDJOIN_FEE);
	lpc[pc].membership[GUILD_PRIEST] = 1;
	return 1;
}

int TempleGuildEligible(int pc)
{
	i16 role;

	if (lpc[pc].membership[GUILD_PRIEST] > 0)
		return 1;
	role = lpc[pc].role;
	return role == ROLE_PRIEST || role == ROLE_PALADIN || role == ROLE_MONK || role == ROLE_WARLOCK || role == ROLE_VALKYRIE || role == ROLE_ZENMASTER ||
	    lpc[pc].roleProgress[ROLE_PALADIN] ||
	    lpc[pc].roleProgress[ROLE_MONK] ||
	    lpc[pc].roleProgress[ROLE_WARLOCK] ||
	    lpc[pc].roleProgress[ROLE_VALKYRIE] ||
	    lpc[pc].roleProgress[ROLE_ZENMASTER];
}

void TempleGuildText(int pc, int update)
{
	char name[80], text[256];
	int rank;

	strcpy(name, lpc[pc].name);
	UpperCaseName(name);
	rank = lpc[pc].membership[GUILD_PRIEST];
	text[0] = 0;
	if (rank > 0)
		sprintf(text, tshopstr[95], name, rank);
	else if (rank < 0)
		sprintf(text, tshopstr[96], name);
	else if (TempleGuildEligible(pc))
		sprintf(text, tshopstr[97], name, GUILDJOIN_FEE);
	else
		sprintf(text, tshopstr[98], name);
	if (text[0])
		DisplayInfoBarLine(text, update);
}

void BlessText(int pc, int update)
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
		sprintf(text, tshopstr[99], name);
	else if (count > 1)
		sprintf(text, tshopstr[101], name, count);
	else
		sprintf(text, tshopstr[100], name, count);
	DisplayInfoBarLine(text, update);
}

void UncurseText(int pc, int update)
{
	char name[80], text[256];
	int i, count, id;
	PC *player = &lpc[pc];

	strcpy(name, player->name);
	UpperCaseName(name);
	count = 0;
	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		id = player->inventory[i].id;
		if (id && (player->inventory[i].flags & INV_CURSED))
			count++;
	}
	if (!count)
		sprintf(text, tshopstr[157], name);
	else if (count > 1)
		sprintf(text, tshopstr[159], name, count);
	else
		sprintf(text, tshopstr[158], name, count);
	DisplayInfoBarLine(text, update);
}

int SetTEMPLEButtons(int field)
{
	int label;

	gShopOpButtI = field;
	gShopOpButtN = 0;
	field = SetSHOPOPField(0, SHOPOP_RITES, bopstr[156], 7, 208, field);
	field = SetSHOPOPField(1, SHOPOP_BLESS, bopstr[157], 52, 208, field);
	field = SetSHOPOPField(2, SHOPOP_DONATE, bopstr[158], 3, 252, field);
	field = SetSHOPOPField(3, SHOPOP_UNCURSE, bopstr[217], 35, 252, field);
	field = SetSHOPOPField(4, SHOPOP_REVIEW, bopstr[159], 67, 252, field);
	label = 180;
	if (lpc[gConPC].membership[GUILD_PRIEST] > 0)
		label = 179;
	else if (TempleGuildEligible(gConPC))
		label = 160;
	field = SetSHOPOPField(5, SHOPOP_GUILD, bopstr[label], 3, 286, field);
	field = SetSHOPOPField(6, SHOPOP_POOLGOLD, bopstr[161], 35, 286, field);
	field = SetSHOPOPField(7, SHOPOP_EXIT, bopstr[162], 67, 286, field);
	gShopOpButtN = field - gShopOpButtI;
	return field;
}

void TempleReq(int refresh)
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
	field = SetTEMPLEButtons(field);
	field = SetPCNEXTButtons(field);
	field = SetDialogSkull(gConPC, field);
	if (PCReply[gConPC].active)
		GMReplyReq(field, gConPC);
	else
		DrawScrollGold(gConPC);
	if (refresh)
		Screen_Update();
}

void Deep6Temple(void)
{
	int field, selected, context, last, info, dirty, op;
	char text[256];

	Card_SetTimerThread(CARDTIMER_START);
	UseMousePointer(mousePtr[MPTR_HOURGLASS]);
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	gTempleNum = 0;
	InitShopOp();
	InitTemple();
	gBlockInput = 500;
	GMInitSpoke();
	GMInitGM(gTempleGM[gTownNumber]);
	UseMousePointer(mousePtr[MPTR_POINT]);
	GMGreet(gConPC);
	TempleReq(1);
	Card_SetTimerThread(CARDTIMER_STOP);
	gJumpModule = -1;
	gJumpTime = context = 0;
	last = 0;
	info = 1;
	while (gGameState == GS_TEMPLE) {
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
			TempleReq(0);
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
				case SHOPOP_RITES: Deep6TEMPLEMorgue(); break;
				case SHOPOP_BLESS: Deep6BuySellTemple(gTempleNum, SHOPMODE_BLESS); break;
				case SHOPOP_UNCURSE: Deep6BuySellTemple(gTempleNum, SHOPMODE_UNCURSE); break;
				case SHOPOP_DONATE: TempleDonate(gConPC); break;
				case SHOPOP_GUILD: Deep6TEMPLEGUILD(); break;
				}
				context = 1;
				gJumpModule = -1;
				gJumpTime = 0;
				TempleReq(1);
				last = 0;
			}
		} else if (field) {
			if (BUTT_FIELD(field, gPartyButtI, gPartyButtN)) {
				context = 1;
				if (field > 0) {
					field = abs(field) - 1;
					op = buttVal[field];
					Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
					if (gLocalI[op] != gConPC) {
						SwapLocalReplyLock(gConPC, gLocalI[op]);
						gConPC = gLocalI[op];
						GMGreet(gConPC);
					}
					TempleReq(0);
					dirty = 1;
				} else {
					field = abs(field) - 1;
					op = buttVal[field];
					if (gProcButtons & PROCBUTT_RIGHT) {
						gProcButtons &= ~PROCBUTT_RIGHT;
						if (gLocalI[op] != gConPC) {
							Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
							SwapLocalReplyLock(gConPC, gLocalI[op]);
							gConPC = gLocalI[op];
							GMGreet(gConPC);
						}
						ClearInfoBarLine(1);
						PCStatusSwitchBox(&lpc[gConPC], gConPC, gConPC, PCPAGE_INVENTORY);
						DrawMain();
						TempleReq(0);
						gNewInfoReady = dirty = 1;
					}
				}
				if (last != field + 1) {
					sprintf(text, tshopstr[110], lpc[gLocalI[op]].name);
					DisplayInfoBarLine(text, 1);
				}
				info = 1;
				last = field + 1;
			} else if (BUTT_FIELD(field, gPCNextButtI, gPCNextButtN)) {
				if (field > 0) {
					Audio__WavePlay(sfxHandle[SFX_PCNEXT], 0);
					field = abs(field) - 1;
					op = buttVal[field];
					gPCNextPress[op] = 200;
					UpdatePCPREVNEXT(op, buttX[field], buttY[field], 1);
					op = op ? LPCSTATUSNextButton(gConPC) : LPCSTATUSPrevButton(gConPC);
					if (op != gConPC) {
						SwapLocalReplyLock(gConPC, op);
						gConPC = op;
						GMGreet(op);
					}
					TempleReq(0);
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
					if (op == SHOPOP_GUILD && !TempleGuildEligible(gConPC))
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
					case SHOPOP_RITES:
						gJumpModule = SHOPOP_RITES;
						gJumpTime = 200;
						break;
					case SHOPOP_BLESS:
						gJumpModule = SHOPOP_BLESS;
						gJumpTime = 200;
						break;
					case SHOPOP_UNCURSE:
						gJumpModule = SHOPOP_UNCURSE;
						gJumpTime = 200;
						break;
					case SHOPOP_DONATE:
						gJumpModule = SHOPOP_DONATE;
						gJumpTime = 200;
						break;
					case SHOPOP_GUILD:
						if (TempleGuildEligible(gConPC)) {
							if (!lpc[gConPC].membership[GUILD_PRIEST] && !TempleGuildJoin(gConPC))
								GMProcessButton(gConPC, GMBUTT_NOGOLD);
							if (lpc[gConPC].membership[GUILD_PRIEST] > 0) {
								GMProcessButton(gConPC, 3);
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
						TempleReq(0);
						gNewInfoReady = dirty = 1;
						break;
					case SHOPOP_POOLGOLD:
						PoolPCGold(&lpc[gConPC], -1);
						gShopOpGlow[selected] = 0;
						break;
					case SHOPOP_EXIT: GMProcessButton(gConPC, 4); break;
					}
					last = 0;
				} else {
					field = abs(field) - 1;
					selected = buttVal[field];
					op = gShopOpVal[selected];
					switch (op) {
					case SHOPOP_RITES:
						if (last != field + 1) {
							strcpy(text, tshopstr[154]);
							DisplayInfoBarLine(text, 1);
						}
						info = 1;
						break;
					case SHOPOP_BLESS:
						if (last != field + 1)
							BlessText(gConPC, 1);
						info = 1;
						break;
					case SHOPOP_UNCURSE:
						if (last != field + 1)
							UncurseText(gConPC, 1);
						info = 1;
						break;
					case SHOPOP_DONATE:
						if (last != field + 1)
							DonateText(gConPC, 1);
						info = 1;
						break;
					case SHOPOP_GUILD:
						if (last != field + 1)
							TempleGuildText(gConPC, 1);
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
							strcpy(text, tshopstr[118]);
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
				ShopScrollDialog(gConPC, TempleReq);
				info = 1;
			}
		} else if (last) {
			if (!dirty) {
				TempleReq(0);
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
	DoneTemple();
}

void ConvertPCUNCURSEInventoryToSmit(int pc, int view)
{
	int i, id, count;
	PC *player = &lpc[pc];

	memset(gSmitInfo[view], 0, sizeof(gSmitInfo[view]));
	memset(correspondingPCSlot, 0, sizeof(correspondingPCSlot));
	count = 0;
	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		id = player->inventory[i].id;
		if (!id || !(player->inventory[i].flags & INV_CURSED))
			continue;
		if (count >= MAX_SHOPITEM)
			return;
		gSmitInfo[view][count].item = id;
		gSmitInfo[view][count].quantity = 1;
		gSmitIDENTIFY[view][count] = i;
		correspondingPCSlot[count] = i;
		count++;
	}
}

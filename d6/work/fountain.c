#include <stddef.h>
#include <stdio.h>
#include "graphobj.h"
#include "palette.h"
#include "combat.h"
#include "d6glob.h"
#include "d6string.h"
#include "globals.h"
#include "pcskill.h"
#include "scenload.h"
#include "treasure.h"
#include "fountain.h"

Fountain gFountain[] = {
	{ 100510, 0x201, 1, 3 },
	{ 200327, 0x009, 1, 3 },
	{ 200328, 0x050, 1, 2 },
	{ 200763, 0x005, 2, 4 },
	{ 100425, 0x005, 2, 4 },
	{ 100428, 0x009, 4, 6 },
	{ 100429, 0x201, 4, 6 },
	{ 100394, 0x043, 6, 8 },
	{ 100395, 0x241, 6, 8 },
	{ 200105, 0x209, 7, 10 },
	{ 100275, 0x052, 8, 12 },
	{ 100276, 0x250, 8, 12 },
	{ 200228, 0x009, 9, 15 },
	{ 200229, 0x201, 9, 15 },
	{ 100258, 0x003, 10, 18 },
	{ 100259, 0x201, 10, 18 },
	{ 100229, 0x203, 12, 20 },
	{ -1 }
};

extern int Random(int);

void FountainEffect(int player, int index)
{
	char message[256];
	long i;
	int heal, amount, count, power, effect, choices[FOUNTAIN_NUMOF];

	if (!gMonster[player].active || gMonster[player].status)
		return;
	if (gFountain[index].wait[player] > 0)
		goto noEffect;
	gFountain[index].wait[player] = gFountain[index].delay;
	count = 0;
	for (i = 0; i < FOUNTAIN_NUMOF; i++) {
		if (gFountain[index].effects & (1 << i))
			choices[count++] = i;
	}
	if (count <= 0)
		goto noEffect;

	power = gFountain[index].power;
	amount = DamageDice(power, 6, power);
	message[0] = 0;
	index = Random(count);
	effect = choices[index];
	heal = 0;
	switch (effect) {
	case FOUNTAIN_REFRESH:
		gMonster[player].fatigue -= amount;
		if (gMonster[player].fatigue < 0)
			gMonster[player].fatigue = 0;
		pc[player].fatigue = gMonster[player].fatigue;
		heal = 1;
		break;
	case FOUNTAIN_HEAL:
	case FOUNTAIN_CURE:
	case FOUNTAIN_HEALCURE:
		if (HasTrait(player, TRAIT_VAMPIRISM))
			goto noEffect;
		if (OKHasTrait(player, TRAIT_REGENERATION))
			amount *= 2;
		if (effect != FOUNTAIN_CURE) {
			gMonster[player].currentHP += amount;
			if (gMonster[player].currentHP > gMonster[player].maxHP)
				gMonster[player].currentHP = gMonster[player].maxHP;
			pc[player].currentHP = gMonster[player].currentHP;
		}
		if (effect != FOUNTAIN_HEAL) {
			SetAffli(player, AFFLICT_BLIND, 0);
			SetAffli(player, AFFLICT_INSANE, 0);
			SetAffli(player, AFFLICT_POISONED, 0);
			SetAffli(player, AFFLICT_POISONINTERVAL, 0);
			SetAffli(player, AFFLICT_POISONTIMER, 0);
			SetAffli(player, AFFLICT_ILL, 0);
			SetAffli(player, AFFLICT_DISEASED, 0);
		}
		heal = 1;
		break;
	case FOUNTAIN_POISON:
		PoisonMonster(player, -1, power, 30, message);
		if (!message[0])
			goto noEffect;
		break;
	case FOUNTAIN_PARALYZE:
		SetAffliAcc(player, AFFLICT_PARALYZED, amount * 1000);
		MonsterDisable(player, amount * 1000);
		break;
	case FOUNTAIN_STONE:
		gMonster[player].status = STATUS_STONE;
		pc[player].status = STATUS_STONE;
		MonsterDisable(player, 3600000);
		break;
	case FOUNTAIN_MANA:
		for (i = 0; i < SCHOOL_NUMOF; i++) {
			if (pc[player].maxMana[i] > 0) {
				pc[player].mana[i] += amount;
				if (pc[player].mana[i] > pc[player].maxMana[i])
					pc[player].mana[i] = pc[player].maxMana[i];
			}
		}
		break;
	case FOUNTAIN_DRAINMANA:
		for (i = 0; i < SCHOOL_NUMOF; i++) {
			if (pc[player].maxMana[i] > 0) {
				pc[player].mana[i] -= amount;
				if (pc[player].mana[i] < 0)
					pc[player].mana[i] = 0;
			}
		}
		break;
	default:
		goto noEffect;
	}
	gPartyU[player] = 1;
	NetMsg_PMAN(player);
	if (heal)
		DropArrowAttachments(player);
	sprintf(zStr, spokestr[130 + effect], MyName(player));
	CombatMessage(pc[player].owner, zStr, 1000, COLOR_WHITE);
	return;
noEffect:
	sprintf(zStr, spokestr[129], MyName(player));
	CombatMessage(pc[player].owner, zStr, 1000, COLOR_WHITE);
}

int FountainDrink(int player, u32 tag)
{
	int i;

	if (gMonster[player].mode == MODE_READY || gMonster[player].mode == MODE_MOVE) {
		for (i = 0; gFountain[i].object != -1; i++) {
			if (tag == gOBJTag[GetObjNum(gFountain[i].object)]) {
				if ((tag & OBJID_PROP) &&
				    (Prop[gTerrObjData[tag & OBJID_INDEX]]->flags & PROPF_FOUNTAIN))
					FountainEffect(player, i);
				return 0;
			}
		}
	}
	return -1;
}

void FountainUpdate(void)
{
	int i, player;

	if (!gMultiPlayer || gController) {
		for (i = 0; gFountain[i].object != -1; i++)
			for (player = 0; player < MAX_PC; player++)
				if (gFountain[i].wait[player] > 0)
					gFountain[i].wait[player]--;
	}
}

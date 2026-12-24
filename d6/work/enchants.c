#include "graphobj.h"
#include "d6glob.h"
#include "globals.h"
#include "enchants.h"

int FindEnchantment(int actor, int effect)
{
	int i;

	for (i = 0; i < gMonster[actor].count; i++)
		if (gMonster[actor].effect[i] == effect)
			return i;
	return -1;
}

void RemoveEnchant(int actor, int slot)
{
	int i, power = gMonster[actor].strength[slot];

	switch (gMonster[actor].effect[slot]) {
	case ENCHANT_BLESS:
		gMonster[actor].hitMod -= power;
		break;
	case ENCHANT_WEAKEN:
		gMonster[actor].hitMod += power;
		gMonster[actor].dodgeMod += power;
		gMonster[actor].damageMod += power;
		break;
	case ENCHANT_SHADOW:
		gMonster[actor].flags &= ~MONF_HIDDEN;
		if (!(gMonster[actor].flags & MONF_FOLLOWER))
			Monster_SetFade(actor, -1, gMonster[actor].fadeLevel, FADE_NONE, 500);
		gMonster[actor].object->flags &= ~OBJF_SHADOW;
		break;
	case ENCHANT_INVISIBLE:
		gMonster[actor].flags &= ~(MONF_HIDDEN | MONF_INVISIBLE);
		if (!(gMonster[actor].flags & MONF_FOLLOWER))
			Monster_SetFade(actor, -1, gMonster[actor].fadeLevel, FADE_NONE, 500);
		gMonster[actor].object->flags &= ~OBJF_SHADOW;
		break;
	case ENCHANT_TOUGHEN:
		gMonster[actor].maxHP -= power;
		if (gMonster[actor].currentHP > gMonster[actor].maxHP)
			gMonster[actor].currentHP = gMonster[actor].maxHP;
		if (actor < MAX_PC) {
			pc[actor].maxHP = gMonster[actor].maxHP;
			pc[actor].currentHP = gMonster[actor].currentHP;
		}
		break;
	case ENCHANT_HASTEN: gMonster[actor].speedMod -= power; break;
	case ENCHANT_SLOW: gMonster[actor].speedMod += power; break;
	case ENCHANT_ARMOR: gMonster[actor].armorMod -= power; break;
	case ENCHANT_SOFTEN: gMonster[actor].armorMod += power; break;
	case ENCHANT_BLOODLUST:
		gMonster[actor].damageMod -= power;
		gMonster[actor].hitMod -= power;
		break;
	case ENCHANT_HEROICMIGHT:
		gMonster[actor].damageMod -= power;
		gMonster[actor].hitMod -= power;
		gMonster[actor].dodgeMod -= power;
		gMonster[actor].armorMod -= power;
		break;
	case ENCHANT_NIMBLE: gMonster[actor].dodgeMod -= power; break;
	case ENCHANT_LURE: gMonster[actor].attractMod -= power; break;
	case ENCHANT_REPEL: gMonster[actor].attractMod += power; break;
	case ENCHANT_VINEOFLIFE: gMonster[actor].enchantFlags &= ~ENCHANTF_VINEOFLIFE; break;
	case ENCHANT_LAVAWALK: gMonster[actor].enchantFlags &= ~ENCHANTF_LAVAWALK; break;
	case ENCHANT_REFLECTDAMAGE: gMonster[actor].enchantFlags &= ~ENCHANTF_REFLECTDAMAGE; break;
	case ENCHANT_BERSERK: gMonster[actor].enchantFlags &= ~ENCHANTF_BERSERK; break;
	case ENCHANT_MERLINSSHIELD: gMonster[actor].enchantFlags &= ~ENCHANTF_MERLINSSHIELD; break;
	}
	gMonster[actor].count--;
	for (i = slot; i < gMonster[actor].count; i++) {
		gMonster[actor].effect[i] = gMonster[actor].effect[i + 1];
		gMonster[actor].strength[i] = gMonster[actor].strength[i + 1];
		gMonster[actor].duration[i] = gMonster[actor].duration[i + 1];
	}
}

void AddEnchant(int actor, int effect, int power, unsigned duration)
{
	int i, slot;

	if (actor == -1 || !gMonster[actor].active || gMonster[actor].status)
		return;
	if ((effect == ENCHANT_SHADOW || effect == ENCHANT_INVISIBLE || effect == ENCHANT_VINEOFLIFE ||
	     effect == ENCHANT_LAVAWALK || effect == ENCHANT_REFLECTDAMAGE || effect == ENCHANT_BERSERK ||
	     effect == ENCHANT_MERLINSSHIELD) && (slot = FindEnchantment(actor, effect)) != -1)
		gMonster[actor].duration[slot] += duration;
	else {
		if (gMonster[actor].count == MAX_MONEFFECT) {
			slot = 0;
			for (i = 0; i < gMonster[actor].count; i++)
				if (gMonster[actor].duration[i] < gMonster[actor].duration[slot])
					slot = i;
			RemoveEnchant(actor, slot);
		}
		slot = gMonster[actor].count;
		gMonster[actor].count++;
		gMonster[actor].effect[slot] = effect;
		gMonster[actor].strength[slot] = power;
		gMonster[actor].duration[slot] = duration;
		switch (gMonster[actor].effect[slot]) {
		case ENCHANT_BLESS: gMonster[actor].hitMod += power; break;
		case ENCHANT_WEAKEN:
			gMonster[actor].hitMod -= power;
			gMonster[actor].dodgeMod -= power;
			gMonster[actor].damageMod -= power;
			break;
		case ENCHANT_SHADOW:
			gMonster[actor].flags |= MONF_HIDING;
			if (!(gMonster[actor].flags & MONF_FOLLOWER))
				Monster_SetFade(actor, 1, gMonster[actor].fadeLevel, FADE_HIDDEN, 500);
			break;
		case ENCHANT_INVISIBLE:
			gMonster[actor].flags |= MONF_INVISIBLE;
			if (!(gMonster[actor].flags & MONF_FOLLOWER))
				Monster_SetFade(actor, 1, gMonster[actor].fadeLevel, FADE_HIDDEN, 500);
			gMonster[actor].object->flags &= ~OBJF_SHADOW;
			break;
		case ENCHANT_TOUGHEN:
			if (!gMonster[actor].status) {
				gMonster[actor].maxHP += power;
				gMonster[actor].currentHP += power;
				if (actor < MAX_PC) {
					pc[actor].maxHP = gMonster[actor].maxHP;
					pc[actor].currentHP = gMonster[actor].currentHP;
				}
			}
			break;
		case ENCHANT_HASTEN: gMonster[actor].speedMod += power; break;
		case ENCHANT_SLOW: gMonster[actor].speedMod -= power; break;
		case ENCHANT_ARMOR: gMonster[actor].armorMod += power; break;
		case ENCHANT_SOFTEN: gMonster[actor].armorMod -= power; break;
		case ENCHANT_BLOODLUST:
			gMonster[actor].damageMod += power;
			gMonster[actor].hitMod += power;
			break;
		case ENCHANT_HEROICMIGHT:
			gMonster[actor].damageMod += power;
			gMonster[actor].hitMod += power;
			gMonster[actor].dodgeMod += power;
			gMonster[actor].armorMod += power;
			break;
		case ENCHANT_NIMBLE: gMonster[actor].dodgeMod += power; break;
		case ENCHANT_LURE: gMonster[actor].attractMod += power; break;
		case ENCHANT_REPEL: gMonster[actor].attractMod -= power; break;
		case ENCHANT_VINEOFLIFE: gMonster[actor].enchantFlags |= ENCHANTF_VINEOFLIFE; break;
		case ENCHANT_LAVAWALK: gMonster[actor].enchantFlags |= ENCHANTF_LAVAWALK; break;
		case ENCHANT_REFLECTDAMAGE: gMonster[actor].enchantFlags |= ENCHANTF_REFLECTDAMAGE; break;
		case ENCHANT_BERSERK: gMonster[actor].enchantFlags |= ENCHANTF_BERSERK; break;
		case ENCHANT_MERLINSSHIELD: gMonster[actor].enchantFlags |= ENCHANTF_MERLINSSHIELD; break;
		}
	}
	if (actor < MAX_PC)
		gPartyU[actor] = 1;
	NetMsg_PMAN(actor);
}

void RemoveAllEnchantments(int actor)
{
	int had_effects;

	if (gMultiPlayer && !gController)
		return;
	had_effects = gMonster[actor].count > 0;
	while (gMonster[actor].count > 0)
		RemoveEnchant(actor, 0);
	gMonster[actor].count = 0;
	if (actor < MAX_PC)
		gPartyU[actor] = 1;
	if (had_effects)
		NetMsg_PMAN(actor);
}

void CheckEnchants(int actor, int elapsed)
{
	int slot, changed, ticks;

	if (gMultiPlayer && !gController)
		return;
	changed = 0;
	for (slot = 0; slot < gMonster[actor].count; ) {
		ticks = gMonster[actor].duration[slot] * PHASE_SCALE;
		if (elapsed < ticks) {
			ticks -= elapsed;
			gMonster[actor].duration[slot] = ticks / PHASE_SCALE;
			slot++;
		} else {
			RemoveEnchant(actor, slot);
			if (actor < MAX_PC)
				gPartyU[actor] = 1;
			changed = 1;
		}
	}
	if (changed)
		NetMsg_PMAN(actor);
}

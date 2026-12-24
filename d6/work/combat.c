#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "effect.h"
#include "events.h"
#include "graphobj.h"
#include "model.h"
#include "objext.h"
#include "soundfx.h"
#include "spells.h"
#include "aset.h"
#include "spoke.h"
#include "olist.h"
#include "pctalk.h"
#include "palette.h"
#include "asets.h"
#include "atqlist.h"
#include "audioc.h"
#include "collide.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "d6string.h"
#include "deep6.h"
#include "enchants.h"
#include "frate.h"
#include "genenc.h"
#include "globals.h"
#include "langutil.h"
#include "missile.h"
#include "msgreq.h"
#include "pccreate.h"
#include "pcinvent.h"
#include "pcmounts.h"
#include "pcorders.h"
#include "pcskill.h"
#include "scenload.h"
#include "smcoll.h"
#include "soundefx.h"
#include "spelleff.h"
#include "terrain.h"
#include "trange.h"
#include "traps.h"
#include "treasure.h"
#include "trig.h"
#include "vector.h"
#include "wcoll.h"
#include "winmain.h"
#include "netmsg.h"
#include "combat.h"

int gSpellAccumN = 0;
int gNoMerlinFlag = 0;
int gVampireHealFlag = 0;
int gVampireDrainFlag = 0;
int hitASfx[10] = {
	SFX_STAB, SFX_HITB, SFX_HITD, SFX_ARMOUR_HIT_SOFT_1, SFX_ARMOUR_HIT_SOFT_2, SFX_ARMOUR_HIT_SOFT_3,
	SFX_FLESH_LEATHER_HIT_HARD_1, SFX_FLESH_LEATHER_HIT_HARD_2, SFX_FLESH_LEATHER_HIT_HARD_3,
	SFX_FLESH_LEATHER_HIT_SOFT_1
};

int hitGSfx[3] = {
	SFX_ETHEREAL_HIT_1, SFX_ETHEREAL_HIT_2, SFX_FLESH_LEATHER_HIT_SOFT_2
};

int hitSSfx[3] = {
	SFX_SLIMY_BODY_HIT_1, SFX_SLIMY_BODY_HIT_2, SFX_FLESH_LEATHER_HIT_SOFT_2
};

int hitMSfx[5] = {
	SFX_MAGIC_HIT1, SFX_MAGIC_HIT3, SFX_ARMOUR_HIT_SOFT_1, SFX_FLESH_LEATHER_HIT_HARD_1, SFX_MAGIC_HIT2
};

int hitPSfx[3] = {
	SFX_PUNCH, SFX_PUNCH_2, SFX_PUNCH10
};

int armorSfx[9] = {
	SFX_ARMOR, SFX_ARMORB, SFX_ARMORC, SFX_GLANCE, SFX_HIT, SFX_HITC, SFX_ARMOR_HIT_HARD_1,
	SFX_ARMOR_HIT_HARD_2, SFX_KNIFE_HIT_ARMOR
};

i16 gCrateEfx[3][2] = {{0, 0}, {EFX_CRATE_EXP, SFX_LARGEBARREL}, {EFX_BARREL_EXP, SFX_SMALLBARREL}};
int gMarkerIndex = -1;
int gCetDeathFlag = 0;
int gCetDeathTimer = 0;
int RandomAffli[] = {
	AFFLICT_ASLEEP, AFFLICT_PARALYZED, AFFLICT_AFRAID, AFFLICT_SILENCED, AFFLICT_BLIND, AFFLICT_INSANE, AFFLICT_ILL
};

int summonALimit[7] = {9, 7, 5, 4, 3, 2, 1};
int summonCLimit[7] = {7, 6, 4, 3, 2, 1, 1};
int splitlanddirbit[MAX_SPLITLANDDIR] = {2, 6, 1, 7, 3, 5, 4, 0};

extern int Random(int);

#define WEAPON_FIELD(owner, item, slot, field) \
	((owner) < MAX_PC ? pc[owner].inventory[slot].enchant.field : Item[item].field)

#define AFFLICT_RANDOM (-1)
#define AFFLICT_TERROR (-2)
#define AFFLICT_MANADRAIN (-3)

#define ACCUM_ASH (AFFLICT_POISONINTERVAL)
#define ACCUM_STONE (AFFLICT_POISONTIMER)
#define ACCUMF_DAMAGE (0x01)
#define ACCUMF_REMOVE (0x02)

#define ILLUMINATE_BRITE (6000)
#define STEAL_RANGE (1536)
#define SPELL_RANGE (8192)

#define RPARTY_BLESS (0)
#define RPARTY_HEAL (1)
#define RPARTY_ARMOR (2)
#define RPARTY_AIR (3)
#define RPARTY_LAVAWALK (4)
#define RPARTY_INVISIBLE (5)

#define RAFFLIF_FOESONLY (0x01)
#define RAFFLIF_NOFOCUS (0x02)

#define MAX_SPELLACCUM (128)

typedef struct SpellAccum {
	int owner;
	int target;
	int spell;
	float exposure;
	int flags;
	int timer;
	int sinceContact;
} SpellAccum;

extern int gMonRecI[];
extern MonRec *gMonRec[];

int FocusValue(int owner, int value);

int gIAnimset;

int CheckGag(int owner, int format);
extern int InBSPArea(const vec3_t);

extern PCMount gPCMount[];

#define KILL_QUEST(member, quest, spoke, flag) do { \
	if (pc[member].questFlags[quest] == QUEST_GIVEN) { \
		pc[member].questFlags[quest] = QUEST_DONE; \
		NetMsg_PCQFLAG(member, quest); \
	} \
	WState[spoke][flag] = 1; \
} while (0)

extern PCAction PCActionQ[];

SpellAccum gSpellAccum[MAX_SPELLACCUM];
char RDMsg1[256], RDMsg0[256];
vec3_t gCetDeathBase;

void DeleteMarker(void)
{
	if (gMarkerIndex != -1)
		DeleteTerrObject(gMarkerIndex);
	gMarkerIndex = -1;
}

void SetMarker(const vec3_t position)
{
	vec3_t origin, rotation;

	if (gMarkerIndex != -1)
		DeleteMarker();
	rotation[0] = 0;
	rotation[1] = 0;
	rotation[2] = 0;
	VectorCopy(position, origin);
	gMarkerIndex = CreateItemObject(ITEMID_RUBY, origin, rotation, LOADITEM_ADJUSTBASE);
}

void SkillPlus(int owner, int skill, int amount)
{
	if (owner >= 0 && owner < MAX_PC && amount &&
	    XSkillLevel(&pc[owner], skill) < MAX_SKILLLEVEL &&
	    pc[owner].skills[skill] > 0) {
		if (HasTrait(owner, TRAIT_QUICKLEARNER))
			amount += amount / 4;
		pc[owner].skills[skill] += amount;
		NetMsg_TALENT(owner, skill);
	}
}

void SkillPlusTest(int owner, int skill, int amount, int opponent)
{
	int threshold, level;

	if (owner < 0 || owner >= MAX_PC || opponent == -1 || amount <= 0 ||
	    XSkillLevel(&pc[owner], skill) >= MAX_SKILLLEVEL || !gMonster[opponent].definition)
		return;
	threshold = 1 + gMonster[opponent].definition->hp.count / 2;
	level = SkillLevel(&pc[owner], skill);
	if (pc[owner].skills[skill] > 0 && level < threshold) {
		if (HasTrait(owner, TRAIT_QUICKLEARNER))
			amount += amount / 4;
		pc[owner].skills[skill] += amount;
		NetMsg_TALENT(owner, skill);
	}
}

void PlayPCWoundSFX(int owner, int wounded)
{
	int sound;

	if (owner < 0 || owner >= MAX_PC || !gMonster[owner].active)
		return;
	if (!wounded || Random(2)) {
		if (pc[owner].clan < CLAN_OMPHAAZ)
			sound = SFX_HUMAN_MALE_DEATH + pc[owner].clan * 4 + pc[owner].gender * 2 + wounded;
		else
			sound = SFX_OOMPH_DEATH + (pc[owner].clan - CLAN_OMPHAAZ) * 2 + wounded;
	} else
		sound = SFX_MALE_GASP_INSIDE2 + pc[owner].gender * 3 + Random(3);
	NetMsg_SFX_Ex(sound, SFXKIND_MONSTER, owner, 0);
}

int GetMonSound(int owner, int group)
{
	MonRec *def = gMonster[owner].definition;
	int choice;

	if (def) {
		if (def->sounds->groups[group].count) {
			choice = Random(def->sounds->groups[group].count);
			return def->sounds->groups[group].sound[choice];
		}
	}
	return 0;
}

void PlayMonSound(int owner, int group)
{
	int sound = GetMonSound(owner, group);

	if (sound)
		NetMsg_SFX_Ex(sound, SFXKIND_MONSTER, owner, 0);
}

float MeanRadialDist(const vec3_t first, float firstHeight, const vec3_t second, float secondHeight)
{
	vec3_t a, b, delta;
	float above, below, gap, distance;

	VectorCopy(first, a);
	VectorCopy(second, b);
	above = a[1] - (b[1] + secondHeight);
	if (above < 0.0f)
		above = 0.0f;
	below = b[1] - (a[1] + firstHeight);
	if (below < 0.0f)
		below = 0.0f;
	gap = max(below, above);
	a[1] = b[1];
	VectorSubtract(b, a, delta);
	distance = VectorMagnitude(delta);
	return max(distance, gap);
}

int MonsterRadiusCollide(int owner, const vec3_t position)
{
	return MeanRadialDist(gMonster[owner].position, gMonster[owner].height,
		position, 16.0f);
}

int MonstersInRadius(const vec3_t center, float radius)
{
	int cx, cz, x, z, owner, head = -1;
	GraphObj *object;
	float distance;

	OListXZ(center, &cx, &cz);
	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			for (object = OListHeadXZ(x, z); object; object = FindOListNext(object)) {
				if (object->objID & OBJID_MONSTER) {
					owner = object->objID & OBJID_INDEX;
					distance = MonsterRadiusCollide(owner, center);
					if (distance < radius && gMonster[owner].active && !gMonster[owner].status) {
						gMonster[owner].radiusNext = head;
						gMonster[owner].radiusDistance = distance;
						head = owner;
					}
				}
			}
		}
	}
	return head;
}

void CombatMessage(u32 destination, const char *text, int duration, int color)
{
	NetMsg_COMBMSG(destination, text, duration, color);
}

int MonsterInvulnerable(int owner, int resistance)
{
	if (gMonster[owner].npcId == NPC_ANEPHAS2 && !WState[SPOKE_PYRAMID][64])
		return 1;
	if (gMonster[owner].npcId == NPC_KERAH2) {
		if (!WState[SPOKE_PYRAMID][59])
			return 1;
		if (gMonster[owner].currentHP < 1000) {
			gMonster[owner].currentHP = 1000;
			gMonster[owner].status = STATUS_OK;
		}
	}
	if (gMonster[owner].flags & MONF_INVULNERABLE) {
		if (!gMonster[owner].definition)
			return 1;
		if (gMonster[owner].definition->type != MONTYPE_ROCK)
			return 1;
		if (resistance != RESIST_MAVIN)
			return 1;
	}
	return 0;
}

int PCSpecialResist(PC *player, int type)
{
	int bonus = 0;

	if (HasPCTrait(player, TRAIT_LUCKYCHARM))
		bonus = 10;
	switch (type) {
	case RESIST_FIRE:
		if (HasPCTrait(player, TRAIT_FIREBRAND))
			bonus += 25;
		break;
	case RESIST_SILENCE:
		if (HasPCTrait(player, TRAIT_MINDSPEAK))
			bonus += 25;
		bonus += player->ability[ABILITY_WILL];
		break;
	case RESIST_POISON:
		if (HasPCTrait(player, TRAIT_SNAKESKIN))
			bonus += 50;
		break;
	case RESIST_MIND:
		bonus += player->ability[ABILITY_WILL];
	case RESIST_PARALYSIS:
		bonus += player->ability[ABILITY_WILL];
		if (HasPCTrait(player, TRAIT_INVINCIBLEWILL))
			bonus += 50;
		break;
	case RESIST_DEATH:
		if (HasPCTrait(player, TRAIT_DIVINEAURA))
			bonus += 50;
	case RESIST_CHARM:
		bonus += player->ability[ABILITY_WILL];
		break;
	}
	return bonus;
}

int ResistValue(int target, int type, int magnitude, int attacker)
{
	int resist, sourceStat, targetSkill, sourceSkill, targetStat;

	if (target < 0)
		return magnitude;
	if (MonsterInvulnerable(target, type))
		return 0;
	if (type < 0)
		return magnitude;
	resist = gMonster[target].resist[type];
	if (target < MAX_PC) {
		resist += PCSpecialResist(&pc[target], type);
		resist += Random(pc[target].luck / 10);
	}
	sourceStat = sourceSkill = 0;
	if (attacker < 0)
		sourceStat = sourceSkill = abs(attacker);
	else if (attacker < MAX_PC) {
		sourceSkill = SkillLevel(&pc[attacker], SKILL_SORCERY);
		sourceStat = gMonster[attacker].ability[ABILITY_WILL];
	} else if (gMonster[attacker].definition) {
		sourceSkill = gMonster[attacker].definition->hp.count / 5;
		sourceStat = gMonster[attacker].ability[ABILITY_WILL];
	}
	targetStat = targetSkill = 0;
	if (target < MAX_PC) {
		targetSkill = SkillLevel(&pc[target], SKILL_SORCERY);
		targetStat = gMonster[target].ability[ABILITY_WILL];
	} else if (gMonster[target].definition) {
		targetSkill = gMonster[target].definition->hp.count / 5;
		targetStat = gMonster[target].ability[ABILITY_WILL];
	}
	if (!gNoMerlinFlag && (gMonster[target].enchantFlags & ENCHANTF_MERLINSSHIELD))
		resist += 50;
	if (resist < 95) {
		resist += (targetStat - sourceStat) * resist / 10;
		if (resist < 0)
			resist = 0;
	}
	if (Random(100) < resist)
		return 0;
	resist += (targetSkill - sourceSkill) * resist / 10;
	if (resist < 0)
		resist = 0;
	resist = resist / 2 + Random(resist / 2);
	magnitude -= magnitude * resist / 100;
	if (magnitude < 0)
		magnitude = 0;
	return magnitude;
}

void TeleportGroupToDest(int owner, const vec3_t position)
{
	int member = owner, mount;

	if (owner < MAX_PC) {
		member = gBannerLeader[pc[owner].orderOps.banner];
		mount = gMonster[member].mount;
		if (mount != -1)
			member = mount;
	}
	TeleportMonsterToBase(member, position);
}

void TeleportToPortal(int owner)
{
	char message[256];
	vec3_t position;
	BSPFile *bsp;
	int area;
	float radius;

	if (gPortalFlag[gSpokeNumber]) {
		if (!gMonster[owner].active || MonsterInvulnerable(owner, RESIST_MAGIC))
			strcpy(message, combatstr[193]);
		else {
			VectorCopy(gPortalBase[gSpokeNumber], position);
			position[1] += 512.0;
			D6_AdjustBase(gTerrain, position, 0.0);
			area = InBSPArea(position);
			bsp = 0;
			if (area != -1)
				bsp = bspListBSP[area];
			radius = gMonster[owner].object->model->radius + 32.0;
			if (ObjectSpaceOK(position, radius, bsp)) {
				TeleportGroupToDest(owner, position);
				sprintf(message, combatstr[212], MyName(owner));
			} else
				strcpy(message, combatstr[193]);
		}
	} else
		strcpy(message, combatstr[2]);
	CombatMessage(0, message, 1000, COLOR_WHITE);
}

void BanishMonster(int owner)
{
	char message[256];
	vec3_t dest;
	int found;

	if (owner < 0)
		return;
	if (MonsterInvulnerable(owner, RESIST_MAGIC))
		found = 0;
	else
		found = FindBanishDest(owner, dest);
	if (!found)
		strcpy(message, combatstr[193]);
	else {
		TeleportGroupToDest(owner, dest);
		sprintf(message, combatstr[211], MyName(owner));
	}
	CombatMessage(0, message, 1000, COLOR_WHITE);
}

void ResetWeaponAttach(int owner, int item)
{
	int slot;
	GraphObj *part;

	if (gMonster[owner].object) {
		slot = ATTACH_SWORD_R;
		part = gMonster[owner].object->attachments[slot];
		if (part) {
			GraphObj_UnAttachObject(gMonster[owner].object, slot);
			GraphObj_Free(part);
			gMonster[owner].object->attachments[slot] = 0;
		}
		if (item && (Item[item].flags & ITEM_ATTACH))
			LoadAttachItemObject(Item[item].model, owner, ATTACH_SWORD_R, item);
	}
}

void SwapWeaponEquip(int owner)
{
	int primary = pc[owner].equipment[EQUIP_PRIMARY];
	int alternate = pc[owner].equipment[EQUIP_ALTERNATE];
	int item;

	if (alternate == -1)
		return;
	pc[owner].equipment[EQUIP_PRIMARY] = alternate;
	pc[owner].equipment[EQUIP_ALTERNATE] = primary;
	item = pc[owner].inventory[alternate].id;
	ResetWeaponAttach(owner, item);
	NetMsg_SWAPWEAPONEQUIP(owner, item);
}

int EvaluateWeaponInSlot(int owner, int target, int slot)
{
	int item, quiver, ammo;
	vec4_t delta;

	if (slot == -1)
		return -1;
	item = pc[owner].inventory[slot].id;
	if (!item)
		return -1;
	if (!gMonster[target].active)
		return -1;
	if (Item[item].type != ITEMTYPE_WEAPON)
		return -1;
	if (!Item[item].subtype) {
		if (!CombatWeaponRange(owner, target, item))
			return -1;
	} else {
		DeltaVec(delta, gMonster[owner].object->collBase,
		    gMonster[target].object->collBase);
		if (delta[3] < Item[item].minRange)
			return -1;
		if ((gMonster[owner].motion & MOTION_UNDERWATER) && item != ITEMID_KRAOKENDON && item != ITEMID_ORIONSHAMMER)
			return -1;
	}
	if (Item[item].subtype == WEAPONTYPE_RANGE) {
		quiver = pc[owner].quiver;
		if (quiver == -1)
			return -1;
		ammo = pc[owner].inventory[quiver].id;
		if (!ammo)
			return -1;
		if (Item[ammo].subtype != Item[item].ammunition)
			return -1;
	}
	return 0;
}

int CheckWeaponInRange(int owner, int target, int primaryOnly)
{
	int alternate = pc[owner].equipment[EQUIP_ALTERNATE];

	if (EvaluateWeaponInSlot(owner, target, pc[owner].equipment[EQUIP_PRIMARY])) {
		if (primaryOnly)
			return -1;
		if (EvaluateWeaponInSlot(owner, target, alternate))
			return -1;
	}
	return 0;
}

int EquipWeaponInRange(int owner, int target)
{
	int primary = pc[owner].equipment[EQUIP_PRIMARY], alternate = pc[owner].equipment[EQUIP_ALTERNATE];

	if (EvaluateWeaponInSlot(owner, target, alternate)) {
		if (!EvaluateWeaponInSlot(owner, target, primary))
			return 0;
		if (Item[pc[owner].inventory[primary].id].subtype &&
		    !Item[pc[owner].inventory[alternate].id].subtype)
			SwapWeaponEquip(owner);
		return -1;
	} else if (EvaluateWeaponInSlot(owner, target, primary) ||
	           (Item[pc[owner].inventory[primary].id].subtype &&
	            !Item[pc[owner].inventory[alternate].id].subtype)) {
		SwapWeaponEquip(owner);
	}
	return 0;
}

void MONSwapWeaponEquip(int owner)
{
	int primary = gMonster[owner].equipment[EQUIP_PRIMARY];
	int alternate = gMonster[owner].equipment[EQUIP_ALTERNATE];
	int item;

	if (alternate <= 0)
		return;
	gMonster[owner].equipment[EQUIP_PRIMARY] = alternate;
	gMonster[owner].equipment[EQUIP_ALTERNATE] = primary;
	item = gMonster[owner].equipment[EQUIP_PRIMARY];
	ResetWeaponAttach(owner, item);
	NetMsg_MONSWAPWEAPONEQUIP(owner, item);
}

int MONEvaluateWeaponInSlot(int owner, int target, int item)
{
	int ammo;
	vec4_t delta;

	if (item <= 0)
		return -1;
	if (!gMonster[target].active)
		return -1;
	if (Item[item].type != ITEMTYPE_WEAPON)
		return -1;
	if (!Item[item].subtype) {
		if (!CombatWeaponRange(owner, target, item))
			return -1;
	} else {
		DeltaVec(delta, gMonster[owner].object->collBase,
		    gMonster[target].object->collBase);
		if (delta[3] < Item[item].minRange)
			return -1;
		if ((gMonster[owner].motion & MOTION_UNDERWATER) && item != ITEMID_KRAOKENDON && item != ITEMID_ORIONSHAMMER)
			return -1;
	}
	if (Item[item].subtype == WEAPONTYPE_RANGE) {
		ammo = gMonster[owner].quiver;
		if (ammo <= 0)
			return -1;
		if (Item[ammo].subtype != Item[item].ammunition)
			return -1;
	}
	return 0;
}

int MONCheckWeaponInRange(int owner, int target, int primaryOnly)
{
	int alternate = gMonster[owner].equipment[EQUIP_ALTERNATE];

	if (MONEvaluateWeaponInSlot(owner, target, gMonster[owner].equipment[EQUIP_PRIMARY])) {
		if (primaryOnly)
			return -1;
		if (MONEvaluateWeaponInSlot(owner, target, alternate))
			return -1;
	}
	return 0;
}

int MONEquipWeaponInRange(int owner, int target)
{
	int primary = gMonster[owner].equipment[EQUIP_PRIMARY];
	int alternate = gMonster[owner].equipment[EQUIP_ALTERNATE];

	if (MONEvaluateWeaponInSlot(owner, target, alternate)) {
		if (!MONEvaluateWeaponInSlot(owner, target, primary))
			return 0;
		if (Item[primary].subtype && !Item[alternate].subtype)
			MONSwapWeaponEquip(owner);
		return -1;
	} else if (!MONEvaluateWeaponInSlot(owner, target, primary)) {
		if (!Item[primary].subtype)
			return 0;
		if (!Item[alternate].subtype)
			MONSwapWeaponEquip(owner);
	} else
		MONSwapWeaponEquip(owner);
	return 0;
}

int NextQuiverSlot(int owner, int subtype)
{
	int i, item;

	for (i = SLOT_QUIVER; i <= SLOT_QUIVER + 2; i++) {
		item = pc[owner].inventory[i].id;
		if (item && Item[item].type == ITEMTYPE_AMMO && Item[item].subtype == subtype)
			return i;
	}
	return -1;
}

int NextHurlSlot(int owner)
{
	int i, item;

	for (i = SLOT_QUIVER; i <= SLOT_QUIVER + 2; i++) {
		item = pc[owner].inventory[i].id;
		if (item && Item[item].type == ITEMTYPE_WEAPON && Item[item].subtype == WEAPONTYPE_THROWING)
			return i;
	}
	return -1;
}

void PCReQuiver(int owner)
{
	int item = pc[owner].inventory[SLOT_SHIELD].id, slot, primary;

	if (item) {
		if (Item[item].type == ITEMTYPE_WEAPON && Item[item].subtype == WEAPONTYPE_RANGE &&
		    pc[owner].quiver == -1) {
			slot = NextQuiverSlot(owner, Item[item].ammunition);
			if (slot != -1) {
				pc[owner].quiver = slot;
				NetMsg_EQUIPQUIVER(owner);
			}
		}
	} else {
		primary = pc[owner].equipment[EQUIP_PRIMARY];
		if (pc[owner].equipment[EQUIP_ALTERNATE] == -1) {
			pc[owner].equipment[EQUIP_PRIMARY] = SLOT_PUNCH;
			pc[owner].equipment[EQUIP_SECONDARY] = -1;
			pc[owner].equipment[EQUIP_ALTERNATE] = -1;
			pc[owner].equipment[EQUIP_ALTERNATE2] = -1;
			item = pc[owner].inventory[SLOT_WEAPON].id;
			if (item)
				pc[owner].equipment[EQUIP_PRIMARY] = SLOT_WEAPON;
			slot = NextHurlSlot(owner);
			if (slot != -1) {
				pc[owner].equipment[EQUIP_ALTERNATE] = slot;
				NetMsg_EQUIPQUIVER(owner);
			} else if (pc[owner].equipment[EQUIP_PRIMARY] != primary)
				NetMsg_EQUIPQUIVER(owner);
		}
	}
}

int GoodBadMagic(int index)
{
	if (index < SPELL_SPECIAL)
		return gSpellData[index].goodBad;
	return MAGIC_GOOD;
}

int MonsterAISpell(int caster)
{
	vec3_t from, to;
	int hit, target, choices[16], chosen, oldCombat, candidate, i;
	int selectedMode, goodBad, count, oldDistance, spell;

	if (gMonster[caster].affliction[AFFLICT_SILENCED] > 0)
		return -1;
	target = gMonster[caster].target;
	oldDistance = gMonster[caster].distance;
	oldCombat = gMonster[caster].inCombat;
	chosen = -1;
	selectedMode = MAGIC_BAD;
	count = 0;
	for (i = 0; i < MAX_MONSPELL; i++) {
		candidate = gMonster[caster].definition->spells[i];
		if (candidate > 0)
			choices[count++] = candidate;
	}
	if (count <= 0)
		return -1;
	for (i = 0; i < count && (chosen == -1 || Random(3)); i++) {
		candidate = choices[Random(count)];
		if (!candidate || (chosen != -1 && Random(3) != 2))
			continue;
		spell = ItemSpell(candidate);
		if (spell == -1) {
			sprintf(zStr, "DEEP6: ERROR! Monster Spell:%d Not Found", spell);
			D6Err(zStr);
		}
		if (gMonster[caster].mana[gSpellData[spell].school] < gSpellData[spell].manaCost)
			continue;
		goodBad = GoodBadMagic(spell);
		switch (goodBad) {
		case MAGIC_BAD: case MAGIC_GOOD:
			gMonster[caster].target = target;
			gMonster[caster].distance = oldDistance;
			gMonster[caster].inCombat = oldCombat;
			break;
		case MAGIC_HEAL: case MAGIC_CURE: case MAGIC_BLESS: case MAGIC_RAISE:
			if (!gMonster[caster].affliction[AFFLICT_POSSESSED])
				AllySpellAIFindTarget(caster, SPELL_RANGE, gSpellData[spell].id, goodBad);
			break;
		}
		if (gMonster[caster].target != -1) {
			chosen = spell;
			selectedMode = goodBad;
		}
	}
	if (chosen != -1 && gMonster[caster].target != -1 && (gSpellData[chosen].flags & SPELLFLAG_AIMED)) {
		VectorCopy(gMonster[caster].position, from);
		from[1] += gMonster[caster].height * 0.75;
		VectorCopy(gMonster[gMonster[caster].target].position, to);
		to[1] += gMonster[gMonster[caster].target].height * 0.75;
		hit = AI_SM_Line_Collide(gMonster[caster].object, from, to);
		if (hit & OBJID_MONSTER) {
			hit &= OBJID_INDEX;
			if (hit != gMonster[caster].target) {
				if (!selectedMode) {
					if (hit >= MAX_PC)
						chosen = -1;
				} else if (hit < MAX_PC)
					chosen = -1;
			}
		}
	}
	if (chosen == -1) {
		gMonster[caster].target = target;
		gMonster[caster].distance = oldDistance;
		gMonster[caster].inCombat = oldCombat;
	}
	return chosen;
}

int PCAISpell(int caster, int spell)
{
	vec3_t from, to;
	int selectedMode, hit, obstruction, goodBad, target, chosen;
	int oldCombat, oldDistance;

	chosen = -1;
	selectedMode = MAGIC_BAD;
	target = gMonster[caster].target;
	oldDistance = gMonster[caster].distance;
	oldCombat = gMonster[caster].inCombat;
	goodBad = GoodBadMagic(spell);
	switch (goodBad) {
	case MAGIC_BAD: case MAGIC_GOOD:
	default:
		break;
	case MAGIC_HEAL: case MAGIC_CURE: case MAGIC_BLESS: case MAGIC_RAISE: case MAGIC_UTILITY:
		if (!gMonster[caster].affliction[AFFLICT_POSSESSED])
			AllySpellAIFindTarget(caster, SPELL_RANGE, gSpellData[spell].id, goodBad);
		break;
	}
	if (gMonster[caster].target != -1) {
		chosen = spell;
		selectedMode = goodBad;
	}
	if (chosen != -1 && gMonster[caster].target != -1 && !gMonster[caster].affliction[AFFLICT_POSSESSED] &&
	    !gMonster[caster].affliction[AFFLICT_INSANE] && (gSpellData[chosen].flags & SPELLFLAG_AIMED)) {
		VectorCopy(gMonster[caster].position, from);
		from[1] += gMonster[caster].height * 0.75;
		VectorCopy(gMonster[gMonster[caster].target].position, to);
		to[1] += gMonster[gMonster[caster].target].height * 0.75;
		hit = AI_SM_Line_Collide(gMonster[caster].object, from, to);
		if (hit & OBJID_MONSTER) {
			obstruction = hit & OBJID_INDEX;
			if (obstruction != gMonster[caster].target) {
				if (!selectedMode) {
					if (obstruction < MAX_PC)
						chosen = -1;
				} else if (obstruction >= MAX_PC)
					chosen = -1;
			}
		}
	}
	if (chosen == -1) {
		gMonster[caster].target = target;
		gMonster[caster].distance = oldDistance;
		gMonster[caster].inCombat = oldCombat;
	}
	return chosen;
}

int CheckSpellTarget(int owner, int spell)
{
	vec3_t dest, source;
	int victim, hit, hostile, goodBad;

	if (spell == -1)
		return -1;
	victim = gMonster[owner].target;
	if (victim == -1)
		victim = owner;
	if (gMonster[owner].target != -1 && (gSpellData[spell].flags & SPELLFLAG_AIMED)) {
		VectorCopy(gMonster[owner].position, source);
		VectorCopy(gMonster[gMonster[owner].target].position, dest);
		source[1] += gMonster[owner].height * 0.75;
		dest[1] += gMonster[gMonster[owner].target].height * 0.75;
		hit = AI_SM_Line_Collide(gMonster[owner].object, source, dest);
		if (hit & OBJID_MONSTER)
			victim = hit & OBJID_INDEX;
	}
	if (owner < MAX_PC) {
		if (victim < MAX_PC)
			hostile = 0;
		else
			hostile = 1;
	} else {
		if (victim < MAX_PC)
			hostile = 1;
		else
			hostile = 0;
	}
	if (gMonster[owner].affliction[AFFLICT_POSSESSED])
		hostile = !hostile;
	else if (gMonster[owner].affliction[AFFLICT_INSANE])
		hostile = -1;
	goodBad = spell < SPELL_SPECIAL ? gSpellData[spell].goodBad : 1;
	switch (goodBad) {
	case MAGIC_BAD: case MAGIC_GOOD:
		if (hostile == 0)
			return -1;
		break;
	case MAGIC_HEAL: case MAGIC_CURE: case MAGIC_BLESS: case MAGIC_RAISE:
		if (hostile == 1)
			return -1;
		break;
	case MAGIC_LEECH:
		if (victim < MAX_PC)
			return -1;
		break;
	case MAGIC_UTILITY: case MAGIC_ARTIFACT: case MAGIC_CHEST:
		return -1;
	}
	return spell;
}

void InitCetDeath(void)
{
	gCetDeathFlag = 0;
	gCetDeathTimer = 0;
}

void CheckCetDeath(void)
{
	vec3_t offset;

	if (gCetDeathFlag <= 0 || gSpokeNumber != SPOKE_PYRAMID)
		return;
	if (gCetDeathTimer > g_frameMS) {
		gCetDeathTimer -= g_frameMS;
		return;
	}
	gCetDeathTimer = 100 + Random(100);
	VectorCopy(gCetDeathBase, offset);
	if (Random(2))
		offset[0] = offset[0] - 512.0 - Random(512);
	else
		offset[0] = offset[0] + 512.0 + Random(512);
	offset[1] = offset[1] - 512.0 + Random(1024);
	if (Random(2))
		offset[2] = offset[2] - 512.0 - Random(512);
	else
		offset[2] = offset[2] + 512.0 + Random(512);
	SpellEff_CreateExplosion(EFX_FB_EXPLOSION, offset);
	NetMsg_SFX_Ex(SFX_EXPLODE, SFXKIND_POINT, -1, offset);
	if (--gCetDeathFlag < 0)
		gCetDeathFlag = 0;
}

void FinalCetDeath(int owner)
{
	if (gSpokeNumber == SPOKE_PYRAMID) {
		gCetDeathFlag = 7 + Random(3);
		gCetDeathTimer = 0;
		VectorCopy(gMonster[owner].object->collBase, gCetDeathBase);
		SpellEff_CreateExplosion(EFX_EXPLOSIONRING, gCetDeathBase);
		NetMsg_SFX_Ex(SFX_EXPLODE, SFXKIND_POINT, -1, gCetDeathBase);
	}
}

int MakeDeadMsg(int owner, char *out)
{
	if (owner < MAX_PC)
		return sprintf(out, combatstr[0], MyName(owner));
	return sprintf(out, combatstr[1], MyName(owner));
}

int ForcePCSolo(int owner)
{
	int counts[MAX_PC], group, leader, next, position, member;
	long i;

	memset(counts, 0, sizeof(counts));
	for (position = 0; position < gPartyN; position++) {
		member = gPartyI[position];
		group = pc[member].orderOps.banner;
		counts[group]++;
	}
	group = pc[owner].orderOps.banner;
	if (counts[group] >= 2) {
		for (i = 0; i < MAX_PC; i++) {
			if (counts[i] <= 0)
				break;
		}
		if (i >= MAX_PC)
			return -1;
		leader = gBannerLeader[group];
		pc[owner].orderOps.banner = i;
		if (leader == owner)
			AssignBannerFollowLeader(group);
		AssignPartyFollow(owner);
		next = gBannerLeader[group];
		if (PCSplitLanding(next, owner, SPLITLAND_ALL,
		    gMonster[next].object->model->radius + gMonster[owner].object->model->radius + 64.0, 0)) {
			pc[owner].orderOps.banner = group;
			AssignPartyFollow(leader);
			return -1;
		}
	}
	NetMsg_ORDEROPS(owner);
	gNewInfoReady = 1;
	return 0;
}

void StartSpellEFX(int owner, int target, int effect)
{
	vec3_t origin, dest;
	mat3_t matrix;

	if (!gMonster[owner].active) {
		VectorCopy(gMonster[target].position, origin);
	} else {
		VectorCopy(gMonster[owner].object->collBase, origin);
	}
	VectorCopy(gMonster[target].position, dest);
	dest[1] += gMonster[target].height * 0.75;
	VecBaseToDestDirMat(origin, dest, matrix);
	NetMsg_EFX(effect, origin, matrix, dest, owner, target, -1, 0, -1);
}

void TwistedMaster(int target, int caster, char *message)
{
	int chance;

	if (target == -1 || gMonster[target].currentHP <= 0 || gMonster[target].status ||
	    MonsterInvulnerable(target, RESIST_MAGIC))
		return;
	if (caster < 0 || (target < MAX_PC && caster < MAX_PC)) {
		sprintf(message, combatstr[147], MyName(target));
		return;
	}
	chance = ResistValue(target, RESIST_MIND, 75 + FocusValue(caster, 25), caster);
	if (Random(125) >= chance) {
		sprintf(message, combatstr[147], MyName(target));
		return;
	}
	if (target < MAX_PC && gMultiPlayer) {
		sprintf(message, combatstr[147], MyName(target));
		return;
	}
	StartSpellEFX(caster, target, EFX_TMASTER);
	SetAffli(target, AFFLICT_POSSESSED, caster + 1);
	sprintf(message, combatstr[148], MyName(target));
	Monster_SetTarget(target, -1, 0);
	NetMsg_PMAN(target);
}

void CharmMonster(int target, int caster, char *message, int duration)
{
	int value;

	if (target == -1 || !gMonster[target].active || gMonster[target].status || MonsterInvulnerable(target, RESIST_MAGIC))
		return;
	value = 75;
	value += FocusValue(caster, 25);
	value = ResistValue(target, RESIST_CHARM, value, caster);
	if (Random(100) >= value) {
		sprintf(message, combatstr[11], MyName(target));
		return;
	}
	duration = FocusValue(caster, duration);
	duration = ResistValue(target, RESIST_MIND, duration, caster);
	if (duration <= 0) {
		sprintf(message, combatstr[11], MyName(target));
		return;
	}
	SetAffliAcc(target, AFFLICT_CHARMED, duration);
	sprintf(message, combatstr[153], MyName(target));
	if (gMonster[target].npc) {
		gMonster[target].npc->enemy = -1;
		if (caster >= 0 && caster < MAX_PC) {
			value = pc[caster].npcRating[gMonster[target].npcId];
			value += 1 + Random(4);
			if (value < -MAX_NPCRATING)
				value = -MAX_NPCRATING;
			else if (value > MAX_NPCRATING)
				value = MAX_NPCRATING;
			pc[caster].npcRating[gMonster[target].npcId] = value;
			NetMsg_NPCREGS(gMonster[target].npcId, caster);
		}
	}
	gMonster[target].target = -1;
	gMonster[target].inCombat = 0;
	NetMsg_PMAN(target);
}

void SlayMonster(int victim, int caster, int spell, char *message, char *result)
{
	int strength;
	int sound;

	message[0] = 0;
	result[0] = 0;
	if (victim == -1 || !gMonster[victim].active || gMonster[victim].status >= STATUS_DEAD ||
	    MonsterInvulnerable(victim, RESIST_MAGIC))
		return;
	strength = 125;
	if (spell)
		strength = 100 + FocusValue(caster, 25);
	strength -= gMonster[victim].currentHP;
	if (strength < 1)
		strength = 0;
	strength = ResistValue(victim, RESIST_DEATH, strength, caster);
	if (Random(150) >= strength) {
		if (spell)
			sprintf(message, combatstr[140], MyName(victim));
		return;
	}
	if (gMonster[victim].currentHP > 2)
		gMonster[victim].currentHP = 2;
	sound = hitASfx[Random(10)];
	DamageMonster(victim, 100, caster, message, sound, -1);
	if (gMonster[victim].status < STATUS_DEAD) {
		if (!spell) {
			sprintf(message, combatstr[141], MyName(victim));
			sprintf(result, combatstr[140], MyName(victim));
		} else
			sprintf(message, combatstr[140], MyName(victim));
	} else {
		if (!spell) {
			sprintf(message, combatstr[141], MyName(victim));
			sprintf(result, combatstr[142], MyName(victim));
		} else
			sprintf(message, combatstr[142], MyName(victim));
	}
}

void StoneMonster(int owner, int caster, int focus, char *msg)
{
	int strength;

	if (owner == -1 || !gMonster[owner].active || gMonster[owner].status ||
	    MonsterInvulnerable(owner, RESIST_MAGIC))
		return;
	strength = 100;
	if (focus)
		strength = FocusValue(caster, 25) + 75;
	strength = ResistValue(owner, RESIST_PETRIFICATION, strength, caster);
	if (Random(125) >= strength) {
		sprintf(msg, combatstr[11], MyName(owner));
		return;
	}
	gMonster[owner].status = STATUS_STONE;
	if (owner < MAX_PC) {
		pc[owner].status = STATUS_STONE;
		gPartyU[owner] = 1;
	}
	sprintf(msg, combatstr[139], MyName(owner));
	MonsterDisable(owner, 60 * MINUTE);
	NetMsg_PMAN(owner);
}

void UnStoneMonster(int owner, int caster, char *message)
{
	if (owner == -1) {
		strcpy(message, combatstr[2]);
		return;
	}
	if (!gMonster[owner].active || gMonster[owner].status != STATUS_STONE) {
		strcpy(message, combatstr[2]);
		return;
	}
	if (owner >= MAX_PC && caster >= 0 && caster < MAX_PC && Random(pc[caster].ability[ABILITY_FORTITUDE]) < 8) {
		strcpy(message, combatstr[2]);
		return;
	}
	sprintf(message, combatstr[138], MyName(owner));
	gMonster[owner].status = STATUS_OK;
	if (gMonster[owner].currentHP < 1)
		gMonster[owner].currentHP = 1;
	if (owner < MAX_PC) {
		pc[owner].currentHP = gMonster[owner].currentHP;
		pc[owner].status = STATUS_OK;
		gPartyU[owner] = 1;
	} else if (gMonster[owner].npcId)
		gNpcStatus[gMonster[owner].npcId] = gMonster[owner].status;
	gMonster[owner].flags &= ~MONF_LATCHED;
	gMonster[owner].mode = MODE_WAIT;
	gMonster[owner].nextMode = MODE_WAIT;
	gMonster[owner].action = 0;
	gMonster[owner].animation = Anim_Ready(owner, ASET_COMBATREADY);
	gMonster[owner].timer = MonsterRampTime(owner) * PHASE_SCALE;
	IntrMonsterAnimSet(owner, gMonster[owner].animation, -1, -1, -1);
	SetMonsterShadow(owner);
	gMonster[owner].floor = 0;
	gMonster[owner].sinkTimer = 0;
	gMonster[owner].removeTimer = 0;
	NetMsg_PMAN(owner);
}

void JoinWithCet(int owner)
{
	if (!gMonster[owner].active || owner < 0 || owner >= MAX_PC)
		return;
	gMonster[owner].currentHP = gMonster[owner].maxHP;
	gMonster[owner].status = STATUS_OK;
	SetAffli(owner, AFFLICT_ASLEEP, 0);
	SetAffli(owner, AFFLICT_PARALYZED, 0);
	SetAffli(owner, AFFLICT_BLIND, 0);
	SetAffli(owner, AFFLICT_INSANE, 0);
	SetAffli(owner, AFFLICT_POISONED, 0);
	SetAffli(owner, AFFLICT_POISONINTERVAL, 0);
	SetAffli(owner, AFFLICT_POISONTIMER, 0);
	SetAffli(owner, AFFLICT_ILL, 0);
	SetAffli(owner, AFFLICT_DISEASED, 0);
	SetAffli(owner, AFFLICT_SILENCED, 0);
	SetAffli(owner, AFFLICT_AFRAID, 0);
	SetAffli(owner, AFFLICT_POSSESSED, 0);
	SetAffli(owner, AFFLICT_CURSED, 0);
	gMonster[owner].motion &= ~(MOTION_CRASH | MOTION_CRASHED);
	if (owner < MAX_PC) {
		pc[owner].currentHP = gMonster[owner].currentHP;
		gPartyU[owner] = 1;
		pc[owner].status = STATUS_OK;
	}
	gMonster[owner].flags &= ~MONF_LATCHED;
	gMonster[owner].mode = MODE_READY;
	gMonster[owner].nextMode = MODE_READY;
	gMonster[owner].action = 0;
	gMonster[owner].animation = Anim_Ready(owner, ASET_COMBATREADY);
	gMonster[owner].timer = 0;
	IntrMonsterAnimSet(owner, gMonster[owner].animation, -1, -1, -1);
	SetMonsterShadow(owner);
	gMonster[owner].floor = 0;
	gMonster[owner].sinkTimer = 0;
	gMonster[owner].removeTimer = 0;
	NetMsg_PMAN(owner);
}

void ResurrectMonster(int owner, int caster, char *message, int maximum)
{
	if (owner == -1 || owner >= MAX_PC) {
		strcpy(message, combatstr[2]);
		return;
	}
	if (!gMonster[owner].active || gMonster[owner].status < STATUS_DEAD) {
		strcpy(message, combatstr[2]);
		return;
	}
	if (gMonster[owner].status > maximum) {
		strcpy(message, combatstr[2]);
		return;
	}
	if ((gMonster[owner].status > STATUS_DEAD || maximum == STATUS_DEAD) && !Random(gMonster[owner].ability[ABILITY_FORTITUDE])) {
		strcpy(message, combatstr[193]);
		if (gMonster[owner].status < STATUS_ASH) {
			gMonster[owner].status++;
			CombatMessage(0, message, 1000, COLOR_WHITE);
			if (gMonster[owner].status == STATUS_BONES)
				sprintf(message, combatstr[194], MyName(owner));
			else
				sprintf(message, combatstr[195], MyName(owner));
		}
		if (owner < MAX_PC) {
			pc[owner].status = gMonster[owner].status;
			gPartyU[owner] = 1;
		}
		NetMsg_PMAN(owner);
		return;
	}
	sprintf(message, combatstr[3], MyName(owner));
	gMonster[owner].status = STATUS_OK;
	if (HasTrait(owner, TRAIT_VAMPIRISM)) {
		gMonster[owner].currentHP = gMonster[owner].maxHP / 10;
		if (gMonster[owner].currentHP < 5) {
			gMonster[owner].currentHP = 5;
			if (gMonster[owner].currentHP > gMonster[owner].maxHP)
				gMonster[owner].currentHP = gMonster[owner].maxHP;
		}
	} else
		gMonster[owner].currentHP = gMonster[owner].maxHP;
	gMonster[owner].motion &= ~(MOTION_CRASH | MOTION_CRASHED);
	if (owner < MAX_PC) {
		pc[owner].currentHP = gMonster[owner].currentHP;
		pc[owner].status = STATUS_OK;
		gPartyU[owner] = 1;
	} else {
		if (gMonster[owner].npcId)
			gNpcStatus[gMonster[owner].npcId] = gMonster[owner].status;
		if (gMonster[owner].definition && (gMonster[owner].definition->flags & MONREC_FLY))
			gMonster[owner].motion |= MOTION_FLY;
	}
	gMonster[owner].flags &= ~MONF_LATCHED;
	gMonster[owner].mode = MODE_WAIT;
	gMonster[owner].nextMode = MODE_WAIT;
	gMonster[owner].action = 0;
	gMonster[owner].animation = Anim_Ready(owner, ASET_COMBATREADY);
	gMonster[owner].timer = MonsterRampTime(owner) * PHASE_SCALE;
	IntrMonsterAnimSet(owner, gMonster[owner].animation, -1, -1, -1);
	SetMonsterShadow(owner);
	gMonster[owner].floor = 0;
	gMonster[owner].sinkTimer = 0;
	gMonster[owner].removeTimer = 0;
	NetMsg_PMAN(owner);
}

void CureMonster(int target, int condition)
{
	char message[256];

	if (target == -1 || !gMonster[target].active || gMonster[target].status)
		return;
	message[0] = 0;
	switch (condition) {
	case CURE_BLIND:
		if (gMonster[target].affliction[AFFLICT_BLIND]) {
			SetAffli(target, AFFLICT_BLIND, 0);
			sprintf(message, combatstr[122], MyName(target));
		}
		break;
	case CURE_INSANE:
		if (gMonster[target].affliction[AFFLICT_INSANE]) {
			SetAffli(target, AFFLICT_INSANE, 0);
			sprintf(message, combatstr[124], MyName(target));
		}
		break;
	case CURE_POISONED:
		if (gMonster[target].affliction[AFFLICT_POISONED]) {
			SetAffli(target, AFFLICT_POISONED, 0);
			SetAffli(target, AFFLICT_POISONINTERVAL, 0);
			SetAffli(target, AFFLICT_POISONTIMER, 0);
			sprintf(message, combatstr[17], MyName(target));
		}
		break;
	case CURE_ILL:
		if (gMonster[target].affliction[AFFLICT_ILL]) {
			SetAffli(target, AFFLICT_ILL, 0);
			sprintf(message, combatstr[128], MyName(target));
		}
		break;
	case CURE_DISEASED:
		if (gMonster[target].affliction[AFFLICT_DISEASED]) {
			SetAffli(target, AFFLICT_ILL, 0);
			SetAffli(target, AFFLICT_DISEASED, 0);
			sprintf(message, combatstr[129], MyName(target));
		}
		break;
	case CURE_SILENCED:
		if (gMonster[target].affliction[AFFLICT_SILENCED]) {
			SetAffli(target, AFFLICT_SILENCED, 0);
			sprintf(message, combatstr[132], MyName(target));
		}
		break;
	case CURE_AFRAID:
		if (gMonster[target].affliction[AFFLICT_AFRAID]) {
			SetAffli(target, AFFLICT_AFRAID, 0);
			sprintf(message, combatstr[133], MyName(target));
		}
		break;
	case CURE_POSSESSED:
		if (gMonster[target].affliction[AFFLICT_POSSESSED]) {
			SetAffli(target, AFFLICT_POSSESSED, 0);
			sprintf(message, combatstr[149], MyName(target));
		}
		break;
	case CURE_CURSED:
		if (gMonster[target].affliction[AFFLICT_CURSED]) {
			SetAffli(target, AFFLICT_CURSED, 0);
			sprintf(message, combatstr[151], MyName(target));
		}
		break;
	}
	if (message[0]) {
		NetMsg_PMAN(target);
		CombatMessage(0, message, 1000, COLOR_WHITE);
	}
}

void HealMonster(int owner, char *message, int amount, int report)
{
	message[0] = 0;
	if (owner == -1) {
		if (report)
			strcpy(message, combatstr[2]);
		return;
	}
	if (!gMonster[owner].active || gMonster[owner].status) {
		if (report)
			strcpy(message, combatstr[2]);
		return;
	}
	if (HasTrait(owner, TRAIT_VAMPIRISM) && !gVampireHealFlag) {
		if (report)
			strcpy(message, combatstr[2]);
		return;
	}
	if (amount == HEAL_ALL)
		amount = gMonster[owner].maxHP - gMonster[owner].currentHP;
	if (gMonster[owner].affliction[AFFLICT_DISEASED])
		amount = Random(amount / 2) + amount / 4;
	else if (OKHasTrait(owner, TRAIT_REGENERATION))
		amount *= 2;
	if (gMonster[owner].currentHP + amount > gMonster[owner].maxHP)
		amount = gMonster[owner].maxHP - gMonster[owner].currentHP;
	gMonster[owner].currentHP += amount;
	if (HasTrait(owner, TRAIT_VAMPIRISM))
		sprintf(message, combatstr[5], MyName(owner), amount);
	else
		sprintf(message, combatstr[4], MyName(owner), amount);
	if (owner < MAX_PC) {
		pc[owner].currentHP = gMonster[owner].currentHP;
		gPartyU[owner] = 1;
	}
	NetMsg_PMAN(owner);
	DropArrowAttachments(owner);
}

void UnBindMonster(int target, char *msg)
{
	int wait;

	if (target == -1) {
		strcpy(msg, combatstr[2]);
		return;
	}
	if (!gMonster[target].active || gMonster[target].status) {
		strcpy(msg, combatstr[2]);
		return;
	}
	if (gMonster[target].affliction[AFFLICT_ASLEEP] || gMonster[target].affliction[AFFLICT_PARALYZED]) {
		wait = MonsterRampTime(target) * PHASE_SCALE;
		if (gMonster[target].timer > wait)
			gMonster[target].timer = wait;
	}
	SetAffli(target, AFFLICT_ASLEEP, 0);
	SetAffli(target, AFFLICT_PARALYZED, 0);
	gPartyU[target] = 1;
	NetMsg_PMAN(target);
}

void ReversePolymorph(PC *player, int form)
{
	float fraction, trait;

	switch (form) {
	case FORM_OGRE:
		TakePCTrait(player, TRAIT_BOOGREISM);
		trait = GetPCClanTrait(player);
		if (trait != -1)
			GivePCTrait(player, (int)trait);
		fraction = (float)player->currentHP / player->maxHP;
		player->rampUp -= 1000;
		player->maxHP -= 100;
		if (player->maxHP < 1)
			player->maxHP = 1;
		if (player->status < STATUS_DEAD) {
			player->currentHP = player->maxHP * fraction;
			if (player->currentHP < 1)
				player->currentHP = 1;
		}
		break;
	case FORM_TOAD:
		break;
	}
}

void ApplyPolymorph(PC *player, int form)
{
	float fraction, trait;

	switch (form) {
	case FORM_OGRE:
		trait = GetPCClanTrait(player);
		if (trait != -1)
			TakePCTrait(player, (int)trait);
		GivePCTrait(player, TRAIT_BOOGREISM);
		fraction = (float)player->currentHP / player->maxHP;
		player->rampUp += 1000;
		player->maxHP += 100;
		if (player->status < STATUS_DEAD) {
			player->currentHP = player->maxHP * fraction;
			if (player->currentHP < 1)
				player->currentHP = 1;
		}
		break;
	case FORM_TOAD:
		break;
	}
}

void PolyMorph(int owner, int form)
{
	int old;
	char message[256];

	if (owner < 0 || owner >= MAX_PC)
		return;
	old = pc[owner].form;
	if (old == form)
		return;
	pc[owner].form = form;
	ReversePolymorph(&pc[owner], old);
	ApplyPolymorph(&pc[owner], form);
	gMonster[owner].phaseTime = pc[owner].rampUp;
	gMonster[owner].maxHP = pc[owner].maxHP;
	gMonster[owner].currentHP = pc[owner].currentHP;
	message[0] = 0;
	if (!form) {
		switch (old) {
		case FORM_OGRE:
		case FORM_TOAD:
			sprintf(message, combatstr[6], MyName(owner));
			break;
		}
	} else {
		switch (form) {
		case FORM_OGRE:
		case FORM_TOAD:
			sprintf(message, combatstr[7], MyName(owner), LPrefixString(polyMStr[form]), polyMStr[form]);
			break;
		}
	}
	if (message[0])
		CombatMessage(0, message, 1000, COLOR_WHITE);
	NetMsg_POLYMORPH(owner);
	PolymorphMonsterModel(owner, MyPCModel(owner));
	gPartyU[owner] = 1;
}

void QuestKillTest(int victim)
{
	int monsterId = gMonster[victim].monsterId, member, i;

	if (monsterId == MON_CETUDE3 || monsterId == MON_ANEPHAS2) {
		for (i = 0; i < gPartyN; i++) {
			member = gPartyI[i];
			if (!gMonster[member].active)
				continue;
			switch (monsterId) {
			case MON_CETUDE3:
				pc[member].questFlags[QFLAG_CETUDE] = 1;
				NetMsg_PCQFLAG(member, QFLAG_CETUDE);
				FinalCetDeath(victim);
				break;
			case MON_ANEPHAS2:
				pc[member].questFlags[QFLAG_ANEPHAS] = 1;
				NetMsg_PCQFLAG(member, QFLAG_ANEPHAS);
				FinalCetDeath(victim);
				break;
			}
		}
	} else if (monsterId == MON_WEREWOLF || monsterId == MON_BLOODBEARD || monsterId == MON_DOSHIGIN || monsterId == MON_XYDUSA || monsterId == MON_HYDRA ||
		   monsterId == MON_JUBATHOBERS || monsterId == MON_MONTHESCULZ || monsterId == MON_TEVIKTEPORN || monsterId == MON_SHREWCHISHI ||
		   monsterId == MON_GHOSTOFGLIEBOTT || monsterId == MON_CRYSTALCOLANTH || monsterId == MON_THEDARKENEDONE || monsterId == MON_GINELENG ||
		   monsterId == MON_MADAMABBIG || monsterId == MON_BANDITKING || monsterId == MON_RAMAKAMIL) {
		for (i = 0; i < gPartyN; i++) {
			int member = gPartyI[i];
			if (!gMonster[member].active)
				continue;
			switch (monsterId) {
			case MON_WEREWOLF:
				KILL_QUEST(member, QFLAG_WEREWOLF, SPOKE_OUTDOOR1, 200);
				break;
			case MON_BLOODBEARD:
				KILL_QUEST(member, QFLAG_BLOODBEARD, SPOKE_OUTDOOR2, 200);
				break;
			case MON_DOSHIGIN:
				KILL_QUEST(member, QFLAG_DOSHIGIN, SPOKE_OUTDOOR1, 201);
				break;
			case MON_JUBATHOBERS:
				KILL_QUEST(member, QFLAG_JUBATHOBERS, SPOKE_OUTDOOR0, 200);
				break;
			case MON_MONTHESCULZ:
				KILL_QUEST(member, QFLAG_MONTHESCULZ, SPOKE_OUTDOOR0, 201);
				break;
			case MON_TEVIKTEPORN:
				KILL_QUEST(member, QFLAG_TEVIKTEPORN, SPOKE_OUTDOOR0, 202);
				break;
			case MON_SHREWCHISHI:
				KILL_QUEST(member, QFLAG_SHREWCHISHI, SPOKE_OUTDOOR1, 202);
				break;
			case MON_GHOSTOFGLIEBOTT:
				KILL_QUEST(member, QFLAG_GHOSTOFGLIEBOTT, SPOKE_SHURU, 200);
				break;
			case MON_XYDUSA:
				KILL_QUEST(member, QFLAG_XYDUSA, SPOKE_TEMPLE, 200);
				break;
			case MON_CRYSTALCOLANTH:
				KILL_QUEST(member, QFLAG_CRYSTALCOLANTH, SPOKE_CAVES, 200);
				break;
			case MON_BANDITKING:
				KILL_QUEST(member, QFLAG_BANDITKING, SPOKE_OUTDOOR1, 203);
				break;
			case MON_THEDARKENEDONE:
				KILL_QUEST(member, QFLAG_THEDARKENEDONE, SPOKE_SHRINE, 200);
				break;
			case MON_HYDRA:
				KILL_QUEST(member, QFLAG_HYDRA, SPOKE_OUTDOOR2, 201);
				break;
			case MON_GINELENG:
				KILL_QUEST(member, QFLAG_GINELENG, SPOKE_OUTDOOR2, 202);
				break;
			case MON_MADAMABBIG:
				KILL_QUEST(member, QFLAG_MADAMABBIG, SPOKE_LICH, 200);
				break;
			case MON_RAMAKAMIL:
				KILL_QUEST(member, QFLAG_RAMAKAMIL, SPOKE_OUTDOOR2, 203);
				break;
			}
		}
	}
}

void VampireSuckBlood(int owner, int target, int amount)
{
	MonRec *definition;

	if (owner < 0 || !gMonster[owner].active || gMonster[owner].status)
		return;
	if (gMonster[owner].currentHP == gMonster[owner].maxHP)
		return;
	if (!OKHasTrait(owner, TRAIT_VAMPIRISM))
		return;
	if (gMonster[target].definition) {
		definition = gMonster[target].definition;
		if (definition->bloodType)
			amount = 0;
		else if (definition->type == MONTYPE_DEMON)
			amount = 0;
	}
	if (amount) {
		gVampireHealFlag = 1;
		if (*RDMsg0)
			HealMonster(owner, RDMsg1, amount, 0);
		else
			HealMonster(owner, RDMsg0, amount, 0);
		gVampireHealFlag = 0;
	}
}

void EPowerKillTest(int owner, int opponent)
{
	int heal, base;

	if (owner < 0 || owner >= MAX_PC || !gMonster[owner].active || gMonster[owner].status)
		return;
	heal = 0;
	if (OKHasTrait(owner, TRAIT_SOULDRAIN)) {
		base = gMonster[opponent].maxHP / 8;
		heal = base + Random(base);
		if (heal < 4)
			heal = Random(gMonster[opponent].maxHP) + 1;
	}
	if (heal) {
		gVampireHealFlag = 1;
		if (*RDMsg0)
			HealMonster(owner, RDMsg1, heal, 0);
		else
			HealMonster(owner, RDMsg0, heal, 0);
		gVampireHealFlag = 0;
	}
}

void DivvyExp(int victim, int killer)
{
	long i;
	int bonus = 0;
	int owners, player, value, xp;
	char participating[MAX_PLAYERS], members[MAX_PLAYERS];

	if (gMonster[victim].definition &&
	    (gMonster[victim].definition->type == MONTYPE_UNDEAD ||
	     gMonster[victim].definition->type == MONTYPE_SHADOW))
		bonus = 1;
	memset(participating, 0, sizeof(participating));
	owners = 0;
	for (i = 0; i < MAX_PC; i++) {
		if ((gMonster[victim].participants & (1 << i)) && gMonster[i].active && !gMonster[i].status) {
			player = PlayerIndex(pc[i].owner);
			if (player == -1)
				D6Debug("DEEP6: DIVVYEXP-A PlayerIndex == -1", 1);
			else if (!participating[player]) {
				participating[player] = 1;
				owners++;
			}
			if (i == killer)
				pc[killer].kills[KILLS_OWN]++;
			else
				pc[i].kills[KILLS_ASSIST]++;
			if (victim >= 0 && victim < MAX_PC)
				pc[i].kills[KILLS_PC]++;
			if (gMonster[victim].npcId)
				pc[i].kills[KILLS_NPC]++;
		}
	}
	if (owners < 1)
		return;
	xp = gMonster[victim].experience / owners;
	memset(members, 0, sizeof(members));
	for (i = 0; i < MAX_PC; i++) {
		if (gMonster[i].active && !gMonster[i].status) {
			player = PlayerIndex(pc[i].owner);
			if (player == -1)
				D6Debug("DEEP6: DIVVYEXP-B PlayerIndex == -1", 1);
			else if (participating[player])
				members[player]++;
		}
	}
	for (i = 0; i < MAX_PC; i++) {
		if (gMonster[i].active && !gMonster[i].status) {
			player = PlayerIndex(pc[i].owner);
			if (player == -1)
				D6Debug("DEEP6: DIVVYEXP-C PlayerIndex == -1", 1);
			else if (participating[player]) {
				value = xp / members[player];
				if (bonus && HasTrait(i, TRAIT_CRUSADE))
					value *= 2;
				if (HasTrait(i, TRAIT_QUICKLEARNER))
					value += value / 10;
				gPCExpAcc[i] += value;
			}
		}
	}
}

void TreasureDivvyExp(int experience, int owner, int share)
{
	int i, member, player = PlayerIndex(pc[owner].owner);

	for (i = 0; i < MAX_PC; i++) {
		if (!gMonster[i].active || gMonster[i].status)
			continue;
		member = PlayerIndex(pc[i].owner);
		if (member == -1)
			D6Debug("DEEP6: TRDIVVYEXP PlayerIndex == -1", 1);
		else if (share || member == player)
			gPCExpAcc[i] += experience;
	}
}

void CombatEffect(int source, int target, int effect, int attach)
{
	vec3_t position, offset;

	if (target == -1)
		return;
	if (attach != -1) {
		if (gMonster[target].active && GraphObj_ValidAttach(gMonster[target].object, attach))
			GraphObj_CalcAttachBase(gMonster[target].object, attach, position);
		else
			attach = -1;
	}
	if (attach == -1) {
		if (source >= 0) {
			VectorSubtract(gMonster[source].position, gMonster[target].position, offset);
			VectorNormalize(offset);
			VectorScale(offset, 128.0, offset);
			offset[1] += gMonster[target].height * 0.75;
		} else {
			offset[0] = 0;
			offset[1] = gMonster[target].height * 0.75;
			offset[2] = 128.0;
			Vec3_MulMat3(offset, gMonster[target].matrix);
		}
		VectorCopy(gMonster[target].position, position);
		Vec3_AddVec3(position, offset);
	}
	NetMsg_EFX(effect, position, gMonster[target].matrix, position, -1, target, -1, 0, attach);
}

int DamageMonster(int victim, int damage, int attacker, char *message, int sound, int resistance)
{
	int reflected, requested, amount, effect = EFX_FLAMESTRIKE, value;
	MonRec *definition;
	vec3_t base;
	int event, missile, kev, wound;

	RDMsg0[0] = 0;
	RDMsg1[0] = 0;
	message[0] = 0;
	if (victim == -1)
		return 0;
	if (gMonster[victim].currentHP <= 0)
		return 0;
	if (MonsterInvulnerable(victim, resistance))
		return 0;
	requested = damage;
	if (victim >= 0 && victim < MAX_PC && damage > 0)
		AddSplatter(victim, damage);
	if (attacker >= 0 && attacker != victim && gMonster[attacker].active && !gMonster[attacker].status) {
		reflected = 0;
		value = 0;
		if (gMonster[victim].enchantFlags & ENCHANTF_REFLECTDAMAGE)
			reflected = 1 + damage / 2 + Random(damage / 2);
		if (OKHasTrait(victim, TRAIT_SOULBANE)) {
			if (gMonster[attacker].definition &&
			    (gMonster[attacker].definition->type == MONTYPE_UNDEAD ||
			     gMonster[attacker].definition->type == MONTYPE_SHADOW))
				value = 1 + damage / 4 + Random(damage / 4);
		}
		if (reflected) {
			amount = DamageMonster(attacker, reflected + value, -1, RDMsg1, sound, resistance);
			sprintf(RDMsg0, combatstr[160], MyName(attacker), amount);
		} else if (value) {
			amount = DamageMonster(attacker, value, -1, RDMsg1, sound, resistance);
			sprintf(RDMsg0, combatstr[162], MyName(attacker), amount);
		}
	}
	if (damage > gMonster[victim].currentHP)
		damage = gMonster[victim].currentHP;
	gMonster[victim].currentHP -= damage;
	if (gVampireDrainFlag && !(gMonster[victim].flags & MONF_SUMMONED))
		VampireSuckBlood(attacker, victim, damage);
	if (gMonster[victim].currentHP <= 0) {
		if (gMonster[victim].enchantFlags & ENCHANTF_VINEOFLIFE) {
			gMonster[victim].currentHP = 1;
			gMonster[victim].enchantFlags &= ~ENCHANTF_VINEOFLIFE;
			sprintf(message, combatstr[131], MyName(victim));
		} else if (HasTrait(victim, TRAIT_GUARDIANANGEL) && damage > 1 && Random(100) > 50) {
			gMonster[victim].currentHP = 1;
			sprintf(message, combatstr[163], MyName(victim));
		}
	}
	if (resistance != RESIST_DROWN) {
		effect = gMonster[victim].currentHP > 0 ? 30 : 29;
		if (gMonster[victim].definition) {
			definition = gMonster[victim].definition;
			switch (definition->bloodType) {
			case BLOOD_RED: break;
			case BLOOD_BONE: effect = EFX_BONE; break;
			case BLOOD_SLIME: effect = EFX_SLIME; break;
			case BLOOD_GREEN: effect = EFX_GBLOOD; break;
			}
		}
		CombatEffect(attacker, victim, effect, -1);
	}
	if (gMonster[victim].currentHP <= 0) {
		if (gMonster[victim].motion & MOTION_FLY) {
			gMonster[victim].motion |= MOTION_CRASH;
			gMonster[victim].motion &= ~MOTION_FLY;
		}
		gMonster[victim].motion &= ~MOTION_PROPEL;
		ClearATQMonster(victim, 0);
		gMonster[victim].mode = MODE_DEATH;
		gMonster[victim].nextMode = MODE_DEATH;
		gMonster[victim].timer = 0;
		SetAffli(victim, AFFLICT_ASLEEP, 0);
		SetAffli(victim, AFFLICT_PARALYZED, 0);
		SetAffli(victim, AFFLICT_POISONTIMER, 0);
		gMonster[victim].spellCycle = Random(768) - 384;
		IntrMonsterAnimSet(victim, Anim_Death(victim, ASET_DEATH), Anim_DeadDown(victim, ASET_DEADDOWN), -1, -1);
		if (resistance != RESIST_DROWN) {
			if (sound != -1)
				NetMsg_SFX_Ex(sound, SFXKIND_MONSTER, victim, 0);
			NetMsg_SFX_Ex(SFX_DEATH, SFXKIND_MONSTER, victim, 0);
		}
		if (victim >= 0 && victim < MAX_PC)
			PlayPCWoundSFX(victim, 0);
		else if (victim >= MAX_PC)
			PlayMonSound(victim, MONSND_DEATH);
		if (gMonster[victim].mount != -1) {
			gMonster[victim].flags |= MONF_FELL;
			if (gMonster[gMonster[victim].mount].status == STATUS_INANIMATE)
				gMonster[victim].flags &= ~MONF_FELL;
			if (gMonster[gMonster[victim].mount].definition &&
			    ((gMonster[gMonster[victim].mount].definition->flags & MONREC_WARSHIP) ||
			     (gMonster[gMonster[victim].mount].definition->flags & MONREC_RAFT)))
				gMonster[victim].flags &= ~MONF_FELL;
			DismountRider(victim, gMonster[victim].mount, 0, 1);
		}
		if (gMonster[victim].mountSlot != -1)
			D6Debug("DEEP6: MOUNT JUST DIED!", 1);
		gMonster[victim].currentHP = 0;
		gMonster[victim].status = STATUS_DEAD;
		if (victim < MAX_PC)
			sprintf(message, combatstr[0], MyName(victim));
		else
			sprintf(message, combatstr[1], MyName(victim));
		if (!(gMonster[victim].flags & MONF_SUMMONED)) {
			if (attacker >= 0 && attacker < MAX_PC) {
				if (gPCLatchProp[attacker])
					NetMsg_PCLATCH(attacker);
				gMonster[victim].participants |= 1 << attacker;
				if (pc[attacker].gameReg.flags & GAMEREG_KILLS) {
					pc[attacker].gameData[GAMEDATA_KILLS]++;
					if (gMultiPlayer && gController && pc[attacker].owner != gLocalPlayer)
						NetMsg_PCGAMEREG(attacker);
				}
			}
			QuestKillTest(victim);
			EPowerKillTest(attacker, victim);
			DivvyExp(victim, attacker);
			gMonster[victim].experience = 0;
			gMonster[victim].participants = 0;
			if (victim >= MAX_PC && gMonster[victim].definition)
				AddMonTreasure(gMonster[victim].definition->treasure, victim);
		}
		if (gMonster[victim].npcId) {
			gNpcStatus[gMonster[victim].npcId] = gMonster[victim].status;
			NpcLeaveAll(victim);
		}
		VectorCopy(gMonster[victim].position, base);
		D6_AdjustBase(gTerrain, base, 0);
		gMonster[victim].sinkTimer = 2000;
		gMonster[victim].removeTimer = 5000;
		gMonster[victim].floor = base[1] - gMonster[victim].height;
	} else {
		if (gMonster[victim].affliction[AFFLICT_ASLEEP] && !gMonster[victim].affliction[AFFLICT_PARALYZED]) {
			SetAffli(victim, AFFLICT_ASLEEP, 0);
			value = MonsterRampTime(victim) * PHASE_SCALE;
			if (gMonster[victim].timer > value)
				gMonster[victim].timer = value;
		}
		if (gMonster[victim].woundCount < 1) {
			gMonster[victim].woundCount++;
			if (gMonster[victim].mode != MODE_WOUND && gMonster[victim].mode != MODE_BLOCK) {
				gMonster[victim].animation = gMonster[victim].sequence;
				if (gMonster[victim].sequence == ASET_ENTRY)
					gMonster[victim].sequence = Anim_Ready(victim, ASET_READY);
			}
			gMonster[victim].mode = MODE_WOUND;
			if (gMonster[victim].nextMode == MODE_FIGHT) {
				event = ResetATQEvent(victim);
				missile = ResetATQMsl(victim);
				kev = ResetATQKev(victim);
				ResetATQSfx(victim);
				if (event == -1 && missile == -1 && kev == -1)
					gMonster[victim].animation = Anim_Ready(victim, ASET_COMBATREADY);
			} else if (gMonster[victim].nextMode == MODE_SPELL || gMonster[victim].nextMode == MODE_USE) {
				event = ResetATQEfx(victim);
				ResetATQSfx(victim);
				if (event == -1)
					gMonster[victim].animation = Anim_Ready(victim, ASET_COMBATREADY);
			}
			wound = Anim_Wound(victim, ASET_WOUNDSM);
			IntrMonsterAnimSet(victim, wound, Anim_Ready(victim, ASET_COMBATREADY), -1, -1);
		}
		if (sound != -1)
			NetMsg_SFX_Ex(sound, SFXKIND_MONSTER, victim, 0);
		if (victim >= 0 && victim < MAX_PC)
			PlayPCWoundSFX(victim, 1);
		else if (victim >= MAX_PC)
			PlayMonSound(victim, MONSND_WOUND);
		if (attacker >= 0 && attacker < MAX_PC)
			gMonster[victim].participants |= 1 << attacker;
		if (attacker >= 0 && victim >= MAX_PC) {
			gMonster[victim].inCombat = 1;
			if (gMonster[victim].target == -1)
				Monster_SetTarget(victim, attacker, 1);
		}
	}
	if (victim < MAX_PC) {
		pc[victim].currentHP = gMonster[victim].currentHP;
		if (pc[victim].currentHP <= 0) {
			gMonster[victim].status = STATUS_DEAD;
			pc[victim].status = STATUS_DEAD;
		}
		gPartyU[victim] = 1;
	}
	NetMsg_PMAN(victim);
	return requested;
}

void MonsterSuicide(int owner, int report)
{
	char message[256];

	gMonster[owner].flags &= ~MONF_INVULNERABLE;
	gMonster[owner].enchantFlags = 0;
	gMonster[owner].currentHP = 1;
	gMonster[owner].participants = 0;
	message[0] = 0;
	DamageMonster(owner, 1000, -1, message, -1, -1);
	if (report && message[0])
		CombatMessage(0, message, 1000, COLOR_WHITE);
}

char *ItemName(int owner, int item, int slot, char *out)
{
	if (owner < MAX_PC) {
		if ((pc[owner].inventory[slot].flags & INV_IDENTIFIED) ||
		    (pc[owner].inventory[slot].flags & INV_ENCHANTED))
			strcpy(out, pc[owner].inventory[slot].enchant.name);
		else
			strcpy(out, Item[item].alternateName);
	} else
		strcpy(out, Item[item].name);
	return out;
}

int ItemSpell(int spell)
{
	int i;

	if (spell > 0) {
		if (spell >= SPELL_SPECIAL)
			return spell;
		for (i = 0; i < SPELL_NUMOF; i++) {
			if (gSpellData[i].id == spell)
				return i;
		}
		sprintf(zStr, "DEEP6: ERROR - ItemSpell #%d Not Found In Spell List", spell);
		D6Err(zStr);
	}
	return -1;
}

void FatigueDice(int owner, Dice *dice)
{
	int factor;

	if (owner < 0 || owner >= MAX_PC)
		return;
	factor = 10 * gMonster[owner].fatigue /
	    pc[owner].maxFatigue;
	if (factor < 0)
		factor = 0;
	else if (factor > 10)
		factor = 10;
	dice->sides -= dice->sides * factor / 10;
	if (dice->sides < 2) {
		dice->sides = dice->count;
		dice->count = 1;
	}
	dice->bonus -= dice->bonus * factor / 10;
	if (dice->bonus < 1)
		dice->bonus = 0;
}

int DamageDice(int count, int sides, int bonus)
{
	Dice dice;

	dice.count = count;
	dice.sides = sides;
	dice.bonus = bonus;
	return DiceRoll(dice);
}

char *MyName(int owner)
{
	if (owner < MAX_PC)
		return pc[owner].name;
	if (gMonster[owner].definition)
		return gMonster[owner].definition->name;
	return combatstr[214];
}

void GetMonRecName(int id, char *out)
{
	int i;

	*out = 0;
	for (i = 0; i < gMonRecN; i++) {
		if (gMonRecI[i] == id) {
			strcpy(out, gMonRec[i]->name);
			return;
		}
	}
	strcpy(out, spokestr[162]);
}

void SpellDamage(int target, int damage, int caster, const vec3_t center, int outer, int inner, int sound, int resistance)
{
	float distance;
	int hitSound, reduced;
	char message[256], result[256];
	float span, blast;
	vec4_t delta;

	if (sound)
		NetMsg_SFX_Ex(sound, SFXKIND_POINT, -1, center);
	if (target == -1 || !gMonster[target].active)
		return;
	distance = (int)MeanRadialDist(gMonster[target].position, gMonster[target].height, center, 16.0f);
	if (outer < distance)
		return;
	if (HasTrait(caster, TRAIT_SPELLFIRE))
		damage += damage / 5 + Random(2);
	if (target < MAX_PC) {
		if (HasTrait(target, TRAIT_OATHOFSWORDS))
			damage += damage / 5 + Random(2);
		if (HasTrait(target, TRAIT_OATHOFSCROLLS))
			damage -= damage / 5 + Random(2);
		if (HasTrait(target, TRAIT_ARCANEVOID))
			damage -= damage / 4 + Random(2);
	}
	blast = 4096.0f;
	span = outer - inner;
	if (span > 0 && distance > inner) {
		reduced = (span - (distance - inner)) * damage / span;
		if (reduced > damage)
			reduced = damage;
		damage = reduced;
		if (outer > 0)
			blast = (outer - distance) * blast / outer;
	}
	if (damage <= 0 || gMonster[target].currentHP <= 0)
		return;
	result[0] = message[0] = 0;
	damage = ResistValue(target, resistance, damage, caster);
	if (damage <= 0)
		sprintf(message, combatstr[8], MyName(target));
	else {
		if (gMonster[target].armor < 8)
			hitSound = hitMSfx[Random(4)];
		else
			hitSound = hitMSfx[Random(5)];
		if (DamageMonster(target, damage, caster, result, hitSound, resistance)) {
			DeltaVec(delta, center, gMonster[target].object->collBase);
			BlastMonster(target, delta, blast);
			sprintf(message, combatstr[9], MyName(target), damage);
		} else
			sprintf(message, combatstr[10], MyName(target));
	}
	if (caster >= 0 && caster < MAX_PC && target >= MAX_PC && gMonster[target].npcId && !gMonster[target].status) {
		gMonster[target].npc->enemy = caster;
		Monster_SetTarget(target, caster, 1);
		SetNPCAct(gMonster[target].npc, caster, ACT_ATTACK, 0);
	}
	if (message[0])
		CombatMessage(0, message, 1000, COLOR_WHITE);
	if (result[0])
		CombatMessage(0, result, 1000, COLOR_WHITE);
	OutputRDMsg();
}

void RadialDamage(int caster, int target, const vec3_t center, float outer, float inner, Dice dice, int filter, int resistance,
	int school)
{
	char message[256], result[256];
	vec4_t delta;
	float span = outer - inner;
	float blast;
	int victim, hitSound, damage, reduced;

	NetMsg_SFX_Ex(SFX_EXPLODE, SFXKIND_POINT, -1, center);
	for (victim = MonstersInRadius(center, outer); victim != -1;
	     victim = gMonster[victim].radiusNext) {
		if (caster >= 0 && caster < MAX_PC && victim < MAX_PC && gSafeMode > SAFEMODE_PROTECTED)
			continue;
		if (!gMonster[victim].active)
			continue;
		if (filter == 1) {
			if (victim < MAX_PC || !gMonster[victim].definition ||
			    (gMonster[victim].definition->type != MONTYPE_UNDEAD &&
			     gMonster[victim].definition->type != MONTYPE_SHADOW))
				continue;
		}
		damage = DiceRoll(dice);
		if (school != -1)
			damage = FocusValue(caster, damage);
		if (HasTrait(caster, TRAIT_SPELLFIRE))
			damage += damage / 5 + Random(2);
		if (victim < MAX_PC) {
			if (HasTrait(victim, TRAIT_OATHOFSWORDS))
				damage += damage / 5 + Random(2);
			if (HasTrait(victim, TRAIT_OATHOFSCROLLS))
				damage -= damage / 5 + Random(2);
			if (HasTrait(victim, TRAIT_ARCANEVOID))
				damage -= damage / 4 + Random(2);
		}
		blast = 4096.0f;
		if (span > 0 && gMonster[victim].radiusDistance > inner) {
			reduced = (span - (gMonster[victim].radiusDistance - inner)) * damage / span;
			if (reduced > damage)
				reduced = damage;
			damage = reduced;
			if (outer > 0)
				blast = (outer - gMonster[victim].radiusDistance) * blast / outer;
		}
		if (damage <= 0 || gMonster[victim].currentHP <= 0)
			continue;
		result[0] = message[0] = 0;
		damage = ResistValue(victim, resistance, damage, caster);
		if (damage <= 0)
			sprintf(message, combatstr[8], MyName(victim));
		else {
			if (gMonster[victim].armor < 8)
				hitSound = hitMSfx[Random(4)];
			else
				hitSound = hitMSfx[Random(5)];
			if (DamageMonster(victim, damage, caster, result, hitSound, resistance)) {
				DeltaVec(delta, center, gMonster[victim].object->collBase);
				BlastMonster(victim, delta, blast);
				sprintf(message, combatstr[9], MyName(victim), damage);
			} else
				sprintf(message, combatstr[10], MyName(victim));
		}
		if (message[0])
			CombatMessage(0, message, 1000, COLOR_WHITE);
		if (result[0])
			CombatMessage(0, result, 1000, COLOR_WHITE);
		OutputRDMsg();
	}
	if (caster >= 0 && caster < MAX_PC && target >= MAX_PC && gMonster[target].npcId && !gMonster[target].status) {
		gMonster[target].npc->enemy = caster;
		Monster_SetTarget(target, caster, 1);
		SetNPCAct(gMonster[target].npc, caster, ACT_ATTACK, 0);
	}
}

void SpellPoison(int victim, int caster, int strength, int interval)
{
	char message[256];

	if (victim == -1 || !gMonster[victim].active || gMonster[victim].currentHP <= 0)
		return;
	if (MonsterInvulnerable(victim, RESIST_MAGIC) || gMonster[victim].status == STATUS_STONE) {
		sprintf(message, combatstr[11], MyName(victim));
		CombatMessage(0, message, 1000, COLOR_WHITE);
		return;
	}
	message[0] = 0;
	PoisonMonster(victim, caster, strength, interval, message);
	if (message[0]) {
		CombatMessage(0, message, 1000, COLOR_WHITE);
		if (caster >= 0 && caster < MAX_PC)
			gMonster[victim].participants |= 1 << caster;
		if (caster >= 0 && victim >= MAX_PC) {
			gMonster[victim].inCombat = 1;
			if (gMonster[victim].target == -1)
				Monster_SetTarget(victim, caster, 1);
		}
		NetMsg_PMAN(victim);
		if (caster >= 0 && caster < MAX_PC && victim >= MAX_PC && gMonster[victim].npcId && !gMonster[victim].status) {
			gMonster[victim].npc->enemy = caster;
			Monster_SetTarget(victim, caster, 1);
			SetNPCAct(gMonster[victim].npc, caster, ACT_ATTACK, 0);
		}
	} else {
		sprintf(message, combatstr[11], MyName(victim));
		CombatMessage(0, message, 1000, COLOR_WHITE);
	}
}

void ManaDrain(int owner, int percent)
{
	int i, balance, drain;

	for (i = 0; i < SCHOOL_NUMOF; i++) {
		if (owner < MAX_PC) {
			balance = pc[owner].mana[i];
			if (balance > 0) {
				drain = balance * percent / 100 + Random(2);
				if (drain < 0)
					drain = 0;
				balance -= drain;
				if (balance < 0)
					balance = 0;
				pc[owner].mana[i] = balance;
			}
		} else {
			balance = gMonster[owner].mana[i];
			if (balance > 0) {
				drain = balance * percent / 100 + Random(2);
				if (drain < 0)
					drain = 0;
				balance -= drain;
				if (balance < 0)
					balance = 0;
				gMonster[owner].mana[i] = balance;
			}
		}
	}
}

void ManaFood(int owner, int amount)
{
	long i;
	int current, maximum;

	for (i = 0; i < SCHOOL_NUMOF; i++) {
		if (owner < MAX_PC) {
			if (pc[owner].maxMana[i]) {
				if (amount) {
					current = pc[owner].mana[i] + amount;
					maximum = pc[owner].maxMana[i];
					if (current > maximum)
						current = maximum;
					pc[owner].mana[i] = current;
				} else {
					pc[owner].mana[i] = pc[owner].maxMana[i];
				}
			}
		} else if (gMonster[owner].definition) {
			if (amount) {
				current = gMonster[owner].mana[i] + amount;
				maximum = gMonster[owner].definition->mana[i];
				if (current > maximum)
					current = maximum;
				gMonster[owner].mana[i] = current;
			} else {
				gMonster[owner].mana[i] =
					gMonster[owner].definition->mana[i];
			}
		}
	}
}

void MonsterDisable(int owner, int duration)
{
	int time;

	gMonster[owner].mode = MODE_WAIT;
	gMonster[owner].nextMode = MODE_WAIT;
	gMonster[owner].action = 0;
	gMonster[owner].animation = Anim_Ready(owner, ASET_COMBATREADY);
	IntrMonsterAnimSet(owner, gMonster[owner].animation, -1, -1, -1);
	time = duration * PHASE_SCALE;
	if (gMonster[owner].timer < time)
		gMonster[owner].timer = time;
}

void SetAffli(int owner, int index, int value)
{
	gMonster[owner].affliction[index] = value;
	if (owner < MAX_PC)
		pc[owner].affliction[index] = value;
}

void SetAffliAcc(int owner, int index, int value)
{
	value += gMonster[owner].affliction[index];
	SetAffli(owner, index, value);
}

void MonsterAffli(int target, int caster, int condition, int duration)
{
	char message[256];

	if (target == -1 || gMonster[target].currentHP <= 0 || gMonster[target].status == STATUS_STONE ||
	    MonsterInvulnerable(target, RESIST_MAGIC))
		return;
	message[0] = 0;
	switch (condition) {
	case AFFLICT_MANADRAIN:
		ManaDrain(target, duration);
		sprintf(message, combatstr[165], MyName(target));
		break;
	case AFFLICT_ASLEEP:
		SetAffliAcc(target, AFFLICT_ASLEEP, duration);
		sprintf(message, combatstr[20], MyName(target));
		MonsterDisable(target, duration);
		break;
	case AFFLICT_PARALYZED:
		SetAffliAcc(target, AFFLICT_PARALYZED, duration);
		sprintf(message, combatstr[21], MyName(target));
		MonsterDisable(target, duration);
		break;
	case AFFLICT_AFRAID:
		SetAffliAcc(target, AFFLICT_AFRAID, duration);
		sprintf(message, combatstr[22], MyName(target));
		break;
	case AFFLICT_SILENCED:
		SetAffliAcc(target, AFFLICT_SILENCED, duration);
		sprintf(message, combatstr[23], MyName(target));
		break;
	case AFFLICT_BLIND:
		SetAffliAcc(target, AFFLICT_BLIND, duration);
		sprintf(message, combatstr[24], MyName(target));
		break;
	case AFFLICT_INSANE:
		SetAffliAcc(target, AFFLICT_INSANE, duration);
		sprintf(message, combatstr[25], MyName(target));
		if (target < MAX_PC && !gMultiPlayer)
			Monster_SetTarget(target, -1, 0);
		break;
	case AFFLICT_CURSED:
		if (duration > gMonster[target].affliction[AFFLICT_CURSED])
			SetAffli(target, AFFLICT_CURSED, duration);
		sprintf(message, combatstr[152], MyName(target));
		break;
	case AFFLICT_ILL:
		SetAffliAcc(target, AFFLICT_ILL, duration);
		sprintf(message, combatstr[196], MyName(target));
		break;
	case AFFLICT_DISEASED:
		if (duration > gMonster[target].affliction[AFFLICT_DISEASED])
			SetAffli(target, AFFLICT_DISEASED, duration);
		sprintf(message, combatstr[197], MyName(target));
		break;
	}
	if (message[0])
		CombatMessage(0, message, 1000, COLOR_WHITE);
	if (caster >= 0 && caster < MAX_PC)
		gMonster[target].participants |= 1 << caster;
	if (caster >= 0 && target >= MAX_PC) {
		gMonster[target].inCombat = 1;
		if (gMonster[target].target == -1)
			Monster_SetTarget(target, caster, 1);
	}
	NetMsg_PMAN(target);
}

void SpellAffli(int target, int condition, int strength, int caster, const vec3_t center, int outer, int inner, int resistance)
{
	char message[256];
	int amount;
	float span, distance;

	if (target == -1 || !gMonster[target].active)
		return;
	if (condition == AFFLICT_RANDOM)
		condition = RandomAffli[Random(7)];
	distance = (int)MeanRadialDist(gMonster[target].position, gMonster[target].height, center, 16.0f);
	if (outer < distance)
		return;
	if (HasTrait(caster, TRAIT_SPELLFIRE))
		strength += strength / 5 + Random(2);
	if (HasTrait(target, TRAIT_ARCANEVOID))
		strength -= strength / 4 + Random(2);
	span = outer - inner;
	if (span > 0 && distance > inner) {
		amount = (span - (distance - inner)) * strength / span;
		if (amount > strength)
			amount = strength;
		strength = amount;
	}
	if (strength <= 0 || gMonster[target].currentHP <= 0)
		return;
	strength = ResistValue(target, resistance, strength, caster);
	if (strength <= 0) {
		sprintf(message, combatstr[11], MyName(target));
		CombatMessage(0, message, 1000, COLOR_WHITE);
	} else
		MonsterAffli(target, caster, condition, strength);
	if (caster >= 0 && caster < MAX_PC && target >= MAX_PC && gMonster[target].npcId && !gMonster[target].status) {
		gMonster[target].npc->enemy = caster;
		Monster_SetTarget(target, caster, 1);
		SetNPCAct(gMonster[target].npc, caster, ACT_ATTACK, 0);
	}
}

void RadialAffli(int caster, int target, const vec3_t center, float outer, float inner, int condition, Dice dice, int resistance,
	int flags)
{
	char message[256];
	float span = outer - inner;
	int victim, side, duration, reduced, applied;

	for (victim = MonstersInRadius(center, outer); victim != -1;
	     victim = gMonster[victim].radiusNext) {
		if (victim == caster)
			continue;
		side = 0;
		if (caster >= 0 && caster < MAX_PC) {
			if (victim < MAX_PC) {
				if (!gMonster[caster].affliction[AFFLICT_POSSESSED] && !gMonster[caster].affliction[AFFLICT_INSANE])
					side = 1;
			} else if (victim >= MAX_PC && gMonster[caster].affliction[AFFLICT_POSSESSED])
				side = 2;
		} else if (caster >= MAX_PC) {
			if (victim >= MAX_PC) {
				if (!gMonster[caster].affliction[AFFLICT_POSSESSED] && !gMonster[caster].affliction[AFFLICT_INSANE])
					side = 2;
			} else if (victim < MAX_PC && gMonster[caster].affliction[AFFLICT_POSSESSED])
				side = 1;
		}
		if (side && ((side == 1 && gSafeMode > SAFEMODE_PROTECTED) || (flags & RAFFLIF_FOESONLY)))
			continue;
		duration = DiceRoll(dice) * 1000;
		if (!(flags & RAFFLIF_NOFOCUS))
			duration = FocusValue(caster, duration);
		if (HasTrait(caster, TRAIT_SPELLFIRE))
			duration += duration / 5 + Random(2);
		if (HasTrait(victim, TRAIT_ARCANEVOID))
			duration -= duration / 4 + Random(2);
		if (span > 0 && gMonster[victim].radiusDistance > inner) {
			reduced = (span - (gMonster[victim].radiusDistance - inner)) * duration / span;
			if (reduced > duration)
				reduced = duration;
			duration = reduced;
		}
		if (duration <= 0 || gMonster[victim].currentHP <= 0)
			continue;
		duration = ResistValue(victim, resistance, duration, caster);
		if (duration <= 0) {
			sprintf(message, combatstr[12], MyName(victim));
			CombatMessage(0, message, 1000, COLOR_WHITE);
		} else {
			applied = condition;
			if (condition == AFFLICT_RANDOM)
				applied = RandomAffli[Random(7)];
			else if (condition == AFFLICT_TERROR) {
				MonsterAffli(victim, caster, AFFLICT_AFRAID, duration);
				applied = AFFLICT_PARALYZED;
			}
			MonsterAffli(victim, caster, applied, duration);
		}
	}
	if (caster >= 0 && caster < MAX_PC && target >= MAX_PC && gMonster[target].npcId && !gMonster[target].status) {
		gMonster[target].npc->enemy = caster;
		Monster_SetTarget(target, caster, 1);
		SetNPCAct(gMonster[target].npc, caster, ACT_ATTACK, 0);
	}
}

void RadialParty(int caster, const vec3_t center, float radius, int operation)
{
	char message[256];
	int actor, amount;
	Dice dice;

	for (actor = MonstersInRadius(center, radius); actor != -1;
	     actor = gMonster[actor].radiusNext) {
		if (caster >= 0 && caster < MAX_PC && actor >= MAX_PC)
			continue;
		if ((caster < 0 || caster >= MAX_PC) && actor < MAX_PC)
			continue;
		if (!gMonster[actor].active || gMonster[actor].status)
			continue;
		message[0] = 0;
		switch (operation) {
		case RPARTY_BLESS:
			AddEnchant(actor, ENCHANT_BLESS, 1, FocusValue(caster, 5 * MINUTE));
			CureMonster(actor, CURE_AFRAID);
			break;
		case RPARTY_HEAL:
			dice.count = 2;
			dice.sides = 8;
			dice.bonus = 2;
			amount = FocusValue(caster, DiceRoll(dice));
			if (OKHasTrait(caster, TRAIT_HEALER))
				amount += amount / 4 + Random(amount / 4);
			HealMonster(actor, message, amount, 0);
			break;
		case RPARTY_ARMOR:
			AddEnchant(actor, ENCHANT_ARMOR, 1, FocusValue(caster, 5 * MINUTE));
			break;
		case RPARTY_AIR:
			RefreshAirSupply(actor);
			if (actor < MAX_PC) {
				gPartyU[actor] = 1;
				NetMsg_PMAN(actor);
			}
			break;
		case RPARTY_LAVAWALK:
			AddEnchant(actor, ENCHANT_LAVAWALK, 0, FocusValue(caster, 3 * MINUTE));
			sprintf(message, combatstr[135], MyName(actor));
			break;
		case RPARTY_INVISIBLE:
			AddEnchant(actor, ENCHANT_INVISIBLE, 0, FocusValue(caster, 2 * MINUTE));
			sprintf(message, combatstr[26], MyName(actor));
			break;
		}
		if (message[0])
			CombatMessage(0, message, 1000, COLOR_WHITE);
	}
}

void RadialDeath(int caster, int target, const vec3_t center, float radius)
{
	char result[256], message[256];
	int victim;
	MonRec *definition;

	NetMsg_SFX_Ex(SFX_EXPLODE, SFXKIND_POINT, -1, center);
	for (victim = MonstersInRadius(center, radius); victim != -1;
	     victim = gMonster[victim].radiusNext) {
		if (caster >= 0 && caster < MAX_PC && victim < MAX_PC && gSafeMode > SAFEMODE_PROTECTED)
			continue;
		if (gMonster[victim].definition) {
			definition = gMonster[victim].definition;
			if (definition->type == MONTYPE_UNDEAD || definition->type == MONTYPE_SHADOW || definition->type == MONTYPE_DEMON)
				continue;
		}
		if (gMonster[victim].status)
			continue;
		SlayMonster(victim, caster, 1, message, result);
		if (message[0])
			CombatMessage(0, message, 1000, COLOR_WHITE);
		if (result[0])
			CombatMessage(0, result, 1000, COLOR_WHITE);
		OutputRDMsg();
	}
	if (caster >= 0 && caster < MAX_PC && target >= MAX_PC && gMonster[target].npcId && !gMonster[target].status) {
		gMonster[target].npc->enemy = caster;
		Monster_SetTarget(target, caster, 1);
		SetNPCAct(gMonster[target].npc, caster, ACT_ATTACK, 0);
	}
}

void RevealFromShadow(int owner, int observer)
{
	int skill, i, changed;

	if (owner == -1 || !gMonster[owner].active || !(gMonster[owner].flags & MONF_HIDDEN))
		return;
	if (owner >= 0 && owner < MAX_PC) {
		skill = SkillLevel(&pc[owner], SKILL_STEALTH);
		if (observer != -1 && skill + Random(gMonster[owner].ability[ABILITY_AGILITY]) >
		    gMonster[observer].ability[ABILITY_INTELLECT])
			return;
	}
	if (OKHasTrait(owner, TRAIT_SNEAK) && observer != -1 && Random(gMonster[owner].ability[ABILITY_AGILITY]) >
	    gMonster[observer].ability[ABILITY_INTELLECT])
		return;
	changed = 0;
	for (i = 0; i < gMonster[owner].count;) {
		if (gMonster[owner].effect[i] == ENCHANT_SHADOW) {
			changed = 1;
			RemoveEnchant(owner, i);
		} else
			i++;
	}
	if (gMonster[owner].flags & MONF_HIDDEN) {
		gMonster[owner].flags &= ~MONF_HIDDEN;
		changed = 1;
		if (!(gMonster[owner].flags & MONF_FOLLOWER))
			Monster_SetFade(owner, -1, gMonster[owner].fadeLevel, FADE_NONE, 500);
		gMonster[owner].object->flags &= ~OBJF_SHADOW;
	}
	if (changed)
		NetMsg_PMAN(owner);
}

void RevealMonsters(const vec3_t center, float radius)
{
	int owner, i, changed;

	for (owner = MonstersInRadius(center, radius); owner != -1;
	     owner = gMonster[owner].radiusNext) {
		if (!gMonster[owner].active)
			continue;
		changed = 0;
		for (i = 0; i < gMonster[owner].count;) {
			if (gMonster[owner].effect[i] == ENCHANT_SHADOW ||
			    gMonster[owner].effect[i] == ENCHANT_INVISIBLE) {
				RemoveEnchant(owner, i);
				changed = 1;
			} else
				i++;
		}
		if ((gMonster[owner].flags & MONF_INVISIBLE) || (gMonster[owner].flags & MONF_HIDDEN)) {
			changed = 1;
			gMonster[owner].flags &= ~(MONF_HIDDEN | MONF_INVISIBLE);
			if (!(gMonster[owner].flags & MONF_FOLLOWER))
				Monster_SetFade(owner, -1, gMonster[owner].fadeLevel, FADE_NONE, 500);
			gMonster[owner].object->flags &= ~OBJF_SHADOW;
		}
		if (changed)
			NetMsg_PMAN(owner);
	}
}

int FocusValue(int owner, int value)
{
	int score;

	if (owner < 0)
		score = abs(owner);
	else {
		if (!gMonster[owner].active || gMonster[owner].status)
			return value;
		score = 0;
		if (owner < MAX_PC) {
			score = SkillLevel(&pc[owner], SKILL_SORCERY);
			if (HasTrait(owner, TRAIT_CHIMASTER))
				score += 2;
		} else if (gMonster[owner].definition)
			score = gMonster[owner].definition->hp.count / 5;
	}
	if (--score < 1)
		return value;
	if (score > 20)
		score = 20;
	return value + value * score / 10;
}

void OpHide(int owner)
{
	char message[256];
	int chance;

	if (owner < 0 || (gMonster[owner].mode != MODE_READY && gMonster[owner].mode != MODE_MOVE) ||
	    !gMonster[owner].active || gMonster[owner].status)
		return;
	if ((gMonster[owner].flags & MONF_INVISIBLE) || (gMonster[owner].flags & MONF_HIDDEN) ||
	    (gMonster[owner].flags & MONF_HIDING)) {
		sprintf(message, combatstr[167], MyName(owner));
		CombatMessage(0, message, 1000, COLOR_WHITE);
		return;
	}
	gMonster[owner].mode = MODE_WAIT;
	gMonster[owner].timer = MonsterRampTime(owner) * PHASE_SCALE;
	gMonster[owner].nextMode = MODE_WAIT;
	gMonster[owner].action = 0;
	gIAnimset = Anim_Ready(owner, ASET_COMBATREADY);
	gMonster[owner].animation = gIAnimset;
	IntrMonsterAnimSet(owner, gIAnimset, -1, -1, -1);
	chance = 5;
	if (owner < MAX_PC)
		chance = 10 * SkillLevel(&pc[owner], SKILL_STEALTH) + pc[owner].ability[ABILITY_WILL];
	else if (gMonster[owner].definition)
		chance = 10 * gMonster[owner].definition->hp.count + gMonster[owner].ability[ABILITY_WILL];
	if (chance > 95)
		chance = 95;
	else if (chance < 5)
		chance = 5;
	if (Random(100) > chance) {
		sprintf(message, combatstr[168], MyName(owner));
		CombatMessage(0, message, 1000, COLOR_WHITE);
		return;
	}
	gMonster[owner].flags |= MONF_HIDING;
	if (!(gMonster[owner].flags & MONF_FOLLOWER))
		Monster_SetFade(owner, 1, gMonster[owner].fadeLevel, FADE_HIDDEN, 500);
	sprintf(message, combatstr[167], MyName(owner));
	NetMsg_PMAN(owner);
	CombatMessage(0, message, 1000, COLOR_WHITE);
}

void SummonSpell(int owner, int id, int amount, char *out, int mode)
{
	vec3_t at;
	int count;

	at[0] = 0;
	at[1] = 0;
	at[2] = 0;
	count = SummonMonsters(owner, id, amount, at, 0, mode);
	if (count > 0) {
		GetMonRecName(id, zStr);
		sprintf(out, combatstr[158], count, zStr);
	} else
		strcpy(out, combatstr[159]);
}

void InitSpellAccum(void)
{
	gSpellAccumN = 0;
	InitCetDeath();
}

void DoneSpellAccum(void)
{
	gSpellAccumN = 0;
}

void CheckSpellAccum(void)
{
	int flags, target, damage, amount, caster, j, action, resistance;
	long bit;
	int sound, code, spell;
	vec3_t center;
	int focus;
	char message[256];
	int duration;
	Dice dice;
	int i, previousHP, exposure;

	if (gCetDeathFlag >= 0)
		CheckCetDeath();
	resistance = RESIST_MAGIC;
	for (i = 0; i < gSpellAccumN;) {
		action = 0;
		gSpellAccum[i].timer += g_frameMS;
		gSpellAccum[i].sinceContact += g_frameMS;
		if (gSpellAccum[i].timer > 1000) {
			action = ACCUMF_DAMAGE;
			gSpellAccum[i].timer = 0;
		}
		if (gSpellAccum[i].sinceContact > 500)
			action = ACCUMF_DAMAGE | ACCUMF_REMOVE;
		if (!gMonster[gSpellAccum[i].target].active)
			action = ACCUMF_REMOVE;
		if (action & ACCUMF_DAMAGE) {
			caster = gSpellAccum[i].owner;
			spell = gSpellAccum[i].spell;
			target = gSpellAccum[i].target;
			if (spell < SPELL_SPECIAL)
				code = gSpellData[spell].id;
			else
				code = spell;
			if (gSpellAccum[i].exposure <= 0) {
				if (gMonster[target].status < STATUS_DEAD) {
					sprintf(message, combatstr[8], MyName(target));
					CombatMessage(0, message, 1000, COLOR_WHITE);
					if (caster >= 0 && caster < MAX_PC && target >= MAX_PC && gMonster[target].npcId &&
					    !gMonster[target].status && gMonster[target].npc->enemy == -1) {
						SetNPCAct(gMonster[target].npc, caster, ACT_ATTACK, 0);
						gMonster[target].npc->enemy = caster;
						Monster_SetTarget(target, caster, 1);
					}
				}
			} else {
				exposure = gSpellAccum[i].exposure + 0.5;
				gSpellAccum[i].exposure -= exposure;
				if (gSpellAccum[i].exposure < 0)
					gSpellAccum[i].exposure = 0;
				if (exposure > 6) {
					dice.count = exposure / 6;
					dice.sides = 6;
					dice.bonus = dice.count + exposure % 6;
				} else {
					dice.count = 1;
					dice.bonus = exposure / 2;
					dice.sides = exposure - dice.bonus;
				}
				sound = 0;
				focus = 1;
				switch (code) {
				case SPELL_MAVINSWORD:
					resistance = RESIST_MAVIN;
					sound = SFX_LIGHTNING;
					focus = 0;
					break;
				case SPELL_LIFESTEAL:
					resistance = RESIST_MAGIC;
					sound = SFX_LIGHTNING;
					break;
				case SPELL_MAVINCURSE:
					resistance = RESIST_MAVIN;
					sound = SFX_LIGHTNING;
					focus = 0;
					break;
				case SPELL_LIGHTNING:
					resistance = RESIST_ELEMENTS;
					sound = SFX_LIGHTNING;
					break;
				case SPELL_FORCEOFMIND:
					resistance = RESIST_MIND;
					sound = SFX_FREEZE;
					break;
				case SPELL_ZAP:
					resistance = RESIST_ELEMENTS;
					sound = SFX_ZAP;
					break;
				case SPELL_VAPORIZE:
					resistance = RESIST_FIRE;
					sound = SFX_ZAP;
					break;
				case SPELL_ASHTOASH:
					resistance = RESIST_DISPEL;
					sound = SFX_ZAP;
					break;
				case SPELL_EVILEYE:
					resistance = RESIST_PARALYSIS;
					FatigueDice(caster, &dice);
					sound = SFX_FREEZE;
					break;
				case SPELL_STONEGAZE:
					resistance = RESIST_PETRIFICATION;
					sound = SFX_FREEZE;
					break;
				case SPELL_ELECTRIFY:
					resistance = RESIST_ELEMENTS;
					sound = SFX_SPARKS;
					break;
				case SPELL_FLAMEDROP:
					resistance = RESIST_FIRE;
					sound = SFX_FIREBALL;
					break;
				case SPELL_DRAGONSBREATH:
					resistance = RESIST_FIRE;
					sound = SFX_FIREBALL;
					break;
				case SPELL_CIRCLEOFFIRE:
					resistance = RESIST_FIRE;
					sound = SFX_FIREBALL;
					break;
				case SPELL_BURNINGHAZE:
					resistance = RESIST_FIRE;
					sound = SFX_FIREBALL;
					break;
				case SPELL_ICEBREATH:
					resistance = RESIST_COLD;
					sound = SFX_FREEZE;
					break;
				case SPELL_POISONBREATH:
					resistance = RESIST_POISON;
					sound = SFX_FREEZE;
					break;
				case SPELL_COLDBREATH:
					FatigueDice(caster, &dice);
					resistance = RESIST_COLD;
					sound = SFX_FREEZE;
					break;
				case SPELL_GAZE:
					resistance = RESIST_MAGIC;
					sound = SFX_FREEZE;
					break;
				case SPELL_DRAGONFIRE:
					resistance = RESIST_FIRE;
					FatigueDice(caster, &dice);
					sound = SFX_FIREBALL;
					break;
				case SPELL_GASBREATH:
					resistance = RESIST_POISON;
					FatigueDice(caster, &dice);
					sound = SFX_FREEZE;
					break;
				case SPELL_VAMPIREBREATH:
					resistance = RESIST_COLD;
					FatigueDice(caster, &dice);
					sound = SFX_FREEZE;
					break;
				case SPELL_DEADLYVAPORS:
					resistance = RESIST_POISON;
					sound = SFX_FREEZE;
					break;
				case SPELL_SPORES:
					FatigueDice(caster, &dice);
					resistance = RESIST_WIND;
					sound = SFX_TINKLE;
					break;
				case SPELL_POLLEN:
					resistance = RESIST_WIND;
					FatigueDice(caster, &dice);
					sound = SFX_TINKLE;
					break;
				case SPELL_WHIRLINGDERVISH:
					resistance = RESIST_WIND;
					sound = SFX_DERVISH;
					break;
				case SPELL_LOCUSTSWARM:
					resistance = RESIST_WIND;
					sound = SFX_LOCUST_CAST;
					break;
				}
				damage = DiceRoll(dice);
				VectorCopy(gMonster[target].object->collBase, center);
				previousHP = gMonster[target].currentHP;
				if (focus)
					amount = FocusValue(caster, damage);
				else
					amount = damage;
				if (action & ACCUMF_REMOVE)
					sound = 0;
				SpellDamage(target, amount, caster, center, 1024, 768, sound, resistance);
				flags = gSpellAccum[i].flags;
				for (bit = 0; bit < AFFLICT_NUMOF; bit++) {
					if ((flags & (1 << bit)) && (Random(100) < 20 || bit == ACCUM_ASH)) {
						switch (bit) {
						case AFFLICT_PARALYZED:
							duration = FocusValue(caster, DamageDice(1, 5, 5) * 1000);
							SpellAffli(target, AFFLICT_PARALYZED, duration, caster, center, 1024, 768, RESIST_PARALYSIS);
							break;
						case AFFLICT_ILL:
							duration = FocusValue(caster, DamageDice(2, 5, 10) * 1000);
							SpellAffli(target, AFFLICT_ILL, duration, caster, center, 1024, 768, RESIST_POISON);
							break;
						case AFFLICT_POISONED:
							SpellPoison(target, caster, FocusValue(caster, 2) - 1, 30);
							break;
						case AFFLICT_ASLEEP:
							duration = FocusValue(caster, DamageDice(2, 5, 10) * 1000);
							SpellAffli(target, AFFLICT_ASLEEP, duration, caster, center, 1024, 768, RESIST_MIND);
							break;
						case ACCUM_STONE:
							if (!Random(4)) {
								message[0] = 0;
								StoneMonster(target, caster, 0, message);
								if (message[0])
									CombatMessage(0, message, 1000, COLOR_WHITE);
							}
							break;
						case ACCUM_ASH:
							if (gMonster[target].status >= STATUS_DEAD)
								gMonster[target].status = STATUS_ASH;
							break;
						}
					}
				}
				gSpellAccum[i].flags = 0;
				if (code == SPELL_LIFESTEAL) {
					previousHP -= gMonster[target].currentHP;
					if (previousHP > 0 && caster >= 0 && target != caster && gMonster[caster].active && !gMonster[caster].status) {
						message[0] = 0;
						gVampireHealFlag = 1;
						HealMonster(caster, message, previousHP, 0);
						gVampireHealFlag = 0;
						if (message[0])
							CombatMessage(0, message, 1000, COLOR_WHITE);
					}
				}
			}
		}
		if (action & ACCUMF_REMOVE) {
			gSpellAccumN--;
			for (j = i; j < gSpellAccumN; j++)
				gSpellAccum[j] = gSpellAccum[j + 1];
		} else
			i++;
	}
}

int FindSpellAccum(int owner, int target, int spell)
{
	int i;

	for (i = 0; i < gSpellAccumN; i++) {
		if (gSpellAccum[i].owner == owner && gSpellAccum[i].target == target &&
		    gSpellAccum[i].spell == spell)
			return i;
	}
	gSpellAccum[gSpellAccumN].owner = owner;
	gSpellAccum[gSpellAccumN].target = target;
	gSpellAccum[gSpellAccumN].spell = spell;
	gSpellAccum[gSpellAccumN].exposure = 0;
	gSpellAccum[gSpellAccumN].flags = 0;
	gSpellAccum[gSpellAccumN].timer = 500;
	gSpellAccum[gSpellAccumN].sinceContact = 0;
	if (++gSpellAccumN >= MAX_SPELLACCUM) {
		gSpellAccumN--;
		return -1;
	}
	return gSpellAccumN - 1;
}

void SpellCollideAccum(int spell, int caster, int target, const vec3_t impact, float value, float divisor)
{
	int code, ignore, index, flags, power;
	float inner, outer, over, fraction;

	if (target < 0 || !gMonster[target].active || spell < 0)
		return;
	if (spell < SPELL_SPECIAL)
		code = gSpellData[spell].id;
	else
		code = spell;
	ignore = 0;
	if (code == SPELL_ASHTOASH) {
		ignore = 1;
		if (gMonster[target].definition &&
		    (gMonster[target].definition->type == MONTYPE_UNDEAD ||
		     gMonster[target].definition->type == MONTYPE_SHADOW))
			ignore = 0;
	}
	index = FindSpellAccum(caster, target, spell);
	if (index == -1)
		return;
	gSpellAccum[index].sinceContact = 0;
	if (ignore) {
		gSpellAccum[index].exposure = 0;
		gSpellAccum[index].flags = 0;
		return;
	}
	flags = 0;
	inner = outer = 0;
	power = 6;
	switch (code) {
	case SPELL_ASHTOASH: power = 250; break;
	case SPELL_MAVINSWORD: power = 52; break;
	case SPELL_MAVINCURSE: power = 10000; flags = 1 << ACCUM_ASH; break;
	case SPELL_LIGHTNING: power = 48; break;
	case SPELL_FORCEOFMIND: power = 20; break;
	case SPELL_ZAP: power = 14; break;
	case SPELL_VAPORIZE: power = 80; break;
	case SPELL_DRAGONSBREATH: power = 36; break;
	case SPELL_LIFESTEAL: power = 36; break;
	case SPELL_DRAGONFIRE: power = 36; break;
	case SPELL_GAZE: power = 12; break;
	case SPELL_STONEGAZE: power = 18; flags = 1 << ACCUM_STONE; break;
	case SPELL_EVILEYE: power = 14; flags = (1 << ACCUM_STONE) | (1 << AFFLICT_PARALYZED); break;
	case SPELL_ELECTRIFY: power = 24; break;
	case SPELL_ICEBREATH: power = 32; flags |= 1 << AFFLICT_PARALYZED; break;
	case SPELL_POISONBREATH: power = 18; flags |= 1 << AFFLICT_POISONED; flags |= 1 << AFFLICT_ILL; break;
	case SPELL_GASBREATH: power = 18; flags = (1 << AFFLICT_ILL) | (1 << AFFLICT_POISONED); break;
	case SPELL_COLDBREATH: power = 32; flags = 1 << AFFLICT_PARALYZED; break;
	case SPELL_VAMPIREBREATH: power = 24; flags = 1 << AFFLICT_PARALYZED; break;
	case SPELL_WHIRLINGDERVISH: power = 15; inner = 1520; outer = 2548; break;
	case SPELL_LOCUSTSWARM: power = 5; inner = 1024; outer = 2048; break;
	case SPELL_BURNINGHAZE: power = 32; inner = 1024; outer = 2548; break;
	case SPELL_DEADLYVAPORS:
		power = 24;
		inner = 1024;
		outer = 2548;
		flags |= 1 << AFFLICT_POISONED;
		flags |= 1 << AFFLICT_ILL;
		break;
	case SPELL_SPORES: power = 9; inner = 1524; outer = 3072; flags = (1 << AFFLICT_ILL) | (1 << AFFLICT_ASLEEP); break;
	case SPELL_POLLEN:
		power = 24;
		inner = 1524;
		outer = 3072;
		flags = (1 << AFFLICT_ILL) | (1 << AFFLICT_POISONED) | (1 << AFFLICT_PARALYZED);
		break;
	case SPELL_FLAMEDROP: power = 15; inner = 512; outer = 1024; break;
	case SPELL_CIRCLEOFFIRE: power = 60; inner = 512; outer = 1024; break;
	}
	switch (code) {
	case SPELL_FORCEOFMIND: case SPELL_ASHTOASH: case SPELL_VAPORIZE: case SPELL_ZAP: case SPELL_LIGHTNING:
	case SPELL_LIFESTEAL: case SPELL_GAZE: case SPELL_EVILEYE: case SPELL_MAVINSWORD: case SPELL_STONEGAZE:
	case SPELL_ELECTRIFY: case SPELL_MAVINCURSE:
		if (divisor) {
			gSpellAccum[index].exposure += g_frameMS * power / (divisor * 1000.0);
			gSpellAccum[index].flags |= flags;
		}
		break;
	case SPELL_DRAGONSBREATH: case SPELL_ICEBREATH: case SPELL_POISONBREATH: case SPELL_COLDBREATH:
	case SPELL_DRAGONFIRE: case SPELL_GASBREATH: case SPELL_VAMPIREBREATH:
		if (divisor) {
			fraction = value / divisor;
			if (fraction) {
				gSpellAccum[index].exposure += power * fraction;
				gSpellAccum[index].flags |= flags;
			}
		}
		break;
	case SPELL_FLAMEDROP: case SPELL_CIRCLEOFFIRE: case SPELL_BURNINGHAZE: case SPELL_LOCUSTSWARM:
	case SPELL_WHIRLINGDERVISH: case SPELL_DEADLYVAPORS: case SPELL_SPORES: case SPELL_POLLEN:
		if (value >= outer)
			return;
		outer -= inner;
		over = value - inner;
		if (over < 0)
			over = 0;
		fraction = (outer - over) / outer;
		if (!fraction)
			return;
		power = power * fraction;
		if (divisor) {
			gSpellAccum[index].exposure += g_frameMS * power / (divisor * 1000.0);
			gSpellAccum[index].flags |= flags;
		}
		break;
	}
}

void SpellCollide(int spell, int caster, int target, const vec3_t impact)
{
	int i;
	int amount;
	Dice dice;
	int level;
	int power;
	int number;
	char message[256];
	int skill;
	char result[256];

	if (target == -1 || spell < 0)
		return;
	result[0] = message[0] = 0;
	if (spell < SPELL_SPECIAL)
		number = gSpellData[spell].id;
	else
		number = spell;
	if (number == SPELL_PRY || number == SPELL_DISARMTRAP) {
		if (!(target & OBJID_PROP) || !gTerrObj[target & OBJID_INDEX])
			return;
	} else if (!gMonster[target].active)
		return;
	level = 1;
	skill = 0;
	if (caster < 0)
		skill = level = abs(caster);
	else if (caster < MAX_PC) {
		level = ClassExpLevel(&pc[caster], ROLE_WIZARD);
		skill = SkillLevel(&pc[caster], SKILL_SORCERY);
		if (HasTrait(caster, TRAIT_CHIMASTER))
			skill += 2;
	} else if (gMonster[caster].definition) {
		level = gMonster[caster].definition->hp.count;
		skill = level / 5;
	}
	switch (number) {
	case SPELL_HEAL: {
		int heal = FocusValue(caster, DamageDice(2, 6, 2));
		if (OKHasTrait(caster, TRAIT_HEALER))
			heal += heal / 4 + Random(heal / 4);
		HealMonster(target, message, heal, 1);
		break;
	}
	case SPELL_AWAKEN:
		if (target != -1) {
			if (gMonster[target].affliction[AFFLICT_ASLEEP] > 0 && !gMonster[target].affliction[AFFLICT_PARALYZED]) {
				sprintf(message, combatstr[18], MyName(target));
				UnBindMonster(target, message);
			}
		}
		break;
	case SPELL_BLESSING:
		RadialParty(caster, impact, 8192.0f, RPARTY_BLESS);
		break;
	case SPELL_CHARM:
		CharmMonster(target, caster, message, 1000 * DamageDice(6, 5, 30));
		break;
	case SPELL_SPIRITEYE:
		if (target == -1)
			target = caster;
		if (target >= 0 && target < MAX_PC) {
			amount = FocusValue(caster, 5 * MINUTE);
			gPCSpiritEye[target] += amount;
			NetMsg_SPIRITEYE(target);
		}
		break;
	case SPELL_REMEDY:
		CureMonster(target, CURE_BLIND);
		CureMonster(target, CURE_ILL);
		amount = FocusValue(caster, DamageDice(4, 6, 8));
		if (OKHasTrait(caster, TRAIT_HEALER))
			amount += amount / 4 + Random(amount / 4);
		HealMonster(target, message, amount, 1);
		break;
	case SPELL_HEROICMIGHT:
		if (target != -1) {
			SetAffli(target, AFFLICT_AFRAID, 0);
			amount = FocusValue(caster, 5 * MINUTE);
			AddEnchant(target, ENCHANT_HEROICMIGHT, 4, amount);
			sprintf(message, combatstr[123], MyName(target));
		}
		break;
	case SPELL_FORCEOFMIND:
		break;
	case SPELL_MINDLEECH:
		if (target != -1 && gMonster[target].active && !gMonster[target].status && gMonster[target].npc) {
			i = FocusValue(caster, 100);
			i = ResistValue(target, RESIST_MIND, i, caster);
			if (Random(100) >= i)
				sprintf(message, combatstr[156], MyName(target));
			else
				NpcMindRead(caster, target);
		}
		break;
	case SPELL_RESURRECT:
		ResurrectMonster(target, caster, message, STATUS_DEAD);
		break;
	case SPELL_DUSTTODUST:
		dice.count = (skill - 1) / 2 + 3;
		i = skill / 2;
		dice.sides = i + 3;
		dice.bonus = skill;
		RadialDamage(caster, target, impact, 3072.0f, 2048.0f, dice, 1, RESIST_DISPEL, SCHOOL_SPIRIT);
		break;
	case SPELL_REGENERATION:
		CureMonster(target, CURE_BLIND);
		CureMonster(target, CURE_ILL);
		CureMonster(target, CURE_INSANE);
		HealMonster(target, message, HEAL_ALL, 1);
		break;
	case SPELL_HEALINGREALM:
		RadialParty(caster, impact, 8192.0f, RPARTY_HEAL);
		break;
	case SPELL_REBIRTH:
		ResurrectMonster(target, caster, message, STATUS_ASH);
		break;
	case SPELL_ARTIFACTOFSPIRIT:
		break;
	case SPELL_ASHTOASH:
		break;
	case SPELL_EXORCISM:
		CureMonster(target, CURE_POSSESSED);
		CureMonster(target, CURE_CURSED);
		CureMonster(target, CURE_INSANE);
		break;
	case SPELL_BURN: {
		int damage = FocusValue(caster, DamageDice(1, 6, 3));
		SpellDamage(target, damage, caster, impact, 1024, 768, SFX_EXPLODE, RESIST_FIRE);
		break;
	}
	case SPELL_TORCHLIGHT:
		if (target == -1)
			target = caster;
		if (target >= 0 && target < MAX_PC) {
			if (gPCSpellBrite[target] <= TORCH_BRITE) {
				amount = FocusValue(caster, 10 * MINUTE);
				gPCSpellBrite[target] = TORCH_BRITE;
				gPCSpellLight[target] += amount;
			} else
				gPCSpellLight[target] += FocusValue(caster, 3 * MINUTE);
			NetMsg_TORCHLIGHT(target);
		}
		break;
	case SPELL_FLASH:
		dice.count = 3;
		dice.sides = 6;
		dice.bonus = 24;
		RadialAffli(caster, target, impact, 2280.0f, 1256.0f, AFFLICT_BLIND, dice, RESIST_LIGHT, RAFFLIF_FOESONLY);
		break;
	case SPELL_FLAMEDROP:
		break;
	case SPELL_DRAGONSBREATH:
		break;
	case SPELL_CIRCLEOFFIRE:
		break;
	case SPELL_ILLUMINATE:
		if (target == -1)
			target = caster;
		if (target >= 0 && target < MAX_PC) {
			amount = FocusValue(caster, 15 * MINUTE);
			gPCSpellBrite[target] = ILLUMINATE_BRITE;
			gPCSpellLight[target] += amount;
			NetMsg_TORCHLIGHT(target);
		}
		break;
	case SPELL_RAINBOWLIGHTS:
		dice.count = 3;
		dice.sides = 8;
		dice.bonus = 32;
		RadialAffli(caster, target, impact, 3072.0f, 1520.0f, AFFLICT_RANDOM, dice, RESIST_LIGHT, RAFFLIF_FOESONLY);
		break;
	case SPELL_FLAMESTRIKE:
		dice.count = 3;
		dice.sides = 6;
		dice.bonus = 4;
		RadialDamage(caster, target, impact, 2048.0f, 1256.0f, dice, 0, RESIST_FIRE, SCHOOL_SUN);
		break;
	case SPELL_REVEAL:
		power = FocusValue(caster, 5000);
		RevealMonsters(impact, power);
		break;
	case SPELL_VAPORIZE:
		break;
	case SPELL_FIREBOMB:
		dice.count = 5;
		dice.sides = 8;
		dice.bonus = 10;
		RadialDamage(caster, target, impact, 3072.0f, 1256.0f, dice, 0, RESIST_FIRE, SCHOOL_SUN);
		break;
	case SPELL_BURNINGHAZE:
		break;
	case SPELL_FIRESTORM:
		dice.count = 3;
		dice.sides = 6;
		dice.bonus = 4;
		RadialDamage(caster, target, impact, 3072.0f, 1520.0f, dice, 0, RESIST_FIRE, SCHOOL_SUN);
		break;
	case SPELL_ARTIFACTOFFIRE:
		break;
	case SPELL_SLEEP:
		dice.count = 1;
		dice.sides = 8;
		dice.bonus = 8;
		RadialAffli(caster, target, impact, 2280.0f, 1256.0f, AFFLICT_ASLEEP, dice, RESIST_MIND, RAFFLIF_FOESONLY);
		break;
	case SPELL_SHADOW:
		if (target != -1) {
			if (gMonster[target].flags & MONF_INVISIBLE)
				sprintf(message, combatstr[137], MyName(target));
			else {
				power = FocusValue(caster, 5 * MINUTE);
				AddEnchant(target, ENCHANT_SHADOW, 0, power);
				sprintf(message, combatstr[13], MyName(target));
			}
		}
		break;
	case SPELL_FRIGHTEN:
		dice.count = 3;
		dice.sides = 6;
		dice.bonus = 24;
		RadialAffli(caster, target, impact, 3072.0f, 1256.0f, AFFLICT_AFRAID, dice, RESIST_MIND, RAFFLIF_FOESONLY);
		break;
	case SPELL_NIMBLE:
		if (target != -1 && !gMonster[target].status) {
			power = FocusValue(caster, 5 * MINUTE);
			AddEnchant(target, ENCHANT_NIMBLE, 6, power);
			sprintf(message, combatstr[125], MyName(target));
		}
		break;
	case SPELL_ARTIFACTOFICE:
		break;
	case SPELL_SILENCE:
		dice.count = 3;
		dice.sides = 7;
		dice.bonus = 21;
		RadialAffli(caster, target, impact, 2048.0f, 1256.0f, AFFLICT_SILENCED, dice, RESIST_SILENCE, RAFFLIF_FOESONLY);
		break;
	case SPELL_UNSILENCE:
		if (target != -1) {
			CureMonster(target, CURE_SILENCED);
		}
		break;
	case SPELL_FREEZE:
		power = FocusValue(caster, DamageDice(2, 5, 2));
		SpellDamage(target, power, caster, impact, 1024, 768, SFX_FIREBALL, RESIST_COLD);
		power = FocusValue(caster, DamageDice(2, 5, 10) * 1000);
		SpellAffli(target, AFFLICT_PARALYZED, power, caster, impact, 1024, 768, RESIST_PARALYSIS);
		break;
	case SPELL_ICEBALL:
		dice.count = 3;
		dice.sides = 8;
		dice.bonus = 6;
		RadialDamage(caster, target, impact, 2048.0f, 1256.0f, dice, 0, RESIST_COLD, SCHOOL_MOON);
		break;
	case SPELL_ICEBREATH:
		break;
	case SPELL_INVISIBILITY:
		RadialParty(caster, impact, 8192.0f, RPARTY_INVISIBLE);
		break;
	case SPELL_SPECTRALRAVEN:
		dice.count = 3;
		dice.sides = 5;
		dice.bonus = 5;
		RadialDamage(caster, target, impact, 3072.0f, 1256.0f, dice, 0, RESIST_MAGIC, SCHOOL_MOON);
		break;
	case SPELL_LOCUSTSWARM:
		break;
	case SPELL_VANISH:
		BanishMonster(target);
		break;
	case SPELL_ICESTORM:
		dice.count = 3;
		dice.sides = 8;
		dice.bonus = 6;
		RadialDamage(caster, target, impact, 2048.0f, 1256.0f, dice, 0, RESIST_COLD, SCHOOL_MOON);
		break;
	case SPELL_CALLOFHOME:
		i = 0;
		if (target >= 0 && target < MAX_PC &&
		    (gSpokeNumber == SPOKE_OUTDOOR0 || gSpokeNumber == SPOKE_OUTDOOR1 || gSpokeNumber == SPOKE_OUTDOOR2) &&
		    pc[target].orderOps.banner == pc[caster].orderOps.banner) {
			VectorCopy(gMonster[target].position, gPortalHome[target]);
			gPortalHRet[target] = 1;
			gTownNumber = pc[caster].townNumber;
			gGameState = GS_LEAVESPOKE;
			i = 1;
		}
		if (!i)
			strcpy(message, combatstr[2]);
		break;
	case SPELL_CREATEPORTAL:
		if (gSpokeNumber != SPOKE_PYRAMID) {
			if (caster < 0 || caster >= MAX_PC || target == -1)
				break;
			VectorCopy(gMonster[target].position, gPortalBase[gSpokeNumber]);
			gPortalFlag[gSpokeNumber] = 1;
			strcpy(message, combatstr[213]);
		} else
			strcpy(message, combatstr[2]);
		break;
	case SPELL_GATE:
		TeleportToPortal(target);
		break;
	case SPELL_STASIS:
		dice.count = 4;
		dice.sides = 5;
		dice.bonus = 20;
		RadialAffli(caster, target, impact, 6144.0f, 6144.0f, AFFLICT_PARALYZED, dice, RESIST_PARALYSIS, RAFFLIF_FOESONLY);
		break;
	case SPELL_SLOW:
		if (target != -1) {
			amount = FocusValue(caster, 3 * MINUTE);
			amount = ResistValue(target, RESIST_PARALYSIS, amount, caster);
			if (HasTrait(caster, TRAIT_SPELLFIRE))
				amount += amount / 5 + Random(2);
			if (HasTrait(target, TRAIT_ARCANEVOID))
				amount -= amount / 5 + Random(2);
			if (amount <= 0)
				sprintf(message, combatstr[32], MyName(target));
			else if (!gMonster[target].status) {
				AddEnchant(target, ENCHANT_SLOW, 1, amount);
				sprintf(message, combatstr[33], MyName(target));
			}
		}
		break;
	case SPELL_HASTE:
		if (target != -1 && !gMonster[target].status) {
			power = FocusValue(caster, 5 * MINUTE);
			AddEnchant(target, ENCHANT_HASTEN, 1, power);
			sprintf(message, combatstr[31], MyName(target));
		}
		break;
	case SPELL_STINKBOMB: {
		int time = FocusValue(caster, DamageDice(3, 5, 15) * 1000);
		SpellAffli(target, AFFLICT_ILL, time, caster, impact, 1024, 768, RESIST_POISON);
		break;
	}
	case SPELL_LURE: {
		int time;
		if (target != -1 && !gMonster[target].status) {
			time = FocusValue(caster, 5 * MINUTE);
			AddEnchant(target, ENCHANT_LURE, 3, time);
			sprintf(message, combatstr[126], MyName(target));
		}
		break;
	}
	case SPELL_REPEL: {
		int time;
		if (target != -1 && !gMonster[target].status) {
			time = FocusValue(caster, 5 * MINUTE);
			AddEnchant(target, ENCHANT_REPEL, 3, time);
			sprintf(message, combatstr[127], MyName(target));
		}
		break;
	}
	case SPELL_PRY:
		PryTheBox(caster, target, skill + 1, 0);
		break;
	case SPELL_DISARMTRAP:
		PryTheBox(caster, target, skill + 1, 1);
		break;
	case SPELL_BINDINGFORCE: {
		int time = FocusValue(caster, DamageDice(6, 5, 30) * 1000);
		SpellAffli(target, AFFLICT_PARALYZED, time, caster, impact, 1024, 768, RESIST_PARALYSIS);
		break;
	}
	case SPELL_UNBIND:
		if (target != -1) {
			if (gMonster[target].affliction[AFFLICT_ASLEEP] > 0 || gMonster[target].affliction[AFFLICT_PARALYZED] > 0) {
				sprintf(message, combatstr[19], MyName(target));
				UnBindMonster(target, message);
			}
		}
		break;
	case SPELL_VENOMBITE:
		i = FocusValue(caster, 2) - 2;
		amount = skill + 1 + i;
		SpellPoison(target, caster, amount, 15);
		break;
	case SPELL_CUREPOISON:
		CureMonster(target, CURE_POISONED);
		break;
	case SPELL_TOUGHEN:
		if (target != -1 && !gMonster[target].status) {
			power = FocusValue(caster, 5 * MINUTE);
			AddEnchant(target, ENCHANT_TOUGHEN, 10, power);
			sprintf(message, combatstr[34], MyName(target));
		}
		break;
	case SPELL_WHIRLINGDERVISH:
	case SPELL_DEADLYVAPORS:
		break;
	case SPELL_CURE:
		CureMonster(target, CURE_POISONED);
		CureMonster(target, CURE_BLIND);
		CureMonster(target, CURE_DISEASED);
		CureMonster(target, CURE_ILL);
		break;
	case SPELL_ARTIFACTOFVINES:
		break;
	case SPELL_BREATHOFAIR:
		if (caster >= 0 && gMonster[caster].currentHP > 1) {
			gMonster[caster].currentHP /= 2;
			if (gMonster[caster].currentHP < 1)
				gMonster[caster].currentHP = 1;
			RadialParty(caster, impact, 8192.0f, RPARTY_AIR);
		}
		break;
	case SPELL_VINEOFLIFE:
		if (target != -1 && !gMonster[target].status) {
			power = FocusValue(caster, 10 * MINUTE);
			AddEnchant(target, ENCHANT_VINEOFLIFE, 0, power);
			sprintf(message, combatstr[130], MyName(target));
		}
		break;
	case SPELL_POISONBREATH:
		break;
	case SPELL_SHOCK:
		power = FocusValue(caster, DamageDice(1, 6, 3));
		SpellDamage(target, power, caster, impact, 1024, 768, SFX_EXPLODE, RESIST_ELEMENTS);
		break;
	case SPELL_ARMORPLATE:
		if (target != -1 && !gMonster[target].status) {
			power = FocusValue(caster, 5 * MINUTE);
			AddEnchant(target, ENCHANT_ARMOR, 4, power);
			sprintf(message, combatstr[28], MyName(target));
		}
		break;
	case SPELL_MELT: {
		int time;
		if (target != -1) {
			time = FocusValue(caster, 3 * MINUTE);
			time = ResistValue(target, RESIST_EARTH, time, caster);
			if (HasTrait(caster, TRAIT_SPELLFIRE))
				time += time / 5 + Random(2);
			if (HasTrait(target, TRAIT_ARCANEVOID))
				time -= time / 5 + Random(2);
			if (time <= 0)
				sprintf(message, combatstr[29], MyName(target));
			else if (!gMonster[target].status) {
				AddEnchant(target, ENCHANT_SOFTEN, 8, time);
				sprintf(message, combatstr[30], MyName(target));
			}
		}
		break;
	}
	case SPELL_ZAP:
		break;
	case SPELL_ELEMENTALMISSILE:
		dice.count = 4;
		dice.sides = 4;
		dice.bonus = 4;
		RadialDamage(caster, target, impact, 2048.0f, 1256.0f, dice, 0, RESIST_MAGIC, SCHOOL_STONE);
		break;
	case SPELL_ARTIFACTOFSTONE:
		break;
	case SPELL_ARMOREDREALM:
		RadialParty(caster, impact, 8192.0f, RPARTY_ARMOR);
		break;
	case SPELL_MERLINSSHIELD:
		if (target != -1 && !gMonster[target].status) {
			if (caster >= 0)
				StartSpellEFX(caster, target, EFX_MAGICSHIELD);
			amount = FocusValue(caster, 2 * MINUTE);
			AddEnchant(target, ENCHANT_MERLINSSHIELD, 0, amount);
			sprintf(message, combatstr[146], MyName(target));
		}
		break;
	case SPELL_NEGATEMAGIC:
		if (target != -1) {
			RemoveAllEnchantments(target);
			sprintf(message, combatstr[134], MyName(target));
		}
		break;
	case SPELL_METEOR:
		dice.count = 3;
		dice.sides = 8;
		dice.bonus = 6;
		RadialDamage(caster, target, impact, 2048.0f, 1256.0f, dice, 0, RESIST_EARTH, SCHOOL_STONE);
		break;
	case SPELL_LIGHTNING:
		break;
	case SPELL_PETRIFICATION:
		StoneMonster(target, caster, 1, message);
		break;
	case SPELL_STONETOFLESH:
		UnStoneMonster(target, caster, message);
		break;
	case SPELL_LAVAWALK:
		RadialParty(caster, impact, 8192.0f, RPARTY_LAVAWALK);
		break;
	case SPELL_REFLECTDAMAGE:
		if (target != -1 && !gMonster[target].status) {
			if (caster >= 0)
				StartSpellEFX(caster, target, EFX_MAGICSHIELD);
			amount = FocusValue(caster, MINUTE);
			AddEnchant(target, ENCHANT_REFLECTDAMAGE, 0, amount);
			sprintf(message, combatstr[136], MyName(target));
		}
		break;
	case SPELL_METEORSTORM:
		dice.count = 5;
		dice.sides = 8;
		dice.bonus = 8;
		RadialDamage(caster, target, impact, 1024.0f, 768.0f, dice, 0, RESIST_EARTH, SCHOOL_STONE);
		break;
	case SPELL_ARTIFACTOFPAIN:
		break;
	case SPELL_BLOODLUST:
		if (target != -1 && !gMonster[target].status) {
			power = FocusValue(caster, 5 * MINUTE);
			AddEnchant(target, ENCHANT_BLOODLUST, 4, power);
			sprintf(message, combatstr[27], MyName(target));
		}
		break;
	case SPELL_PAIN:
		power = FocusValue(caster, DamageDice(2, 4, 4));
		SpellDamage(target, power, caster, impact, 1024, 768, SFX_EXPLODE, RESIST_MAGIC);
		break;
	case SPELL_ENFEEBLE:
		if (target != -1) {
			amount = FocusValue(caster, 3 * MINUTE);
			amount = ResistValue(target, RESIST_MIND, amount, caster);
			if (HasTrait(caster, TRAIT_SPELLFIRE))
				amount += amount / 5 + Random(2);
			if (HasTrait(target, TRAIT_ARCANEVOID))
				amount -= amount / 5 + Random(2);
			if (amount <= 0)
				sprintf(message, combatstr[14], MyName(target));
			else if (!gMonster[target].status) {
				AddEnchant(target, ENCHANT_WEAKEN, 4, amount);
				sprintf(message, combatstr[15], MyName(target));
			}
		}
		break;
	case SPELL_BLOODTOGOLD:
		i = 0;
		if (caster >= 0 && gMonster[caster].active && !gMonster[caster].status &&
		    gMonster[caster].maxHP > 1) {
			gMonster[caster].maxHP--;
			if (gMonster[caster].currentHP > gMonster[caster].maxHP)
				gMonster[caster].currentHP = gMonster[caster].maxHP;
			if (caster < MAX_PC) {
				pc[caster].maxHP = gMonster[caster].maxHP;
				pc[caster].currentHP = gMonster[caster].currentHP;
			}
			NetMsg_PCGOLD(caster, 50);
			NetMsg_PMAN(caster);
			sprintf(message, combatstr[157], MyName(caster));
			i = 1;
		}
		if (!i)
			strcpy(message, combatstr[2]);
		break;
	case SPELL_SUMMONCREATURE:
		power = min(skill, 5);
		if (power < 1)
			power = 1;
		while (power > 1 && !Random(2))
			power--;
		number = power < 3 ? 2 : 1;
		i = skill;
		while (i > power) {
			i--;
			if (!Random(2))
				number++;
		}
		if (number < 1)
			number = 1;
		else
			number = min(summonALimit[power], number);
		switch (power) {
		case 0:
		case 1:
			if (Random(2))
				i = MON_WORGUR;
			else
				i = MON_WILDMONKEY;
			break;
		case 2:
			if (Random(2))
				i = MON_TEMPLEVIPER;
			else
				i = MON_WORGURMONGREL;
			break;
		case 3: i = MON_GIANTTREESPIDER; break;
		case 4:
			if (Random(2))
				i = MON_LONGTOOTH;
			else
				i = MON_GIANTSWAMPFLY;
			break;
		case 5:
			if (Random(2))
				i = MON_DESERTRAPTOR;
			else
				i = MON_DRAGONFLY;
			break;
		}
		SummonSpell(caster, i, number, message, SUMMON_TIMED);
		break;
	case SPELL_DEMENTIA:
		dice.count = 4;
		dice.sides = 8;
		dice.bonus = 32;
		RadialAffli(caster, target, impact, 3072.0f, 1520.0f, AFFLICT_INSANE, dice, RESIST_MIND, RAFFLIF_FOESONLY);
		break;
	case SPELL_FRENZY:
		if (target != -1 && !gMonster[target].status) {
			power = FocusValue(caster, 5 * MINUTE);
			AddEnchant(target, ENCHANT_BERSERK, 0, power);
			sprintf(message, combatstr[143], MyName(target));
		}
		break;
	case SPELL_DEMONICFIST:
		power = FocusValue(caster, DamageDice(6, 6, 0));
		SpellDamage(target, power, caster, impact, 1024, 768, SFX_EXPLODE, RESIST_MAGIC);
		break;
	case SPELL_VOICEOFTERROR:
		dice.count = 3;
		dice.sides = 5;
		dice.bonus = 15;
		RadialAffli(caster, target, impact, 2048.0f, 1536.0f, AFFLICT_TERROR, dice, RESIST_MIND, RAFFLIF_FOESONLY);
		break;
	case SPELL_SUMMONUNDEAD:
		power = min(skill, 5);
		if (power < 1)
			power = 1;
		while (power > 1 && !Random(2))
			power--;
		number = power < 3 ? 2 : 1;
		i = skill;
		while (i > power) {
			i--;
			if (!Random(2))
				number++;
		}
		if (number < 1)
			number = 1;
		else
			number = min(summonALimit[power], number);
		switch (power) {
		case 0:
		case 1: i = MON_GRAVEYARDSKELETON; break;
		case 2: i = MON_ZOMBIEGHOUL; break;
		case 3:
			i = Random(3) ? (Random(2) ? MON_GHOST : MON_BANSHEE) : MON_BONEARCHER;
			break;
		case 4:
			i = Random(3) ? (Random(2) ? MON_SWAMPZOMBIE : MON_ROTTINGMUMMY) : MON_SPECTRALKNIGHT;
			break;
		case 5:
			if (Random(2))
				i = MON_TAINTEDSPECTRE;
			else
				i = MON_HOWLINGBANSHEE;
			break;
		}
		SummonSpell(caster, i, number, message, SUMMON_TIMED);
		break;
	case SPELL_FACEOFDEATH:
		SlayMonster(target, caster, 1, message, result);
		if (message[0])
			CombatMessage(0, message, 1000, COLOR_WHITE);
		if (result[0])
			CombatMessage(0, result, 1000, COLOR_WHITE);
		OutputRDMsg();
		message[0] = 0;
		break;
	case SPELL_TWISTEDMASTER:
		TwistedMaster(target, caster, message);
		break;
	case SPELL_SUMMONFIEND:
		power = min(skill, 6);
		if (power < 1)
			power = 1;
		while (power > 1 && !Random(2))
			power--;
		number = power < 3 ? 2 : 1;
		i = skill;
		while (i > power) {
			i--;
			if (!Random(2))
				number++;
		}
		if (number < 1)
			number = 1;
		else if (number > summonCLimit[power])
			number = summonCLimit[power];
		switch (power) {
		case 0:
		case 1: i = MON_DEMONICMINION; break;
		case 2: i = MON_ICESPRITE; break;
		case 3: i = MON_SWAMPMUCK; break;
		case 4: i = MON_FIREHOUND; break;
		case 5:
			i = Random(2) ? MON_EARTHELEMENTAL : MON_HELLSPAWN;
			break;
		case 6: i = MON_ICEELEMENTAL; break;
		}
		SummonSpell(caster, i, number, message, SUMMON_TIMED);
		break;
	case SPELL_LIFESTEAL:
		break;
	case SPELL_BLOODBATH: {
		int damage;
		dice.count = 0;
		dice.sides = 0;
		dice.bonus = 0;
		if (caster >= 0 && gMonster[caster].active && !gMonster[caster].status) {
			damage = gMonster[caster].currentHP / 2;
			if (damage > 7) {
				dice.count = damage / 7;
				dice.sides = 7;
				dice.bonus = damage % 7 + damage / 7;
			} else {
				dice.count = 1;
				dice.sides = damage;
				dice.bonus = 0;
			}
			damage = dice.count * dice.sides;
			DamageMonster(caster, damage, -1, message, SFX_STAB, RESIST_MAGIC);
			if (gMonster[caster].status)
				dice.count = 0;
		}
		if (dice.count > 0)
			RadialDamage(caster, target, impact, 3072.0f, 1580.0f, dice, 0, RESIST_MAGIC, -1);
		break;
	}
	case SPELL_WORDOFDEATH:
		RadialDeath(caster, target, impact, 2580.0f);
		break;
	case SPELL_SCREAM:
		dice.count = 2;
		dice.sides = 8;
		dice.bonus = 16;
		FatigueDice(caster, &dice);
		RadialAffli(caster, target, impact, 2048.0f, 1536.0f, AFFLICT_TERROR, dice, RESIST_MIND, RAFFLIF_FOESONLY);
		break;
	case SPELL_VOMIT:
		amount = level / 3 + 1;
		SpellDamage(target, DamageDice(amount, amount + 3, amount), caster, impact, 1024, 768, 0, RESIST_POISON);
		amount = DamageDice(5, level + 5, 2 * level);
		SpellAffli(target, AFFLICT_ILL, 1000 * amount, caster, impact, 1024, 768, RESIST_POISON);
		break;
	case SPELL_GAZE:
	case SPELL_COLDBREATH:
	case SPELL_DRAGONFIRE:
		break;
	case SPELL_EVILEYE:
		break;
	case SPELL_RELEASED:
		if (caster >= 0 && gMonster[caster].active) {
			NetMsg_POLYMONS(caster, FORM_RELEASED, MON_ERATHSMEDOR);
			RemoveAllEnchantments(caster);
		}
		break;
	case SPELL_MAVINSWORD:
		break;
	case SPELL_OOZE:
		amount = level / 3 + 1;
		SpellDamage(target, DamageDice(amount, amount + 3, amount), caster, impact, 1024, 768, 0, RESIST_POISON);
		break;
	case SPELL_SHOWTWISTEDMASTER:
		break;
	case SPELL_GASBREATH:
		break;
	case SPELL_SPORES:
	case SPELL_POLLEN:
	case SPELL_STONEGAZE:
		break;
	case SPELL_VAMPIREBREATH:
		break;
	case SPELL_POISONOOZE:
		amount = level / 3 + 1;
		SpellDamage(target, DamageDice(amount, amount + 3, amount), caster, impact, 1024, 768, 0, RESIST_POISON);
		SpellPoison(target, caster, 1, 30);
		break;
	case SPELL_FLARE:
		SpellDamage(target, DamageDice(1, 6, 2), caster, impact, 1024, 768, SFX_EXPLODE, RESIST_FIRE);
		break;
	case SPELL_OGRECURSE:
		if (target != -1) {
			if (target < MAX_PC) {
				PolyMorph(target, FORM_OGRE);
				for (i = 0; i < gPartyN; i++) {
					if (target != gPartyI[i] && gMonster[gPartyI[i]].active && !pc[gPartyI[i]].form)
						PolyMorph(gPartyI[i], FORM_OGRE);
				}
			} else
				sprintf(message, combatstr[35], MyName(target));
		}
		break;
	case SPELL_REMOVECURSE:
		if (target != -1) {
			if (target < MAX_PC) {
				if (pc[target].form)
					PolyMorph(target, FORM_NORMAL);
			} else
				sprintf(message, combatstr[36], MyName(target));
		}
		break;
	case SPELL_TRANSFORM:
		if (caster >= 0) {
			if (caster < MAX_PC)
				sprintf(message, combatstr[37], MyName(caster));
			else if (gMonster[caster].active && gMonster[caster].status < STATUS_DEAD)
				NetMsg_POLYMONS(caster, FORM_VEMORA, MON_GEZERREDRA);
		}
		break;
	case SPELL_POSSESSED:
		if (caster >= 0) {
			if (gMonster[caster].active) {
				StartSpellEFX(caster, caster, EFX_TMASTER);
				NetMsg_POLYMONS(caster, FORM_POSSESSED, MON_ERATHSMEDOR);
				HealMonster(caster, message, HEAL_ALL, 0);
			}
			message[0] = 0;
		}
		break;
	case SPELL_MANAVACUUM:
		dice.count = 5;
		dice.sides = level + 5;
		dice.bonus = 25;
		RadialAffli(caster, target, impact, 4096.0f, 2048.0f, AFFLICT_MANADRAIN, dice, RESIST_MAGIC, RAFFLIF_FOESONLY);
		break;
	case SPELL_CETPOSSESS:
		if (target != -1) {
			if (gMonster[target].active) {
				NetMsg_POLYCET(target);
				JoinWithCet(target);
			}
			message[0] = 0;
		}
		break;
	case SPELL_MINIONSCURSE:
		dice.count = 1;
		dice.sides = 24;
		dice.bonus = 0;
		FatigueDice(caster, &dice);
		amount = DamageDice(dice.count, dice.sides, dice.bonus);
		SpellAffli(target, AFFLICT_CURSED, amount, caster, impact, 1024, 768, RESIST_DEATH);
		break;
	case SPELL_FIREBREATH:
		dice.count = 3;
		dice.sides = 3;
		dice.bonus = 3;
		FatigueDice(caster, &dice);
		amount = DamageDice(dice.count, dice.sides, dice.bonus);
		SpellDamage(target, amount, caster, impact, 1024, 768, SFX_EXPLODE, RESIST_FIRE);
		break;
	case SPELL_CALLVIPERS:
		SummonSpell(caster, MON_TEMPLEVIPER, 6, message, SUMMON_PERMANENT);
		break;
	case SPELL_CALLUNDEAD:
		if (gMonster[caster].definition) {
			if (gMonster[caster].definition->hp.count > 10)
				SummonSpell(caster, MON_PLAGUEHORDE, 3, message, SUMMON_PERMANENT);
			else
				SummonSpell(caster, MON_GRAVEYARDSKELETON, 2, message, SUMMON_PERMANENT);
		} else
			SummonSpell(caster, MON_GRAVEYARDSKELETON, 2, message, SUMMON_PERMANENT);
		break;
	case SPELL_CALLHOUNDS:
		SummonSpell(caster, MON_FIREHOUND, 3, message, SUMMON_PERMANENT);
		break;
	case SPELL_ELECTRIFY:
		break;
	case SPELL_HYDRABREATH:
		break;
	case SPELL_CALLZOMBIES:
		if (gMonster[caster].definition) {
			if (gMonster[caster].definition->hp.count > 10)
				SummonSpell(caster, MON_ZOMBIE, 3, message, SUMMON_PERMANENT);
			else
				SummonSpell(caster, MON_ZOMBIEGHOUL, 2, message, SUMMON_PERMANENT);
		} else
			SummonSpell(caster, MON_ZOMBIEGHOUL, 2, message, SUMMON_PERMANENT);
		break;
	case SPELL_CALLLEGION:
		SummonSpell(caster, MON_DARKLEGIONAIRE, 3, message, SUMMON_PERMANENT);
		break;
	case SPELL_CALLMERMAIDENS:
		SummonSpell(caster, MON_MERMAIDENAVENGER, 4, message, SUMMON_PERMANENT);
		break;
	case SPELL_CALLHATAMOTO:
		SummonSpell(caster, MON_HATAMOTO, 4, message, SUMMON_PERMANENT);
		break;
	case SPELL_CALLRANGERS:
		SummonSpell(caster, MON_FORESTRANGER, 5, message, SUMMON_PERMANENT);
		break;
	case SPELL_CALLBOOGRES:
		SummonSpell(caster, MON_BOOGREGRUNT, 2, message, SUMMON_PERMANENT);
		break;
	case SPELL_CALLTREES:
		SummonSpell(caster, MON_TREEOTHEGROVE, 3, message, SUMMON_PERMANENT);
		break;
	case SPELL_MAVINCURSE:
		break;
	case SPELL_CALLGUARDS:
		SummonSpell(caster, MON_STOUTGUARD, 4, message, SUMMON_PERMANENT);
		break;
	case SPELL_SWAMPGAS:
		amount = level / 3 + 1;
		SpellDamage(target, DamageDice(amount, amount + 3, amount), caster, impact, 1024, 768, 0, RESIST_POISON);
		amount = DamageDice(5, level + 5, 2 * level);
		SpellAffli(target, AFFLICT_ILL, 1000 * amount, caster, impact, 1024, 768, RESIST_POISON);
		break;
	case SPELL_SQUAWK:
		dice.count = 4;
		dice.sides = 8;
		dice.bonus = 48;
		FatigueDice(caster, &dice);
		RadialAffli(caster, target, impact, 3072.0f, 1520.0f, AFFLICT_INSANE, dice, RESIST_MIND, RAFFLIF_FOESONLY);
		break;
	case SPELL_RADIATE:
		dice.count = 2;
		dice.sides = 8;
		dice.bonus = 24;
		FatigueDice(caster, &dice);
		RadialAffli(caster, target, impact, 3072.0f, 1520.0f, AFFLICT_RANDOM, dice, RESIST_LIGHT, RAFFLIF_FOESONLY);
		break;
	case SPELL_MANAPOTION:
		if (target != -1) {
			ManaFood(target, 20);
			sprintf(message, combatstr[225], MyName(target), 20);
		}
		break;
	case SPELL_MANAMOREPOTION:
		if (target != -1) {
			ManaFood(target, 50);
			sprintf(message, combatstr[225], MyName(target), 50);
		}
		break;
	case SPELL_MANAMAXPOTION:
		if (target != -1) {
			ManaFood(target, 0);
			sprintf(message, combatstr[226], MyName(target));
		}
		break;
	case SPELL_KERIELLESELIXIR:
		if (target != -1) {
			if (gMonster[target].active && !gMonster[target].status && target >= MAX_PC &&
			    (gMonster[target].monsterId == MON_XYDUSA || gMonster[target].monsterId == MON_NEMUZITINAGA))
				MonsterAffli(target, caster, AFFLICT_ASLEEP, 10 * MINUTE);
		}
		break;
	case SPELL_GOLDLAMP:
		if (target >= 0 && target < MAX_PC) {
			if (!WorldMonsterExists(MON_ALABABA))
				SummonSpell(target, MON_ALABABA, 1, message, SUMMON_NPC);
			else
				sprintf(message, combatstr[230], MyName(target));
		}
		break;
	}
	if (message[0])
		CombatMessage(0, message, 1000, COLOR_WHITE);
}

void CastSpell(int spell, int caster, int target)
{
	int effect = spell, attachment;
	int flags;

	if (spell < SPELL_SPECIAL)
		effect = gSpellData[spell].id;
	switch (effect) {
	case SPELL_OGRECURSE:
		flags = EFXF_NOWORLD;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_RED, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_TRANSFORM:
		flags = EFXF_NOWORLD;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_RED, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_FRIGHTEN:
	case SPELL_DEMENTIA:
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_RED, spell, -1, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_RESURRECT2);
		break;
	case SPELL_ELEMENTALMISSILE:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_MMISSILE, spell, ATTACH_SWORD_R, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_MISSILE);
		break;
	case SPELL_PRY:
	case SPELL_DISARMTRAP:
		ATQAnimEfx(caster, gIAnimset, target, EFX_TRAIL_YSPARK, spell, -1, EFXF_PROPTARGET);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BODYARMOR);
		break;
	case SPELL_SHADOW:
	case SPELL_NIMBLE:
	case SPELL_INVISIBILITY:
	case SPELL_HASTE:
	case SPELL_ARMORPLATE:
	case SPELL_ARMOREDREALM:
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_BLUE, spell, -1, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BODYARMOR);
		break;
	case SPELL_TORCHLIGHT:
	case SPELL_ILLUMINATE:
		ATQAnimEfx(caster, gIAnimset, target, EFX_LIGHT, spell, ATTACH_SWORD_R, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BURN);
		break;
	case SPELL_FLAMEDROP:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_FIREDROP, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FREEZE);
		break;
	case SPELL_SPIRITEYE:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PCOLLAPSE, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BODYARMOR);
		break;
	case SPELL_VANISH:
	case SPELL_CALLOFHOME:
	case SPELL_CREATEPORTAL:
	case SPELL_GATE:
		ATQAnimEfx(caster, gIAnimset, target, EFX_PORTAL, spell, -1, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_RESURRECT);
		break;
	case SPELL_BURNINGHAZE:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_FIRECLOUD, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FIREBALL);
		break;
	case SPELL_METEOR:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_METEOR, spell, ATTACH_SWORD_R, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FIREBALL);
		break;
	case SPELL_ICEBALL:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_ICEBALL, spell, ATTACH_SWORD_R, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BLIZZARD);
		break;
	case SPELL_SUMMONCREATURE:
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_RED, spell, -1, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_CONJURE2);
		break;
	case SPELL_SUMMONUNDEAD:
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_RED, spell, -1, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_CONJURE2);
		break;
	case SPELL_SUMMONFIEND:
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_RED, spell, -1, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_CONJURE2);
		break;
	case SPELL_DEADLYVAPORS:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_POISONCLOUD, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_MERLINSSHIELD:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_BLUE, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BODYARMOR);
		break;
	case SPELL_ICESTORM:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_ICESTORM, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BLIZZARD);
		break;
	case SPELL_METEORSTORM:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_ROCKSTORM, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FIREBALL);
		break;
	case SPELL_FIRESTORM:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_FIRESTORM, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FIREBALL);
		break;
	case SPELL_HEAL:
	case SPELL_REMEDY:
	case SPELL_REGENERATION:
	case SPELL_BREATHOFAIR:
	case SPELL_VINEOFLIFE:
		ATQAnimEfx(caster, gIAnimset, target, EFX_PCOLLAPSE, spell, -1, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_HEAL);
		break;
	case SPELL_RESURRECT:
	case SPELL_REBIRTH:
		ATQAnimEfx(caster, gIAnimset, target, EFX_PCOLLAPSE, spell, -1, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_RESURRECT);
		break;
	case SPELL_AWAKEN:
	case SPELL_HEALINGREALM:
	case SPELL_CUREPOISON:
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_BLUE, spell, -1, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_HEAL);
		break;
	case SPELL_CHARM:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_BLUE, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_CURE:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_GREEN, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_HEAL);
		break;
	case SPELL_STONETOFLESH:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_GREEN, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_HEAL);
		break;
	case SPELL_MINDLEECH:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_GREEN, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FREEZE);
		break;
	case SPELL_BLESSING:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_BLESSCROSS, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BLESS);
		break;
	case SPELL_FORCEOFMIND:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_GAZE, spell, ATTACH_GAZE, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FREEZE);
		break;
	case SPELL_GAZE:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_GAZE, spell, ATTACH_GAZE, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FREEZE);
		break;
	case SPELL_SLEEP:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PIXIE, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_STASIS:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_BLUE, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_RESURRECT2);
		break;
	case SPELL_TWISTEDMASTER:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_GOLD, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_MANAVACUUM:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_GOLD, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_DUSTTODUST:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_DISPELL, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_DISPEL);
		break;
	case SPELL_VAPORIZE:
	case SPELL_ZAP:
		if (target == caster) {
			ATQAnimEfx(caster, gIAnimset, caster, EFX_PARTICLECLOUD_GOLD, spell, -1, 0);
			ATQAnimSfx(caster, gIAnimset, caster, SFX_ZAP);
		} else {
			ATQAnimEfx(caster, gIAnimset, target, EFX_ZAP, spell, ATTACH_SWORD_R, 0);
			ATQAnimSfx(caster, gIAnimset, target, SFX_ZAP);
		}
		break;
	case SPELL_ASHTOASH:
		ATQAnimEfx(caster, gIAnimset, target, EFX_ZAP, spell, ATTACH_SWORD_R, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_ZAP);
		break;
	case SPELL_EXORCISM:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_RED, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_MINIONSCURSE:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_RED, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_REVEAL:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_GREEN, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BODYARMOR);
		break;
	case SPELL_NEGATEMAGIC:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_GREEN, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BODYARMOR);
		break;
	case SPELL_REFLECTDAMAGE:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_GOLD, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BODYARMOR);
		break;
	case SPELL_BURN:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_GASBALL_FIRE, spell, ATTACH_SWORD_R, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BURN);
		break;
	case SPELL_FLASH:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_BLIND, spell, ATTACH_SWORD_R, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_SHOCK:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_SPARKBALL, spell, ATTACH_SWORD_R, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_SPARKS);
		break;
	case SPELL_LOCUSTSWARM:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_SWARM, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_LOCUST_CAST);
		break;
	case SPELL_RAINBOWLIGHTS:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_DAZZLEBATH, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_FLAMESTRIKE:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_FLAMESTRIKE, spell, ATTACH_SWORD_R, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FIREBALL);
		break;
	case SPELL_DRAGONSBREATH:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_FIREBREATH, spell, ATTACH_BREATH, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FIREBALL);
		break;
	case SPELL_CIRCLEOFFIRE:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_FIREWALL, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FIREBALL);
		break;
	case SPELL_FIREBOMB:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_FIREBOMB, spell, ATTACH_SWORD_R, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FIREBALL);
		break;
	case SPELL_SILENCE:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_SCREAM, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_SILENCE);
		break;
	case SPELL_VOICEOFTERROR:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_SCREAM, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_SILENCE);
		break;
	case SPELL_SCREAM:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_SCREAM, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_SILENCE);
		break;
	case SPELL_UNSILENCE:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_BLUE, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_SILENCE);
		break;
	case SPELL_FREEZE:
	case SPELL_PETRIFICATION:
		ATQAnimEfx(caster, gIAnimset, target, EFX_FREEZE, spell, ATTACH_SWORD_R, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FREEZE);
		break;
	case SPELL_VENOMBITE:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_VIPER, spell, ATTACH_SWORD_R, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FREEZE);
		break;
	case SPELL_ICEBREATH:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_ICEBREATH, spell, ATTACH_BREATH, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BLIZZARD);
		break;
	case SPELL_SPECTRALRAVEN:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_ICERAVEN, spell, ATTACH_SWORD_R, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_RAVEN);
		break;
	case SPELL_MELT:
	case SPELL_ENFEEBLE:
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_GOLD, spell, -1, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_WEAKEN);
		break;
	case SPELL_STINKBOMB:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_GASBALL_POIS, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_SWAMPGAS:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_GASBALL_POIS, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_SLOW:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_GREEN, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_LURE:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_GREEN, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_REMOVECURSE:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_GREEN, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_REPEL:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_GOLD, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_WEAKEN);
		break;
	case SPELL_BINDINGFORCE:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_BCIRCLE, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BINDINGF);
		break;
	case SPELL_UNBIND:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_UNBCIRCLE, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BINDINGF);
		break;
	case SPELL_HEROICMIGHT:
	case SPELL_TOUGHEN:
	case SPELL_LAVAWALK:
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_RED, spell, -1, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_HEAL);
		break;
	case SPELL_POISONBREATH:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_POISONBREATH, spell, ATTACH_BREATH, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FIREBALL);
		break;
	case SPELL_BLOODLUST:
	case SPELL_BLOODTOGOLD:
	case SPELL_FRENZY:
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_RED, spell, -1, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_BLOODBATH:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_BLOODBATH, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_CONJURE2);
		break;
	case SPELL_WHIRLINGDERVISH:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_VORTEX, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_DERVISH);
		break;
	case SPELL_LIGHTNING:
		if (target == caster) {
			flags = 0;
			ATQAnimEfx(caster, gIAnimset, caster, EFX_PARTICLECLOUD_BLUE, spell, -1, flags);
			ATQAnimSfx(caster, gIAnimset, caster, SFX_LIGHTNING);
		} else {
			flags = 0;
			ATQAnimEfx(caster, gIAnimset, target, EFX_LIGHTNING, spell, ATTACH_SWORD_R, flags);
			ATQAnimSfx(caster, gIAnimset, target, SFX_LIGHTNING);
		}
		break;
	case SPELL_LIFESTEAL:
		if (target == caster) {
			flags = 0;
			ATQAnimEfx(caster, gIAnimset, caster, EFX_PARTICLECLOUD_RED, spell, -1, flags);
			ATQAnimSfx(caster, gIAnimset, caster, SFX_LIGHTNING);
		} else {
			flags = 0;
			ATQAnimEfx(caster, gIAnimset, target, EFX_DRAINLIFE, spell, ATTACH_SWORD_R, flags);
			ATQAnimSfx(caster, gIAnimset, target, SFX_LIGHTNING);
		}
		break;
	case SPELL_PAIN:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_GASBALL_PAIN, spell, ATTACH_SWORD_R, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_PAIN);
		break;
	case SPELL_DEMONICFIST:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_FIST, spell, ATTACH_SWORD_R, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FLYINGFIST);
		break;
	case SPELL_FACEOFDEATH:
	case SPELL_WORDOFDEATH:
		ATQAnimEfx(caster, gIAnimset, target, EFX_SKULL, spell, ATTACH_SWORD_R, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_DEATHHEAD);
		break;
	case SPELL_VOMIT:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_VOMIT, spell, ATTACH_BREATH, flags);
		break;
	case SPELL_OOZE:
		ATQAnimEfx(caster, gIAnimset, target, EFX_SLIMESPIT, spell, ATTACH_BREATH, 0);
		break;
	case SPELL_POISONOOZE:
		ATQAnimEfx(caster, gIAnimset, target, EFX_SLIMESPIT, spell, ATTACH_BREATH, 0);
		break;
	case SPELL_FLARE:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_FLARE, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BURN);
		break;
	case SPELL_EVILEYE:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_GAZE, spell, ATTACH_BREATH, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FREEZE);
		break;
	case SPELL_COLDBREATH:
		if (gMonster[caster].spellCycle == 2)
			attachment = ATTACH_LBREATH;
		else if (gMonster[caster].spellCycle == 1)
			attachment = ATTACH_RBREATH;
		else
			attachment = ATTACH_BREATH;
		ATQAnimEfx(caster, gIAnimset, target, EFX_ICEBREATH, spell, attachment, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BLIZZARD);
		break;
	case SPELL_DRAGONFIRE:
		if (gMonster[caster].spellCycle == 2)
			attachment = ATTACH_LBREATH;
		else if (gMonster[caster].spellCycle == 1)
			attachment = ATTACH_RBREATH;
		else
			attachment = ATTACH_BREATH;
		ATQAnimEfx(caster, gIAnimset, target, EFX_FIREBREATH, spell, attachment, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FIREBALL);
		break;
	case SPELL_POSSESSED:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, caster, EFX_PARTICLECLOUD_RED, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, caster, SFX_TINKLE);
		break;
	case SPELL_RELEASED:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, caster, EFX_PARTICLECLOUD_BLUE, spell, -1, flags);
		ATQAnimSfx(caster, gIAnimset, caster, SFX_TINKLE);
		break;
	case SPELL_MAVINSWORD:
		if (target == caster) {
			flags = 0;
			ATQAnimEfx(caster, gIAnimset, caster, EFX_PARTICLECLOUD_BLUE, spell, -1, flags);
			ATQAnimSfx(caster, gIAnimset, caster, SFX_LIGHTNING);
		} else {
			flags = 0;
			ATQAnimEfx(caster, gIAnimset, target, EFX_CHAINLIGHTNING, spell, ATTACH_SWORD_R, flags);
			ATQAnimSfx(caster, gIAnimset, target, SFX_LIGHTNING);
		}
		break;
	case SPELL_MAVINCURSE:
		ATQAnimEfx(caster, gIAnimset, target, EFX_CHAINLIGHTNING, spell, ATTACH_SWORD_R, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_LIGHTNING);
		break;
	case SPELL_CETPOSSESS:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_RED, spell, ATTACH_SWORD_R, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_CONJURE2);
		break;
	case SPELL_SHOWTWISTEDMASTER:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_RED, -1, -1, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_FIREBREATH:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_GASBALL_FIRE, spell, ATTACH_BREATH, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BURN);
		break;
	case SPELL_GASBREATH:
		if (gMonster[caster].spellCycle == 2)
			attachment = ATTACH_LBREATH;
		else if (gMonster[caster].spellCycle == 1)
			attachment = ATTACH_RBREATH;
		else
			attachment = ATTACH_BREATH;
		ATQAnimEfx(caster, gIAnimset, target, EFX_POISONBREATH, spell, attachment, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FIREBALL);
		break;
	case SPELL_SPORES:
	case SPELL_POLLEN:
		flags = 0;
		ATQAnimEfx(caster, gIAnimset, target, EFX_SPORECLOUD, spell, ATTACH_BREATH, flags);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_STONEGAZE:
		ATQAnimEfx(caster, gIAnimset, target, EFX_GAZE, spell, ATTACH_GAZE, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_FREEZE);
		break;
	case SPELL_VAMPIREBREATH:
		ATQAnimEfx(caster, gIAnimset, target, EFX_ICEBREATH, spell, ATTACH_BREATH, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_BLIZZARD);
		break;
	case SPELL_ELECTRIFY:
		ATQAnimEfx(caster, gIAnimset, target, EFX_LIGHTNING, spell, ATTACH_BREATH, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_SPARKS);
		break;
	case SPELL_SQUAWK:
		ATQAnimEfx(caster, gIAnimset, target, EFX_SCREAM, spell, ATTACH_BREATH, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_SILENCE);
		break;
	case SPELL_RADIATE:
		ATQAnimEfx(caster, gIAnimset, target, EFX_DAZZLEBATH, spell, ATTACH_GAZE, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_MANAPOTION:
	case SPELL_MANAMOREPOTION:
	case SPELL_MANAMAXPOTION:
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_BLUE, spell, -1, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_KERIELLESELIXIR:
		ATQAnimEfx(caster, gIAnimset, target, EFX_PARTICLECLOUD_GREEN, spell, -1, 0);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
		break;
	case SPELL_CALLVIPERS:
	case SPELL_CALLUNDEAD:
	case SPELL_CALLHATAMOTO:
	case SPELL_CALLRANGERS:
	case SPELL_CALLBOOGRES:
	case SPELL_CALLHOUNDS:
	case SPELL_CALLTREES:
	case SPELL_CALLZOMBIES:
	case SPELL_CALLLEGION:
	case SPELL_CALLMERMAIDENS:
	case SPELL_GOLDLAMP:
	case SPELL_CALLGUARDS:
		ATQAnimEvent(caster, gIAnimset, target, ACTION_SPELL, spell);
		ATQAnimSfx(caster, gIAnimset, target, SFX_TINKLE);
	case SPELL_ARTIFACTOFSPIRIT:
	case SPELL_ARTIFACTOFFIRE:
	case SPELL_ARTIFACTOFICE:
	case SPELL_ARTIFACTOFVINES:
	case SPELL_ARTIFACTOFSTONE:
	case SPELL_ARTIFACTOFPAIN:
	case SPELL_HYDRABREATH:
		break;
	}
}

int FindSpellAnimSeq(int owner, int preferred)
{
	int skill;

	if (ASetLoaded(gMonster[owner].object, preferred))
		return Anim_Spell(owner, preferred);
	switch (preferred) {
	case ASET_SPELLA:
		if (ASetLoaded(gMonster[owner].object, ASET_BREATHINIT))
			return Anim_Spell(owner, ASET_BREATHINIT);
		if (ASetLoaded(gMonster[owner].object, ASET_GAZEINIT))
			return Anim_Spell(owner, ASET_GAZEINIT);
		break;
	case ASET_SPELLB:
	case ASET_SPELLC:
		if (ASetLoaded(gMonster[owner].object, ASET_SPELLD))
			return Anim_Spell(owner, ASET_SPELLD);
		break;
	case ASET_SPELLD:
		if (ASetLoaded(gMonster[owner].object, ASET_SPELLC))
			return Anim_Spell(owner, ASET_SPELLC);
		break;
	case ASET_BREATHINIT:
		if (ASetLoaded(gMonster[owner].object, ASET_GAZEINIT))
			return Anim_Spell(owner, ASET_GAZEINIT);
		break;
	case ASET_GAZEINIT:
		if (ASetLoaded(gMonster[owner].object, ASET_BREATHINIT))
			return Anim_Spell(owner, ASET_BREATHINIT);
		break;
	}
	for (skill = ASET_SPELLA; skill <= ASET_SPELLD; skill++) {
		if (ASetLoaded(gMonster[owner].object, skill))
			return Anim_Spell(owner, skill);
	}
	return Anim_Ready(owner, ASET_COMBATREADY);
}

int SpellAnimSeq(int owner, int spell)
{
	if (spell < SPELL_SPECIAL)
		return gSpellData[spell].animSeq;
	switch (spell) {
	case SPELL_SCREAM: case SPELL_VOMIT: case SPELL_COLDBREATH: case SPELL_DRAGONFIRE: case SPELL_EVILEYE:
	case SPELL_OOZE: case SPELL_FIREBREATH: case SPELL_GASBREATH: case SPELL_SWAMPGAS: case SPELL_SPORES:
	case SPELL_POLLEN: case SPELL_VAMPIREBREATH: case SPELL_POISONOOZE: case SPELL_ELECTRIFY: case SPELL_SQUAWK:
		return Anim_Breath(owner, ASET_BREATHINIT);
	case SPELL_GAZE: case SPELL_STONEGAZE: case SPELL_RADIATE:
		return Anim_Breath(owner, ASET_GAZEINIT);
	case SPELL_POSSESSED: case SPELL_RELEASED:
		return ASET_READY;
	case SPELL_MAVINSWORD: case SPELL_MAVINCURSE:
		return ASET_SPELLC;
	case SPELL_HYDRABREATH:
		if (gMonster[owner].spellCycle == 2)
			return Anim_Breath(owner, ASET_H3BREATHINIT);
		if (gMonster[owner].spellCycle == 1)
			return Anim_Breath(owner, ASET_H2BREATHINIT);
		return Anim_Breath(owner, ASET_BREATHINIT);
	case SPELL_FLARE: case SPELL_OGRECURSE: case SPELL_REMOVECURSE: case SPELL_TRANSFORM: case SPELL_MANAVACUUM:
	case SPELL_CETPOSSESS: case SPELL_MINIONSCURSE: case SPELL_SHOWTWISTEDMASTER: case SPELL_CALLVIPERS:
	case SPELL_CALLUNDEAD: case SPELL_CALLHATAMOTO: case SPELL_CALLRANGERS: case SPELL_CALLBOOGRES:
	case SPELL_CALLHOUNDS: case SPELL_CALLTREES: case SPELL_CALLZOMBIES: case SPELL_CALLLEGION:
	case SPELL_CALLMERMAIDENS: case SPELL_MANAPOTION: case SPELL_MANAMOREPOTION: case SPELL_MANAMAXPOTION:
	case SPELL_KERIELLESELIXIR: case SPELL_GOLDLAMP: case SPELL_CALLGUARDS:
		break;
	}
	return ASET_SPELLA;
}

void OpSpell(int owner, int target)
{
	int score, spell, onSelf, cast, failed, value, monSound, sound;
	int school, exempt;
	char message[256];
	u8 rank;

	if (owner < 0 || target == -1)
		return;
	if ((gMonster[owner].mode != MODE_READY && gMonster[owner].mode != MODE_MOVE) ||
	    gMonster[owner].selectedSpell == -1 || CheckGag(owner, 200))
		return;
	if (gMonster[owner].selectedSpell == SPELL_HYDRABREATH)
		gMonster[owner].spellCycle = (gMonster[owner].spellCycle + 1) % 3;
	sound = -1;
	gIAnimset = SpellAnimSeq(owner, gMonster[owner].selectedSpell);
	cast = 1;
	gIAnimset = FindSpellAnimSeq(owner, gIAnimset);
	exempt = 0;
	failed = 0;
	onSelf = 0;
	gMonster[owner].phaseAdjustment = 0;
	if (gMonster[owner].selectedSpell < SPELL_SPECIAL) {
		value = 0;
		school = gSpellData[gMonster[owner].selectedSpell].school;
		rank = gSpellData[gMonster[owner].selectedSpell].rank;
		value = rank - 1;
		if (owner < MAX_PC) {
			if (pc[owner].mana[school] < gSpellData[gMonster[owner].selectedSpell].manaCost)
				return;
			pc[owner].mana[school] -= gSpellData[gMonster[owner].selectedSpell].manaCost;
			if (pc[owner].form == FORM_OGRE) {
				score = value + 1;
				if (score < 1)
					score = 1;
				score = pc[owner].ability[ABILITY_INTELLECT] - score;
				if (pc[owner].gender == GENDER_FEMALE)
					score += 2;
				score += Random(3);
				if (Random(pc[owner].ability[ABILITY_INTELLECT] + 1) > score)
					failed = 1;
			}
			if (gSpokeNumber == SPOKE_PRISON && !WState[SPOKE_PRISON][1])
				failed = 1;
		} else if (gMonster[owner].mana[school] != MANA_UNLIMITED) {
			if (gMonster[owner].mana[school] < gSpellData[gMonster[owner].selectedSpell].manaCost) {
				gMonster[owner].mana[school] += 5 + Random(10);
				return;
			}
			gMonster[owner].mana[school] -= gSpellData[gMonster[owner].selectedSpell].manaCost;
		}
		if (gMonster[owner].motion & MOTION_HOLDBREATH) {
			if (gSpellData[gMonster[owner].selectedSpell].flags & SPELLFLAG_SHOCKSELF)
				onSelf = 1;
			else if (gSpellData[gMonster[owner].selectedSpell].flags & SPELLFLAG_NOWATER)
				failed = 1;
		}
		gMonster[owner].phaseAdjustment = gSpellData[gMonster[owner].selectedSpell].castTime;
		sound = MONSND_SPELL;
		spell = gMonster[owner].selectedSpell;
		sprintf(message, combatstr[38], MyName(owner), gSpellData[spell].name);
	} else {
		switch (gMonster[owner].selectedSpell) {
		case SPELL_SCREAM:
			sprintf(message, combatstr[39], MyName(owner));
			sound = MONSND_BREATH;
			break;
		case SPELL_VOMIT:
			sprintf(message, combatstr[40], MyName(owner));
			sound = MONSND_BREATH;
			exempt = 1;
			break;
		case SPELL_GAZE:
			sprintf(message, combatstr[41], MyName(owner));
			sound = MONSND_GAZE;
			exempt = 1;
			break;
		case SPELL_STONEGAZE:
			sprintf(message, combatstr[41], MyName(owner));
			sound = MONSND_GAZE;
			exempt = 1;
			break;
		case SPELL_EVILEYE:
			sprintf(message, combatstr[42], MyName(owner));
			sound = MONSND_BREATH;
			exempt = 1;
			break;
		case SPELL_ELECTRIFY:
			sprintf(message, combatstr[221], MyName(owner));
			sound = MONSND_BREATH;
			exempt = 1;
			break;
		case SPELL_COLDBREATH:
			sprintf(message, combatstr[43], MyName(owner));
			sound = MONSND_BREATH;
			exempt = 1;
			break;
		case SPELL_FIREBREATH:
			sprintf(message, combatstr[43], MyName(owner));
			sound = MONSND_BREATH;
			exempt = 1;
			break;
		case SPELL_GASBREATH:
			sprintf(message, combatstr[43], MyName(owner));
			sound = MONSND_BREATH;
			exempt = 1;
			break;
		case SPELL_VAMPIREBREATH:
			sprintf(message, combatstr[43], MyName(owner));
			sound = MONSND_BREATH;
			exempt = 1;
			break;
		case SPELL_DRAGONFIRE:
			sprintf(message, combatstr[44], MyName(owner));
			sound = MONSND_BREATH;
			exempt = 1;
			break;
		case SPELL_OGRECURSE:
			sprintf(message, combatstr[45], MyName(owner));
			sound = MONSND_SPELL;
			exempt = 1;
			break;
		case SPELL_REMOVECURSE:
			sprintf(message, combatstr[46], MyName(owner));
			sound = -1;
			exempt = 1;
			break;
		case SPELL_TRANSFORM:
			sprintf(message, combatstr[47], MyName(owner));
			sound = -1;
			exempt = 1;
			break;
		case SPELL_POSSESSED:
			sprintf(message, combatstr[48], MyName(owner));
			sound = -1;
			exempt = 1;
			break;
		case SPELL_RELEASED:
			sprintf(message, combatstr[49], MyName(owner));
			sound = -1;
			exempt = 1;
			break;
		case SPELL_MANAVACUUM:
			sprintf(message, combatstr[164], MyName(owner));
			sound = -1;
			exempt = 1;
			break;
		case SPELL_MAVINSWORD:
			sprintf(message, combatstr[190], MyName(owner));
			sound = -1;
			exempt = 1;
			break;
		case SPELL_MAVINCURSE:
			sprintf(message, combatstr[231], MyName(owner));
			sound = MONSND_GAZE;
			exempt = 1;
			break;
		case SPELL_CETPOSSESS:
			if (target >= 0 && target < MAX_PC)
				sprintf(message, combatstr[191], MyName(owner), MyName(target));
			else
				sprintf(message, combatstr[192], MyName(owner));
			exempt = 1;
			sound = -1;
			break;
		case SPELL_OOZE:
		case SPELL_POISONOOZE:
			sprintf(message, combatstr[198], MyName(owner));
			sound = MONSND_BREATH;
			exempt = 1;
			break;
		case SPELL_MINIONSCURSE:
			sprintf(message, combatstr[171], MyName(owner));
			sound = MONSND_SPELL;
			break;
		case SPELL_SHOWTWISTEDMASTER:
			if (target >= 0)
				sprintf(message, combatstr[215], MyName(owner), MyName(target));
			else
				sprintf(message, combatstr[216], MyName(owner));
			sound = MONSND_SPELL;
			break;
		case SPELL_CALLVIPERS:
		case SPELL_CALLUNDEAD:
		case SPELL_CALLHATAMOTO:
		case SPELL_CALLRANGERS:
		case SPELL_CALLBOOGRES:
		case SPELL_CALLTREES:
		case SPELL_CALLZOMBIES:
		case SPELL_CALLLEGION:
		case SPELL_CALLMERMAIDENS:
		case SPELL_CALLGUARDS:
			sprintf(message, combatstr[217], MyName(owner));
			sound = MONSND_SPELL;
			break;
		case SPELL_CALLHOUNDS:
			sprintf(message, combatstr[220], MyName(owner));
			sound = MONSND_SPELL;
			break;
		case SPELL_SWAMPGAS:
			sprintf(message, combatstr[218], MyName(owner));
			sound = MONSND_BREATH;
			exempt = 1;
			break;
		case SPELL_SPORES:
		case SPELL_POLLEN:
			sprintf(message, combatstr[43], MyName(owner));
			sound = MONSND_BREATH;
			exempt = 1;
			break;
		case SPELL_HYDRABREATH:
			switch (gMonster[owner].spellCycle) {
			case 1:
				gMonster[owner].selectedSpell = SPELL_DRAGONFIRE;
				break;
			case 2:
				gMonster[owner].selectedSpell = SPELL_GASBREATH;
				break;
			default:
				gMonster[owner].selectedSpell = SPELL_COLDBREATH;
				break;
			}
			sprintf(message, combatstr[43], MyName(owner));
			sound = MONSND_BREATH;
			exempt = 1;
			break;
		case SPELL_SQUAWK:
			sprintf(message, combatstr[222], MyName(owner));
			sound = MONSND_BREATH;
			break;
		case SPELL_RADIATE:
			sprintf(message, combatstr[223], MyName(owner));
			sound = MONSND_GAZE;
			break;
		case SPELL_MANAPOTION:
		case SPELL_MANAMOREPOTION:
		case SPELL_MANAMAXPOTION:
			sprintf(message, combatstr[227], MyName(owner));
			exempt = 1;
			break;
		case SPELL_KERIELLESELIXIR:
			sprintf(message, combatstr[228], MyName(owner));
			exempt = 1;
			break;
		case SPELL_GOLDLAMP:
			sprintf(message, combatstr[229], MyName(owner));
			sound = MONSND_SPELL;
			break;
		default:
			sprintf(message, combatstr[50], MyName(owner));
			sound = MONSND_BREATH;
			exempt = 1;
			break;
		}
	}
	if (failed || (!exempt && gMonster[owner].affliction[AFFLICT_SILENCED])) {
		gMonster[owner].mode = MODE_SPELL;
		gMonster[owner].nextMode = MODE_SPELL;
		gMonster[owner].action = gMonster[owner].selectedSpell;
		gMonster[owner].animation = gIAnimset;
		IntrMonsterAnimSet(owner, gIAnimset, Anim_Ready(owner, ASET_COMBATREADY), -1, -1);
		ATQAnimSfx(owner, gIAnimset, target, SFX_DUD_4);
		if (failed)
			strcat(message, combatstr[166]);
		else
			strcat(message, combatstr[51]);
		cast = 0;
	}
	if (onSelf)
		target = owner;
	if (cast) {
		gMonster[owner].nextMode = gMonster[owner].mode = MODE_SPELL;
		gMonster[owner].action = gMonster[owner].selectedSpell;
		gMonster[owner].animation = gIAnimset;
		IntrMonsterAnimSet(owner, gIAnimset, Anim_Ready(owner, ASET_COMBATREADY), -1, -1);
		if (sound != -1) {
			monSound = GetMonSound(owner, sound);
			if (monSound > 0)
				ATQAnimSfx(owner, gIAnimset, target, monSound);
		}
		CastSpell(gMonster[owner].selectedSpell, owner, target);
	}
	CombatMessage(0, message, 1000, COLOR_WHITE);
}

void OpUse(int owner, int target)
{
	char message[256], name[24];
	int spell, item, slot, level, consume, use, skill;
	int failed, redirect, proceed;
	int wait;

	if (owner < 0 || target == -1 ||
	    (gMonster[owner].mode != MODE_READY && gMonster[owner].mode != MODE_MOVE) ||
	    gMonster[owner].selectedItem == -1 || CheckGag(owner, 201))
		return;
	redirect = 0;
	failed = 0;
	proceed = 1;
	if (owner < MAX_PC) {
		slot = gMonster[owner].selectedItem;
		item = pc[owner].inventory[slot].id;
		if (!item)
			return;
		spell = ItemSpell(pc[owner].inventory[slot].enchant.spell);
		consume = 1;
		if (Item[item].type == ITEMTYPE_INSTRUMENT)
			consume = 0;
		if (item == ITEMID_GOLDLAMP)
			consume = 0;
		if (Item[item].type == ITEMTYPE_SCROLL && OKHasTrait(owner, TRAIT_SCROLLLORE) && Random(2))
			consume = 0;
		if (consume && pc[owner].inventory[slot].quantity > 0 &&
		    --pc[owner].inventory[slot].quantity == 0) {
			if ((spell > 0 && !Item[item].spell) || item == ITEMID_MAVINSWORD || item == ITEMID_STAFFOFDEATH)
				pc[owner].inventory[slot].enchant.spell = 0;
			else
				NetMsg_ZEROINVITEM(owner, slot);
		}
	} else {
		slot = 0;
		item = gMonster[owner].selectedItem;
		spell = ItemSpell(Item[item].spell);
	}
	gIAnimset = Anim_Useitem(owner, ASET_USELEFT);
	if (Item[item].usable == USABLE_LOCKPICK)
		gIAnimset = Anim_Useitem(owner, ASET_PICKINIT);
	else if (Item[item].type == ITEMTYPE_WEAPON && !(Item[item].flags & ITEM_2NDHAND))
		gIAnimset = Anim_Useitem(owner, ASET_USEITEM);
	if (!ASetLoaded(gMonster[owner].object, gIAnimset)) {
		gIAnimset = ASET_SWORDSWING + ASetRandom(owner, ASET_SWORDSWING, 3);
		gIAnimset = Anim_SwordSwing(owner, gIAnimset);
		if (!ASetLoaded(gMonster[owner].object, gIAnimset))
			gIAnimset = Anim_Ready(owner, ASET_COMBATREADY);
	}
	ItemName(owner, item, slot, name);
	if (owner < MAX_PC)
		sprintf(message, combatstr[52], MyName(owner), name);
	else
		sprintf(message, combatstr[53], MyName(owner), name);
	if (spell > 0 && spell < SPELL_SPECIAL && (gMonster[owner].motion & MOTION_HOLDBREATH)) {
		if (gSpellData[spell].flags & SPELLFLAG_SHOCKSELF)
			redirect = 1;
		else if (gSpellData[spell].flags & SPELLFLAG_NOWATER)
			failed = 1;
	}
	if (Item[item].type == ITEMTYPE_INSTRUMENT) {
		sprintf(message, combatstr[224], MyName(owner), name);
		if (gMonster[owner].motion & MOTION_HOLDBREATH) {
			failed = 1;
			redirect = 0;
		}
		if (owner < MAX_PC) {
			level = 3;
			if (spell > 0 && spell < SPELL_SPECIAL) {
				level = gSpellData[spell].rank;
				if (SkillLevel(&pc[owner], SKILL_MUSIC) < level)
					failed = 1;
			}
			gMonster[owner].fatigue += 5 * level + Random(10);
			if (gMonster[owner].fatigue > pc[owner].maxFatigue)
				gMonster[owner].fatigue = pc[owner].maxFatigue;
			pc[owner].fatigue = gMonster[owner].fatigue;
			if (Random(pc[owner].maxFatigue) < gMonster[owner].fatigue)
				failed = 1;
		}
	}
	if (failed) {
		gMonster[owner].mode = MODE_WAIT;
		gMonster[owner].nextMode = MODE_WAIT;
		gMonster[owner].action = 0;
		wait = MonsterRampTime(owner) * PHASE_SCALE;
		if (gMonster[owner].timer < wait)
			gMonster[owner].timer = wait;
		gMonster[owner].animation = gIAnimset;
		IntrMonsterAnimSet(owner, gIAnimset, Anim_Ready(owner, ASET_COMBATREADY), -1, -1);
		ATQAnimSfx(owner, gIAnimset, target, SFX_DUD_4);
		strcat(message, combatstr[166]);
		proceed = 0;
	}
	if (proceed) {
		if (redirect)
			target = owner;
		gMonster[owner].mode = MODE_USE;
		gMonster[owner].nextMode = MODE_USE;
		gMonster[owner].action = gMonster[owner].selectedItem;
		gMonster[owner].animation = gIAnimset;
		IntrMonsterAnimSet(owner, gIAnimset, Anim_Ready(owner, ASET_COMBATREADY), -1, -1);
		use = Item[item].usable > 0;
		if (spell > 0) {
			CastSpell(spell, owner, target);
			use = 0;
		}
		if (use || Item[item].usable == USABLE_NPC) {
			switch (Item[item].usable) {
			case USABLE_THING:
				strcat(message, combatstr[54]);
				break;
			case USABLE_NPC:
				if (target != -1 && gMonster[target].active &&
				    gMonster[target].npcId && gMonster[target].npc)
					SetNPCAct(gMonster[target].npc, owner, ACT_USE, item);
				break;
			case USABLE_LOCKPICK:
				CombatMessage(0, message, 1000, COLOR_WHITE);
				message[0] = 0;
				skill = SkillLevel(&pc[owner], SKILL_TRAPS);
				skill += Item[item].minStrength;
				PryTheBox(owner, target, skill, 1);
				break;
			default:
				strcat(message, combatstr[55]);
				break;
			}
		}
	}
	if (message[0])
		CombatMessage(0, message, 1000, COLOR_WHITE);
}

void OpSpecOp(int owner, int target, int mode)
{
	char message[256], failText[256];
	int spell, sound, fizzle, unrestricted, needBreath, monSound, cast, wait;

	if (owner < 0 || target == -1 || !gMonster[target].active ||
	    (gMonster[owner].mode != MODE_READY && gMonster[owner].mode != MODE_MOVE))
		return;
	needBreath = 0;
	unrestricted = 0;
	sound = -1;
	spell = -1;
	switch (mode) {
	case SPECOP_DRAGONFIRE:
		spell = SPELL_DRAGONFIRE;
		gIAnimset = ASET_SPELLC;
		sound = MONSND_BREATH;
		unrestricted = needBreath = 1;
		sprintf(message, combatstr[169], MyName(owner));
		sprintf(failText, combatstr[172], MyName(owner));
		break;
	case SPECOP_EVILEYE:
		spell = SPELL_EVILEYE;
		gIAnimset = ASET_SPELLA;
		sound = MONSND_BREATH;
		unrestricted = 1;
		sprintf(message, combatstr[170], MyName(owner));
		sprintf(failText, combatstr[173], MyName(owner));
		break;
	case SPECOP_VAMPIREBREATH:
		spell = SPELL_VAMPIREBREATH;
		gIAnimset = ASET_SPELLC;
		sound = MONSND_BREATH;
		unrestricted = needBreath = 1;
		sprintf(message, combatstr[171], MyName(owner));
		sprintf(failText, combatstr[174], MyName(owner));
		break;
	}
	if (spell == -1)
		return;
	cast = 1;
	fizzle = 0;
	gIAnimset = FindSpellAnimSeq(owner, gIAnimset);
	if (needBreath && (gMonster[owner].motion & MOTION_HOLDBREATH))
		fizzle = 1;
	if (owner < MAX_PC) {
		gMonster[owner].fatigue += 10 + Random(10);
		if (gMonster[owner].fatigue > pc[owner].maxFatigue)
			gMonster[owner].fatigue = pc[owner].maxFatigue;
		pc[owner].fatigue = gMonster[owner].fatigue;
		if (Random(pc[owner].maxFatigue) < gMonster[owner].fatigue)
			fizzle = 1;
	}
	if (fizzle || (!unrestricted && gMonster[owner].affliction[AFFLICT_SILENCED])) {
		gMonster[owner].mode = MODE_WAIT;
		gMonster[owner].nextMode = MODE_WAIT;
		gMonster[owner].action = 0;
		wait = MonsterRampTime(owner) * PHASE_SCALE;
		if (gMonster[owner].timer < wait)
			gMonster[owner].timer = wait;
		gMonster[owner].animation = gIAnimset;
		IntrMonsterAnimSet(owner, gIAnimset, Anim_Ready(owner, ASET_COMBATREADY), -1, -1);
		ATQAnimSfx(owner, gIAnimset, target, SFX_DUD_4);
		if (fizzle)
			strcpy(message, failText);
		else
			strcat(message, combatstr[51]);
		cast = 0;
	}
	if (cast) {
		gMonster[owner].mode = MODE_SPELL;
		gMonster[owner].nextMode = MODE_SPELL;
		gMonster[owner].action = spell;
		gMonster[owner].animation = gIAnimset;
		IntrMonsterAnimSet(owner, gIAnimset, Anim_Ready(owner, ASET_COMBATREADY), -1, -1);
		if (sound != -1) {
			monSound = GetMonSound(owner, sound);
			if (monSound > 0)
				ATQAnimSfx(owner, gIAnimset, target, monSound);
		}
		CastSpell(spell, owner, target);
	}
	CombatMessage(0, message, 1000, COLOR_WHITE);
}

void OpGiveItem(int owner, int target, int selected)
{
	char message[256], name[24];
	int item, slot;

	if (target == -1 || !gMonster[target].active ||
	    (gMonster[owner].mode != MODE_READY && gMonster[owner].mode != MODE_MOVE) || gMonster[target].status ||
	    selected == -1 || gMonster[owner].selectedItem == -1)
		return;
	gIAnimset = Anim_Ready(owner, ASET_COMBATREADY);
	if (owner < MAX_PC) {
		slot = gMonster[owner].selectedItem;
		item = pc[owner].inventory[slot].id;
	} else {
		slot = 0;
		item = gMonster[owner].selectedItem;
	}
	ItemName(owner, item, slot, name);
	if (owner < MAX_PC)
		sprintf(message, combatstr[58], MyName(owner), name);
	else
		sprintf(message, combatstr[59], MyName(owner), name);
	gMonster[owner].mode = MODE_GIVE;
	gMonster[owner].nextMode = MODE_GIVE;
	gMonster[owner].action = gMonster[owner].selectedItem;
	gMonster[owner].animation = gIAnimset;
	IntrMonsterAnimSet(owner, gIAnimset, Anim_Ready(owner, ASET_COMBATREADY), -1, -1);
	if (target < MAX_PC) {
		NetMsg_GIVEITEMTOPC(target, item, GIVE_GIFT, &pc[owner].inventory[slot]);
		NetMsg_ZEROINVITEM(owner, slot);
	} else if (gMonster[target].npc) {
		if (!NPCGiveItem(target, owner, slot))
			sprintf(message, combatstr[60], MyName(target), name);
	} else
		sprintf(message, combatstr[61], MyName(target), name);
	CombatMessage(0, message, 1000, COLOR_WHITE);
}

void OpBuySellItem(int owner, int target, int sell, int selected)
{
	int result;
	NPC *npc;

	if (owner < 0 || target == -1 || !gMonster[target].active ||
	    (gMonster[owner].mode != MODE_READY && gMonster[owner].mode != MODE_MOVE) || selected == -1)
		return;
	npc = gMonster[target].npc;
	if (npc == 0)
		return;
	gIAnimset = Anim_Ready(owner, ASET_COMBATREADY);
	if (sell)
		result = NPCSellItem(target, owner, selected);
	else
		result = NPCBuyItem(target, owner, selected);
	if (result) {
		gMonster[owner].mode = MODE_GIVE;
		gMonster[owner].nextMode = MODE_GIVE;
		gMonster[owner].action = gMonster[owner].selectedItem;
		gMonster[owner].animation = gIAnimset;
		IntrMonsterAnimSet(owner, gIAnimset, Anim_Ready(owner, ASET_COMBATREADY), -1, -1);
	}
}

void OpBlock(int owner)
{
	int block, next;

	if (gMonster[owner].mode == MODE_READY ||
	    gMonster[owner].mode == MODE_MOVE) {
		gMonster[owner].mode = MODE_BLOCK;
		gMonster[owner].nextMode = MODE_READY;
		gMonster[owner].animation = Anim_Ready(owner, ASET_COMBATREADY);
		block = Anim_Block(owner, ASET_BLOCKINIT);
		next = gMonster[owner].animation;
		if (!ASetLoaded(gMonster[owner].object, block)) {
			block = gMonster[owner].animation;
			next = -1;
		}
		IntrMonsterAnimSet(owner, block, next, -1, -1);
		NetMsg_PMAN(owner);
	}
	NetMsg_SFX_Ex(armorSfx[Random(9)], SFXKIND_MONSTER, owner, 0);
}

void AttackString(int owner, char *out, char *text)
{
	int i;

	for (i = strlen(text) - 1; i >= 0; i--) {
		if (text[i] == '$') {
			text[i] = 0;
			if (owner < MAX_PC)
				sprintf(out, combatstr[62], text, MyName(owner));
			else
				sprintf(out, combatstr[63], text, LPrefixString(MyName(owner)), MyName(owner));
			if (text[i + 1]) {
				i++;
				strcat(out, " ");
				strcat(out, text + i);
			}
			return;
		}
	}
	strcpy(out, text);
}

void OpBite(int owner, int target)
{
	char message[256], attack[256];
	int sound, slot, hand;

	if (owner < 0 || target == -1 || !gMonster[target].active || owner >= MAX_PC ||
	    (gMonster[owner].mode != MODE_READY && gMonster[owner].mode != MODE_MOVE))
		return;
	gIAnimset = Anim_Ready(owner, ASET_COMBATREADY);
	sound = Random(2) ? SFX_SWING : SFX_SWISH_2;
	hand = EQUIP_ALTERNATE2;
	pc[owner].equipment[hand] = SLOT_BITE;
	slot = pc[owner].equipment[hand];
	ItemName(owner, pc[owner].inventory[slot].id, slot, zStr);
	AttackString(target, attack, zStr);
	gIAnimset = ASET_BITEINIT;
	if (!ASetLoaded(gMonster[owner].object, gIAnimset))
		gIAnimset = ASET_SPELLC;
	if (!ASetLoaded(gMonster[owner].object, gIAnimset))
		gIAnimset = Anim_Ready(owner, ASET_COMBATREADY);
	sprintf(message, combatstr[70], MyName(owner), attack);
	gMonster[owner].mode = MODE_FIGHT;
	gMonster[owner].nextMode = MODE_FIGHT;
	gMonster[owner].action = hand;
	gMonster[owner].animation = gIAnimset;
	IntrMonsterAnimSet(owner, gIAnimset, Anim_Ready(owner, ASET_COMBATREADY), -1, -1);
	ATQAnimEvent(owner, gIAnimset, target, ACTION_FIGHT, -1);
	ATQAnimSfx(owner, gIAnimset, target, sound);
	CombatMessage(0, message, 1000, COLOR_WHITE);
}

void MonsterSetAttackWait(int owner)
{
	int time = FightRampAdjust(owner, MonsterRampTime(owner));

	gMonster[owner].mode = MODE_WAIT;
	gMonster[owner].woundCount = 0;
	if (time < 500)
		time = 500;
	time = time * PHASE_SCALE;
	if (gMonster[owner].timer < time)
		gMonster[owner].timer = time;
	gMonster[owner].nextMode = MODE_WAIT;
	gMonster[owner].action = 0;
	gMonster[owner].animation = Anim_Ready(owner, ASET_COMBATREADY);
	IntrMonsterAnimSet(owner, Anim_Ready(owner, ASET_COMBATREADY), -1, -1, -1);
}

int CheckGag(int owner, int format)
{
	char msg[256];

	if (gMonster[owner].affliction[AFFLICT_ILL] && Random(20) > gMonster[owner].ability[ABILITY_WILL]) {
		MonsterSetAttackWait(owner);
		sprintf(msg, combatstr[format], MyName(owner), combatstr[203]);
		CombatMessage(0, msg, 1000, COLOR_WHITE);
		return 1;
	}
	if (gMonster[owner].affliction[AFFLICT_CURSED] && Random(24) > gMonster[owner].ability[ABILITY_WILL]) {
		MonsterSetAttackWait(owner);
		sprintf(msg, combatstr[format], MyName(owner), combatstr[204]);
		CombatMessage(0, msg, 1000, COLOR_WHITE);
		return 1;
	}
	return 0;
}

void OpFight(int owner, int target)
{
	int ammo, quiver, hand;
	char action[256];
	int thrown;
	char message[256];
	int weapon, penetration, slot, regrowItem, vocal, hitBonus, sound, style, projectile;
	Dice damage;
	int lastProjectile, enchantLevel, secondHand, frameOffset, bow, skill;

	secondHand = 0;
	if (gMonster[owner].attackFlags & ATTACKF_2NDWEAPON) {
		secondHand = 1;
		gMonster[owner].attackFlags &= ~ATTACKF_2NDWEAPON;
	}
	if (owner < 0 || target == -1 || !gMonster[target].active ||
	    (gMonster[owner].mode != MODE_READY && gMonster[owner].mode != MODE_MOVE))
		return;
	gIAnimset = Anim_Ready(owner, ASET_COMBATREADY);
	sound = Random(2) ? SFX_SWING : SFX_SWISH_2;
	vocal = Random(2);
	if (CheckGag(owner, 199))
		return;
	lastProjectile = 0;
	skill = 0;
	if (owner < MAX_PC) {
		hand = EQUIP_PRIMARY;
		skill = SkillLevel(&pc[owner], SKILL_KUNGFU);
		if (skill > 0 && pc[owner].equipment[EQUIP_PRIMARY] == SLOT_PUNCH && pc[owner].equipment[EQUIP_SECONDARY] == SLOT_KICK) {
			if (Random(2))
				hand = EQUIP_SECONDARY;
		} else if (secondHand) {
			if (EvaluateWeaponInSlot(owner, target, pc[owner].equipment[EQUIP_SECONDARY])) {
				MonsterSetAttackWait(owner);
				return;
			}
			if (Item[pc[owner].inventory[pc[owner].equipment[EQUIP_SECONDARY]].id].subtype != WEAPONTYPE_HAND) {
				MonsterSetAttackWait(owner);
				return;
			}
			hand = EQUIP_SECONDARY;
		} else
			EquipWeaponInRange(owner, target);
		slot = pc[owner].equipment[hand];
		weapon = pc[owner].inventory[slot].id;
		quiver = pc[owner].quiver;
		ammo = 0;
		if (quiver != -1)
			ammo = pc[owner].inventory[quiver].id;
		if (Item[weapon].subtype == WEAPONTYPE_THROWING) {
			if (Item[weapon].flags & ITEM_STACK) {
				if (pc[owner].inventory[slot].quantity <= 1)
					lastProjectile = 1;
			} else
				lastProjectile = 1;
		} else if (Item[weapon].subtype == WEAPONTYPE_RANGE) {
			if (!ammo) {
				sprintf(message, combatstr[64], MyName(owner));
				CombatMessage(0, message, 1000, COLOR_WHITE);
				return;
			}
			if (Item[ammo].flags & ITEM_STACK) {
				if (pc[owner].inventory[quiver].quantity <= 1)
					lastProjectile = 1;
			} else
				lastProjectile = 1;
		}
	} else {
		if (gMonster[owner].definition)
			skill = gMonster[owner].definition->weaponSkill;
		hand = EQUIP_PRIMARY;
		if (gMonster[owner].equipment[EQUIP_SECONDARY] != -1 && !Random(3) &&
		    !MONEvaluateWeaponInSlot(owner, target, gMonster[owner].equipment[EQUIP_SECONDARY]))
			hand = EQUIP_SECONDARY;
		if (hand == EQUIP_PRIMARY)
			MONEquipWeaponInRange(owner, target);
		slot = 0;
		quiver = 0;
		weapon = gMonster[owner].equipment[hand];
		ammo = gMonster[owner].quiver;
		if (Item[weapon].subtype == WEAPONTYPE_THROWING) {
			if (!(Item[weapon].flags & ITEM_STACK) && !(Item[weapon].attackKind & WEAPON_BOMB))
				lastProjectile = 1;
		} else if (Item[weapon].subtype == WEAPONTYPE_RANGE) {
			if (ammo == -1 || !ammo)
				return;
			if (!(Item[ammo].flags & ITEM_STACK))
				lastProjectile = 1;
		}
	}
	projectile = 0;
	thrown = 0;
	regrowItem = 0;
	bow = 0;
	switch (Item[weapon].subtype) {
	case WEAPONTYPE_HAND:
		if (Item[weapon].attackKind & WEAPON_BITE) {
			ItemName(owner, weapon, slot, zStr);
			AttackString(target, action, zStr);
			vocal = 1;
			gIAnimset = ASET_BITEINIT;
		} else if (Item[weapon].attackKind & WEAPON_CLAW) {
			ItemName(owner, weapon, slot, zStr);
			AttackString(target, action, zStr);
			vocal = 1;
			gIAnimset = ASET_CLAW + ASetRandom(owner, ASET_CLAW, 2);
		} else if (Item[weapon].attackKind & WEAPON_PUNCH) {
			ItemName(owner, weapon, slot, zStr);
			AttackString(target, action, zStr);
			vocal = 1;
			if (skill > 3 && Random(2)) {
				gIAnimset = ASET_PUNCHDOUBLE;
				if (!ASetLoaded(gMonster[owner].object, gIAnimset))
					gIAnimset = ASET_PUNCH;
			} else {
				gIAnimset = ASET_PUNCH;
				if (!ASetLoaded(gMonster[owner].object, gIAnimset))
					gIAnimset = ASET_PUNCHDOUBLE;
			}
			if (!ASetLoaded(gMonster[owner].object, gIAnimset)) {
				if (Item[weapon].attackKind & WEAPON_THRUST)
					gIAnimset = ASET_POLESTAB + ASetRandom(owner, ASET_POLESTAB, 4);
				else
					gIAnimset = ASET_SWORDSWING + ASetRandom(owner, ASET_SWORDSWING, 3);
			}
		} else if (Item[weapon].attackKind & WEAPON_KICK) {
			ItemName(owner, weapon, slot, zStr);
			AttackString(target, action, zStr);
			vocal = 1;
			if (skill > 6 && Random(2)) {
				gIAnimset = ASET_KICKFLY;
				if (!ASetLoaded(gMonster[owner].object, gIAnimset))
					gIAnimset = ASET_KICK;
			} else {
				gIAnimset = ASET_KICK;
				if (!ASetLoaded(gMonster[owner].object, gIAnimset))
					gIAnimset = ASET_KICKFLY;
			}
		} else {
			ItemName(owner, weapon, slot, zStr);
			if (Item[weapon].attackKind & WEAPON_THRUST) {
				style = ASetRandom(owner, ASET_POLESTAB, 4);
				gIAnimset = ASET_POLESTAB + style;
				if (!ASetLoaded(gMonster[owner].object, gIAnimset)) {
					style = ASetRandom(owner, ASET_SWORDSWING, 3);
					gIAnimset = ASET_SWORDSWING + style;
					sprintf(action, combatstr[65], weapatkstr[style], zStr);
				} else {
					if (style != 1)
						style = 2;
					sprintf(action, combatstr[66], weapatkstr[style], zStr);
				}
			} else {
				style = 0;
				if (Item[weapon].flags & ITEM_2NDHAND) {
					gIAnimset = ASET_SWLFTSWING;
					if (!ASetLoaded(gMonster[owner].object, gIAnimset)) {
						style = ASetRandom(owner, ASET_SWORDSWING, 3);
						gIAnimset = ASET_SWORDSWING + style;
					}
				} else {
					style = ASetRandom(owner, ASET_SWORDSWING, 3);
					gIAnimset = ASET_SWORDSWING + style;
				}
				sprintf(action, combatstr[67], weapatkstr[style], zStr);
			}
			if (!secondHand && OKHasTrait(owner, TRAIT_GIANTSTRIKE) && Random(100) < 25) {
				gMonster[owner].attackFlags |= ATTACKF_GIANTSTRIKE;
				sprintf(action, combatstr[161], zStr);
			}
		}
		gIAnimset = Anim_SwordSwing(owner, gIAnimset);
		break;
	case WEAPONTYPE_THROWING:
		sound = SFX_KNIFE_THROW;
		vocal = 0;
		ItemName(owner, weapon, slot, zStr);
		style = Random(2);
		sprintf(action, combatstr[68], weapatkstr[3 + style], zStr);
		gIAnimset = Anim_Throw(owner, ASET_THROW);
		projectile = weapon;
		thrown = 1;
		if (!lastProjectile)
			regrowItem = weapon;
		break;
	case WEAPONTYPE_RANGE:
		ItemName(owner, ammo, quiver, zStr);
		style = Random(2);
		bow = 1;
		sprintf(action, combatstr[69], weapatkstr[5 + style], zStr);
		vocal = 0;
		gIAnimset = Anim_LBow(owner, ASET_LONGBOW);
		if (!ASetLoaded(gMonster[owner].object, gIAnimset))
			gIAnimset = Anim_Ready(owner, ASET_COMBATREADY);
		if (owner < MAX_PC)
			frameOffset = 8;
		else if (gMonster[owner].definition)
			frameOffset = gMonster[owner].definition->missileFrameOffset;
		else
			frameOffset = 0;
		ATQAnimKev(owner, gIAnimset, frameOffset, target, ACTION_ATTACH, ammo, ATTACH_SWORD_L, SFX_DRAWBOW);
		sound = SFX_FIREBOW;
		thrown = 0;
		regrowItem = 0;
		projectile = ammo;
		break;
	}
	if (!ASetLoaded(gMonster[owner].object, gIAnimset))
		gIAnimset = Anim_Ready(owner, ASET_COMBATREADY);
	sprintf(message, combatstr[70], MyName(owner), action);
	gMonster[owner].action = hand;
	gMonster[owner].mode = MODE_FIGHT;
	gMonster[owner].nextMode = MODE_FIGHT;
	gMonster[owner].animation = gIAnimset;
	IntrMonsterAnimSet(owner, gIAnimset, Anim_Ready(owner, ASET_COMBATREADY), -1, -1);
	if (projectile) {
		damage = bow ? WEAPON_FIELD(owner, ammo, quiver, damage) : WEAPON_FIELD(owner, weapon, slot, damage);
		penetration = bow ? WEAPON_FIELD(owner, ammo, quiver, penetration) : WEAPON_FIELD(owner, weapon, slot, penetration);
		hitBonus = WEAPON_FIELD(owner, weapon, slot, hitBonus);
		if (bow)
			hitBonus += WEAPON_FIELD(owner, ammo, quiver, hitBonus);
		enchantLevel = WEAPON_FIELD(owner, weapon, slot, enchantLevel);
		if (bow)
			enchantLevel += WEAPON_FIELD(owner, ammo, quiver, enchantLevel);
		ATQAnimMsl(owner, gIAnimset, target, thrown, projectile, 4096.0f, 1, regrowItem,
			weapon, bow ? ammo : weapon, bow ? quiver : slot, penetration, hitBonus, enchantLevel, damage);
	} else {
		if (vocal)
			PlayMonSound(owner, MONSND_FIGHT);
		ATQAnimEvent(owner, gIAnimset, target, ACTION_FIGHT, secondHand);
	}
	ATQAnimSfx(owner, gIAnimset, target, sound);
	CombatMessage(0, message, 1000, COLOR_WHITE);
}

void PoisonMonster(int victim, int source, int strength, int interval, char *message)
{
	int scale, previousInterval, damage, original;

	scale = ResistValue(victim, RESIST_POISON, 100, source);
	if (!scale)
		return;
	while (strength > 1 && scale <= 50) {
		strength /= 2;
		scale *= 2;
	}
	original = interval;
	while (scale < 100) {
		scale *= 2;
		interval += original;
	}
	damage = gMonster[victim].affliction[AFFLICT_POISONED];
	previousInterval = gMonster[victim].affliction[AFFLICT_POISONINTERVAL] / 1000;
	if (previousInterval < 1)
		previousInterval = interval;
	if (damage < strength)
		damage = strength + damage / 3;
	else
		damage += strength / 3;
	if (damage < 1)
		damage = 1;
	if (previousInterval > interval)
		previousInterval = interval;
	SetAffli(victim, AFFLICT_POISONED, damage);
	SetAffli(victim, AFFLICT_POISONINTERVAL, 1000 * previousInterval);
	SetAffli(victim, AFFLICT_POISONTIMER, 0);
	sprintf(message, combatstr[71], MyName(victim));
}

void SpecialAttacks(int victim, int attacker, int item, char *message, int missile)
{
	long i;
	int stunDuration, amount, effectValue, duration;
	char text[256], result[256];
	int fearChance, stunChance, fearDuration, slayChance, messageIndex;

	if (MonsterInvulnerable(victim, RESIST_MAGIC) || gMonster[victim].status >= STATUS_STONE)
		return;
	gNoMerlinFlag = 1;
	slayChance = 0;
	stunChance = 0;
	stunDuration = 0;
	fearChance = 0;
	fearDuration = 0;
	messageIndex = 0;
	for (i = 0; i < MAX_ITEMEFFECT; i++) {
		if (Item[item].effects[i].kind && Random(100) < Item[item].effects[i].chance) {
			text[0] = 0;
			switch (Item[item].effects[i].kind) {
			case SATK_NONE:
			case SATK_INSANE:
			case SATK_SILENCE:
			case SATK_BREAK:
			case SATK_DESTROY:
				break;
			case SATK_SLEEP:
				effectValue = (Random(Item[item].effects[i].roll) + Item[item].effects[i].bonus) * 1000;
				amount = ResistValue(victim, RESIST_MIND, effectValue, attacker);
				if (amount > 0) {
					SetAffliAcc(victim, AFFLICT_ASLEEP, amount);
					sprintf(text, combatstr[72], MyName(victim));
					MonsterDisable(victim, amount);
				}
				break;
			case SATK_STUN:
			case SATK_KNOCKOUT:
			case SATK_PARALYZE:
				messageIndex = Item[item].effects[i].kind == SATK_STUN ? 208 :
				    Item[item].effects[i].kind == SATK_KNOCKOUT ? 209 : 73;
				stunChance = 100;
				stunDuration = (Random(Item[item].effects[i].roll) + Item[item].effects[i].bonus) * 1000;
				break;
			case SATK_FEAR:
				effectValue = (Random(Item[item].effects[i].roll) + Item[item].effects[i].bonus) * 1000;
				fearDuration = effectValue;
				fearChance = 100;
				break;
			case SATK_BLIND:
				effectValue = (Random(Item[item].effects[i].roll) + Item[item].effects[i].bonus) * 1000;
				amount = ResistValue(victim, RESIST_LIGHT, effectValue, attacker);
				if (amount > 0) {
					SetAffliAcc(victim, AFFLICT_BLIND, amount);
					sprintf(text, combatstr[24], MyName(victim));
				}
				break;
			case SATK_POISON:
				PoisonMonster(victim, attacker, Item[item].effects[i].roll, Item[item].effects[i].bonus, text);
				break;
			case SATK_STONE:
				StoneMonster(victim, attacker, 0, text);
				break;
			case SATK_DEATHSTRIKE:
				slayChance = 100;
				break;
			case SATK_DISEASE:
				if (Item[item].effects[i].roll > gMonster[victim].affliction[AFFLICT_DISEASED]) {
					SetAffli(victim, AFFLICT_DISEASED, Item[item].effects[i].roll);
				}
				sprintf(text, combatstr[210], MyName(victim));
				break;
			case SATK_DRAIN:
				effectValue = Item[item].effects[i].roll;
				ManaDrain(victim, effectValue);
				sprintf(text, combatstr[219], MyName(victim));
				break;
			}
			if (text[0]) {
				NetMsg_PMAN(victim);
				CombatMessage(0, message, 1000, COLOR_WHITE);
				strcpy(message, text);
			}
		}
	}
	if (!missile && OKHasTrait(attacker, TRAIT_WARCRY)) {
		duration = (Random(5) + 5) * 1000;
		fearChance += 15;
		if (duration > fearDuration)
			fearDuration = duration;
	}
	if (Random(100) < fearChance) {
		amount = ResistValue(victim, RESIST_MIND, fearDuration, attacker);
		if (amount > 0) {
			SetAffliAcc(victim, AFFLICT_AFRAID, amount);
			sprintf(text, combatstr[74], MyName(victim));
			NetMsg_PMAN(victim);
			CombatMessage(0, message, 1000, COLOR_WHITE);
			strcpy(message, text);
		}
	}
	if (!missile && OKHasTrait(attacker, TRAIT_STUNNINGBLOW)) {
		if (!messageIndex || Random(100) < 15)
			messageIndex = 208;
		stunChance += 15;
		duration = (Random(10) + 5) * 1000;
		if (duration > stunDuration) {
			stunDuration = duration;
			messageIndex = 208;
		}
	}
	if (Random(100) < stunChance) {
		amount = ResistValue(victim, RESIST_PARALYSIS, stunDuration, attacker);
		if (amount > 0) {
			SetAffliAcc(victim, AFFLICT_PARALYZED, amount);
			sprintf(text, combatstr[messageIndex], MyName(victim));
			MonsterDisable(victim, amount);
			NetMsg_PMAN(victim);
			CombatMessage(0, message, 1000, COLOR_WHITE);
			strcpy(message, text);
		}
	}
	if (!missile) {
		if (attacker < MAX_PC) {
			slayChance += SkillLevel(&pc[attacker], SKILL_DEATHSTRIKE);
			if (slayChance)
				slayChance += 4;
		}
		if (OKHasTrait(attacker, TRAIT_LETHALFIST))
			slayChance += 10;
	}
	if (Random(100) < slayChance) {
		SlayMonster(victim, attacker, 0, text, result);
		if (text[0]) {
			CombatMessage(0, message, 1000, COLOR_WHITE);
			CombatMessage(0, text, 1000, COLOR_WHITE);
			strcpy(message, result);
			NetMsg_PMAN(victim);
		}
	}
	gNoMerlinFlag = 0;
}

void ArmorDamage(int owner, int damage, int shield, char *message)
{
	int count, value, i, toughness, slots[24], slot, item, wear;

	message[0] = 0;
	if (damage <= 0 || owner >= MAX_PC)
		return;
	if (shield) {
		if (!gMonster[owner].shield)
			return;
		count = 0;
		for (i = 0; i < SLOT_PUNCH && !count; i++) {
			item = pc[owner].inventory[i].id;
			if (item && Item[item].type == ITEMTYPE_SHIELD &&
			    (pc[owner].inventory[i].flags & INV_EQUIPPED))
				slots[count++] = i;
		}
	} else {
		count = 0;
		for (i = 0; i < SLOT_PUNCH; i++) {
			item = pc[owner].inventory[i].id;
			if (item && Item[item].type == ITEMTYPE_ARMOR &&
			    (pc[owner].inventory[i].flags & INV_EQUIPPED))
				slots[count++] = i;
		}
	}
	if (!count)
		return;
	value = Random(count);
	slot = slots[value];
	item = pc[owner].inventory[slot].id;
	value = Item[item].condition.count *
	        Item[item].condition.sides + Item[item].condition.bonus;
	if (value <= 0)
		return;
	toughness = WEAPON_FIELD(owner, item, slot, toughness);
	if (Random(400) < 300 + toughness)
		return;
	wear = Random(damage / 3 + 2) * (100 - toughness) / 100;
	i = pc[owner].inventory[slot].condition - wear;
	if (i > value / 2)
		pc[owner].inventory[slot].condition -= wear;
	else {
		NetMsg_ZEROINVITEM(owner, slot);
		ItemName(owner, item, slot, zStr);
		sprintf(message, combatstr[75], MyName(owner), zStr);
	}
}

void OutputRDMsg(void)
{
	if (*RDMsg0) {
		CombatMessage(0, RDMsg0, 1000, COLOR_WHITE);
		if (*RDMsg1)
			CombatMessage(0, RDMsg1, 1000, COLOR_WHITE);
	}
	*RDMsg0 = 0;
	*RDMsg1 = 0;
}

int NaturalLeader(int owner)
{
	int i, member;
	vec4_t delta;

	if (owner < 0 || owner >= MAX_PC || OKHasTrait(owner, TRAIT_NATURALLEADER))
		return 0;
	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (member != owner && OKHasTrait(member, TRAIT_NATURALLEADER)) {
			DeltaVec(delta, gMonster[owner].object->collBase,
			    gMonster[member].object->collBase);
			if (delta[3] < 6144.0)
				return 1;
		}
	}
	return 0;
}

void OutputFightMsg(char *message, const char *last, const char *first, const char *second)
{
	if (*first) {
		CombatMessage(0, message, 1000, COLOR_WHITE);
		strcpy(message, first);
	}
	if (*second) {
		CombatMessage(0, message, 1000, COLOR_WHITE);
		strcpy(message, second);
	}
	if (*last) {
		CombatMessage(0, message, 1000, COLOR_WHITE);
		strcpy(message, last);
	}
}

int ExecFight(int attacker, int victim, int secondHand, char *message)
{
	int vampire, quiver, undead, hand, weapon, slot, resistance;
	int rangeMode, ammo, neededLevel, sound, ranged, style, enchantLevel, skill;
	int penalty, strength, maximum, posture, score, i, toughness, shield;
	int damage, wear, armor, dodge, roll, penetration, critical, offhand;
	vec4_t delta;
	char extra[256], breakText[256], armorText[256];

	if (attacker < 0 || victim == -1)
		return 0;
	if (!gMonster[victim].active)
		return 0;
	if (attacker >= 0)
		gMonster[attacker].woundCount = 0;
	if (attacker >= 0 && attacker < MAX_PC && victim >= MAX_PC && gMonster[victim].npcId &&
	    !gMonster[victim].status) {
		gMonster[victim].npc->enemy = attacker;
		Monster_SetTarget(victim, attacker, 1);
		SetNPCAct(gMonster[victim].npc, attacker, ACT_ATTACK, 0);
	}
	vampire = undead = 0;
	hand = gMonster[attacker].action;
	if (gMonster[attacker].nextMode != MODE_FIGHT)
		hand = EQUIP_PRIMARY;
	if (hand < EQUIP_PRIMARY || hand > EQUIP_ALTERNATE2)
		hand = EQUIP_PRIMARY;
	resistance = -1;
	if (attacker < MAX_PC) {
		slot = pc[attacker].equipment[hand];
		quiver = pc[attacker].quiver;
		weapon = pc[attacker].inventory[slot].id;
		ammo = pc[attacker].inventory[quiver].id;
		if (pc[attacker].inventory[slot].flags & INV_BLACKFIRE)
			resistance = RESIST_MAVIN;
		if (pc[attacker].inventory[slot].id == ITEMID_MAVINSWORD && gMonster[victim].npcId == NPC_GEZERREDRA1)
			resistance = RESIST_MAVIN;
	} else {
		weapon = gMonster[attacker].equipment[hand];
		ammo = gMonster[attacker].quiver;
		slot = quiver = 0;
	}
	sound = hitASfx[Random(10)];
	neededLevel = 0;
	if (victim >= MAX_PC && gMonster[victim].definition) {
		if (gMonster[victim].definition->type == MONTYPE_SLIME ||
		    gMonster[victim].definition->type == MONTYPE_PLANT)
			sound = hitSSfx[Random(3)];
		if (gMonster[victim].definition->type == MONTYPE_UNDEAD ||
		    gMonster[victim].definition->type == MONTYPE_SHADOW) {
			sound = hitGSfx[Random(3)];
			undead = 1;
		}
		neededLevel = gMonster[victim].definition->enchantLevel;
	}
	ranged = 0;
	style = 0;
	skill = 0;
	rangeMode = 0;
	switch (Item[weapon].subtype) {
	case WEAPONTYPE_HAND:
		if ((Item[weapon].attackKind & WEAPON_CLAW) || (Item[weapon].attackKind & WEAPON_PUNCH) ||
		    (Item[weapon].attackKind & WEAPON_KICK))
			sound = hitPSfx[Random(3)];
		if ((Item[weapon].attackKind & WEAPON_PUNCH) || (Item[weapon].attackKind & WEAPON_KICK)) {
			if (attacker < MAX_PC)
				skill = SkillLevel(&pc[attacker], SKILL_KUNGFU);
			else if (gMonster[attacker].definition)
				skill = gMonster[attacker].definition->weaponSkill;
			else
				skill = 0;
		}
		if (Item[weapon].attackKind & WEAPON_VAMPIRE) {
			vampire = 1;
			if (attacker < MAX_PC)
				skill += ClassExpLevel(&pc[attacker], ROLE_WARRIOR) / 3;
			else if (gMonster[attacker].definition)
				skill += gMonster[attacker].definition->hp.count / 3;
		}
		style = Random(2);
		break;
	case WEAPONTYPE_THROWING:
		style = 1 + Random(2);
		sound = SFX_ARROWHIT;
		break;
	case WEAPONTYPE_RANGE:
		ranged = 1;
		style = 1 + Random(2);
		sound = SFX_ARROWHIT;
		rangeMode = 3;
		break;
	}
	penalty = 0;
	DeltaVec(delta, gMonster[attacker].object->collBase, gMonster[victim].object->collBase);
	if (!CombatWeaponRange(attacker, victim, weapon)) {
		if (!rangeMode) {
			sprintf(message, combatstr[76], MyName(attacker));
			return 1;
		}
		penalty = (delta[3] - Item[weapon].range) / 2048.0f;
		if (penalty < 0)
			penalty = 0;
	}
	if (gMonster[victim].status == STATUS_INANIMATE || gMonster[victim].status == STATUS_STONE ||
	    MonsterInvulnerable(victim, resistance)) {
		if (gMonster[victim].npcId == NPC_KOLTHEHERETIC2)
			sprintf(message, combatstr[85], MyName(victim), 112 + Random(32));
		else
			sprintf(message, combatstr[77], MyName(victim), parrystr[1 + Random(2)]);
		NetMsg_SFX_Ex(armorSfx[Random(9)], SFXKIND_MONSTER, victim, 0);
		return 1;
	}
	if (gMonster[victim].currentHP <= 0) {
		sprintf(message, combatstr[78], MyName(victim));
		NetMsg_SFX_Ex(SFX_STAB, SFXKIND_MONSTER, victim, 0);
		return 1;
	}
	if (delta[3] < Item[weapon].minRange && rangeMode) {
		sprintf(message, combatstr[79], MyName(attacker));
		return 1;
	}
	score = gMonster[attacker].attack + WEAPON_FIELD(attacker, weapon, slot, hitBonus);
	if (ranged)
		score += WEAPON_FIELD(attacker, ammo, quiver, hitBonus);
	if (neededLevel) {
		enchantLevel = WEAPON_FIELD(attacker, weapon, slot, enchantLevel);
		if (ranged)
			enchantLevel += WEAPON_FIELD(attacker, ammo, quiver, enchantLevel);
		if (enchantLevel <= 0) {
			if (gMonster[attacker].hitMod > 0)
				score -= neededLevel * 3;
			else
				score -= neededLevel * 5;
		} else if (neededLevel > enchantLevel) {
			if (gMonster[attacker].hitMod <= 0)
				score -= 2;
		} else if (neededLevel < enchantLevel) {
			if (gMonster[attacker].hitMod >= 0)
				score += 2;
		}
	}
	if (skill)
		score += skill;
	else if (Item[weapon].skill > 0 && attacker < MAX_PC)
		score += SkillLevel(&pc[attacker], Item[weapon].skill);
	strength = 0;
	if (attacker < MAX_PC && Item[weapon].minStrength) {
		strength = gMonster[attacker].ability[ABILITY_STRENGTH] - Item[weapon].minStrength;
		if (strength > 0) {
			if (Item[weapon].minStrength > 11)
				strength /= 4;
			else
				strength = 0;
		}
		score += strength;
	}
	score += gMonster[attacker].hitMod;
	score += NaturalLeader(attacker);
	if (gMonster[attacker].flags & MONF_INVISIBLE)
		score += 6;
	else if (gMonster[attacker].flags & MONF_HIDDEN)
		score += 3;
	score -= penalty;
	if (gMonster[attacker].affliction[AFFLICT_BLIND])
		score -= 10;
	else if (gMonster[attacker].affliction[AFFLICT_AFRAID])
		score -= 2;
	else if (gMonster[attacker].enchantFlags & ENCHANTF_BERSERK)
		score += 2;
	if (attacker < MAX_PC)
		score -= EncumberClass(&pc[attacker]);
	posture = 1;
	if (gMonster[victim].affliction[AFFLICT_ASLEEP] || gMonster[victim].affliction[AFFLICT_PARALYZED] ||
	    gMonster[victim].status) {
		score += 10;
		posture = 0;
	} else if (gMonster[victim].affliction[AFFLICT_BLIND]) {
		score += 8;
		posture = -1;
	} else if (gMonster[victim].affliction[AFFLICT_AFRAID]) {
		score += 4;
		posture = -1;
	} else if (gMonster[victim].enchantFlags & ENCHANTF_BERSERK) {
		score += 6;
		posture = -1;
	}
	if (gMonster[victim].flags & MONF_INVISIBLE)
		score -= 6;
	else if (gMonster[victim].flags & MONF_HIDDEN)
		score -= 3;
	if (secondHand == 1 && attacker < MAX_PC) {
		i = SkillLevel(&pc[attacker], SKILL_2NDWEAPON) / 2;
		score -= 4;
		if (i > 4)
			i = 4;
		score += i;
	}
	armor = gMonster[victim].armor;
	armor += gMonster[victim].armorMod;
	shield = gMonster[victim].shield;
	dodge = 0;
	if (posture) {
		dodge = gMonster[victim].parry;
		if (posture > 0 || gMonster[victim].dodgeMod <= 0)
			dodge += gMonster[victim].dodgeMod;
		else
			dodge += gMonster[victim].dodgeMod / 2;
		if (OKHasTrait(victim, TRAIT_DODGE)) {
			if (posture > 0)
				dodge += 4;
			else
				dodge += 2;
		}
	}
	if (victim < MAX_PC)
		dodge -= 2 * EncumberClass(&pc[victim]);
	if (OKHasTrait(attacker, TRAIT_NOBLECAUSE) && undead)
		score += 3;
	if (OKHasTrait(attacker, TRAIT_ANCESTRALGUIDE))
		score += 2;
	if (attacker < MAX_PC)
		score += Random(SkillLevel(&pc[attacker], SKILL_GALLANTRY));
	if (victim < MAX_PC)
		score -= Random(SkillLevel(&pc[victim], SKILL_LEADERSHIP));
	roll = Random(20);
	if (victim >= MAX_PC && gMonster[victim].npcId == NPC_KOLTHEHERETIC2)
		roll = 0;
	if (roll && (roll == 19 || roll >= score - dodge)) {
		sprintf(message, combatstr[80], MyName(attacker));
		return 1;
	}
	damage = DiceRoll(ranged ? WEAPON_FIELD(attacker, ammo, quiver, damage)
	                         : WEAPON_FIELD(attacker, weapon, slot, damage));
	if (!vampire) {
		if (strength) {
			if (strength > 0)
				damage += strength;
			else {
				strength = abs(strength) / 2;
				if (strength > damage / 2)
					strength = damage / 2;
				damage -= strength;
			}
		}
		if (gMonster[attacker].damageMod > 0)
			damage += Random(gMonster[attacker].damageMod) + 1;
		else if (gMonster[attacker].damageMod < 0)
			damage -= Random(abs(gMonster[attacker].damageMod)) + 1;
	}
	extra[0] = 0;
	breakText[0] = 0;
	armorText[0] = 0;
	if (!vampire && attacker < MAX_PC) {
		maximum = Item[weapon].condition.count * Item[weapon].condition.sides +
		          Item[weapon].condition.bonus;
		if (maximum > 0) {
			i = pc[attacker].inventory[slot].condition * damage / maximum;
			damage -= (damage - i) / 2;
			toughness = WEAPON_FIELD(attacker, weapon, slot, toughness);
			if (Random(400) >= 300 + toughness) {
				wear = Random(armor / 3 + 2) * (100 - toughness) / 100;
				i = pc[attacker].inventory[slot].condition - wear;
				if (i > maximum / 2)
					pc[attacker].inventory[slot].condition -= wear;
				else {
					NetMsg_ZEROINVITEM(attacker, slot);
					ItemName(attacker, weapon, slot, zStr);
					sprintf(breakText, combatstr[81], MyName(attacker), zStr);
				}
			}
		}
	}
	penetration = ranged ? WEAPON_FIELD(attacker, ammo, quiver, penetration)
	                : WEAPON_FIELD(attacker, weapon, slot, penetration);
	penetration += skill;
	if (roll && (roll == 19 || roll >= score + penetration - armor - shield)) {
		if (shield > 0 && roll < score + penetration - armor) {
			if (!vampire)
				ArmorDamage(victim, damage, 1, armorText);
			sprintf(message, combatstr[82], MyName(victim), shieldstr[style]);
		} else {
			if (!vampire)
				ArmorDamage(victim, damage, 0, armorText);
			sprintf(message, combatstr[83], MyName(victim), parrystr[style]);
		}
		OutputFightMsg(message, breakText, armorText, extra);
		OpBlock(victim);
		return 1;
	}
	if (!vampire)
		ArmorDamage(victim, damage, 0, armorText);
	if (skill) {
		damage += DamageDice(2, skill, 0);
		SkillPlusTest(attacker, SKILL_KUNGFU, 1 + Random(2), victim);
	} else if (Item[weapon].skill)
		SkillPlusTest(attacker, Item[weapon].skill, 1 + Random(2), victim);
	if (secondHand == 1)
		SkillPlusTest(attacker, SKILL_2NDWEAPON, 1 + Random(2), victim);
	if (!vampire) {
		if (OKHasTrait(attacker, TRAIT_ARMOFARGUS))
			damage += Random(5) + 4;
		if (OKHasTrait(attacker, TRAIT_IRONMIGHT))
			damage += damage / 10 + 1;
		if (OKHasTrait(attacker, TRAIT_BERSERK))
			damage += damage / 4;
		if (OKHasTrait(attacker, TRAIT_NOBLECAUSE) && undead)
			damage += damage / 5 + 1;
		if (attacker < MAX_PC)
			damage += Random(SkillLevel(&pc[attacker], SKILL_GALLANTRY) / 2);
		if (victim < MAX_PC)
			damage -= Random(SkillLevel(&pc[victim], SKILL_LEADERSHIP) / 2);
		if (OKHasTrait(victim, TRAIT_BERSERK))
			damage += damage / 4 + 1;
		if (HasTrait(victim, TRAIT_OATHOFSCROLLS))
			damage += damage / 5 + Random(2);
		if (HasTrait(victim, TRAIT_GUARDIANWARD))
			damage -= damage / 5 + Random(2);
		if (HasTrait(victim, TRAIT_OATHOFSWORDS))
			damage -= damage / 5 + Random(2);
		critical = 0;
		if (OKHasTrait(attacker, TRAIT_FURY) && Random(100) < 10)
			critical = 1;
		if (OKHasTrait(victim, TRAIT_FURY) && Random(100) < 10)
			critical = 1;
		if (gMonster[attacker].attackFlags & ATTACKF_GIANTSTRIKE)
			critical = 1;
		if (gMonster[attacker].enchantFlags & ENCHANTF_BERSERK)
			critical = 1;
		if (((gMonster[attacker].flags & MONF_INVISIBLE) || (gMonster[attacker].flags & MONF_HIDDEN)) &&
		    OKHasTrait(attacker, TRAIT_BACKSTAB))
			critical++;
		if (critical > 3)
			critical = 3;
		if (gMonster[victim].enchantFlags & ENCHANTF_BERSERK)
			critical++;
		if (critical)
			damage *= critical + 1;
	}
	if (damage <= 0) {
		sprintf(message, combatstr[84], MyName(victim));
		OutputFightMsg(message, breakText, armorText, extra);
		return 1;
	}
	if (gMonster[attacker].flags & MONF_HIDDEN)
		RevealFromShadow(attacker, victim);
	if (gMonster[victim].flags & MONF_HIDDEN)
		RevealFromShadow(victim, attacker);
	gVampireDrainFlag = 0;
	if (vampire)
		gVampireDrainFlag = 1;
	if (DamageMonster(victim, damage, attacker, extra, sound, resistance))
		sprintf(message, combatstr[85], MyName(victim), damage);
	else
		sprintf(message, combatstr[86], MyName(victim));
	gVampireDrainFlag = 0;
	SpecialAttacks(victim, attacker, weapon, message, 0);
	OutputFightMsg(message, breakText, armorText, extra);
	if (Item[weapon].usable == USABLE_NPC && gMonster[victim].npcId &&
	    gMonster[victim].npc)
		SetNPCAct(gMonster[victim].npc, attacker, ACT_USE, weapon);
	if (!secondHand && attacker < MAX_PC && gMonster[victim].status < STATUS_DEAD &&
	    Item[weapon].subtype == WEAPONTYPE_HAND && pc[attacker].equipment[EQUIP_SECONDARY] != -1) {
		offhand = pc[attacker].inventory[pc[attacker].equipment[EQUIP_SECONDARY]].id;
		if (offhand > 0 && Item[offhand].type == ITEMTYPE_WEAPON &&
		    Item[offhand].subtype == WEAPONTYPE_HAND) {
			i = SkillLevel(&pc[attacker], SKILL_2NDWEAPON) + skill;
			if (Random(12) < i) {
				gMonster[attacker].attackFlags |= ATTACKF_2NDWEAPON;
				if (PCActionQ[attacker].action == -1) {
					PCActionQ[attacker].action = ACTION_FIGHT;
					PCActionQ[attacker].target = victim;
					PCActionQ[attacker].value = 0;
					PCActionQ[attacker].option = 0;
				}
			}
		}
	}
	return 1;
}

int ExecMissileBomb(int item, int source, int target, const vec3_t impact, mat3_t matrix)
{
	vec3_t offset;
	int spell;

	if (Item[item].attackKind & WEAPON_BOMB) {
		spell = ItemSpell(Item[item].spell);
		VectorCopy(matrix[2], offset);
		VectorInverse(offset);
		VectorScale(offset, 512.0f, offset);
		VectorAdd(offset, impact, offset);
		switch (Item[item].spell) {
		case SPELL_DEADLYVAPORS:
			SpellEff_CreateExplosion(EFX_ROCKSTORM_EXP, offset);
			NetMsg_EFX(EFX_POISONCLOUD, offset, matrix, offset, source, target, spell, 0, -1);
			NetMsg_SFX_Ex(SFX_EXPLODE, SFXKIND_POINT, -1, offset);
			break;
		case SPELL_BURNINGHAZE:
			SpellEff_CreateExplosion(EFX_FB_EXPLOSION, offset);
			NetMsg_EFX(EFX_FIRECLOUD, offset, matrix, offset, source, target, spell, 0, -1);
			NetMsg_SFX_Ex(SFX_EXPLODE, SFXKIND_POINT, -1, offset);
			break;
		default:
			SpellEff_CreateExplosion(EFX_FB_EXPLOSION, offset);
			if (!gMultiPlayer || gController)
				SpellCollide(spell, -1, target, impact);
			break;
		}
	}
	return MISSILERES_EXPLODED;
}

int ExecMissile(int attacker, int victim, char *message, int missed, int weapon,
	int ammo, int penetration, int hitBonus, int enchantLevel, Dice dice)
{
	char result[256];
	vec4_t delta;
	int sound, neededLevel, rangePenalty, rangeMode, style, skill;
	int penalty, undead, score, posture, dodge, armor;
	int shield, roll, damage;

	if (victim == -1)
		return MISSILERES_NONE;
	if (!gMonster[victim].active)
		return MISSILERES_NONE;
	if (attacker >= 0)
		gMonster[attacker].woundCount = 0;
	if (attacker >= 0 && attacker < MAX_PC && victim >= MAX_PC && gMonster[victim].npcId && !gMonster[victim].status) {
		gMonster[victim].npc->enemy = attacker;
		Monster_SetTarget(victim, attacker, 1);
		SetNPCAct(gMonster[victim].npc, attacker, ACT_ATTACK, 0);
	}
	if (missed == 1) {
		sprintf(message, combatstr[87], MyName(attacker));
		return MISSILERES_MISSED;
	}
	if (missed == 2 || gMonster[victim].status == STATUS_INANIMATE || gMonster[victim].status == STATUS_STONE ||
	    MonsterInvulnerable(victim, RESIST_MAGIC)) {
		sprintf(message, combatstr[88], MyName(victim), parrystr[1 + Random(2)]);
		NetMsg_SFX_Ex(armorSfx[Random(9)], SFXKIND_MONSTER, victim, 0);
		return MISSILERES_MISSED;
	}
	sound = hitASfx[Random(10)];
	undead = 0;
	neededLevel = 0;
	if (victim >= MAX_PC && gMonster[victim].definition) {
		if (gMonster[victim].definition->type == MONTYPE_SLIME || gMonster[victim].definition->type == MONTYPE_PLANT)
			sound = hitSSfx[Random(3)];
		if (gMonster[victim].definition->type == MONTYPE_UNDEAD || gMonster[victim].definition->type == MONTYPE_SHADOW) {
			undead = 1;
			sound = hitGSfx[Random(3)];
		}
		neededLevel = gMonster[victim].definition->enchantLevel;
	}
	style = 0;
	rangeMode = 0;
	skill = 0;
	switch (Item[weapon].subtype) {
	case WEAPONTYPE_HAND:
		if ((Item[weapon].attackKind & WEAPON_CLAW) || (Item[weapon].attackKind & WEAPON_PUNCH))
			sound = hitPSfx[Random(3)];
		if ((Item[weapon].attackKind & WEAPON_PUNCH) || (Item[weapon].attackKind & WEAPON_KICK)) {
			if (attacker < MAX_PC)
				skill = SkillLevel(&pc[attacker], SKILL_KUNGFU);
			else if (gMonster[attacker].definition)
				skill = gMonster[attacker].definition->weaponSkill;
			else
				skill = 0;
		}
		style = Random(2);
		break;
	case WEAPONTYPE_THROWING:
		style = 1 + Random(2);
		sound = SFX_ARROWHIT;
		rangeMode = 2;
		break;
	case WEAPONTYPE_RANGE:
		style = 1 + Random(2);
		sound = SFX_ARROWHIT;
		rangeMode = 3;
		break;
	}
	rangePenalty = 0;
	if (!CombatWeaponRange(attacker, victim, weapon)) {
		if (!rangeMode) {
			sprintf(message, combatstr[89], MyName(attacker));
			return MISSILERES_MISSED;
		}
		DeltaVec(delta, gMonster[attacker].object->collBase, gMonster[victim].object->collBase);
		rangePenalty = (delta[3] - Item[weapon].range) / 2048.0f;
	}
	if (gMonster[victim].currentHP <= 0) {
		sprintf(message, combatstr[90], MyName(victim));
		NetMsg_SFX_Ex(SFX_STAB, SFXKIND_MONSTER, victim, 0);
		return MISSILERES_HIT;
	}
	score = hitBonus + gMonster[attacker].attack;
	if (neededLevel) {
		if (enchantLevel <= 0) {
			if (gMonster[attacker].hitMod > 0)
				score -= neededLevel * 3;
			else
				score -= neededLevel * 5;
		} else if (neededLevel > enchantLevel) {
			if (gMonster[attacker].hitMod <= 0)
				score -= 2;
		} else if (neededLevel < enchantLevel) {
			if (gMonster[attacker].hitMod >= 0)
				score += 2;
		}
	}
	if (skill)
		score += skill;
	else if (Item[weapon].skill > 0 && attacker < MAX_PC)
		score += SkillLevel(&pc[attacker], Item[weapon].skill);
	penalty = 0;
	if (attacker < MAX_PC && Item[weapon].minStrength) {
		penalty = gMonster[attacker].ability[ABILITY_STRENGTH] - Item[weapon].minStrength;
		if (penalty > 0)
			penalty = 0;
		score += penalty;
	}
	score += gMonster[attacker].hitMod;
	score += NaturalLeader(attacker);
	score -= rangePenalty;
	if (gMonster[attacker].affliction[AFFLICT_BLIND])
		score -= 10;
	else if (gMonster[attacker].affliction[AFFLICT_AFRAID])
		score -= 2;
	posture = 1;
	if (gMonster[victim].affliction[AFFLICT_ASLEEP] || gMonster[victim].affliction[AFFLICT_PARALYZED] || gMonster[victim].status) {
		score += 10;
		posture = 0;
	} else if (gMonster[victim].affliction[AFFLICT_BLIND]) {
		score += 8;
		posture = -1;
	} else if (gMonster[victim].affliction[AFFLICT_AFRAID]) {
		score += 4;
		posture = -1;
	}
	if (gMonster[victim].flags & MONF_INVISIBLE)
		score -= 8;
	else if (gMonster[victim].flags & MONF_HIDDEN)
		score -= 4;
	armor = gMonster[victim].armor;
	armor += gMonster[victim].armorMod;
	shield = gMonster[victim].shield;
	dodge = 0;
	if (posture) {
		dodge = gMonster[victim].parry;
		if (posture > 0 || gMonster[victim].dodgeMod <= 0)
			dodge += gMonster[victim].dodgeMod;
		else
			dodge += gMonster[victim].dodgeMod / 2;
		if (OKHasTrait(victim, TRAIT_DODGE)) {
			if (posture > 0)
				dodge += 4;
			else
				dodge += 2;
		}
	}
	if (victim < MAX_PC)
		dodge -= 2 * EncumberClass(&pc[victim]);
	if (HasTrait(attacker, TRAIT_NOBLECAUSE) && undead)
		score += 3;
	if (HasTrait(attacker, TRAIT_HAWKSBROW))
		score += 3;
	if (HasTrait(attacker, TRAIT_ANCESTRALGUIDE))
		score += 2;
	roll = Random(20);
	if (roll && (roll == 19 || roll >= score - dodge)) {
		sprintf(message, combatstr[92], MyName(attacker));
		return MISSILERES_MISSED;
	}
	penetration += skill;
	if (roll && (roll == 19 || roll >= score + penetration - armor - shield)) {
		if (shield > 0 && roll < score + penetration - armor)
			sprintf(message, combatstr[93], MyName(victim), shieldstr[style]);
		else
			sprintf(message, combatstr[94], MyName(victim), parrystr[style]);
		OpBlock(victim);
		return MISSILERES_MISSED;
	}
	damage = DiceRoll(dice);
	if (penalty) {
		if (penalty < 0) {
			penalty = abs(penalty) / 3;
			if (penalty > damage / 2)
				penalty = damage / 2;
			damage -= penalty;
		}
	}
	if (skill) {
		damage += DamageDice(2, skill, 0);
		SkillPlusTest(attacker, SKILL_KUNGFU, 1 + Random(2), victim);
	} else if (Item[weapon].skill)
		SkillPlusTest(attacker, Item[weapon].skill, 1 + Random(2), victim);
	if (HasTrait(attacker, TRAIT_HAWKSBROW))
		damage += damage / 5 + 1;
	if (HasTrait(attacker, TRAIT_NOBLECAUSE) && undead)
		damage += damage / 5 + 1;
	if (HasTrait(victim, TRAIT_OATHOFSCROLLS))
		damage += damage / 5 + Random(2);
	if (HasTrait(victim, TRAIT_GUARDIANWARD))
		damage -= damage / 5 + Random(2);
	if (HasTrait(victim, TRAIT_OATHOFSWORDS))
		damage -= damage / 5 + Random(2);
	if (HasTrait(victim, TRAIT_BERSERK))
		damage += damage / 4 + 1;
	if (gMonster[victim].enchantFlags & ENCHANTF_BERSERK)
		damage *= 2;
	if (damage <= 0) {
		sprintf(message, combatstr[95], MyName(victim));
		return MISSILERES_MISSED;
	}
	gVampireDrainFlag = 0;
	if (DamageMonster(victim, damage, attacker, result, sound, -1))
		sprintf(message, combatstr[96], MyName(victim), damage);
	else
		sprintf(message, combatstr[97], MyName(victim));
	SpecialAttacks(victim, attacker, ammo, message, 1);
	if (result[0]) {
		CombatMessage(0, message, 1000, COLOR_WHITE);
		strcpy(message, result);
	}
	return MISSILERES_HIT;
}

void PCOwnerMessage(int owner, const char *text)
{
	if (owner < MAX_PC)
		CombatMessage(pc[owner].owner, text, 1000, COLOR_WHITE);
}

void OpSteal(int owner, int target)
{
	char message[256];

	if (owner < 0 || target == -1 || !gMonster[target].active ||
	    (gMonster[owner].mode != MODE_READY && gMonster[owner].mode != MODE_MOVE) ||
	    (gMonster[owner].flags & MONF_SUMMONED) || CheckGag(owner, 202))
		return;
	gIAnimset = Anim_Steal(owner, ASET_STEAL);
	if (!ASetLoaded(gMonster[owner].object, gIAnimset)) {
		gIAnimset = ASET_SWORDSWING + ASetRandom(owner, ASET_SWORDSWING, 3);
		gIAnimset = Anim_SwordSwing(owner, gIAnimset);
	}
	gMonster[owner].mode = MODE_STEAL;
	gMonster[owner].nextMode = MODE_STEAL;
	gMonster[owner].action = 0;
	gMonster[owner].animation = gIAnimset;
	IntrMonsterAnimSet(owner, gIAnimset, Anim_Ready(owner, ASET_COMBATREADY), -1, -1);
	ATQAnimEvent(owner, gIAnimset, target, ACTION_STEAL, -1);
	sprintf(message, combatstr[98], MyName(owner));
	PCOwnerMessage(owner, message);
}

int GetStealPCSlot(int owner, int attempts)
{
	int i, item;

	while (attempts > 0) {
		i = Random(PACK_NUMOF);
		item = pc[owner].inventory[i].id;
		if (item)
			return i;
		attempts--;
	}
	return -1;
}

int GetStealNPCSlot(int owner, int attempts)
{
	int i;

	while (attempts > 0) {
		i = Random(MAX_NPCITEM);
		if (abs(gMonster[owner].npc->inventory[i]))
			return i;
		attempts--;
	}
	return -1;
}

int GetStealMONSlot(int owner, int attempts)
{
	int i;

	while (attempts > 0) {
		i = Random(MAX_MONITEM);
		if (abs(gMonster[owner].inventory[i]))
			return i;
		attempts--;
	}
	return -1;
}

void ExecSteal(int thief, int victim)
{
	char message[256];
	ItemSlot stolen;
	vec4_t delta;
	int score, level, victimLevel, skill, roll, item;
	int slot, dest, i;

	if ((gMultiPlayer && !gController) || thief < 0 || victim == -1 || !gMonster[victim].active)
		return;
	if (thief >= 0)
		gMonster[thief].woundCount = 0;
	if (victim >= 0 && victim < MAX_PC && gPlayerReview[victim]) {
		sprintf(message, combatstr[99], MyName(thief));
		PCOwnerMessage(thief, message);
		return;
	}
	if (gMonster[victim].status) {
		sprintf(message, combatstr[100], MyName(thief));
		PCOwnerMessage(thief, message);
		return;
	}
	DeltaVec(delta, gMonster[thief].object->collBase, gMonster[victim].object->collBase);
	if (delta[3] > STEAL_RANGE) {
		sprintf(message, combatstr[101], MyName(thief));
		PCOwnerMessage(thief, message);
		return;
	}
	score = gMonster[thief].ability[ABILITY_DEXTERITY];
	score += gMonster[thief].ability[ABILITY_INTELLECT] - gMonster[victim].ability[ABILITY_INTELLECT];
	if (OKHasTrait(thief, TRAIT_TRICKERY))
		score += 15;
	if (OKHasTrait(victim, TRAIT_TRICKERY))
		score -= 15;
	level = 1;
	skill = 0;
	if (thief < MAX_PC) {
		level = ClassExpLevel(&pc[thief], ROLE_ROGUE);
		skill = SkillLevel(&pc[thief], SKILL_PICKPOCKET);
		if (pc[thief].role == ROLE_ROGUE)
			score += 5;
	} else if (gMonster[thief].definition) {
		level = gMonster[thief].definition->hp.count;
		skill = level / 2 + 1;
	}
	if (victim < MAX_PC) {
		victimLevel = ClassExpLevel(&pc[victim], ROLE_ROGUE);
		if (pc[victim].role == ROLE_ROGUE)
			score -= 10;
		else if (pc[victim].role == ROLE_BARD || pc[victim].role == ROLE_NINJA)
			score -= 5;
		skill -= SkillLevel(&pc[victim], SKILL_PICKPOCKET);
	} else {
		victimLevel = 1;
		if (gMonster[victim].definition) {
			victimLevel = gMonster[victim].definition->hp.count;
			if (gMonster[victim].definition->role == ROLE_ROGUE)
				score -= 25;
		}
	}
	score += 10 * skill;
	if (level > victimLevel)
		score += 2 * (level - victimLevel);
	else
		score -= 5 * (victimLevel - level);
	roll = Random(100);
	dest = -1;
	if (thief >= MAX_PC) {
		if (gMonster[thief].npcId) {
			for (i = 0; i < MAX_NPCITEM && dest == -1; i++)
				if (!gMonster[thief].npc->inventory[i])
					dest = i;
		} else {
			for (i = 0; i < MAX_MONITEM && dest == -1; i++)
				if (!gMonster[thief].inventory[i])
					dest = i;
		}
	}
	if (victim < MAX_PC) {
		slot = GetStealPCSlot(victim, skill);
		if (slot == -1)
			item = 0;
		else
			item = pc[victim].inventory[slot].id;
		if (item) {
			if (pc[victim].inventory[slot].flags & INV_EQUIPPED)
				item = 0;
			else if (Item[item].flags & ITEM_NOSTEAL)
				item = 0;
			else if (Item[item].type == ITEMTYPE_STORAGE)
				item = 0;
			if (thief >= MAX_PC) {
				if (pc[victim].inventory[slot].flags & INV_ENCHANTED)
					item = 0;
				if ((Item[item].flags & ITEM_QUEST) && dest == -1)
					item = 0;
			}
		}
		if (score < 2)
			score = 2;
		else if (score > 95)
			score = 95;
		if (item > 0 && roll < score) {
			if (thief >= MAX_PC) {
				sprintf(message, combatstr[102], MyName(thief));
				PCOwnerMessage(victim, message);
			}
			memcpy(&stolen, &pc[victim].inventory[slot], sizeof(stolen));
			NetMsg_ZEROINVITEM(victim, slot);
			if (thief < MAX_PC) {
				NetMsg_GIVEITEMTOPC(thief, item, GIVE_STOLEN, &stolen);
				SkillPlusTest(thief, SKILL_PICKPOCKET, 5 + Random(5), victim);
			} else if (dest != -1) {
				if (gMonster[thief].npcId) {
					gMonster[thief].npc->inventory[dest] = item;
					gMonster[thief].npc->itemValues[dest] = GetNPCItemPrice(gMonster[thief].npc, item);
				} else
					gMonster[thief].inventory[dest] = item;
			}
		} else if (roll > 100 - (100 - score) / 2) {
			sprintf(message, combatstr[103], MyName(thief));
			CombatMessage(0, message, 1000, COLOR_WHITE);
			if (thief >= 0 && thief < MAX_PC && victim >= MAX_PC)
				Monster_SetTarget(victim, thief, 1);
			if (thief < MAX_PC) {
				SkillPlusTest(thief, SKILL_PICKPOCKET, 1 + Random(3), victim);
			}
		} else {
			sprintf(message, combatstr[104], MyName(thief));
			PCOwnerMessage(thief, message);
		}
	} else if (gMonster[victim].npcId) {
		slot = GetStealNPCSlot(victim, skill);
		if (slot == -1)
			item = 0;
		else
			item = abs(gMonster[victim].npc->inventory[slot]);
		if (item > 0) {
			if (Item[item].flags & ITEM_NOSTEAL)
				item = 0;
			else if (Item[item].type == ITEMTYPE_STORAGE)
				item = 0;
			if (thief >= MAX_PC) {
				if ((Item[item].flags & ITEM_QUEST) && dest == -1)
					item = 0;
			}
		}
		if (score < 2)
			score = 2;
		else if (score > 95)
			score = 95;
		if (item > 0 && roll < score) {
			gMonster[victim].npc->inventory[slot] = 0;
			gMonster[victim].npc->itemValues[slot] = 0;
			if (thief < MAX_PC) {
				NetMsg_GIVEITEMTOPC(thief, item, GIVE_STOLEN, 0);
				SkillPlusTest(thief, SKILL_PICKPOCKET, 5 + Random(5), victim);
			} else if (dest != -1) {
				if (gMonster[thief].npcId) {
					gMonster[thief].npc->inventory[dest] = item;
					gMonster[thief].npc->itemValues[dest] = GetNPCItemPrice(gMonster[thief].npc, item);
				} else
					gMonster[thief].inventory[dest] = item;
			}
		} else if (roll > 100 - (100 - score) / 2) {
			sprintf(message, combatstr[105], MyName(thief));
			CombatMessage(0, message, 1000, COLOR_WHITE);
			if (thief >= 0 && thief < MAX_PC && victim >= MAX_PC)
				Monster_SetTarget(victim, thief, 1);
			if (thief < MAX_PC) {
				SetNPCAct(gMonster[victim].npc, thief, ACT_STEAL, 0);
				SkillPlusTest(thief, SKILL_PICKPOCKET, 1 + Random(3), victim);
			}
		} else {
			sprintf(message, combatstr[106], MyName(thief));
			PCOwnerMessage(thief, message);
		}
	} else {
		slot = GetStealMONSlot(victim, skill);
		if (slot == -1)
			item = 0;
		else
			item = abs(gMonster[victim].inventory[slot]);
		if (item > 0) {
			if (Item[item].flags & ITEM_NOSTEAL)
				item = 0;
			else if (Item[item].type == ITEMTYPE_STORAGE)
				item = 0;
			if (thief >= MAX_PC) {
				if ((Item[item].flags & ITEM_QUEST) && dest == -1)
					item = 0;
			}
		}
		if (score < 2)
			score = 2;
		else if (score > 95)
			score = 95;
		if (item > 0 && roll < score) {
			gMonster[victim].inventory[slot] = 0;
			if (thief < MAX_PC) {
				NetMsg_GIVEITEMTOPC(thief, item, GIVE_STOLEN, 0);
				SkillPlusTest(thief, SKILL_PICKPOCKET, 5 + Random(5), victim);
			} else if (dest != -1) {
				if (gMonster[thief].npcId) {
					gMonster[thief].npc->inventory[dest] = item;
					gMonster[thief].npc->itemValues[dest] = GetNPCItemPrice(gMonster[thief].npc, item);
				} else
					gMonster[thief].inventory[dest] = item;
			}
		} else if (roll > 100 - (100 - score) / 2) {
			sprintf(message, combatstr[107], MyName(thief));
			CombatMessage(0, message, 1000, COLOR_WHITE);
			if (thief >= 0 && thief < MAX_PC && victim >= MAX_PC)
				Monster_SetTarget(victim, thief, 1);
			if (thief < MAX_PC) {
				SkillPlusTest(thief, SKILL_PICKPOCKET, 1 + Random(3), victim);
			}
		} else {
			sprintf(message, combatstr[108], MyName(thief));
			PCOwnerMessage(thief, message);
		}
	}
}

void SmashTheCrate(int owner, int target)
{
	int sound, object = target & OBJID_INDEX;

	if (!gTerrObj[object] || !(Prop[gTerrObjData[object]]->flags & PROPF_SMASH))
		return;
	if (gMonster[owner].mode != MODE_READY && gMonster[owner].mode != MODE_MOVE)
		return;
	gIAnimset = Anim_Ready(owner, ASET_COMBATREADY);
	sound = Random(2) ? SFX_SWING : SFX_SWISH_2;
	gIAnimset = Anim_SwordSwing(owner, ASET_SWORDSWING);
	if (!ASetLoaded(gMonster[owner].object, gIAnimset))
		gIAnimset = Anim_Ready(owner, ASET_COMBATREADY);
	gMonster[owner].mode = MODE_STEAL;
	gMonster[owner].nextMode = MODE_STEAL;
	gMonster[owner].action = 0;
	gMonster[owner].animation = gIAnimset;
	IntrMonsterAnimSet(owner, gIAnimset, Anim_Ready(owner, ASET_COMBATREADY), -1, -1);
	ATQAnimEvent(owner, gIAnimset, target, ACTION_SMASH, 0);
	ATQAnimSfx(owner, gIAnimset, target, sound);
}

void ExecSmash(int actor, int target)
{
	char message[256], name[256];
	vec3_t angles, impact, position;
	int id, replacement, treasure, kind, sound;

	if (actor == -1 || !gMonster[actor].active)
		return;
	id = target & OBJID_INDEX;
	if (!gTerrObj[id] || !(Prop[gTerrObjData[id]]->flags & PROPF_SMASH))
		return;
	VectorCopy(gTerrObj[id]->position, impact);
	impact[1] += 512.0;
	if (Random(2))
		sound = SFX_HIT;
	else
		sound = SFX_HITC;
	NetMsg_SFX_Ex(sound, SFXKIND_POINT, target, impact);
	strcpy(name, Prop[gTerrObjData[id]]->name);
	sprintf(message, combatstr[189], MyName(actor), name);
	CombatMessage(0, message, 1000, COLOR_WHITE);
	kind = Prop[gTerrObjData[id]]->effect;
	if (kind)
		EventSpell(gCrateEfx[kind][0], gCrateEfx[kind][1], -1, gTerrObj[id]->position, -1, impact, 1);
	replacement = Prop[gTerrObjData[id]]->replacement;
	kind = (gTerrObjData[id] == PROP_BARREL || gTerrObjData[id] == PROP_BARREL2) ? 0 : 1;
	VectorCopy(gTerrObj[id]->position, position);
	angles[0] = gTerrObj[id]->rotation[0];
	angles[1] = gTerrObj[id]->rotation[1];
	angles[2] = gTerrObj[id]->rotation[2];
	NetMsg_DELTERROBJ(id);
	if (LoadPropObject(id, replacement, position, angles, 0) != -1)
		NetMsg_NEWPROP(id);
	switch (gSpokeNumber) {
	case SPOKE_OUTDOOR0:
	case SPOKE_CRYPT:
	case SPOKE_TEMPLE:
	case SPOKE_OUTDOOR1:
	case SPOKE_SHURU:
	case SPOKE_MINES:
	case SPOKE_PRISON:
	case SPOKE_CAVES:
	case SPOKE_LICH:
	case SPOKE_SUNKEN:
	case SPOKE_SHRINE:
	case SPOKE_OUTDOOR2:
	case SPOKE_PYRAMID:
	case 13:
	default:
		treasure = kind ? TREASUREROW_CRATE : TREASUREROW_BARREL;
		break;
	}
	if (treasure > 0)
		SetCrateTreasure(actor, target, treasure);
}

void OpDefend(int owner, int unused)
{
	char msg[256];

	if (gMonster[owner].mode == MODE_READY ||
	    gMonster[owner].mode == MODE_MOVE) {
		gIAnimset = Anim_Ready(owner, ASET_COMBATREADY);
		gMonster[owner].mode = MODE_WAIT;
		gMonster[owner].timer = MonsterRampTime(owner) * PHASE_SCALE;
		gMonster[owner].nextMode = MODE_WAIT;
		gMonster[owner].action = 0;
		gMonster[owner].animation = gIAnimset;
		IntrMonsterAnimSet(owner, gIAnimset, Anim_Ready(owner, ASET_COMBATREADY), -1, -1);
		sprintf(msg, combatstr[109], MyName(owner));
		CombatMessage(0, msg, 1000, COLOR_WHITE);
	}
}

void OpGetItem(int owner, int object, int mode)
{
	long i;
	int item, occupied, sent;

	if (gMonster[owner].mode != MODE_READY && gMonster[owner].mode != MODE_MOVE)
		return;
	if (!gTerrObj[object])
		return;
	item = gTerrObjData[object];
	if (!item)
		return;
	gMonster[owner].mode = MODE_WAIT;
	gMonster[owner].timer = MonsterRampTime(owner) * PHASE_SCALE;
	gMonster[owner].nextMode = MODE_WAIT;
	gMonster[owner].action = 0;
	if (mode) {
		switch (mode) {
		case 1:
			WState[SPOKE_CRYPT][45] = 1;
			break;
		}
	}
	for (i = 0; i < MAX_WOCCUPIED; i++) {
		if (WOccupied[gSpokeNumber][i] == object)
			WOccupied[gSpokeNumber][i] = 0;
	}
	sent = 0;
	if (gTerrObjExt[object] && gTerrObjExt[object]->type == OEXT_ITEM) {
		sent = 1;
		NetMsg_GIVEITEMTOPC(owner, item, GIVE_FOUND, &gTerrObjExt[object]->item);
	}
	if (!sent)
		NetMsg_GIVEITEMTOPC(owner, item, GIVE_FOUND, 0);
	occupied = FindObjExtItem(object);
	if (occupied != -1)
		NetMsg_DELOEXT(occupied, object);
	NetMsg_DELTERROBJ(object);
}

void OpReturnItem(int owner, int id)
{
	int index, item, sent;

	if (!(id & OBJID_ITEM))
		return;
	index = id & OBJID_INDEX;
	if (!gTerrObj[index])
		return;
	item = gTerrObjData[index];
	if (!item)
		return;
	if (owner < MAX_PC) {
		sent = 0;
		if (gTerrObjExt[index] && gTerrObjExt[index]->type == OEXT_ITEM) {
			sent = 1;
			NetMsg_GIVEITEMTOPC(owner, item, GIVE_RETURNED, &gTerrObjExt[index]->item);
		}
		if (!sent)
			NetMsg_GIVEITEMTOPC(owner, item, GIVE_RETURNED, 0);
	} else if (!RegrowAttachItem(owner, item))
		return;
	NetMsg_DELTERROBJ(index);
}

int PCSplitLanding(int owner, int mover, int allowed, float distance, float clearance)
{
	BSPFile *bsp;
	int dir, area, i;
	int yaw = gMonster[owner].rotation[1];
	int angle;
	vec3_t candidate, test;
	float x, y, z;

	x = gMonster[owner].position[0];
	z = gMonster[owner].position[2];
	y = gMonster[owner].position[1];
	for (i = 0; i < MAX_SPLITLANDDIR; i++) {
		dir = splitlanddirbit[i];
		if (!(allowed & (1 << dir)))
			continue;
		angle = (yaw + ANGLE_45 * dir) & ANGLE_MASK;
		candidate[0] = x + distance * gSin[angle];
		candidate[2] = z + distance * gCos[angle];
		candidate[1] = y;
		D6_AdjustBase(gTerrain, candidate, clearance);
		if (candidate[1] < y)
			candidate[1] = y;
		area = InBSPArea(candidate);
		bsp = area != -1 ? bspListBSP[area] : 0;
		VectorCopy(candidate, test);
		test[1] += gMonster[mover].object->model->height;
		if (collide_seg2world(gTerrain, gMonster[mover].position, test, 0, 0, 768.0f) & COLLIDE_WALL)
			continue;
		if (!ObjectSpaceOK(test, 512.0f, bsp))
			continue;
		RemOList(gMonster[mover].object, gMonster[mover].position);
		VectorCopy(candidate, gMonster[mover].position);
		D6_AdjustBase(gTerrain, gMonster[mover].position, clearance);
		if (gMonster[mover].position[1] < y)
			gMonster[mover].position[1] = y;
		AddOList(gMonster[mover].object, gMonster[mover].position);
		GraphObj_CalcCollBase(gMonster[mover].object, gMonster[mover].position);
		return 0;
	}
	return -1;
}

void MountRiderAdjust(int rider, int mount)
{
	vec3_t base;
	vec4_t delta;
	MonRec *definition;
	Attachment *attach;
	int mounted;

	if (gMonster[rider].motion & MOTION_FLY)
		PCFlyMode(rider, 1);
	mounted = 1;
	if (gMonster[mount].status == STATUS_INANIMATE)
		mounted = 0;
	if (gMonster[mount].definition) {
		definition = gMonster[mount].definition;
		if ((definition->flags & MONREC_WARSHIP) || (definition->flags & MONREC_RAFT))
			mounted = 0;
	}
	if (!mounted) {
		gMonster[rider].flags &= ~MONF_RIDING;
		return;
	}
	gMonster[rider].flags |= MONF_RIDING;
	if (rider >= MAX_PC && ASetLoaded(gMonster[rider].object, ASET_HORSEREADY))
		gMonster[rider].height = CalcModelHeight(gMonster[rider].object->model,
		    gMonster[rider].object->model->sequences[ASET_HORSEREADY].first);
	else
		gMonster[rider].height = CalcModelHeight(gMonster[rider].object->model, 0) * 0.75;
	gMonster[rider].height *= 0.5;
	attach = gMonster[mount].object->model->attachments + ATTACH_SADDLE;
	if (attach->nFrames > 0)
		GraphObj_CalcAttachBase(gMonster[mount].object, ATTACH_SADDLE, base);
	else
		GraphObj_CalcAttachBase(gMonster[mount].object, ATTACH_ARROW_A, base);
	DeltaVec(delta, gMonster[mount].position, base);
	gMonster[mount].height = delta[1] + gMonster[rider].height;
}

void SwapRider(int old, int replacement)
{
	int mount = gMonster[old].mount;
	int slot = gMonster[mount].mountSlot;

	if (slot == -1)
		D6Debug("DEEP6: SwapMount Mount Has no index!", 1);
	else
		RemovePCFromMount(old, mount);
	gMonster[old].flags &= ~MONF_RIDING;
	gMonster[old].mount = -1;
	gMonster[old].height = CalcModelHeight(gMonster[old].object->model, 0);
	NetMsg_DOMOUNT(old, mount, slot);
	slot = AddPCToMount(replacement, mount);
	if (slot == -1)
		D6Debug("DEEP6: SwapMount RE-Mount Has no index!", 1);
	else {
		MountRiderAdjust(replacement, mount);
		EndWalk(replacement);
		NetMsg_DOMOUNT(old, mount, slot);
	}
}

void DismountRider(int rider, int mount, int stop, int force)
{
	int slot = gMonster[mount].mountSlot;
	float clearance;

	if (slot == -1)
		D6Debug("DEEP6: Dismount Mount Has no index!", 1);
	else {
		if (gPCMount[slot].steering && !force)
			return;
		if (gMonster[mount].status != STATUS_INANIMATE &&
		    (!gMonster[mount].definition ||
		     (!(gMonster[mount].definition->flags & MONREC_WARSHIP) &&
		      !(gMonster[mount].definition->flags & MONREC_RAFT)))) {
			clearance = gMonster[rider].position[1] - gMonster[mount].position[1];
			if (gMonster[rider].status < STATUS_DEAD)
				clearance *= 0.5f;
			if (PCSplitLanding(mount, rider, SPLITLAND_SIDES, gMonster[mount].object->model->radius +
			    gMonster[rider].object->model->radius + 128.0, clearance) && !force) {
				Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
				return;
			}
		}
		if (gMonster[rider].mount != mount)
			D6Debug("DEEP6: Dismount Mount & Rider Mismatch!", 1);
		else
			RemovePCFromMount(rider, mount);
	}
	if (gMonster[mount].mountSlot == -1) {
		gMonster[mount].height = CalcModelHeight(gMonster[mount].object->model, 0);
		VectorCopy(gMonster[mount].object->collBase, gMonster[mount].goal);
		NetMsg_DSTACK(mount);
	}
	gMonster[rider].mount = -1;
	gMonster[rider].flags &= ~MONF_RIDING;
	gMonster[rider].height = CalcModelHeight(gMonster[rider].object->model, 0);
	if (stop)
		EndWalk(rider);
	NetMsg_DOMOUNT(rider, mount, slot);
}

void OpMount(int rider, int target)
{
	int talk, slot;
	int mount = target & OBJID_INDEX;
	char message[256];

	if (!gMonster[mount].active || !gMonster[mount].definition)
		return;
	if (!(gMonster[mount].definition->flags & MONREC_MOUNT) &&
	    !(gMonster[mount].definition->flags & MONREC_WARSHIP) &&
	    !(gMonster[mount].definition->flags & MONREC_RAFT))
		return;

	message[0] = 0;
	if (mount == gMonster[rider].mount) {
		DismountRider(rider, mount, 1, 0);
		if (gMonster[rider].mount == -1) {
			talk = PCTALK_DISMOUNTING;
			if (gMonster[mount].status == STATUS_INANIMATE)
				talk = PCTALK_ENDOFTHELINE;
			if ((gMonster[mount].definition->flags & MONREC_WARSHIP) ||
			    (gMonster[mount].definition->flags & MONREC_RAFT))
				talk = PCTALK_ASHORE;
			NetMsg_PCTALK(rider, talk, "");
		}
	} else if (gMonster[rider].mount == -1) {
		slot = AddPCToMount(rider, mount);
		if (slot != -1) {
			MountRiderAdjust(rider, mount);
			EndWalk(rider);
			NetMsg_DOMOUNT(rider, mount, slot);
			talk = PCTALK_GIDDYUP;
			if (gMonster[mount].status == STATUS_INANIMATE) {
				talk = PCTALK_ALLABOARD;
				NetMsg_SFX_Ex(SFX_LIGHT_MINE, SFXKIND_MONSTER, mount, 0);
			}
			if (gMonster[mount].definition->flags & MONREC_WARSHIP) {
				talk = PCTALK_HIAYE;
				NetMsg_SFX_Ex(SFX_SHIPS_BELL_2, SFXKIND_MONSTER, mount, 0);
			}
			if (gMonster[mount].definition->flags & MONREC_RAFT) {
				talk = PCTALK_HIAYE;
				NetMsg_SFX_Ex(SFX_SHIPS_BELL_2, SFXKIND_MONSTER, mount, 0);
			}
			if (talk == PCTALK_GIDDYUP)
				NetMsg_SFX_Ex(SFX_HORSE_WHINNY, SFXKIND_MONSTER, mount, 0);
			NetMsg_PCTALK(rider, talk, "");
		} else
			NetMsg_PCTALK(rider, PCTALK_ISTAKEN, MyName(mount));
	} else
		NetMsg_PCTALK(rider, PCTALK_CANTRIDE, MyName(mount));
	if (message[0])
		CombatMessage(pc[rider].owner, message, 1000, COLOR_WHITE);
}

void OpLatchProp(int owner, int target)
{
	char name[80];
	int old, id, i, prop, holder;

	old = gPCLatchProp[owner];
	gPCLatchProp[owner] = 0;
	if (old) {
		if (old & OBJID_PROP) {
			id = old & OBJID_INDEX;
			if (gTerrObj[id])
				gTerrObj[id]->flags &= ~OBJF_LATCHED;
		} else if (old & OBJID_MONSTER) {
			id = old & OBJID_INDEX;
			if (gMonster[id].active)
				gMonster[id].flags &= ~MONF_LATCHED;
		}
	}
	if (target & OBJID_PROP) {
		id = target & OBJID_INDEX;
		if (!gTerrObj[id])
			return;
		prop = gTerrObjData[id];
		strcpy(name, Prop[prop]->name);
		if (Prop[prop]->weight == 0 || gTerrObj[id]->model->radius < 1.0f) {
			NetMsg_PCTALK(owner, PCTALK_CANTGET, name);
			return;
		}
	} else if (target & OBJID_MONSTER) {
		id = target & OBJID_INDEX;
		if (!gMonster[id].active)
			return;
		strcpy(name, MyName(id));
		if (gMonster[id].status < STATUS_STONE)
			NetMsg_PCTALK(owner, PCTALK_CANTGET, name);
	} else
		return;
	for (i = 0; i < gPartyN; i++) {
		holder = gPartyI[i];
		if (holder != owner && gPCLatchProp[holder] == target) {
			if (!gMonster[holder].affliction[AFFLICT_ASLEEP] && !gMonster[holder].affliction[AFFLICT_PARALYZED]) {
				NetMsg_PCTALK(owner, PCTALK_CANTGET, name);
				return;
			}
			NetMsg_PCLATCH(holder);
		}
	}
	if (target == old) {
		gPCLatchProp[owner] = 0;
		NetMsg_PCTALK(owner, PCTALK_RELEASING, name);
	} else {
		gPCLatchProp[owner] = target;
		NetMsg_PCTALK(owner, PCTALK_MOVING, name);
	}
}

void CheckInsane(int owner)
{
	if (gMonster[owner].affliction[AFFLICT_INSANE]) {
		gMonster[owner].target = -1;
		gMonster[owner].inCombat = 0;
	}
}

int TestForSummoning(int owner, int spell)
{
	int limit;

	if (spell == SPELL_CALLVIPERS || spell == SPELL_CALLUNDEAD || spell == SPELL_CALLHATAMOTO || spell == SPELL_CALLRANGERS ||
	    spell == SPELL_CALLBOOGRES || spell == SPELL_CALLHOUNDS || spell == SPELL_CALLTREES || spell == SPELL_CALLGUARDS ||
	    spell == SPELL_CALLZOMBIES || spell == SPELL_CALLLEGION || spell == SPELL_CALLMERMAIDENS) {
		limit = 2 + gMonster[owner].definition->hp.count / 5;
		if (limit > 6)
			limit = 6;
		if (CountConjureMonsters(owner) >= limit)
			spell = -1;
	}
	return spell;
}

void MonsterCombatAI(int owner)
{
	int action;
	float range;
	MonRec *definition;

	if (!gMonster[owner].definition)
		return;
	gMonster[owner].selectedSpell = -1;
	gMonster[owner].selectedItem = -1;
	gMonster[owner].flags &= ~MONF_APPROACH;
	if (gMonster[owner].target == -1) {
		gMonster[owner].inCombat = 0;
		return;
	}
	if (!gMonster[gMonster[owner].target].active ||
	    gMonster[gMonster[owner].target].status ||
	    (gMonster[gMonster[owner].target].flags & MONF_VANISHED)) {
		gMonster[owner].target = -1;
		gMonster[owner].inCombat = 0;
		return;
	}
	if ((gMonster[owner].flags & MONF_PEACEFUL) || (gMonster[owner].flags & MONF_IGNORE) ||
	    gMonster[owner].affliction[AFFLICT_CHARMED])
		return;
	action = ACTION_NONE;
	if (gMonster[owner].target != -1 && !(gMonster[owner].flags & MONF_SUMMONED) &&
	    Random(100) < gMonster[owner].definition->steal) {
		range = STEAL_RANGE;
		definition = gMonster[owner].definition;
		if (definition->optionRange)
			range = definition->optionRange;
		if (InOptionRange(owner, gMonster[owner].target, range))
			action = ACTION_STEAL;
	}
	if (action == ACTION_NONE && gMonster[owner].target != -1 &&
	    Random(100) < gMonster[owner].definition->spellChance[0]) {
		range = SPELL_RANGE;
		definition = gMonster[owner].definition;
		if (definition->optionRange)
			range = definition->optionRange;
		if (InOptionRange(owner, gMonster[owner].target, range)) {
			gMonster[owner].selectedSpell = gMonster[owner].definition->spell[0];
			if (gMonster[owner].selectedSpell < SPELL_SPECIAL)
				gMonster[owner].selectedSpell = ItemSpell(gMonster[owner].selectedSpell);
			gMonster[owner].selectedSpell = TestForSummoning(owner, gMonster[owner].selectedSpell);
			if (gMonster[owner].selectedSpell != -1)
				action = ACTION_SPELL;
		}
	}
	if (action == ACTION_NONE && gMonster[owner].target != -1 &&
	    Random(100) < gMonster[owner].definition->spellChance[1]) {
		range = SPELL_RANGE;
		definition = gMonster[owner].definition;
		if (definition->optionRange)
			range = definition->optionRange;
		if (InOptionRange(owner, gMonster[owner].target, range)) {
			gMonster[owner].selectedSpell = gMonster[owner].definition->spell[1];
			if (gMonster[owner].selectedSpell < SPELL_SPECIAL)
				gMonster[owner].selectedSpell = ItemSpell(gMonster[owner].selectedSpell);
			gMonster[owner].selectedSpell = TestForSummoning(owner, gMonster[owner].selectedSpell);
			if (gMonster[owner].selectedSpell != -1)
				action = ACTION_SPELL;
		}
	}
	if (action == ACTION_NONE && gMonster[owner].target != -1 && gMonster[owner].form != FORM_VEMORA &&
	    Random(100) < gMonster[owner].definition->magic && InOptionRange(owner, gMonster[owner].target, SPELL_RANGE)) {
		gMonster[owner].selectedSpell = MonsterAISpell(owner);
		if (gMonster[owner].selectedSpell != -1)
			action = ACTION_SPELL;
	}
	if (action == ACTION_NONE && gMonster[owner].target != -1 && gMonster[owner].definition->fight) {
		MONEquipWeaponInRange(owner, gMonster[owner].target);
		if (InWeaponRange(owner, gMonster[owner].target))
			action = ACTION_FIGHT;
	}
	gMonster[owner].faceTarget = gMonster[owner].target;
	if (action != ACTION_NONE && !(gMonster[owner].definition->flags & MONREC_FLY) &&
	    !(gMonster[owner].flags & MONF_FLIER) && gMonster[owner].definition->flightChance > 0) {
		if (gMonster[owner].sequence == ASET_FLYREADY || gMonster[owner].sequence == ASET_FLYLOOP) {
			gMonster[owner].action = 0;
			EndFly(owner);
			return;
		}
		if (gMonster[owner].sequence == ASET_FLYEND)
			return;
	}
	switch (action) {
	case ACTION_FIGHT:
		OpFight(owner, gMonster[owner].target);
		gMonster[owner].inCombat = 1;
		CheckInsane(owner);
		break;
	case ACTION_SPELL:
		OpSpell(owner, gMonster[owner].target);
		gMonster[owner].inCombat = 1;
		CheckInsane(owner);
		break;
	case ACTION_STEAL:
		OpSteal(owner, gMonster[owner].target);
		gMonster[owner].inCombat = 1;
		CheckInsane(owner);
		break;
	case ACTION_USE:
		OpUse(owner, gMonster[owner].target);
		gMonster[owner].inCombat = 1;
		CheckInsane(owner);
		break;
	case ACTION_NONE:
		if (!InWeaponRange(owner, gMonster[owner].target))
			gMonster[owner].flags |= MONF_APPROACH;
		break;
	}
}

void CheckFriendlyTarget(int owner)
{
	if (owner < 0 || gMonster[owner].affliction[AFFLICT_POSSESSED])
		return;
	CheckInsane(owner);
	if (owner < MAX_PC && gMonster[owner].target < MAX_PC) {
		gMonster[owner].target = -1;
		gMonster[owner].inCombat = 0;
	}
}

void PCCombatAI(int owner, int execute)
{
	int slot, item, spell, valid, action, mode;
	float range;

	gMonster[owner].flags &= ~MONF_APPROACH;
	if (gMultiPlayer)
		return;
	if (gMonster[owner].target == -1) {
		gMonster[owner].inCombat = 0;
		return;
	}
	if (!gMonster[gMonster[owner].target].active ||
	    (gMonster[gMonster[owner].target].status >= STATUS_DEAD && gMonster[owner].target >= MAX_PC) ||
	    (gMonster[gMonster[owner].target].flags & MONF_VANISHED)) {
		gMonster[owner].target = -1;
		gMonster[owner].inCombat = 0;
		return;
	}
	if ((gMonster[owner].flags & MONF_PEACEFUL) || (gMonster[owner].flags & MONF_IGNORE) ||
	    gMonster[owner].affliction[AFFLICT_CHARMED])
		return;
	action = ACTION_NONE;
	mode = -1;
	switch (gPCReadyMode[owner]) {
	case ACTION_LATCH: action = ACTION_NONE; break;
	case ACTION_GIVE: case ACTION_TALK: case ACTION_TRADE: return;
	case ACTION_SPELL:
		gMonster[owner].selectedSpell = gPCReadyData[owner];
		spell = CheckSpellTarget(owner, gMonster[owner].selectedSpell);
		if ((gMonster[owner].motion & MOTION_HOLDBREATH) && spell != -1) {
			if ((gSpellData[spell].flags & SPELLFLAG_NOWATER) || (gSpellData[spell].flags & SPELLFLAG_SHOCKSELF))
				spell = -1;
		}
		range = SPELL_RANGE;
		if (spell != -1 && InOptionRange(owner, gMonster[owner].target, range))
			action = ACTION_SPELL;
		break;
	case ACTION_USE:
		gMonster[owner].selectedItem = gPCReadyData[owner];
		if (gMonster[owner].selectedItem == -1)
			break;
		slot = gMonster[owner].selectedItem;
		if (slot != -1) {
			item = pc[owner].inventory[slot].id;
			if (!item)
				break;
			spell = pc[owner].inventory[slot].enchant.spell;
			spell = ItemSpell(spell);
			if (spell != -1) {
				valid = CheckSpellTarget(owner, spell);
				if (valid == -1)
					break;
				range = SPELL_RANGE;
				if (InOptionRange(owner, gMonster[owner].target, range))
					action = ACTION_USE;
			}
		}
		break;
	case ACTION_STEAL:
		if (InOptionRange(owner, gMonster[owner].target, STEAL_RANGE))
			action = ACTION_STEAL;
		break;
	case ACTION_FIGHT:
		if (InWeaponRange(owner, gMonster[owner].target))
			action = ACTION_FIGHT;
		break;
	case ACTION_SPECOP:
		switch (gPCSpecOpMode[owner]) {
		case SPECOP_DRAGONFIRE:
			action = ACTION_SPECOP;
			mode = SPECOP_DRAGONFIRE;
			break;
		case SPECOP_EVILEYE:
			action = ACTION_SPECOP;
			mode = SPECOP_EVILEYE;
			break;
		case SPECOP_VAMPIREBREATH:
			action = ACTION_SPECOP;
			mode = SPECOP_VAMPIREBREATH;
			break;
		case SPECOP_VAMPIREBITE: action = ACTION_BITE; break;
		case SPECOP_SHADOWCLOAK:
			action = ACTION_HIDE;
			if (gMonster[owner].flags & MONF_HIDDEN)
				action = ACTION_NONE;
			break;
		}
		break;
	}
	if (action == ACTION_NONE && InWeaponRange(owner, gMonster[owner].target))
		action = ACTION_FIGHT;
	if (gMonster[owner].target == -1)
		action = ACTION_NONE;
	if (!execute)
		action = ACTION_NONE;
	switch (action) {
	case ACTION_FIGHT:
		ClearPCOrders(owner);
		OpFight(owner, gMonster[owner].target);
		gMonster[owner].inCombat = 1;
		NetMsg_FIGHTACK(owner);
		CheckFriendlyTarget(owner);
		break;
	case ACTION_SPELL:
		ClearPCOrders(owner);
		OpSpell(owner, gMonster[owner].target);
		gMonster[owner].inCombat = 1;
		NetMsg_SPELLACK(owner);
		CheckFriendlyTarget(owner);
		break;
	case ACTION_USE:
		ClearPCOrders(owner);
		OpUse(owner, gMonster[owner].target);
		gMonster[owner].inCombat = 1;
		NetMsg_USEACK(owner, slot);
		CheckFriendlyTarget(owner);
		break;
	case ACTION_STEAL:
		ClearPCOrders(owner);
		OpSteal(owner, gMonster[owner].target);
		gMonster[owner].inCombat = 1;
		NetMsg_STEALACK(owner);
		CheckFriendlyTarget(owner);
		break;
	case ACTION_BITE:
		ClearPCOrders(owner);
		OpBite(owner, gMonster[owner].target);
		gMonster[owner].inCombat = 1;
		NetMsg_FIGHTACK(owner);
		CheckFriendlyTarget(owner);
		break;
	case ACTION_HIDE:
		OpHide(owner);
		gMonster[owner].inCombat = 1;
		NetMsg_FIGHTACK(owner);
		CheckFriendlyTarget(owner);
		break;
	case ACTION_SPECOP:
		ClearPCOrders(owner);
		OpSpecOp(owner, gMonster[owner].target, mode);
		gMonster[owner].inCombat = 1;
		NetMsg_FIGHTACK(owner);
		CheckFriendlyTarget(owner);
		break;
	case ACTION_NONE:
		if (!InWeaponRange(owner, gMonster[owner].target))
			gMonster[owner].flags |= MONF_APPROACH;
		break;
	}
}

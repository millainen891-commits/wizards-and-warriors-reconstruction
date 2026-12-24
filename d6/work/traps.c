#include <stddef.h>
#include "effect.h"
#include "traps.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
#include "events.h"
#include "graphobj.h"
#include "model.h"
#include "aset.h"
#include "spells.h"
#include "soundfx.h"
#include "pctalk.h"
#include "palette.h"
#include "objext.h"
#include "asets.h"
#include "atqlist.h"
#include "combat.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6string.h"
#include "deep6.h"
#include "genenc.h"
#include "langutil.h"
#include "msgreq.h"
#include "pccreate.h"
#include "pcskill.h"
#include "scenload.h"
#include "treasure.h"
#include "winmain.h"

int gTrapsN;
i16 gTrapDevices[TRAP_NUMOF] = {0, 85, 266, 204, 314, 177, 373, 99, 220, 362, 414, 180, 282, 273};
Bmp16 *gTrapBack;
int gTrapButtI;
int gTrapButtN;
Bmp16 *gTrapStar;

Trap *gTrap[MAX_TRAPS];
extern int Random(int);

Trap *trapbuff;
Bmp16 *gTrapDev[4][9];
Bmp16 *gTrapButt[3][2];

TreasureRec tmpTreasure[MAX_TREASURE];

void OpenChestSFX(int i)
{
	vec3_t sound;

	if (gTerrObj[i]) {
		sound[0] = 0;
		sound[1] = gTerrObj[i]->model->height;
		sound[2] = PROPSFX_RANGE;
		NetMsg_SFX_Ex(Prop[gTerrObjData[i]]->sound, SFXKIND_PROP, i, sound);
	}
}

void SetCrateTreasure(int player, int tag, int row)
{
	int file, item, other, created, height;
	int object = tag & OBJID_INDEX;
	int bonus;
	vec3_t position;
	long i;
	TreasureRec *treasure;

	if (!gTerrObj[object])
		return;
	height = gTerrObj[object]->model->radius - 64.0f;
	if (height < 0)
		height = 0;
	VectorCopy(gTerrObj[object]->position, position);

	file = open("D6TREAS.DAT", O_RDONLY | O_BINARY);
	if (file == -1)
		D6Err("DEEP6: Error! Can't Open D6TREAS.DAT");
	lseek(file, row * sizeof(tmpTreasure), SEEK_SET);
	treasure = tmpTreasure;
	read(file, treasure, sizeof(tmpTreasure));
	close(file);

	bonus = Random(100) < pc[player].luck;
	if (OKHasTrait(player, TRAIT_GOLDDIGGER))
		bonus = 1;
	for (i = 0; i < MAX_TREASURE; i++) {
		if (treasure[i].type && Random(100) < treasure[i].chance) {
			switch (treasure[i].type) {
			case TREASURE_GOLD:
			case TREASURE_ITEM:
				item = DiceRoll(treasure[i].result.dice);
				if (bonus && Random(3) == 0) {
					other = DiceRoll(treasure[i].result.dice);
					if (other != item && Item[other].price > Item[item].price)
						item = other;
				}
				if (item) {
					created = PutItemInTheWorld(item, position, 16.0f, height, 0, 0);
					if (created != -1)
						NetMsg_ADDOEXT(object, created, OEXT_BOX);
				}
				break;
			case TREASURE_LIST:
				item = GetTreasureListItem(treasure[i].result.choices, treasure[i].chance1, treasure[i].chance2);
				if (bonus && Random(3) == 0) {
					other = GetTreasureListItem(treasure[i].result.choices, treasure[i].chance1, treasure[i].chance2);
					if (other != item && Item[other].price > Item[item].price)
						item = other;
				}
				if (item) {
					created = PutItemInTheWorld(item, position, 16.0f, height, 0, 0);
					if (created != -1)
						NetMsg_ADDOEXT(object, created, OEXT_BOX);
				}
				break;
			case TREASURE_EXP:
				TreasureDivvyExp(DiceRoll(treasure[i].result.dice), player, 1);
				break;
			case 5:
				break;
			}
		}
	}
}

void SetChestTreasure(int player, int tag, int row)
{
	int other, file;
	int object = tag & OBJID_INDEX;
	int item, bonus;
	TreasureRec *treasure;
	vec3_t position;
	long i;

	if (!gTerrObj[object])
		return;
	ATQAnimSet(gTerrObj[object], PROPSEQ_OPEN);
	OpenChestSFX(object);
	if (row <= 0) {
		GraphObj_HidePolys(gTerrObj[object], 1, 0);
		return;
	}
	VectorCopy(gTerrObj[object]->position, position);
	position[1] += 576.0;
	if (gTerrObjData[object] == PROP_TREASURECHEST)
		position[1] += 336.0;

	file = open("D6TREAS.DAT", O_RDONLY | O_BINARY);
	if (file == -1)
		D6Err("DEEP6: Error! Can't Open D6TREAS.DAT");
	lseek(file, row * sizeof(tmpTreasure), SEEK_SET);
	treasure = tmpTreasure;
	read(file, treasure, sizeof(tmpTreasure));
	close(file);

	bonus = Random(100) < pc[player].luck;
	if (OKHasTrait(player, TRAIT_GOLDDIGGER))
		bonus = 1;
	for (i = 0; i < MAX_TREASURE; i++) {
		if (treasure[i].type && Random(100) < treasure[i].chance) {
			switch (treasure[i].type) {
			case TREASURE_GOLD:
			case TREASURE_ITEM:
				item = DiceRoll(treasure[i].result.dice);
				if (bonus && Random(3) == 0) {
					other = DiceRoll(treasure[i].result.dice);
					if (other != item && Item[other].price > Item[item].price)
						item = other;
				}
				if (item) {
					item = BoxItemInTheWorld(item, position, gTerrObj[object]->rotation, 96);
					if (item != -1)
						NetMsg_ADDOEXT(object, item, OEXT_BOX);
				}
				break;
			case TREASURE_LIST:
				item = GetTreasureListItem(treasure[i].result.choices, treasure[i].chance1, treasure[i].chance2);
				if (bonus && Random(3) == 0) {
					other = GetTreasureListItem(treasure[i].result.choices, treasure[i].chance1, treasure[i].chance2);
					if (other != item && Item[other].price > Item[item].price)
						item = other;
				}
				if (item) {
					item = BoxItemInTheWorld(item, position, gTerrObj[object]->rotation, 96);
					if (item != -1)
						NetMsg_ADDOEXT(object, item, OEXT_BOX);
				}
				break;
			case TREASURE_EXP:
				TreasureDivvyExp(DiceRoll(treasure[i].result.dice), player, 1);
				break;
			case 5:
				break;
			}
		}
	}
}

void TrapSpell(int effect, int sound, int spell, vec3_t origin, int actor, int power)
{
	vec3_t target;
	mat3_t matrix;

	if (actor == -1)
		return;
	VectorCopy(gMonster[actor].position, target);
	target[1] += gMonster[actor].height * 3 / 4;
	VecBaseToDestDirMat(origin, target, matrix);
	if (sound)
		NetMsg_SFX_Ex(sound, SFXKIND_POINT, -1, origin);
	NetMsg_EFX(effect, origin, matrix, target, power, actor, ItemSpell(spell), 0, -1);
}

void TrapEffect(int player, int kind, int tag, int strength)
{
	int power = strength;
	int object, spell;

	if (!(tag & OBJID_ITEM) && !(tag & OBJID_PROP)) {
		D6Debug("DEEP6: Trap On Non-Item/Non-Prop Type Object!", 1);
		return;
	}
	object = tag & OBJID_INDEX;
	if (!gTerrObj[object]) {
		D6Debug("DEEP6: Trap Object Is NULL!", 1);
		return;
	}
	if (power < 1)
		power = 1;
	power = -power;
	switch (kind) {
	case TRAP_LOCK:
		break;
	case TRAP_POISONFANG:
		TrapSpell(EFX_VIPER, SFX_FREEZE, SPELL_VENOMBITE, gTerrObj[object]->position, player, power);
		break;
	case TRAP_SUMMONER:
		spell = power < 4 ? SPELL_SUMMONCREATURE : power < 9 ? SPELL_SUMMONUNDEAD : SPELL_SUMMONFIEND;
		TrapSpell(EFX_PARTICLECLOUD_RED, SFX_CONJURE2, spell, gTerrObj[object]->position, player, power);
		break;
	case TRAP_WHIRLWIND:
		TrapSpell(EFX_VORTEX, SFX_DERVISH, SPELL_WHIRLINGDERVISH, gTerrObj[object]->position, player, power);
		break;
	case TRAP_INFERNO:
		TrapSpell(EFX_FIREBOMB, SFX_FIREBALL, SPELL_FIREBOMB, gTerrObj[object]->position, player, power);
		break;
	case TRAP_MANALEAK:
		TrapSpell(EFX_PARTICLECLOUD_GOLD, SFX_TINKLE, SPELL_MANAVACUUM, gTerrObj[object]->position, player, power);
		break;
	case TRAP_DEATHSHEAD:
		TrapSpell(EFX_SKULL, SFX_DEATHHEAD, SPELL_FACEOFDEATH, gTerrObj[object]->position, player, power);
		break;
	case TRAP_STONEGRAVE:
		TrapSpell(EFX_GASBALL_ICE, SFX_FREEZE, SPELL_PETRIFICATION, gTerrObj[object]->position, player, power);
		break;
	case TRAP_GIANTSBREATH:
		TrapSpell(EFX_ICEBREATH, SFX_BLIZZARD, SPELL_ICEBREATH, gTerrObj[object]->position, player, power);
		break;
	case TRAP_MINIONSCURSE:
		TrapSpell(EFX_BLIND, SFX_TINKLE, SPELL_MINIONSCURSE, gTerrObj[object]->position, player, power);
		break;
	case TRAP_FIREBALL:
		TrapSpell(EFX_FLAMESTRIKE, SFX_FIREBALL, SPELL_FLAMESTRIKE, gTerrObj[object]->position, player, power);
		break;
	case TRAP_MAGICBLAST:
		TrapSpell(EFX_MMISSILE, SFX_MISSILE, SPELL_ELEMENTALMISSILE, gTerrObj[object]->position, player, power);
		break;
	case TRAP_SHOCKER:
		TrapSpell(EFX_SPARKBALL, SFX_SPARKS, SPELL_SHOCK, gTerrObj[object]->position, player, power);
		break;
	case TRAP_PAINWAVE:
		TrapSpell(EFX_GASBALL_PAIN, SFX_PAIN, SPELL_PAIN, gTerrObj[object]->position, player, power);
		break;
	}
}

void InitTrapMonster(int i, int request)
{
	IntrMonsterAnimSet(i, request, Anim_Ready(i, ASET_READY), -1, -1);
	gMonster[i].mode = MODE_ENTRY;
	gMonster[i].nextMode = MODE_ENTRY;
	gMonster[i].action = 0;
	gMonster[i].animation = gMonster[i].sequence;
	gMonster[i].timer = 0;
}

void FixTheTrap(int player, int index, int tag)
{
	vec3_t position, orientation;
	int request, object, i, choices[TRAP_NUMOF], n, monster;

	if (gTrap[index]->active == TRAPSTATE_FIXED)
		return;
	gTrap[index]->active = TRAPSTATE_FIXED;
	memset(gTrap[index]->result, 0, sizeof(gTrap[index]->result));
	gTrap[index]->kind = 0;
	gTrap[index]->attempts = 0;
	gTrap[index]->inspected = 0;
	if (Random(100) < gTrap[index]->noTrapChance)
		gTrap[index]->kinds = 0;
	if (!gTrap[index]->kinds) {
		if (Random(100) >= gTrap[index]->monsterChance || gTrap[index]->monster <= 0)
			return;
		object = tag & OBJID_INDEX;
		if (!gTerrObj[object])
			return;
		VectorCopy(gTerrObj[object]->position, position);
		VectorCopy(gTerrObj[object]->rotation, orientation);
		if (gTrap[index]->spawnType == TRAPSPAWN_CHEST)
			position[1] += 140.0;
		ATQAnimSet(gTerrObj[object], PROPSEQ_OPEN);
		OpenChestSFX(object);
		monster = ChestMonster(player, position, orientation, gTrap[index]->monster);
		if (monster) {
			request = ASET_ENTRY;
			if (gTrap[index]->spawnType == TRAPSPAWN_COFFIN)
				request = ASET_EXIT;
			InitTrapMonster(monster, request);
			if (gTrap[index]->spawnType == TRAPSPAWN_CHEST) {
				NetMsg_ADDOEXT(object, monster, OEXT_MONSTER);
				UpdateChestMonster(object);
			}
		}
		gTrap[index]->active = TRAPSTATE_OFF;
	} else {
		for (i = n = 0; i < TRAP_NUMOF; i++)
			if (gTrap[index]->kinds & (1 << i))
				choices[n++] = i;
		if (n > 0)
			gTrap[index]->kind = choices[Random(n)];
		else
			gTrap[index]->kinds = 0;
	}
}

void BlowTheTrap(int player, int index, int tag, int clear, int quiet)
{
	int kind;
	char message[256];

	if (!gTrap[index]->kinds)
		return;
	kind = gTrap[index]->kind;
	if (!kind)
		return;
	if (!quiet)
		NetMsg_PCTALK(player, PCTALK_OOPS, "");
	sprintf(message, spokestr[81], MyName(player), PrefixString(gTrapName[kind]), gTrapName[kind]);
	CombatMessage(0, message, 1000, COLOR_WHITE);
	TrapEffect(player, kind, tag, gTrap[index]->difficulty);
	if (clear) {
		gTrap[index]->kinds = 0;
		gTrap[index]->kind = 0;
	}
}

void OpenTheBox(int player, int tag, int trap, int item)
{
	int index = tag & OBJID_INDEX;
	PropRec *p;

	if (gTerrObj[index]) {
		if (tag & OBJID_PROP) {
			p = Prop[gTerrObjData[index]];
			if (p->flags & PROPF_CHEST)
				SetChestTreasure(player, tag, gTrap[trap]->treasure);
			else if (p->flags & PROPF_SWITCH)
				HitTheSwitch(player, tag, item, 1);
		} else if (tag & OBJID_ITEM)
			OpGetItem(player, index, 0);
		gTrap[trap]->active = TRAPSTATE_OFF;
	}
}

int DisarmSkill(int player, int difficulty)
{
	int level = ClassExpLevel(&pc[player], ROLE_ROGUE);
	int score;

	if (pc[player].role == ROLE_ROGUE) {
		score = 25 + pc[player].ability[ABILITY_DEXTERITY];
		if (level > 10)
			level = 10;
		score += 3 * level;
	} else if (level > 0) {
		score = 20 + pc[player].ability[ABILITY_DEXTERITY];
		if (level > 10)
			level = 10;
		score += 3 * level;
	} else {
		score = 5 + pc[player].ability[ABILITY_DEXTERITY];
		level = ClassExpLevel(&pc[player], ROLE_WARRIOR);
		if (level > 10)
			level = 10;
		score += 2 * level;
	}
	if (OKHasTrait(player, TRAIT_TRICKERY))
		score += 15;
	score += (SkillLevel(&pc[player], SKILL_TRAPS) - difficulty) * 10;
	if (score < 5)
		score = 5;
	else if (score > 95)
		score = 95;
	return score;
}

int InspectSkill(int player, int difficulty)
{
	int level = ClassExpLevel(&pc[player], ROLE_ROGUE);
	int score, chance;

	if (pc[player].role == ROLE_ROGUE) {
		score = 50;
		if (level > 10)
			level = 10;
		score += 2 * level;
	} else if (level > 0) {
		score = 50;
		if (level > 10)
			level = 10;
		score += 2 * level;
	} else {
		score = 15;
		level = ClassExpLevel(&pc[player], ROLE_WARRIOR);
	}
	if (level > 10)
		level = 10;
	score += level;
	if (OKHasTrait(player, TRAIT_TRICKERY))
		score += 15;
	chance = 10 * (SkillLevel(&pc[player], SKILL_TRAPS) - difficulty) + score;
	if (chance < 10)
		return 10;
	if (chance > 90)
		return 90;
	return chance;
}

void InitSpokeTraps(void)
{
	char name[80];
	int i;
	FILE *fp;

	sprintf(name, "D6TRAP%02d.DAT", gSpokeNumber);
	gTrapsN = 0;
	fp = fopen(name, "rb");
	if (!fp) {
		sprintf(zStr, "DEEP6: Open Error On %s", name);
		D6Err(zStr);
	}
	fseek(fp, 0, SEEK_SET);
	fread(&gTrapsN, sizeof(gTrapsN), 1, fp);
	if (gTrapsN >= MAX_TRAPS) {
		sprintf(zStr, "DEEP6: MAX TRAPS EXCEEDED");
		D6Err(zStr);
	}
	trapbuff = D6malloc(sizeof(Trap) * gTrapsN);
	for (i = 0; i < gTrapsN; i++) {
		gTrap[i] = &trapbuff[i];
		fseek(fp, (i + 1) * sizeof(Trap), SEEK_SET);
		fread(gTrap[i], sizeof(Trap), 1, fp);
	}
	fclose(fp);
}

void DoneSpokeTraps(void)
{
	free(trapbuff);
	gTrapsN = 0;
}

int IsTrapActive(int unused, int tag)
{
	int i;

	for (i = 0; i < gTrapsN; i++)
		if (gOBJTag[GetObjNum(gTrap[i]->object)] == tag) {
			if (gTrap[i]->active)
				return 1;
			break;
		}
	return 0;
}

void PryTheBox(int player, int tag, int strength, int careful)
{
	char name[80], message[256];
	int i, chance, success, difficulty, margin, object;

	for (i = 0; i < gTrapsN; i++) {
		object = GetObjNum(gTrap[i]->object);
		if (tag == gOBJTag[object]) {
			if (!gTrap[i]->active)
				return;
			if (gTrap[i]->active == TRAPSTATE_SET) {
				FixTheTrap(player, i, tag);
				if (!gTrap[i]->active)
					return;
			}

			difficulty = gTrap[i]->difficulty;
			margin = strength + 1 - difficulty;
			chance = 45 + 20 * margin;
			if (chance < 0)
				chance = 0;
			else if (chance > 95)
				chance = 95;

			success = 0;
			if (Random(100) < chance)
				success = 1;

			if (careful) {
				if (success)
					gTrap[i]->kinds = 0;
				else if (!Random(strength + 1))
					BlowTheTrap(player, i, tag, 0, 1);
			} else
				BlowTheTrap(player, i, tag, 0, 1);

			if (tag & OBJID_ITEM)
				strcpy(name, Item[gTerrObjData[tag & OBJID_INDEX]].alternateName);
			else if (tag & OBJID_PROP)
				strcpy(name, Prop[gTerrObjData[tag & OBJID_INDEX]]->name);
			else
				strcpy(name, spokestr[83]);

			if (success) {
				sprintf(message, spokestr[157], name);
				CombatMessage(0, message, 1000, COLOR_WHITE);
				OpenTheBox(player, tag, i, -1);
			} else {
				sprintf(message, spokestr[158], name);
				CombatMessage(0, message, 1000, COLOR_WHITE);
			}
			return;
		}
	}
}

void InspectTrap(int player, int trap)
{
	int kind, chance;

	gTrap[trap]->inspected |= 1 << player;
	gTrap[trap]->result[player] = 0;
	if (gTrap[trap]->kinds) {
		kind = gTrap[trap]->kind;
		chance = InspectSkill(player, gTrap[trap]->difficulty);
		if (Random(100) >= chance && kind <= 0)
			kind = 0;
		gTrap[trap]->result[player] = kind;
	}
}

void RateTrap(int player, int index, int tag)
{
	char name[80], message[256];

	if (!gTerrObj[tag & OBJID_INDEX])
		return;
	if (tag & OBJID_ITEM)
		strcpy(name, Item[gTerrObjData[tag & OBJID_INDEX]].alternateName);
	else if (tag & OBJID_PROP)
		strcpy(name, Prop[gTerrObjData[tag & OBJID_INDEX]]->name);
	else
		strcpy(name, spokestr[83]);
	sprintf(message, spokestr[82], MyName(player), name);
	CombatMessage(pc[player].owner, message, 1000, COLOR_WHITE);
}

void SetTrapDisarm(int i)
{
	int first = ASET_PICKINIT;

	gMonster[i].mode = MODE_DISARM;
	gMonster[i].nextMode = MODE_DISARM;
	gMonster[i].action = 0;
	gMonster[i].animation = first;
	IntrMonsterAnimSet(i, first, ASET_PICKLOOP, ASET_PICKLOOP, ASET_PICKLOOP);
}

int ExamineTrap(int player, int tag, int key, int *difficulty)
{
	int i;
	char message[256];

	*difficulty = 0;
	if (gMonster[player].mode != MODE_READY && gMonster[player].mode != MODE_MOVE)
		return -2;
	for (i = 0; i < gTrapsN; i++) {
		if (gOBJTag[GetObjNum(gTrap[i]->object)] != tag)
			continue;
		if (!gTrap[i]->active)
			break;
		if (gTrap[i]->active == TRAPSTATE_SET) {
			FixTheTrap(player, i, tag);
			if (!gTrap[i]->active)
				break;
		}
		if ((tag & OBJID_PROP) && (Prop[gTerrObjData[tag & OBJID_INDEX]]->flags & PROPF_SWITCH) &&
		    UsingTheRightKey(player, tag, key))
			gTrap[i]->kinds = 0;
		if (!gTrap[i]->kinds) {
			OpenTheBox(player, tag, i, key);
			return -2;
		}
		if (gTrap[i]->attempts < 0) {
			strcpy(message, spokestr[143]);
			CombatMessage(pc[player].owner, message, 1000, COLOR_WHITE);
			return -2;
		}
		if (!(gTrap[i]->inspected & (1 << player)))
			InspectTrap(player, i);
		RateTrap(player, i, tag);
		SetTrapDisarm(player);
		*difficulty = gTrap[i]->difficulty;
		return gTrap[i]->kind;
	}
	return -1;
}

int DisarmTheTrap(int player, int tag, int trap)
{
	int active, index = -1, i, points, kind;

	for (i = 0; i < gTrapsN; i++)
		if (gOBJTag[GetObjNum(gTrap[i]->object)] == tag && gTrap[i]->active)
			index = i;
	if (index != -1) {
		active = index;
		kind = gTrap[active]->kind;
		gTrap[active]->kinds = 0;
		if (trap > 0) {
			points = gTrap[active]->difficulty;
			points += 5;
			SkillPlus(player, SKILL_TRAPS, Random(points) + points);
		}

		NetMsg_PCTALK(player, PCTALK_DIDIT, "");
		if (!kind)
			sprintf(zStr, spokestr[115], MyName(player));
		else
			sprintf(zStr, spokestr[85], MyName(player), gTrapName[kind]);
		CombatMessage(0, zStr, 1000, COLOR_WHITE);
		OpenTheBox(player, tag, active, -1);
	}
	return 1;
}

int SetOffTheTrap(int player, int tag, int trap, int trip)
{
	int active, index = -1, kind, i, forced;

	for (i = 0; i < gTrapsN; i++)
		if (gOBJTag[GetObjNum(gTrap[i]->object)] == tag && gTrap[i]->active)
			index = i;
	if (index != -1) {
		active = index;
		kind = gTrap[active]->kind;
		gTrap[active]->attempts++;
		forced = 0;
		if (!(trip & TRIPF_OPENED) && !gTrap[active]->noForce &&
		    Random(gTrap[active]->attempts) > gTrap[active]->difficulty + 1)
			forced = 1;
		if (!kind) {
			if (forced) {
				if (trip & TRIPF_FORCE)
					sprintf(zStr, spokestr[141], MyName(player));
				else
					sprintf(zStr, spokestr[115], MyName(player));
			} else if (trip & TRIPF_OPENED)
				sprintf(zStr, spokestr[141], MyName(player));
			else if (Random(100) < 5 * gTrap[active]->attempts) {
				sprintf(zStr, spokestr[144], MyName(player));
				gTrap[active]->attempts = -1;
			} else {
				if (trip & TRIPF_FORCE)
					sprintf(zStr, spokestr[145], MyName(player));
				else
					sprintf(zStr, spokestr[84], MyName(player));
			}
			CombatMessage(pc[player].owner, zStr, 1000, COLOR_WHITE);
		} else {
			BlowTheTrap(player, active, tag, (trip & TRIPF_OPENED) | forced, 0);
			if (trip & TRIPF_OPENED) {
				sprintf(zStr, spokestr[142], MyName(player), Prop[gTerrObjData[tag & OBJID_INDEX]]->name);
				CombatMessage(pc[player].owner, zStr, 1000, COLOR_WHITE);
			}
		}
		if (!forced && !(trip & TRIPF_OPENED))
			return 0;
		OpenTheBox(player, tag, active, -1);
	}
	return 1;
}

#ifndef WW_COMBAT_H
#define WW_COMBAT_H

#include "d6types.h"
#include "dice.h"
#include "mathlib.h"

#define MAX_SPLITLANDDIR (8)
#define SPLITLAND_ALL (0xff)
#define SPLITLAND_SIDES (0xee)

void SkillPlus(int owner, int skill, int amount);
void PlayMonSound(int owner, int group);
int MonstersInRadius(const vec3_t center, float radius);
void CombatMessage(u32 destination, const char *text, int duration, int color);
int MonsterInvulnerable(int owner, int resistance);
int PCSpecialResist(PC *player, int type);
void ResetWeaponAttach(int owner, int item);
void SwapWeaponEquip(int owner);
void MONSwapWeaponEquip(int owner);
int NextHurlSlot(int owner);
void PCReQuiver(int owner);
int GoodBadMagic(int index);
void CureMonster(int target, int condition);
void ReversePolymorph(PC *player, int form);
void ApplyPolymorph(PC *player, int form);
void TreasureDivvyExp(int experience, int owner, int share);
int DamageMonster(int victim, int damage, int attacker, char *message, int sound, int resistance);
void MonsterSuicide(int owner, int report);
char *ItemName(int owner, int item, int slot, char *out);
int ItemSpell(int spell);
int DamageDice(int count, int sides, int bonus);
char *MyName(int owner);
void ManaFood(int owner, int amount);
void MonsterDisable(int owner, int duration);
void SetAffli(int owner, int index, int value);
void SetAffliAcc(int owner, int index, int value);
void OpHide(int owner);
void InitSpellAccum(void);
void DoneSpellAccum(void);
void CheckSpellAccum(void);
void SpellCollideAccum(int spell, int caster, int target, const vec3_t impact, float value, float divisor);
void SpellCollide(int spell, int caster, int target, const vec3_t impact);
void OpSpell(int owner, int target);
void OpUse(int owner, int target);
void OpSpecOp(int owner, int target, int mode);
void OpGiveItem(int owner, int target, int selected);
void OpBuySellItem(int owner, int target, int sell, int selected);
void OpBite(int owner, int target);
void OpFight(int owner, int target);
void PoisonMonster(int victim, int source, int strength, int interval, char *message);
void OutputRDMsg(void);
int ExecFight(int attacker, int victim, int secondHand, char *message);
int ExecMissileBomb(int item, int source, int target, const vec3_t impact, mat3_t matrix);
int ExecMissile(int attacker, int victim, char *message, int missed, int weapon, int ammo, int penetration,
	int hitBonus, int enchantLevel, Dice dice);
void OpSteal(int owner, int target);
void ExecSteal(int thief, int victim);
void SmashTheCrate(int owner, int target);
void ExecSmash(int actor, int target);
void OpGetItem(int owner, int object, int mode);
void OpReturnItem(int owner, int id);
int PCSplitLanding(int owner, int mover, int allowed, float distance, float clearance);
void SwapRider(int old, int replacement);
void DismountRider(int rider, int mount, int stop, int force);
void OpMount(int rider, int target);
void OpLatchProp(int owner, int target);
void MonsterCombatAI(int owner);

#endif

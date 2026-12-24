#ifndef WW_ATQLIST_H
#define WW_ATQLIST_H

#include "d6types.h"
#include "dice.h"

void ClearATQMonster(int owner, int all);
int ResetATQKev(int owner);
int ResetATQEvent(int owner);
int ResetATQEfx(int owner);
int ResetATQMsl(int owner);
int ResetATQSfx(int owner);
void ATQAnimSet(GraphObj *object, int sequence);
void ATQAnimEvent(int owner, int sequence, int target, int action, int value);
void ATQAnimMsl(int owner, int sequence, int target, int thrown, int item, float speed, int tracking, int
	regrowItem, int weapon, int ammo, int ammoSlot, int penetration, int hitBonus, int enchantLevel, Dice
	damage);
void ATQAnimEfx(int owner, int sequence, int target, int effect, int spell, int attachment, int flags);
void ATQAnimSfx(int owner, int sequence, int target, int sound);
void ATQAnimKev(int owner, int sequence, int frame, int target, int action, int item, int attachment, int
	sound);
void CheckATQAnimObjects(void);
void ATQCheck(void);
void InitATQList(void);

#endif

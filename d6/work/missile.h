#ifndef WW_MISSILE_H
#define WW_MISSILE_H

#include "d6types.h"
#include "dice.h"
#include "mathlib.h"

#define MAX_MISSILES (32)

#define MISSILEPHASE_LAUNCH (0)
#define MISSILEPHASE_FLY (2)
#define MISSILEPHASE_FALL (3)

#define MISSILEHIT_NONE (0)
#define MISSILEHIT_ACTOR (1)
#define MISSILEHIT_WORLD (2)
#define MISSILEHIT_ATTACHED (3)

#define MISSILERES_NONE (0)
#define MISSILERES_MISSED (1)
#define MISSILERES_HIT (2)
#define MISSILERES_EXPLODED (3)

struct Missile {
	GraphObj *gObj;
	mat3_t direction;
	float speed;
	i16 source;
	i16 target;
	i16 lastHit;
	i16 quantity;
	u8 variant;
	u8 missed;
	int item;
	int ammo;
	int penetration;
	int hitBonus;
	int enchantLevel;
	Dice damage;
	vec3_t normal;
	float distance;
	u8 unk_0068[4];
	u8 active;
	u8 collision;
	u8 phase;
	u8 tracking;
	int pitch;
	int yaw;
};

extern Missile gMissile[MAX_MISSILES];

void Missile_Launch(int source, int target, int item, GraphObj *object, int phase, vec3_t origin,
	int quantity, float speed, int track, int weapon, int ammo, int penetration, int hitBonus, int enchantLevel, Dice damage);
void Missile_Update(void);
void Missile_Init(void);
void Missile_Done(void);

#endif

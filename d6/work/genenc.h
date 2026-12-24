#ifndef WW_GENENC_H
#define WW_GENENC_H

#include "d6types.h"
#include "mathlib.h"
#include "monster.h"

extern i16 gFaunaSlot[MAX_FAUNA];
extern i16 gConjureSlot[MAX_CONJURE];
extern i16 gGenEncSlot[MAX_GENENC];
extern int gConjureTime[MAX_CONJURE];
extern int gConjureTurn[MAX_CONJURE];
extern int gGenEncTime;
extern int gGenEncDistance;
extern int gGenEncNextRoll;
extern int gGenEncIdx;
extern int gConjureIdx;
extern int gFaunaIdx;

void CheckFauna(int target);
int CountConjureMonsters(u32 owner);
void PurgeGenEncSlots(int count);
int ObjectSpaceOK(const vec3_t position, float radius, BSPFile *bsp);
int FindATarget(int fallback);
int BaseOOSight(BSPFile *bsp, const vec3_t position);
int WaterStatus(const vec3_t position);
int FindBanishDest(int actor, vec3_t dest);
void TrackTheMonsters(void);
void GenerateEncounter(int target, vec3_t center, int explicitPosition, int monRec, int flags, int maximum);
void SpawnMonster(int target, vec3_t position, vec3_t orientation, int monRec, float radius, int flags);
int ChestMonster(int target, vec3_t position, vec3_t orientation, int monRec);
void RollForRandomEncounter(int actor, int force);
int SummonMonsters(int source, int monRec, int maximum, vec3_t center, int yaw, int mode);
void InitGenEnc(void);

#endif

#ifndef WW_PCSKILL_H
#define WW_PCSKILL_H

#include "d6types.h"

#define SKILLMETER_WIDTH (18)
#define MAX_SKILLROW (10)

extern int gSkillMeter[SKILL_NUMOF];

int HasPCTrait(const PC *pc, unsigned trait);
int HasTrait(int actor, unsigned trait);
int OKHasTrait(int actor, unsigned trait);
void TakePCTrait(PC *pc, unsigned trait);
void GivePCTrait(PC *pc, unsigned trait);
int SkillMeter(PC *actor, int skill);
void LoadSkillMeters(PC *actor);
int PCSkillBook(PC *player, int index, int camera);

#endif

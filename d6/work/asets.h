#ifndef WW_ASETS_H
#define WW_ASETS_H

#include "d6types.h"

int ASetLoaded(GraphObj *object, int sequence);
int ASetRandom(int actor, int base, int count);
int ASetRandSeq(int actor, int base, int count, int *out);
void SetModelReadDefaults(int selector);
int Anim_ISReady(int sequence);
int Anim_Ready(int i, int fallback);
int Anim_Walk(int i, int fallback);
int Anim_Run(int i, int fallback);
int Anim_SwordSwing(int i, int fallback);
int Anim_Spell(int i, int fallback);
int Anim_Useitem(int i, int fallback);
int Anim_Throw(int i, int fallback);
int Anim_LBow(int i, int fallback);
int Anim_Wound(int i, int fallback);
int Anim_Death(int i, int fallback);
int Anim_DeadDown(int i, int fallback);
int Anim_Block(int i, int fallback);
int Anim_Steal(int index, int fallback);
int Anim_TakeOff(int i, int unused_sequence);
int Anim_Landing(int i, int unused_sequence);
int Anim_Breath(int i, int fallback);
int Anim_Talk(int i, int fallback);

#endif

#ifndef WW_EFX_H
#define WW_EFX_H

#include "d6types.h"
#include "effect.h"

extern int g_EFX_Frame_Count;
extern int g_EFXRAM;
extern Effect *gEffect[MAX_EFX];
extern Fireball *gFirebomb;
extern Fireball *gFireball;

int FindEffectSlot(void);
void DrawSpellEFX(Camera *context);
void EFX_End(int i);
void HandleSpellEFX(Camera *camera);
void ClearEFX(void);
void InitEFX(void);
void DoneEFX(void);

#endif

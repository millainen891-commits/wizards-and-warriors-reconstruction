#ifndef WW_PART_SYS_H
#define WW_PART_SYS_H

#include "d6types.h"
#include "mathlib.h"
#include "pal16.h"

extern int g_numCircleFrames;
extern Pal16 *g_particle_Pal16;
extern Pal16 *g_expanim_Pal16;
extern Pal16 *g_rainbow_Pal16;
extern int g_curframe;
void Load256SmokeMap(const char *name, int index);
void Particle_Project(Camera *camera, const vec3_t pos, vec3_t screen);
void CircleParticleTrans50(Camera *camera, const vec3_t screen, float size, u8 color, const Pal16 *palette);
void FillParticleNoTrans(Camera *camera, const vec3_t screen, float size, u8 color, const Pal16 *palette);

#endif

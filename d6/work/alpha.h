#ifndef WW_ALPHA_H
#define WW_ALPHA_H

#include "d6types.h"
#include "mathlib.h"

void Alpha_Init(void);
Alpha *Alpha_Load(const char *name);
void Alpha_Free(Alpha *alpha);
void Alpha_DrawSpriteFixedSize(Alpha *alpha, Camera *camera, const vec3_t pos, float width, float height);
void Alpha_DisplaySpriteFixedSize(Alpha *alpha, Camera *camera, const vec3_t pos, float width, float height);
void Alpha_DrawSprite(Alpha *alpha, Camera *camera, const vec3_t pos, float width, float height);
void Alpha_DisplaySprite(Alpha *alpha, Camera *camera, const vec3_t pos, float width, float height);

#endif

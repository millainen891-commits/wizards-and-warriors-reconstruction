#ifndef WW_STARS_H
#define WW_STARS_H

#include "d6types.h"
#include "canvas.h"

extern int gMoonOrbit;

void StarsSetColors(u32 sky, u32 maximum, float brightness);
void StarsInit(u32 format);
void StarsDraw(Canvas *canvas, Camera *camera);
void SunMoonDraw(Canvas *canvas, Camera *camera);

#endif

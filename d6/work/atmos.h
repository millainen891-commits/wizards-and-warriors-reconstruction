#ifndef WW_ATMOS_H
#define WW_ATMOS_H

#include "d6types.h"
#include "canvas.h"

extern int gWeather;
extern int gWaterPhase;

void InitAtmos(void);
void HandleWeather(Canvas *canvas, Camera *camera);
void HandleSky(Canvas *canvas, Camera *camera);

#endif

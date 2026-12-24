#ifndef WW_RAIN_H
#define WW_RAIN_H

#include "d6types.h"
#include "canvas.h"

void RainInit(int format);
void RainDraw(Canvas *canvas, Camera *camera, int direction, int strength, int count, int temperature, int
	velocity, int length);

#endif

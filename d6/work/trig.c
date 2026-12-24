#include <math.h>
#include "trig.h"

float gCos[ANGLE_360], gSin[ANGLE_360];

void BuildTrigTables(void)
{
	int i;

	for (i = 0; i < ANGLE_360; i++) {
		gSin[i] = sin(i * 6.28 / ANGLE_360);
		gCos[i] = cos(i * 6.28 / ANGLE_360);
	}
}

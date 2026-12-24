#ifndef WW_TRIG_H
#define WW_TRIG_H

#include "d6types.h"

#define ANGLE_360 (1024)
#define ANGLE_270 (768)
#define ANGLE_180 (512)
#define ANGLE_90 (256)
#define ANGLE_45 (128)
#define ANGLE_MASK (1023)

extern float gCos[ANGLE_360];
extern float gSin[ANGLE_360];

void BuildTrigTables(void);

#endif

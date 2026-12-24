#ifndef WW_PATH_H
#define WW_PATH_H

#include "d6types.h"
#include "mathlib.h"

#define PATHEXCL_LAND (1)
#define PATHEXCL_WATER (2)
#define PATHEXCL_GROUND (4)
#define PATHEXCL_HEIGHT (8)

struct PathRequest {
	vec3_t next;
	float range;
	vec3_t lastDest;
	float lastDestRadius;
	vec3_t dest;
	float destRadius;
	int timer;
	int waitTime;
	i16 destNav;
	i16 lastNav;
	i16 destTnav;
	i16 lastTnav;
	i16 linkNav;
	i16 waitNav;
};

#endif

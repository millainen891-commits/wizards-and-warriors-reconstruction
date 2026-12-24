#ifndef WW_LIGHT_H
#define WW_LIGHT_H

#include "d6types.h"
#include "mathlib.h"

#define MAX_DLIGHTS (32)
#define MAX_PTLIGHTS (48)
#define MAX_LIGHT_CHANGES (256)
#define LLIST_SIZE (96)

#define DLIGHT_BACKUP (0x80000000)

struct DynLight {
	float radius;
	float intensity;
	vec3_t rgb;
	vec3_t position;
};

struct ColoredLight {
	float radius;
	int style;
	vec3_t position;
	float red;
	float green;
	float blue;
	LightObj *object;
};

struct LightObj {
	vec3_t position;
	int id;
	ColoredLight *owner;
	BSPFile *world;
	LightObj *prev;
	LightObj *next;
};

struct LightChange {
	u32 index;
	i16 delta;
};

struct PointLight {
	PointLight *next;
	int count;
	LightChange changes[MAX_LIGHT_CHANGES];
	u8 active;
};

#endif

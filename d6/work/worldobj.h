#ifndef WW_WORLDOBJ_H
#define WW_WORLDOBJ_H

#include "bspfile.h"
#include "vector.h"

#define MAX_WORLDOBJECTS (5120)
#define MAX_WORLDTAGS (5360)
#define MAX_TNAV_LOOKUP (2000)
#define MAX_PROPS (256)

#define WORLDREC_BSP ('B')
#define WORLDREC_ITEM ('I')
#define WORLDREC_MONSTER ('M')
#define WORLDREC_NAV ('N')
#define WORLDREC_PROP ('P')
#define WORLDREC_STATIC ('F')

#define WORLDREC_TYPE(tag) ((tag) & 255)
#define WORLDREC_NUMBER(tag) \
	((((tag) >> 8 & 255) - '0') * 100 + \
	 (((tag) >> 16 & 255) - '0') * 10 + \
	 (((tag) >> 24 & 255) - '0'))

typedef struct {
	int tag;
	vec3_t position;
	vec3_t rotation;
	int unk_001C;
	i8 param[4];
	i16 unk_0024[6];
	char name[16];
} WorldObjRec;

typedef struct {
	int tag;
	vec3_t position;
	vec3_t rotation;
	int unk_001C;
	float clearance;
	i16 neighbours[MAX_NAVLINKS];
	u16 flags;
	u16 id;
	u8 unk_0034[12];
} WorldNavRec;

#endif

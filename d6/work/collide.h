#ifndef WW_COLLIDE_H
#define WW_COLLIDE_H

#include "d6types.h"
#include "mathlib.h"

#define SPLIT_EPSILON (0.0001)
#define DIST_EPSILON (0.03125)

#define SPLIT_FRONT (0)
#define SPLIT_BACK (1)
#define SPLIT_FRONTBACK (2)
#define SPLIT_BACKFRONT (3)

#define HITTYPE_HULL (0)
#define HITTYPE_WATER (1)
#define HITTYPE_AIR (2)
#define HITTYPE_BAD (3)
#define HITTYPE_NONSOLID (4)
#define HITTYPE_EMPTY2SOLID (3)
#define HITTYPE_SOLID2EMPTY (4)

#define HITPLANE_START (-1)
#define HITPLANE_NONE (-2)

#define CLIP_WALL (0x01)
#define CLIP_FLOOR (0x02)
#define CLIP_SOLID (0x08)
#define CLIP_CREASE (0x10)
#define CLIP_PLANE (0x20)
#define CLIP_SLOPE (0x40)
#define CLIP_ENTITY (0x80)

#define COLLIDE_INBSP (0x01)
#define COLLIDE_INBOUNDS (0x02)
#define COLLIDE_HIT (0x04)
#define COLLIDE_WALL (0x08)

u8 StopAtBSPCollision(BSPFile *bsp, vec3_t from, vec3_t to, int model);
int collide_seg2world(Terrain *terrain, vec3_t from, vec3_t to, u8 slide, int adjust, float height);
void ClipBSPBound(BSPFile *bsp, vec3_t start, vec3_t end);
int CameraHit(Terrain *terrain, vec3_t from, vec3_t end, u8 slide, int unused, int hull);
int CameraHitBad(Terrain *terrain, vec3_t from, vec3_t end, u8 slide, int unused, int hull);
int CameraHitNonSolid(Terrain *terrain, vec3_t from, vec3_t end, u8 slide, int unused, int hull);
int CameraHitWater(Terrain *terrain, vec3_t from, vec3_t end, u8 slide, int unused, int hull, float height);
int CameraHitAir(Terrain *terrain, vec3_t from, vec3_t end, u8 slide, int unused, int hull, float height);
float Collide_BspWaterY(vec3_t point);
int IsLiquid(vec3_t point);

#endif

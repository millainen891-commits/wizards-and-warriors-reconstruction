#ifndef WW_ROTOBJ_H
#define WW_ROTOBJ_H

#include "d6types.h"
#include <stdio.h>
#include "mathlib.h"

#define MAX_ROTOBJBSP (16)
#define MAX_ROTOBJS (32)

#define ROTBSP_WARSHIP (0)
#define ROTBSP_SHIPWRECK (1)
#define ROTBSP_RAFT (2)

#define ROTOBJ_NORMAL (0x01)
#define ROTOBJ_WARSHIP (0x02)

#define PHYSBODY_BOB (0)
#define PHYSBODY_PITCH (1)
#define PHYSBODY_ROLL (2)
#define PHYSBODY_IMPULSE (3)

struct RotObj {
	BSPFile *bsp;
	GraphObj *object;
	int flags;
	float bob;
	PhysicsBody *bobBody;
	float roll;
	PhysicsBody *rollBody;
	float pitch;
	PhysicsBody *pitchBody;
	float impulse;
	PhysicsBody *impulseBody;
	int steering;
};

struct PhysicsBody {
	float startVelocity;
	float finalVelocity;
	float distance;
	float acceleration;
	float time;
	float direction;
	float velocity;
};

extern BSPFile *g_RotObjBSP[MAX_ROTOBJBSP];
extern RotObj *g_RotObjList[MAX_ROTOBJS];
extern int g_nRotObjs;

void NewRotObject(GraphObj *object, BSPFile *bsp, int flags);
void FreeRotObject(GraphObj *object);
void World2RotObjTrans(RotObj *rot, const vec3_t world, vec3_t out);
void RotObj2WorldTrans(RotObj *rot, const vec3_t local, vec3_t out);
int Rotate_RotObj(RotObj *rot, float rotation, int hull, float *yaw);
int Move_RotObj(RotObj *rot, const vec3_t motion, int hull, vec3_t out);
int GatherRotObjects(const vec3_t start, const vec3_t end);
int RotObjectLadder(Monster *monster, const vec3_t pos, float *speed);
void RotObj_SetPhysics(RotObj *rot);
int MountedOnBoat(const Monster *monster);
int RObj_FindFreeSpace(RotObj *rot, const vec3_t point, vec3_t out);
void RObj_Write(RotObj *rot, FILE *file);
void RObj_Read(RotObj *rot, FILE *file);
int RObj_ValidArea(vec3_t point);

#endif

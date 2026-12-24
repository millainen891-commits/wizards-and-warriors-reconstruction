#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "graphobj.h"
#include "model.h"
#include "terrain.h"
#include "bsp_phys.h"
#include "collide.h"
#include "d6glob.h"
#include "frate.h"
#include "obj_phys.h"
#include "olist.h"
#include "pushy.h"
#include "vector.h"
#include "rotobj.h"

#define MAX_MOVELIST (64)
#define RHULL_NUMOF (4)
#define FREEDIR_NUMOF (10)
#define FREEDIST_STEP (16)
#define MAX_FREEDIST (64)
#define MAX_LADDERSPEED (4000)

typedef struct {
	int isMonster;
	int monster;
	GraphObj *object;
	vec3_t position;
	vec3_t monsterPosition;
} MoveObj;

static int robj_hitfound;

static int robj_hitplane;

static float PhysicsBody_GetAcceleration(PhysicsBody *body)
{
	return (body->finalVelocity - body->velocity) / body->time;
}

float PhysicsBody_GetAccelerationByDist(PhysicsBody *body, float distance)
{
	return (body->finalVelocity * body->finalVelocity - body->velocity * body->velocity) / (2.0f * distance);
}

static float PhysicsBody_GetTime(PhysicsBody *body)
{
	return (body->finalVelocity - body->velocity) / body->acceleration;
}

static float PhysicsBody_GetFinalVelocity(PhysicsBody *body, float time)
{
	return body->acceleration * time + body->velocity;
}

float PhysicsBody_GetInitialVelocity(float distance, float time, float finalVelocity)
{
	return 2.0f * (distance / time) - finalVelocity;
}

static float PhysicsBody_GetDistance(PhysicsBody *body, float time)
{
	return (body->acceleration * 0.5f) * (time * time) + body->velocity * time;
}

BSPFile *g_RotObjBSP[MAX_ROTOBJBSP];
RotObj *g_RotObjList[MAX_ROTOBJS];
MoveObj g_MoveList[MAX_MOVELIST];
int g_NumRotObjBSP = 0;
int g_nRotObjs = 0;
RotObj *g_RotObjSkip = NULL;
int g_NumMoveList = 0;
static int s_nCorners[2] = { 0, 0 };
static vec3_t rhull_norms[RHULL_NUMOF] = {
	{ 0, 0, 1 },
	{ 0, 0, -1 },
	{ 1, 0, 0 },
	{ -1, 0, 0 }
};

static float rhull_dists[RHULL_NUMOF] = { 0, 0, 0, 0 };
static int rhull_nodes[RHULL_NUMOF][2] = {
	{ CONTENTS_EMPTY, 1 },
	{ CONTENTS_EMPTY, 2 },
	{ CONTENTS_EMPTY, 3 },
	{ CONTENTS_EMPTY, CONTENTS_SOLID }
};

static vec3_t s_vFreeDirs[FREEDIR_NUMOF] = {
	{ 0, 1, 0 },
	{ 1, 0, 0 },
	{ -1, 0, 0 },
	{ 0, 0, 1 },
	{ 0, 0, -1 },
	{ 1, 0, 1 },
	{ -1, 0, -1 },
	{ 1, 0, -1 },
	{ -1, 0, 1 },
	{ 0, -1, 0 }
};

static float *robj_hitpoint;
static int robj_splitval;
extern void asm_rotate_vec(const vec3_t, vec3_t, const mat3_t);

void PhysicsBody_Handle(PhysicsBody *body, float frametime, float impulse, int mode)
{
	float time, velocity;

	switch (mode) {
	case PHYSBODY_BOB:
	case PHYSBODY_PITCH:
	case PHYSBODY_ROLL:
		time = PhysicsBody_GetTime(body);
		if (time <= frametime) {
			frametime -= time;
			if (body->finalVelocity < body->startVelocity) {
				body->distance += PhysicsBody_GetDistance(body, time) * body->direction;
				body->direction = -body->direction;
			} else {
				body->distance = 0;
			}
			velocity = body->finalVelocity;
			body->finalVelocity = body->startVelocity;
			body->startVelocity = velocity;
			body->velocity = body->startVelocity;
			body->acceleration = PhysicsBody_GetAcceleration(body);
			PhysicsBody_Handle(body, frametime, impulse, mode);
		} else {
			body->distance += PhysicsBody_GetDistance(body, frametime) * body->direction;
			body->velocity = PhysicsBody_GetFinalVelocity(body, frametime);
			return;
		}
	}
}

static void PhysicsBody_Init(PhysicsBody *body, int mode)
{
	switch (mode) {
	case PHYSBODY_BOB:
		body->startVelocity = 250;
		body->finalVelocity = 0;
		body->velocity = body->startVelocity;
		body->time = 1;
		body->acceleration = PhysicsBody_GetAcceleration(body);
		body->distance = 0;
		body->direction = 1;
		break;
	case PHYSBODY_ROLL:
		body->startVelocity = 10;
		body->finalVelocity = 0;
		body->velocity = body->startVelocity;
		body->time = 1.5f;
		body->acceleration = PhysicsBody_GetAcceleration(body);
		body->distance = 0;
		body->direction = 1;
		break;
	case PHYSBODY_PITCH:
		body->startVelocity = 3;
		body->finalVelocity = 0;
		body->velocity = body->startVelocity;
		body->time = 2;
		body->acceleration = PhysicsBody_GetAcceleration(body);
		body->distance = 0;
		body->direction = 1;
		break;
	case PHYSBODY_IMPULSE:
		body->startVelocity = 0;
		body->finalVelocity = 10;
		body->velocity = body->startVelocity;
		body->time = 0.75f;
		body->acceleration = PhysicsBody_GetAcceleration(body);
		body->distance = 0;
		body->direction = 1;
		break;
	default:
		body->startVelocity = 250;
		body->finalVelocity = 0;
		body->velocity = body->startVelocity;
		body->time = 1;
		body->acceleration = PhysicsBody_GetAcceleration(body);
		body->distance = 0;
		body->direction = 0;
		break;
	}
}

void NewRotObject(GraphObj *object, BSPFile *bsp, int flags)
{
	RotObj *rot;

	rot = malloc(sizeof(RotObj));
	rot->bob = 0;
	rot->roll = 0;
	rot->pitch = 0;
	rot->flags = flags;
	rot->bsp = bsp;
	rot->object = object;
	if (flags & ROTOBJ_WARSHIP) {
		rot->bobBody = malloc(sizeof(PhysicsBody));
		rot->pitchBody = malloc(sizeof(PhysicsBody));
		rot->rollBody = malloc(sizeof(PhysicsBody));
		rot->impulseBody = malloc(sizeof(PhysicsBody));
		rot->steering = 1;
		PhysicsBody_Init(rot->bobBody, PHYSBODY_BOB);
		PhysicsBody_Init(rot->pitchBody, PHYSBODY_PITCH);
		PhysicsBody_Init(rot->rollBody, PHYSBODY_ROLL);
		PhysicsBody_Init(rot->impulseBody, PHYSBODY_IMPULSE);
	} else {
		rot->bobBody = NULL;
		rot->pitchBody = NULL;
		rot->rollBody = NULL;
	}
	object->rot = rot;
}

void FreeRotObject(GraphObj *object)
{
	if (object->rot) {
		if (object->rot->bobBody)
			free(object->rot->bobBody);
		if (object->rot->pitchBody)
			free(object->rot->pitchBody);
		if (object->rot->rollBody)
			free(object->rot->rollBody);
		free(object->rot);
	}
	object->rot = NULL;
}

void World2RotObjTrans(RotObj *rot, const vec3_t world, vec3_t out)
{
	mat3_t matrix, inverse;

	Identity(matrix);
	Identity(inverse);
	Mat3_RotateY(matrix, rot->object->rotation[1]);
	Mat3_TransposeCopy(matrix, inverse);
	VectorSubtract(world, rot->object->position, out);
	VectorScale(out, 1 / BSP_SCALE, out);
	asm_rotate_vec(out, out, inverse);
}

void RotObj2WorldTrans(RotObj *rot, const vec3_t local, vec3_t out)
{
	mat3_t matrix;

	Identity(matrix);
	Mat3_RotateY(matrix, rot->object->rotation[1]);
	asm_rotate_vec(local, out, matrix);
	VectorScale(out, BSP_SCALE, out);
	VectorAdd(rot->object->position, out, out);
}

static void SetPushList(void)
{
	int i;
	MoveObj *move;
	GraphObj *object;

	g_pushlist = NULL;
	for (i = 0, move = g_MoveList; i < g_NumMoveList; i++, move++) {
		move->object->pushNext = NULL;
		if (!g_pushlist) {
			g_pushlist = move->object;
		} else {
			object = g_pushlist;
			while (object->pushNext) {
				if (object == move->object)
					return;
				object = object->pushNext;
			}
			object->pushNext = move->object;
		}
	}
}

static void ResetMoveListObjects(void)
{
	int i;
	MoveObj *move;

	for (i = 0, move = g_MoveList; i < g_NumMoveList; i++, move++) {
		if (move->isMonster) {
			RemOList(move->object, gMonster[move->monster].position);
			VectorCopy(move->position, move->object->position);
			VectorCopy(move->monsterPosition, gMonster[move->monster].position);
			GraphObj_CalcCollBase(move->object, gMonster[move->monster].position);
			AddOList(move->object, gMonster[move->monster].position);
			if (gMonster[move->monster].mountSlot != -1)
				SetMonsterMount(move->monster, gMonster[move->monster].mountSlot);
		} else {
			RemOList(move->object, move->object->position);
			VectorCopy(move->position, move->object->position);
			Terrain_MoveObject(gTerrain, move->object, move->object->position);
			GraphObj_CalcCollBase(move->object, move->object->position);
			AddOList(move->object, move->object->position);
		}
	}
}

static void AddObjectToMoveList(GraphObj *object, int monster)
{
	int i;
	MoveObj *move;

	for (i = 0, move = g_MoveList; i < g_NumMoveList; i++, move++) {
		if (move->object == object)
			return;
	}
	move = &g_MoveList[g_NumMoveList++];
	if (object->objID & OBJID_MONSTER) {
		move->isMonster = 1;
		move->object = object;
		move->monster = monster;
		VectorCopy(object->position, move->position);
		VectorCopy(gMonster[monster].position, move->monsterPosition);
	} else {
		move->isMonster = 0;
		move->object = object;
		VectorCopy(object->position, move->position);
	}
}

static int MoveGraphObj(GraphObj *obj, const vec3_t motion)
{
	int index, moved;
	vec3_t from, to, delta;

	delta[0] = delta[1] = delta[2] = 0;
	index = obj->objID & OBJID_INDEX;
	if (obj->objID & OBJID_MONSTER) {
		RemOList(obj, gMonster[index].position);
		VectorCopy(gMonster[index].position, from);
	} else {
		RemOList(obj, obj->position);
		VectorCopy(obj->position, from);
	}
	VectorAdd(from, motion, to);
	if (collide_seg2world(gTerrain, from, to, 0, 0, 0) & COLLIDE_HIT) {
		moved = 0;
		goto done;
	}
	if (object_weight(obj) == 0) {
		moved = 0;
		goto done;
	}
	if (obj->objID & OBJID_MONSTER) {
		VectorCopy(to, from);
		to[1] += gMonster[index].height;
		if (collide_seg2world(gTerrain, from, to, 0, 0, 0) & COLLIDE_HIT) {
			moved = 0;
			goto done;
		}
	}
	VectorCopy(motion, delta);
	moved = 1;
done:
	if (moved == 1 && g_NumMoveList < MAX_MOVELIST) {
		AddObjectToMoveList(obj, index);
	} else {
		delta[0] = delta[1] = delta[2] = 0;
		moved = 0;
	}
	if (obj->objID & OBJID_MONSTER) {
		VectorAdd(gMonster[index].position, delta, gMonster[index].position);
		GraphObj_CalcCollBase(obj, gMonster[index].position);
		AddOList(obj, gMonster[index].position);
		if (gMonster[index].mountSlot != -1)
			SetMonsterMount(index, gMonster[index].mountSlot);
	} else {
		VectorAdd(obj->position, delta, obj->position);
		Terrain_MoveObject(gTerrain, obj, obj->position);
		GraphObj_CalcCollBase(obj, obj->position);
		AddOList(obj, obj->position);
	}
	return moved;
}

extern int RotObj_RotateCollide(RotObj *, float, RotObj *), RotObj_MoveCollide(RotObj *, const vec3_t, RotObj *);
extern int RotObj_MoveIsValid(RotObj *, const vec3_t);

int Rotate_RotObj(RotObj *rot, float rotation, int hull, float *yaw)
{
	vec3_t start, world, end, local;
	float saved, height, degrees;
	GraphObj *obj, *next;
	int hit, z, cz, cx, x, index, entity;
	mat3_t matrix, inverse, reverse, turn;

	g_NumMoveList = 0;
	if (!rot)
		return 0;
	entity = rot->bsp->dmodels->entity;
	VectorCopy(rot->object->position, rot->bsp->origin);
	g_pushlist = NULL;
	Identity(matrix);
	Identity(inverse);
	Identity(turn);
	Identity(reverse);
	g_collNumSkipObj = 1;
	g_collSkipObj[0] = rot->object;
	g_RotObjSkip = rot;
	degrees = floor(rotation + 0.5);
	if (degrees == 0)
		goto blocked;
	if (rot->flags & ROTOBJ_WARSHIP) {
		if (rotation > 0)
			rot->impulse = 1;
		else
			rot->impulse = -1;
	}
	Mat3_RotateY(matrix, rot->object->rotation[1]);
	Mat3_TransposeCopy(matrix, inverse);
	Mat3_RotateY(turn, degrees);
	Mat3_TransposeCopy(turn, reverse);
	OListXZ(rot->object->position, &cx, &cz);
	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			obj = OListHeadXZ(x, z);
			for (next = obj; next; next = next->oNext)
				next->link = NULL;
			while (obj) {
				if (obj == rot->object || obj->link || (obj->type & OBJTYPE_TREE) ||
					obj->model->radius < 1 || (obj->flags & OBJF_FIXED) || object_weight(obj) == 0)
					goto nextObject;
				if (obj->rot) {
					if (RotObj_RotateCollide(rot, degrees, obj->rot))
						goto blocked;
					goto nextObject;
				}
				index = obj->objID & OBJID_INDEX;
				obj->link = obj;
				if (obj->objID & OBJID_MONSTER) {
					if (!gMonster[index].active || gMonster[index].status >= STATUS_DEAD || gMonster[index].mount != -1)
						goto nextObject;
					height = gMonster[index].height / BSP_SCALE;
					VectorCopy(gMonster[index].position, world);
				} else {
					if (!(obj->objID & OBJID_ITEM) && !(obj->objID & OBJID_PROP))
						goto nextObject;
					height = 0;
					VectorCopy(obj->position, world);
				}
				World2RotObjTrans(rot, world, local);
				VectorCopy(local, start);
				end[0] = end[2] = 0;
				end[1] = -1;
				rot->bsp->entities[entity].type = 0;
				hit = rotobj_hitmodel(rot->bsp, rot->bsp->dmodels, start, end, height, hull);
				if (hit == ENTHIT_SOLID)
					goto nextObject;
				if (hit <= ENTHIT_NONE) {
					asm_rotate_vec(local, end, reverse);
					VectorSubtract(end, local, end);
					rot->bsp->entities[entity].type = 0;
					hit = rotobj_hitmodel(rot->bsp, rot->bsp->dmodels, local, end, height, hull);
					if (hit == ENTHIT_SOLID || hit <= ENTHIT_NONE)
						goto nextObject;
				}
				RotObj2WorldTrans(rot, local, start);
				asm_rotate_vec(local, end, turn);
				RotObj2WorldTrans(rot, end, end);
				saved = rot->object->rotation[1];
				rot->object->rotation[1] += degrees;
				if (RObj_FindFreeSpace(rot, end, end)) {
					rot->object->rotation[1] = saved;
					VectorSubtract(end, start, end);
					MoveGraphObj(obj, end);
				} else {
					rot->object->rotation[1] = saved;
				}
nextObject:
				obj = FindOListNext(obj);
			}
		}
	}
	*yaw = rot->object->rotation[1] + degrees;
	g_collNumSkipObj = 0;
	g_RotObjSkip = NULL;
	SetPushList();
	return 1;
blocked:
	g_collNumSkipObj = 0;
	g_RotObjSkip = NULL;
	ResetMoveListObjects();
	return 0;
}

int Move_RotObj(RotObj *rot, const vec3_t motion, int hull, vec3_t out)
{
	int cz, hit, index;
	mat3_t matrix;
	vec3_t back, saved, world, move, end, local, start;
	float height;
	int dir, z, x, i, corner, entity, cx;
	mat3_t inverse;
	int angle;
	GraphObj *next, *obj;

	g_NumMoveList = 0;
	if (!rot)
		return 0;
	entity = rot->bsp->dmodels->entity;
	VectorCopy(out, rot->object->position);
	VectorCopy(rot->object->position, rot->bsp->origin);
	g_pushlist = NULL;
	Identity(matrix);
	Identity(inverse);
	g_collNumSkipObj = 1;
	g_collSkipObj[0] = rot->object;
	g_RotObjSkip = rot;
	Mat3_RotateY(matrix, rot->object->rotation[1]);
	Mat3_TransposeCopy(matrix, inverse);
	VectorScale(motion, 1 / BSP_SCALE, move);
	asm_rotate_vec(move, back, inverse);
	VectorScale(back, -1.0f, back);
	if ((rot->flags & ROTOBJ_WARSHIP) && !RotObj_MoveIsValid(rot, move)) {
		g_collNumSkipObj = 0;
		g_RotObjSkip = NULL;
		ResetMoveListObjects();
		index = rot->object->objID & OBJID_INDEX;
		corner = -1;
		for (i = 0; i < 2; i++) {
			if (!s_nCorners[i]) {
				if (corner == -1)
					corner = i;
				else
					corner = -2;
			}
		}
		switch (corner) {
		case 1:
			dir = -1;
			break;
		case 0:
			dir = 1;
			break;
		default:
			dir = rot->steering;
			break;
		}
		rot->steering = dir;
		if (rot->steering) {
			if (rot->steering < 0) {
				angle = g_sysframetime * -96.0f;
				if (angle > -1)
					angle = -1;
			} else {
				angle = g_sysframetime * 96.0f;
				if (angle < 1)
					angle = 1;
			}
			angle += (int)gMonster[index].rotation[1];
			MonsterRotate(index, angle);
		}
		return 0;
	}
	OListXZ(rot->object->position, &cx, &cz);
	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			obj = OListHeadXZ(x, z);
			for (next = obj; next; next = next->oNext)
				next->link = NULL;
			while (obj) {
				if (obj == rot->object || obj->link || (obj->type & OBJTYPE_TREE) ||
					obj->model->radius < 1 || (obj->flags & OBJF_FIXED) || object_weight(obj) == 0)
					goto nextObject;
				if (obj->rot) {
					if (RotObj_MoveCollide(rot, move, obj->rot))
						goto blocked;
					goto nextObject;
				}
				index = obj->objID & OBJID_INDEX;
				obj->link = obj;
				if (obj->objID & OBJID_MONSTER) {
					if (!gMonster[index].active || gMonster[index].status >= STATUS_DEAD || gMonster[index].mount != -1)
						goto nextObject;
					height = gMonster[index].height / BSP_SCALE;
					VectorCopy(gMonster[index].position, world);
				} else {
					if (!(obj->objID & OBJID_ITEM) && !(obj->objID & OBJID_PROP))
						goto nextObject;
					height = 0;
					VectorCopy(obj->position, world);
				}
				World2RotObjTrans(rot, world, local);
				VectorCopy(local, start);
				end[0] = end[2] = 0;
				end[1] = -1;
				rot->bsp->entities[entity].type = 0;
				hit = rotobj_hitmodel(rot->bsp, rot->bsp->dmodels, start, end, height, hull);
				if (hit == ENTHIT_SOLID)
					goto nextObject;
				if (hit <= ENTHIT_NONE) {
					VectorCopy(back, end);
					rot->bsp->entities[entity].type = 0;
					hit = rotobj_hitmodel(rot->bsp, rot->bsp->dmodels, local, end, height, hull);
					if (hit == ENTHIT_SOLID || hit <= ENTHIT_NONE)
						goto nextObject;
				}
				RotObj2WorldTrans(rot, local, end);
				VectorAdd(end, motion, end);
				VectorCopy(rot->object->position, saved);
				VectorAdd(rot->object->position, motion, rot->object->position);
				if (RObj_FindFreeSpace(rot, end, end)) {
					VectorCopy(saved, rot->object->position);
					VectorSubtract(end, world, end);
					MoveGraphObj(obj, end);
				} else {
					VectorCopy(saved, rot->object->position);
				}
nextObject:
				obj = FindOListNext(obj);
			}
		}
	}
	VectorAdd(rot->object->position, motion, out);
	VectorCopy(out, rot->bsp->origin);
	g_collNumSkipObj = 0;
	g_RotObjSkip = NULL;
	SetPushList();
	return 1;
blocked:
	g_collNumSkipObj = 0;
	g_RotObjSkip = NULL;
	ResetMoveListObjects();
	return 0;
}

int GatherRotObjects(const vec3_t start, const vec3_t end)
{
	int x, z, cx, cz, i;
	GraphObj *obj;

	g_nRotObjs = 0;
	OListXZ(end, &cx, &cz);
	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			obj = OListHeadXZ(x, z);
			while (obj) {
				if (!obj->rot || obj->rot == g_RotObjSkip)
					goto nextObject;
				for (i = 0; i < g_nRotObjs; i++) {
					if (g_RotObjList[i] == obj->rot)
						goto nextObject;
				}
				if (g_nRotObjs < MAX_ROTOBJS)
					g_RotObjList[g_nRotObjs++] = obj->rot;
nextObject:
				obj = FindOListNext(obj);
			}
		}
	}
	return g_nRotObjs;
}

int RotObj_SplitSegment(int plane, const vec3_t start, const vec3_t end, vec3_t split)
{
	int counts[3], sides[2];
	float dists[2], frac;

	counts[0] = counts[1] = counts[2] = 0;
	dists[0] = DotProduct(start, rhull_norms[plane]);
	dists[0] -= rhull_dists[plane];
	if (dists[0] > SPLIT_EPSILON)
		sides[0] = SIDE_FRONT;
	else if (dists[0] < -SPLIT_EPSILON)
		sides[0] = SIDE_BACK;
	else
		sides[0] = SIDE_ON;
	counts[sides[0]]++;
	dists[1] = DotProduct(end, rhull_norms[plane]);
	dists[1] -= rhull_dists[plane];
	if (dists[1] > SPLIT_EPSILON)
		sides[1] = SIDE_FRONT;
	else if (dists[1] < -SPLIT_EPSILON)
		sides[1] = SIDE_BACK;
	else
		sides[1] = SIDE_ON;
	counts[sides[1]]++;
	if (!counts[SIDE_BACK])
		return SPLIT_FRONT;
	if (!counts[SIDE_FRONT])
		return SPLIT_BACK;
	frac = dists[0] / (dists[0] - dists[1]);
	VectorSubtract(end, start, split);
	VectorScale(split, frac, split);
	VectorAdd(split, start, split);
	if (sides[0] != SIDE_BACK)
		return SPLIT_FRONTBACK;
	return SPLIT_BACKFRONT;
}

void RotObj_ClipToHull_r(const vec3_t start, const vec3_t end, int plane, int node)
{
	vec3_t mid;

	if (robj_hitfound)
		return;
	if (node < 0) {
		if (node == CONTENTS_SOLID) {
			robj_hitfound = 1;
			robj_hitplane = plane;
			VectorCopy(start, robj_hitpoint);
		}
		return;
	}
	robj_splitval = RotObj_SplitSegment(node, start, end, mid);
	if (robj_splitval == SPLIT_FRONT) {
		RotObj_ClipToHull_r(start, end, plane, rhull_nodes[node][0]);
	} else if (robj_splitval == SPLIT_BACK) {
		RotObj_ClipToHull_r(start, end, plane, rhull_nodes[node][1]);
	} else if (robj_splitval == SPLIT_FRONTBACK) {
		RotObj_ClipToHull_r(start, mid, plane, rhull_nodes[node][0]);
		RotObj_ClipToHull_r(mid, end, node, rhull_nodes[node][1]);
	} else if (robj_splitval == SPLIT_BACKFRONT) {
		RotObj_ClipToHull_r(start, mid, plane, rhull_nodes[node][1]);
		RotObj_ClipToHull_r(mid, end, node, rhull_nodes[node][0]);
	}
}

int RotObj_Hit(RotObj *rot, const vec3_t start, const vec3_t end)
{
	vec3_t hit;

	robj_hitfound = 0;
	robj_hitpoint = hit;
	RotObj_ClipToHull_r(start, end, HITPLANE_START, 0);
	if (!robj_hitfound || robj_hitplane < 0)
		return 0;
	return 1;
}

extern int InBSPArea(const vec3_t);

void RotObj_MakeCollideBSP(RotObj *rot)
{
	dmodel_t *model;
	mat3_t matrix;
	vec3_t point;

	model = rot->bsp->dmodels;
	Identity(matrix);
	Mat3_RotateY(matrix, rot->object->rotation[1]);
	rhull_norms[0][0] = 0;
	rhull_norms[0][1] = 0;
	rhull_norms[0][2] = 1;
	asm_rotate_vec(rhull_norms[0], rhull_norms[0], matrix);
	VectorScale(rhull_norms[0], fabs(model->maxs[2] * BSP_SCALE), point);
	VectorAdd(rot->object->position, point, point);
	rhull_dists[0] = DotProduct(point, rhull_norms[0]);
	rhull_norms[1][0] = 0;
	rhull_norms[1][1] = 0;
	rhull_norms[1][2] = -1;
	asm_rotate_vec(rhull_norms[1], rhull_norms[1], matrix);
	VectorScale(rhull_norms[1], fabs(model->maxs[2] * BSP_SCALE), point);
	VectorAdd(rot->object->position, point, point);
	rhull_dists[1] = DotProduct(point, rhull_norms[1]);
	rhull_norms[2][0] = 1;
	rhull_norms[2][1] = 0;
	rhull_norms[2][2] = 0;
	asm_rotate_vec(rhull_norms[2], rhull_norms[2], matrix);
	VectorScale(rhull_norms[2], fabs(model->maxs[2] * BSP_SCALE), point);
	VectorAdd(rot->object->position, point, point);
	rhull_dists[2] = DotProduct(point, rhull_norms[1]);
	rhull_norms[3][0] = -1;
	rhull_norms[3][1] = 0;
	rhull_norms[3][2] = 0;
	asm_rotate_vec(rhull_norms[3], rhull_norms[3], matrix);
	VectorScale(rhull_norms[3], fabs(model->maxs[2] * BSP_SCALE), point);
	VectorAdd(rot->object->position, point, point);
	rhull_dists[3] = DotProduct(point, rhull_norms[1]);
}

int RotObj_RotateCollide(RotObj *rot, float rotation, RotObj *other)
{
	dmodel_t *model;
	mat3_t matrix;
	vec3_t corners[4];
	int i, next;

	model = rot->bsp->dmodels;
	VectorCopy(model->mins, corners[0]);
	VectorCopy(model->maxs, corners[2]);
	corners[1][0] = model->mins[0];
	corners[1][2] = model->maxs[2];
	corners[3][0] = model->maxs[0];
	corners[3][2] = model->mins[2];
	corners[0][1] = corners[1][1] = corners[2][1] = corners[3][1] = 0;
	Identity(matrix);
	Mat3_RotateY(matrix, rot->object->rotation[1] + rotation);
	for (i = 0; i < 4; i++) {
		asm_rotate_vec(corners[i], corners[i], matrix);
		VectorScale(corners[i], BSP_SCALE, corners[i]);
		VectorAdd(corners[i], rot->object->position, corners[i]);
	}
	RotObj_MakeCollideBSP(other);
	for (i = 0; i < 4; i++) {
		next = (i + 1) & 3;
		if (RotObj_Hit(other, corners[i], corners[next]))
			return 1;
		if (RotObj_Hit(other, corners[next], corners[i]))
			return 1;
	}
	return 0;
}

int RotObj_MoveCollide(RotObj *rot, const vec3_t motion, RotObj *other)
{
	dmodel_t *model;
	vec3_t corners[4];
	mat3_t matrix;
	int i, next;

	model = rot->bsp->dmodels;
	VectorCopy(model->mins, corners[0]);
	VectorCopy(model->maxs, corners[2]);
	corners[1][0] = model->mins[0];
	corners[1][2] = model->maxs[2];
	corners[3][0] = model->maxs[0];
	corners[3][2] = model->mins[2];
	corners[0][1] = corners[1][1] = corners[2][1] = corners[3][1] = 0;
	Identity(matrix);
	Mat3_RotateY(matrix, rot->object->rotation[1]);
	for (i = 0; i < 4; i++) {
		asm_rotate_vec(corners[i], corners[i], matrix);
		VectorAdd(corners[i], motion, corners[i]);
		VectorScale(corners[i], BSP_SCALE, corners[i]);
		VectorAdd(corners[i], rot->object->position, corners[i]);
	}
	RotObj_MakeCollideBSP(other);
	for (i = 0; i < 4; i++) {
		next = (i + 1) & 3;
		if (RotObj_Hit(other, corners[i], corners[next]))
			return 1;
		if (RotObj_Hit(other, corners[next], corners[i]))
			return 1;
	}
	return 0;
}

int RotObj_RotateIsValid(RotObj *rot, float rotation)
{
	dmodel_t *model;
	vec3_t corners[2];
	mat3_t matrix;
	int i, x, z, water;

	model = rot->bsp->dmodels;
	corners[0][0] = model->mins[0];
	corners[0][2] = model->maxs[2];
	VectorCopy(model->maxs, corners[1]);
	corners[0][1] = corners[1][1] = 0;
	Identity(matrix);
	Mat3_RotateY(matrix, rot->object->rotation[1] + rotation);
	for (i = 0; i < 2; i++) {
		asm_rotate_vec(corners[i], corners[i], matrix);
		VectorScale(corners[i], BSP_SCALE, corners[i]);
		VectorAdd(corners[i], rot->object->position, corners[i]);
		if (InBSPArea(corners[i]) == -1) {
			x = (int)corners[i][0] >> TILE_SHIFT;
			z = (int)corners[i][2] >> TILE_SHIFT;
			water = Terrain_XYToTile(gTerrain, x, z)->water;
			if (!water)
				return 0;
		}
	}
	return 1;
}

int RotObj_MoveIsValid(RotObj *rot, const vec3_t motion)
{
	dmodel_t *model;
	vec3_t corners[2];
	mat3_t matrix;
	int i, x, z, water, valid;

	model = rot->bsp->dmodels;
	corners[0][0] = model->mins[0];
	corners[0][2] = model->maxs[2];
	VectorCopy(model->maxs, corners[1]);
	corners[0][1] = corners[1][1] = 0;
	valid = 1;
	Identity(matrix);
	Mat3_RotateY(matrix, rot->object->rotation[1]);
	for (i = 0; i < 2; i++) {
		asm_rotate_vec(corners[i], corners[i], matrix);
		VectorAdd(corners[i], motion, corners[i]);
		VectorScale(corners[i], BSP_SCALE, corners[i]);
		VectorAdd(corners[i], rot->object->position, corners[i]);
		if (InBSPArea(corners[i]) != -1) {
			s_nCorners[i] = 0;
			valid = 0;
			continue;
		}
		x = (int)corners[i][0] >> TILE_SHIFT;
		z = (int)corners[i][2] >> TILE_SHIFT;
		if (x < 0 || z < 0)
			continue;
		water = Terrain_XYToTile(gTerrain, x, z)->water;
		if (!water) {
			s_nCorners[i] = 0;
			valid = 0;
		} else {
			s_nCorners[i] = 1;
		}
	}
	return valid;
}

static i16 RotObjContents_r(BSPFile *bsp, const vec3_t point, i16 num, int hull)
{
	i16 front, back;
	dnode_t *node;
	dclipnode_t *clipnode;
	dplane_t *plane;

	if (!hull) {
		if (num < 0)
			return -(num + 1);
		node = &bsp->dnodes[num];
		front = node->children[0];
		back = node->children[1];
		plane = &bsp->dplanes[node->planenum];
	} else {
		if (num < 0)
			return num;
		clipnode = &bsp->dclipnodes[num];
		front = clipnode->children[0];
		back = clipnode->children[1];
		plane = &bsp->dplanes[clipnode->planenum];
	}
	if (DotProduct(point, plane->normal) - plane->dist > 0)
		return RotObjContents_r(bsp, point, front, hull);
	return RotObjContents_r(bsp, point, back, hull);
}

int RotObjectLadder(Monster *monster, const vec3_t pos, float *speed)
{
	vec3_t start, end;
	int i;
	RotObj *rot;
	BSPFile *bsp;

	GatherRotObjects(pos, monster->position);
	if (g_nRotObjs) {
		for (i = 0; i < g_nRotObjs; i++) {
			rot = g_RotObjList[i];
			bsp = rot->bsp;
			World2RotObjTrans(rot, pos, start);
			if (bsp->dleafs[RotObjContents_r(bsp, start, 0, 0)].contents != CONTENTS_LAVA)
				continue;
			VectorScale(monster->matrix[2], 64.0f, end);
			VectorAdd(end, pos, end);
			World2RotObjTrans(rot, end, end);
			if (!ep_Move(bsp, start, end, 1))
				continue;
			World2RotObjTrans(rot, monster->position, end);
			if (ep_Move(bsp, start, end, 1)) {
				VectorSubtract(monster->position, pos, start);
				VectorNormalize(start);
				start[1] += 0.33f;
				if (start[1] > 1)
					start[1] = 1;
				if (start[1] > 0) {
					*speed = start[1] * 16000.0f;
					if (*speed > MAX_LADDERSPEED)
						*speed = MAX_LADDERSPEED;
				} else {
					*speed = 0;
				}
			} else {
				*speed = 0;
			}
			return 1;
		}
	}
	return 0;
}

void RotObj_SetPhysics(RotObj *rot)
{
	PhysicsBody_Handle(rot->bobBody, g_sysframetime, 0, PHYSBODY_BOB);
	PhysicsBody_Handle(rot->pitchBody, g_sysframetime, 0, PHYSBODY_PITCH);
	PhysicsBody_Handle(rot->rollBody, g_sysframetime, 0, PHYSBODY_ROLL);
	PhysicsBody_Handle(rot->rollBody, g_sysframetime, rot->impulse, PHYSBODY_IMPULSE);
	rot->bob = rot->bobBody->distance;
	rot->pitch = rot->pitchBody->distance;
	rot->roll = rot->rollBody->distance + rot->impulseBody->distance;
	rot->impulse = 0;
}

int MountedOnBoat(const Monster *monster)
{
	Monster *mount;
	RotObj *rot;

	if (monster->mount == -1)
		return 0;
	mount = &gMonster[monster->mount];
	if (mount && mount->object) {
		rot = mount->object->rot;
		if (rot && (rot->flags & ROTOBJ_WARSHIP))
			return 1;
	}
	return 0;
}

static int RObj_IsValidSpace(RotObj *rot, const vec3_t point)
{
	return RotObjContents_r(rot->bsp, point, 0, 1) != CONTENTS_SOLID;
}

int RObj_FindFreeSpace(RotObj *rot, const vec3_t point, vec3_t out)
{
	vec3_t start, dir, pos;
	int i, dist;

	World2RotObjTrans(rot, point, start);
	if (RObj_IsValidSpace(rot, start)) {
		RotObj2WorldTrans(rot, start, out);
		return 1;
	}
	for (i = 0; i < FREEDIR_NUMOF; i++) {
		VectorCopy(s_vFreeDirs[i], dir);
		VectorNormalize(dir);
		for (dist = FREEDIST_STEP; dist <= MAX_FREEDIST; dist += FREEDIST_STEP) {
			VectorScale(dir, dist, pos);
			VectorAdd(pos, start, pos);
			if (RObj_IsValidSpace(rot, pos)) {
				RotObj2WorldTrans(rot, pos, out);
				return 1;
			}
		}
	}
	VectorCopy(point, out);
	return 0;
}

void RObj_Write(RotObj *rot, FILE *file)
{
	fwrite(&rot->flags, sizeof(rot->flags), 1, file);
	if (rot->flags & ROTOBJ_WARSHIP) {
		fwrite(&rot->bob, sizeof(rot->bob), 1, file);
		fwrite(rot->bobBody, sizeof(PhysicsBody), 1, file);
		fwrite(&rot->roll, sizeof(rot->roll), 1, file);
		fwrite(rot->rollBody, sizeof(PhysicsBody), 1, file);
		fwrite(&rot->pitch, sizeof(rot->pitch), 1, file);
		fwrite(rot->pitchBody, sizeof(PhysicsBody), 1, file);
		fwrite(&rot->steering, sizeof(rot->steering), 1, file);
	}
}

void RObj_Read(RotObj *rot, FILE *file)
{
	fread(&rot->flags, sizeof(rot->flags), 1, file);
	if (rot->flags & ROTOBJ_WARSHIP) {
		fread(&rot->bob, sizeof(rot->bob), 1, file);
		fread(rot->bobBody, sizeof(PhysicsBody), 1, file);
		fread(&rot->roll, sizeof(rot->roll), 1, file);
		fread(rot->rollBody, sizeof(PhysicsBody), 1, file);
		fread(&rot->pitch, sizeof(rot->pitch), 1, file);
		fread(rot->pitchBody, sizeof(PhysicsBody), 1, file);
		fread(&rot->steering, sizeof(rot->steering), 1, file);
	}
}

int RObj_ValidArea(vec3_t point)
{
	int i;
	vec3_t local;
	RotObj *rot;

	if (GatherRotObjects(point, point)) {
		for (i = 0; i < g_nRotObjs; i++) {
			rot = g_RotObjList[i];
			World2RotObjTrans(rot, point, local);
			if (RObj_IsValidSpace(rot, local))
				return 1;
			return 0;
		}
	}
	return 1;
}

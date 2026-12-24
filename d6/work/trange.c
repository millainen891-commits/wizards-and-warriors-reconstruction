#include <stddef.h>
#include "graphobj.h"
#include "model.h"
#include "d6glob.h"
#include "deep6.h"
#include "scenload.h"
#include "trange.h"

int InTouchRange(int owner, int tag, int range, int type)
{
	vec4_t delta;
	vec3_t to, from;
	int index;

	index = tag & OBJID_INDEX;
	VectorCopy(gMonster[owner].object->collBase, from);
	switch (type) {
	case TOUCH_MONSTER:
		VectorCopy(gMonster[index].object->collBase, to);
		break;
	case TOUCH_OBJECT:
	default:
		VectorCopy(gTerrObj[index]->position, to);
		to[1] += gTerrObj[index]->model->height;
		break;
	}
	if (to[1] < gMonster[owner].position[1] - TOUCH_HEIGHT)
		return 0;
	if (to[1] > gMonster[owner].position[1] + gMonster[owner].height + TOUCH_HEIGHT)
		return 0;
	to[1] = from[1];
	DeltaVec(delta, from, to);
	return delta[3] <= range;
}

int InWeaponRange(int owner, int target)
{
	vec4_t delta;
	vec3_t to;
	int range, radius1, radius2, reach;

	if (target == -1)
		return 0;
	if (owner < MAX_PC)
		range = Item[pc[owner].inventory[pc[owner].equipment[EQUIP_PRIMARY]].id].range;
	else
		range = Item[gMonster[owner].equipment[EQUIP_PRIMARY]].range;
	reach = range;
	if (gMonster[owner].position[1] + gMonster[owner].height + range / 3 < gMonster[target].position[1])
		return 0;
	if (gMonster[target].position[1] + gMonster[target].height + range / 4 < gMonster[owner].position[1])
		return 0;
	radius1 = gMonster[owner].object->model->radius;
	if (radius1 < BODY_RADIUS)
		radius1 = BODY_RADIUS;
	radius2 = gMonster[target].object->model->radius;
	if (radius2 < BODY_RADIUS)
		radius2 = BODY_RADIUS;
	reach += (radius1 - BODY_RADIUS) + (radius2 - BODY_RADIUS);
	VectorCopy(gMonster[target].position, to);
	to[1] = gMonster[owner].position[1];
	DeltaVec(delta, gMonster[owner].position, to);
	return delta[3] < reach;
}

int CombatWeaponRange(int owner, int target, int item)
{
	vec4_t delta;
	vec3_t to;
	int range, radius1, radius2;

	if (target == -1)
		return 0;
	range = Item[item].range;
	if (gMonster[owner].position[1] + gMonster[owner].height + range / 3 < gMonster[target].position[1])
		return 0;
	if (gMonster[target].position[1] + gMonster[target].height + range / 4 < gMonster[owner].position[1])
		return 0;
	radius1 = gMonster[owner].object->model->radius;
	if (radius1 < BODY_RADIUS)
		radius1 = BODY_RADIUS;
	radius2 = gMonster[target].object->model->radius;
	if (radius2 < BODY_RADIUS)
		radius2 = BODY_RADIUS;
	range += (radius1 - BODY_RADIUS) + (radius2 - BODY_RADIUS);
	range += 64.0;
	VectorCopy(gMonster[target].position, to);
	to[1] = gMonster[owner].position[1];
	DeltaVec(delta, gMonster[owner].position, to);
	return delta[3] < range;
}

int InOptionRange(int owner, int target, float range)
{
	vec4_t delta;

	if (target == -1)
		return 0;
	DeltaVec(delta, gMonster[owner].position, gMonster[target].position);
	return delta[3] < range;
}

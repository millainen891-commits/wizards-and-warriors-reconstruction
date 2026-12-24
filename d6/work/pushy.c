#include <math.h>
#include <stddef.h>
#include "events.h"
#include "graphobj.h"
#include "model.h"
#include "collide.h"
#include "olist.h"
#include "d6glob.h"
#include "entity.h"
#include "obj_phys.h"
#include "scenload.h"
#include "terrain.h"
#include "wcoll.h"
#include "winmain.h"
#include "pushy.h"

#define MAX_STACK_ITEM (128)
#define MAX_CONTACTS (16)

typedef struct StackItem {
	GraphObj *object;
	struct StackItem *next;
} StackItem;

GraphObj *g_pushlist;

GraphObj *s_stacklist[MAX_STACKLIST];
GraphObj *s_olisthead = 0;
int s_numstack = 0;
static int s_stackfree = 0;
vec3_t s_origin = {0, 0, 0};

int liftpush_r(GraphObj *object, int axis, float distance)
{
	vec3_t from, destination, to, previous, offset, base;
	GraphObj *other;
	int index;
	int hit, success;
	float remaining = distance, length;

	index = object->objID & OBJID_INDEX;
	if (object->objID & OBJID_MONSTER) {
		RemOList(object, gMonster[index].position);
		VectorCopy(gMonster[index].position, from);
	} else {
		RemOList(object, object->position);
		VectorCopy(object->position, from);
	}
	VectorSubtract(object->collBase, from, offset);
	VectorCopy(from, to);
	to[axis] += distance;
	if (collide_seg2world(gTerrain, from, to, 0, 0, 0.0f) & COLLIDE_HIT) {
		if (object->objID & OBJID_ITEM) {
			VectorSubtract(from, g_entCenter, destination);
			destination[axis] = 0.0f;
			length = VectorMagnitude(destination);
			if (length > 0.03125) {
				VectorNormalize(destination);
				length += 2048.0f;
				VectorScale(destination, length, to);
				VectorAdd(to, from, to);
				collide_seg2world(gTerrain, from, to, 0, 0, 0.0f);
				VectorAdd(to, offset, object->collBase);
				success = 1;
			} else
				success = 0;
		} else
			success = 0;
		goto finish;
	}
	VectorCopy(to, destination);
	if (object->objID & OBJID_MONSTER) {
		VectorCopy(to, from);
		to[1] += gMonster[index].height;
		if (collide_seg2world(gTerrain, from, to, 0, 0, 0.0f) & COLLIDE_HIT) {
			success = 0;
			goto finish;
		}
	}
	VectorAdd(destination, offset, object->collBase);
	VectorCopy(object->collBase, base);
	push_addpushlist(object);
	if (!(object->objID & OBJID_ITEM)) {
		for (;;) {
			VectorCopy(base, object->collBase);
			VectorCopy(base, previous);
			previous[axis] -= remaining;
			hit = ObjectCollision_nof(object, previous, 0);
			if (hit <= 0)
				break;
			remaining -= object->collBase[axis] - previous[axis];
			if (hit & OBJID_MONSTER)
				other = gMonster[hit & OBJID_INDEX].object;
			else
				other = gTerrObj[hit & OBJID_INDEX];
			if (!liftpush_r(other, axis, remaining)) {
				success = 0;
				goto finish;
			}
		}
	}
	success = 1;
finish:
	if (object->objID & OBJID_MONSTER) {
		VectorSubtract(object->collBase, offset, gMonster[index].position);
		GraphObj_CalcCollBase(object, gMonster[index].position);
		AddOList(object, gMonster[index].position);
		if (gMonster[index].mountSlot != -1)
			SetMonsterMount(index, gMonster[index].mountSlot);
	} else {
		VectorSubtract(object->collBase, offset, object->position);
		object->flags &= ~OBJF_STATIC;
		Terrain_MoveObject(gTerrain, object, object->position);
		GraphObj_CalcCollBase(object, object->position);
		AddOList(object, object->position);
	}
	return success;
}

static GraphObj *s_beenpushed;

int rotpush_r(GraphObj *object, const vec3_t delta)
{
	vec3_t applied, from, to, offset, previous, base, destination, remaining;
	GraphObj *other;
	int index, otherIndex;
	int success;
	int hit;

	VectorCopy(delta, remaining);
	index = object->objID & OBJID_INDEX;
	if (object->objID & OBJID_MONSTER) {
		RemOList(object, gMonster[index].position);
		VectorCopy(gMonster[index].position, from);
	} else {
		RemOList(object, object->position);
		VectorCopy(object->position, from);
	}
	VectorSubtract(object->collBase, from, offset);
	VectorAdd(from, delta, to);
	if (collide_seg2world(gTerrain, from, to, 0, 0, 0.0f) & COLLIDE_HIT) {
		success = 0;
		goto finish;
	}
	VectorCopy(to, destination);
	if (object->objID & OBJID_MONSTER) {
		VectorCopy(to, from);
		to[1] += gMonster[index].height;
		if (collide_seg2world(gTerrain, from, to, 0, 0, 0.0f) & COLLIDE_HIT) {
			success = 0;
			goto finish;
		}
	}
	VectorAdd(destination, offset, object->collBase);
	VectorCopy(object->collBase, base);
	push_addpushlist(object);
	if (object->objID & OBJID_ITEM) {
		success = 1;
		goto finish;
	}
	for (;;) {
		VectorCopy(base, object->collBase);
		VectorSubtract(base, remaining, previous);
		hit = ObjectCollision_nof(object, previous, 0);
		if (hit <= 0)
			break;
		VectorSubtract(object->collBase, previous, applied);
		VectorSubtract(remaining, applied, remaining);
		otherIndex = hit & OBJID_INDEX;
		if (hit & OBJID_MONSTER)
			other = gMonster[otherIndex].object;
		else
			other = gTerrObj[otherIndex];
		success = rotpush_r(other, remaining);
		if (!success) {
			success = 0;
			goto finish;
		}
	}
	success = 1;
finish:
	if (object->objID & OBJID_MONSTER) {
		VectorSubtract(object->collBase, offset, gMonster[index].position);
		GraphObj_CalcCollBase(object, gMonster[index].position);
		AddOList(object, gMonster[index].position);
		if (gMonster[index].mountSlot != -1)
			SetMonsterMount(index, gMonster[index].mountSlot);
	} else {
		VectorSubtract(object->collBase, offset, object->position);
		object->flags &= ~OBJF_STATIC;
		Terrain_MoveObject(gTerrain, object, object->position);
		GraphObj_CalcCollBase(object, object->position);
		AddOList(object, object->position);
	}
	return success;
}

static StackItem s_stackmem[MAX_STACK_ITEM];

void push_MakeStackList_r(GraphObj *root)
{
	vec3_t low, high;
	GraphObj *p, *previous;

	s_stacklist[s_numstack++] = root;
	low[0] = root->collBase[0] - root->model->radius;
	high[0] = root->collBase[0] + root->model->radius;
	low[1] = root->collBase[1] + root->model->height - STACK_MARGIN;
	high[1] = root->collBase[1] + root->model->height + STACK_MARGIN;
	low[2] = root->collBase[2] - root->model->radius;
	high[2] = root->collBase[2] + root->model->radius;
	previous = 0;
	p = s_olisthead;
	while (p) {
		if (p->position[0] >= low[0] && p->position[0] < high[0] &&
		    p->position[1] >= low[1] && p->position[1] < high[1] &&
		    p->position[2] >= low[2] && p->position[2] < high[2]) {
			if (previous)
				previous->link = p->link;
			else
				s_olisthead = p->link;
			if (s_numstack < MAX_STACKLIST) {
				push_MakeStackList_r(p);
				previous = 0;
				p = s_olisthead;
				continue;
			}
		} else
			previous = p;
		p = p->link;
	}
}

static float s_massA;
static float s_massB;
static float s_scale;
static float s_mag;

void push_MakeObjList(GraphObj *root)
{
	int cellZ, cellX, x, z, propIndex;
	GraphObj *p;

	s_olisthead = 0;
	OListXZ(root->collBase, &cellX, &cellZ);
	for (z = cellZ - 1; z <= cellZ + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = cellX - 1; x <= cellX + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			for (p = OListHeadXZ(x, z); p; p = FindOListNext(p)) {
				if (p == root || !(p->objID & OBJID_PROP))
					continue;
				propIndex = gTerrObjData[p->objID & OBJID_INDEX];
				if (Prop[propIndex]->weight > 0.0f && p->model->radius >= 1.0f) {
					p->link = s_olisthead;
					s_olisthead = p;
				}
			}
		}
	}
}

StackItem *NewStackItem(void)
{
	StackItem *item = &s_stackmem[s_stackfree++];

	if (s_stackfree == MAX_STACK_ITEM) {
		D6Err("NewStackItem: Items > MAX_STACK_ITEM");
		return 0;
	}
	return item;
}

StackItem *push_GetStack(GraphObj *root)
{
	StackItem *head = 0;
	StackItem *p;
	int i;

	push_MakeObjList(root);
	s_numstack = 0;
	push_MakeStackList_r(root);
	for (i = s_numstack - 1; i > 0; i--) {
		p = NewStackItem();
		p->object = s_stacklist[i];
		p->next = head;
		head = p;
	}
	return head;
}

int push_StackUpDown(GraphObj *obj, float height)
{
	vec3_t from, to;
	int hit;

	VectorCopy(obj->position, from);
	VectorCopy(from, to);
	to[1] += height;
	if (collide_seg2world(gTerrain, from, to, 1, 0, 0.0f) & COLLIDE_HIT)
		return 0;
	VectorCopy(obj->collBase, from);
	obj->collBase[1] += height;
	hit = ObjectCollision_nof(obj, from, obj->tileX >= 0);
	VectorCopy(from, obj->collBase);
	if (hit > 0)
		return 0;
	return 1;
}

void push_addpushlist(GraphObj *obj)
{
	GraphObj *p;

	if (!g_pushlist) {
		g_pushlist = obj;
		obj->pushNext = 0;
		return;
	}
	for (p = g_pushlist; p; p = p->pushNext) {
		if (p == obj)
			return;
		if (!p->pushNext) {
			p->pushNext = obj;
			obj->pushNext = 0;
			return;
		}
	}
}

void push_MoveStackItem(GraphObj *obj, vec3_t delta)
{
	MoveRequest request;

	request.object = obj;
	VectorCopy(obj->position, request.old);
	VectorAdd(obj->position, delta, obj->position);
	request.stepHeight = 0;
	request.flags = MOVEF_SLIDE | MOVEF_NOPUSH | MOVEF_KEEPLIST;
	world_move(&request);
	VectorSubtract(obj->position, request.old, delta);
	push_addpushlist(obj);
}

float object_weight(GraphObj *object)
{
	float weight = 0.0f;
	int index = object->objID & OBJID_INDEX;
	int i, owner;

	if (object->objID & OBJID_MONSTER) {
		if (index < MAX_PC) {
			owner = index;
			for (i = 0; i < gPartyN; i++) {
				index = gPartyI[i];
				if (!gMonster[index].active)
					continue;
				if (!gMonster[index].status &&
				    pc[index].orderOps.banner == pc[owner].orderOps.banner)
					weight += pc[index].weight;
			}
		} else {
			weight = gMonster[index].definition->weight;
		}
	} else if (object->objID & OBJID_PROP) {
		if (object == g_latchptr)
			weight = 1.0f;
		else
			weight = Prop[gTerrObjData[index]]->weight;
	}
	return weight;
}

static int objpush_r(GraphObj *object, vec3_t delta)
{
	int success;
	int prop;
	int contacts[MAX_CONTACTS];
	GraphObj *visited, *other;
	vec3_t clipped, to, residual, previous, from, target, direction, offset, applied;
	int index;
	u8 revert, upward;
	StackItem *item, *stack;
	int attempt, hit, i;

	revert = 0;
	success = 0;
	prop = 0;
	index = object->objID & OBJID_INDEX;

	if (object->objID & OBJID_MONSTER) {
		RemOList(object, gMonster[index].position);
		VectorCopy(gMonster[index].position, from);
	} else if (object->objID & OBJID_PROP) {
		prop = 1;
		stack = push_GetStack(object);
		for (item = stack; item; item = item->next)
			RemOList(item->object, item->object->position);
		if (stack)
			object->flags |= OBJF_STACKED;
		RemOList(object, object->position);
		VectorCopy(object->position, from);
	} else {
		return 0;
	}
	VectorSubtract(object->collBase, from, offset);
	object->parent = 0;
	if (!s_beenpushed)
		s_beenpushed = object;
	else {
		for (visited = s_beenpushed; visited; visited = visited->parent) {
			if (visited == object) {
				success = 0;
				goto finish;
			}
			if (!visited->parent) {
				visited->parent = object;
				break;
			}
		}
	}

	VectorCopy(from, to);
	VectorAdd(to, delta, to);
	collide_seg2world(gTerrain, from, to, 1, 0, 0.0);
	VectorSubtract(to, from, residual);
	VectorCopy(to, clipped);
	if (object->objID & OBJID_MONSTER) {
		VectorCopy(to, from);
		to[1] += gMonster[index].height;
		if (collide_seg2world(gTerrain, from, to, 0, 0, 0.0) & COLLIDE_HIT) {
			success = 0;
			goto finish;
		}
	}
	VectorAdd(clipped, offset, object->collBase);
	VectorCopy(object->collBase, target);
	if (object->objID & OBJID_PROP)
		push_addpushlist(object);
	for (i = 0; i < MAX_CONTACTS; i++)
		contacts[i] = 0;
	for (attempt = 0; attempt < MAX_CONTACTS; attempt++) {
		int otherIndex;
		VectorCopy(target, object->collBase);
		VectorSubtract(target, residual, previous);
		hit = ObjectCollision_nof(object, previous, object->tileX >= 0);
		if (VectorMagnitude(residual) < 0.64) {
			revert = 1;
			success = 0;
			goto finish;
		}
		if (hit > 0) {
			for (i = 0; i < MAX_CONTACTS; i++) {
				if (contacts[i] == hit) {
					revert = 1;
					success = 0;
					goto finish;
				}
				if (!contacts[i]) {
					contacts[i] = hit;
					break;
				}
			}
			if (i == MAX_CONTACTS) {
				revert = 1;
				success = 0;
				goto finish;
			}
			VectorSubtract(object->collBase, previous, clipped);
			VectorSubtract(residual, clipped, residual);
			otherIndex = hit & OBJID_INDEX;
			if (hit & OBJID_MONSTER) {
				other = gMonster[otherIndex].object;
			} else if ((hit & OBJID_PROP) && prop) {
				other = gTerrObj[otherIndex];
				if (other->physFlags & PHYSF_FLOATING) {
					success = 0;
					goto finish;
				}
			} else {
				other = gTerrObj[otherIndex];
			}
			s_massA = object_weight(object);
			if (s_massA > 200.0)
				s_massA = 200.0;
			s_massB = object_weight(other);
			if (s_massB == 0.0) {
				success = 0;
				goto finish;
			}
			if ((g_ohit_top || g_ohit_bottom) && (other->flags & OBJF_LATCHED)) {
				success = 0;
				goto finish;
			}
			if ((s_scale = s_massA / (s_massA + s_massB)) < 0.2) {
				success = 0;
				goto finish;
			}
			s_mag = VectorMagnitude(residual);
			if ((s_mag = s_scale * s_mag) <= 0.65) {
				success = 0;
				goto finish;
			}
			VectorSubtract(other->collBase, object->collBase, direction);
			if (g_ohit_top || g_ohit_bottom) {
				direction[0] = direction[2] = 0;
				if (direction[1] < 0)
					direction[1] = -1.0;
				else
					direction[1] = 1.0;
			} else {
				direction[1] = 0;
				VectorNormalize(direction);
			}
			VectorScale(direction, s_mag, direction);
			if (VectorMagnitude(direction) < 0.64) {
				success = 0;
				goto finish;
			}
			if (object->objID & OBJID_MONSTER) {
				VectorSubtract(object->collBase, offset, gMonster[index].position);
				GraphObj_CalcCollBase(object, gMonster[index].position);
				AddOList(object, gMonster[index].position);
				VectorCopy(gMonster[index].position, clipped);
				if (gMonster[index].mountSlot != -1)
					SetMonsterMount(index, gMonster[index].mountSlot);
			} else {
				VectorSubtract(object->collBase, offset, object->position);
				object->flags &= ~OBJF_STATIC;
				Terrain_MoveObject(gTerrain, object, object->position);
				GraphObj_CalcCollBase(object, object->position);
				AddOList(object, object->position);
				VectorCopy(object->position, clipped);
			}
			if (objpush_r(other, direction)) {
				RemOList(object, clipped);
				continue;
			} else {
				RemOList(object, clipped);
				success = 0;
				goto finish;
			}
		} else {
			success = 1;
			goto finish;
		}
	}
finish:
	if (object->objID & OBJID_MONSTER) {
		if (revert) {
			VectorSubtract(previous, offset, gMonster[index].position);
		} else {
			VectorSubtract(object->collBase, offset, gMonster[index].position);
		}
		GraphObj_CalcCollBase(object, gMonster[index].position);
		AddOList(object, gMonster[index].position);
		if (gMonster[index].mountSlot != -1)
			SetMonsterMount(index, gMonster[index].mountSlot);
		return success;
	}
	if (revert) {
		VectorSubtract(previous, offset, object->position);
	} else {
		VectorSubtract(object->collBase, offset, object->position);
	}
	upward = 0;
	if (stack && (object->objID & OBJID_PROP) && !revert) {
		VectorSubtract(object->collBase, previous, applied);
		if (fabs(applied[1]) > 0.3125) {
			if (applied[1] > 0)
				upward = 1;
			for (item = stack; item; item = item->next)
				if (!push_StackUpDown(item->object, applied[1])) {
					VectorSubtract(previous, offset, object->position);
					revert = 1;
					goto restore;
				}
			for (item = stack; item; item = item->next) {
				item->object->position[1] += applied[1];
				item->object->collBase[1] += applied[1];
			}
		}
		applied[1] = 0;
	}
restore:
	for (item = stack; item; item = item->next) {
		item->object->flags &= ~OBJF_STATIC;
		Terrain_MoveObject(gTerrain, item->object, item->object->position);
		GraphObj_CalcCollBase(item->object, item->object->position);
		AddOList(item->object, item->object->position);
	}
	object->flags &= ~OBJF_STATIC;
	Terrain_MoveObject(gTerrain, object, object->position);
	GraphObj_CalcCollBase(object, object->position);
	AddOList(object, object->position);
	if (stack && (object->objID & OBJID_PROP) && !revert)
		for (item = stack; item; item = item->next) {
			if (upward)
				item->object->flags |= OBJF_SKIPPHYSICS;
			push_MoveStackItem(item->object, applied);
		}
	return success;
}

void PushObjects(GraphObj *obj, vec3_t delta)
{
	s_stackfree = 0;
	s_beenpushed = 0;
	objpush_r(obj, delta);
}

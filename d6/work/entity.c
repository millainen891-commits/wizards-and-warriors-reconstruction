#include <math.h>
#include <stdio.h>
#include "graphobj.h"
#include "model.h"
#include "events.h"
#include "bsp_phys.h"
#include "d6glob.h"
#include "msgreq.h"
#include "olist.h"
#include "pushy.h"
#include "terrain.h"
#include "vector.h"
#include "trig.h"
#include "entity.h"

#define MAX_ENTOLIST (512)

typedef struct {
	vec3_t position;
	GraphObj *object;
} EntObjPos;

static EntObjPos s_entOList[MAX_ENTOLIST];
vec3_t g_entCenter;
static vec3_t cliphull_size[3][2] = {
	{ { 0, 0, 0 }, { 0, 0, 0 } },
	{ { -32, -4, -32 }, { 32, 2, 32 } },
	{ { -32, -16, -32 }, { 32, 96, 32 } }
};

int g_EntityStopFlag = 1;
static vec3_t cliphull_pad[2] = { { -8, -8, -8 }, { 8, 8, 8 } };
static int s_numentOList = 0;

int entobj_inbounds(const vec3_t point, float height, vec3_t bounds[2])
{
	int i;
	vec3_t top;

	VectorCopy(point, top);
	top[1] += height;
	for (i = 0; i < 3; i++) {
		if (top[i] < bounds[0][i])
			return 0;
		if (point[i] > bounds[1][i])
			return 0;
	}
	return 1;
}

static void Ent_RecordObjPositions(int cx, int cz, const vec3_t position)
{
	int x, z, id;
	GraphObj *object;
	EntObjPos *entry;

	OListXZ(position, &cx, &cz);
	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			for (object = OListHeadXZ(x, z); object; object = FindOListNext(object)) {
				entry = &s_entOList[s_numentOList++];
				id = object->objID & OBJID_INDEX;
				if (object->objID & OBJID_MONSTER) {
					VectorCopy(gMonster[id].position, entry->position);
				} else {
					VectorCopy(object->position, entry->position);
				}
				entry->object = object;
			}
		}
	}
}

static void Ent_RestoreObjPositions(void)
{
	int i, id;
	GraphObj *object;
	EntObjPos *entry;

	for (i = 0; i < s_numentOList; i++) {
		entry = &s_entOList[i];
		object = entry->object;
		id = object->objID & OBJID_INDEX;
		if (object->objID & OBJID_MONSTER) {
			RemOList(object, gMonster[id].position);
			VectorCopy(entry->position, gMonster[id].position);
			GraphObj_CalcCollBase(object, gMonster[id].position);
			AddOList(object, gMonster[id].position);
			if (gMonster[id].mountSlot != -1)
				SetMonsterMount(id, gMonster[id].mountSlot);
		} else {
			RemOList(object, object->position);
			VectorCopy(entry->position, object->position);
			object->flags &= ~OBJF_STATIC;
			Terrain_MoveObject(gTerrain, object, object->position);
			GraphObj_CalcCollBase(object, object->position);
			AddOList(object, object->position);
		}
	}
	s_numentOList = 0;
}

void GetEntityWorldPos(BSPFile *bsp, int entnum, vec3_t pos)
{
	dmodel_t *model;
	BSPEntity *entity;
	i16 index;

	pos[0] = 0;
	pos[1] = 0;
	pos[2] = 0;
	index = bsp->entity_index[entnum];
	if (index < 0)
		return;
	entity = &bsp->entities[index];
	model = &bsp->dmodels[entity->model_index];
	VectorSubtract(model->maxs, model->mins, pos);
	VectorScale(pos, 0.5f, pos);
	VectorAdd(pos, model->mins, pos);
	Bsp2WorldTrans(bsp, pos, pos);
}

extern void asm_rotate_vec(vec3_t, const vec3_t, const mat3_t);

int MoveEntity(BSPFile *bsp, int entnum, float step, int hull, u8 mode, float *position)
{
	vec3_t dir;
	mat3_t matrix, inverse;
	dmodel_t *model;
	vec3_t start, bounds[2];
	int z;
	vec3_t motion, pos, center, push;
	int cz, hit, isMonster;
	float amount, height;
	BSPEntity *entity;
	i16 index;
	GraphObj *object, *next;
	vec3_t oldstart;
	int cx, wrap, flags, id, i, x;

	*position = 0;
	g_EntityStopFlag = 0;
	wrap = 0;
	index = bsp->entity_index[entnum];
	g_pushlist = 0;
	if (index < 0) {
		sprintf(zStr, "DEEP6: MOVEENTITY<0 ENTNUM:%d MODELNUM:%d", entnum, index);
		D6Debug(zStr, 1);
		return -1;
	}
	entity = &bsp->entities[index];
	model = &bsp->dmodels[entity->model_index];
	if (mode == MOVENT_QUERY) {
		if (entity->type == ENTTYPE_ROTATE)
			*position = entity->angle;
		else
			*position = model->origin[entity->axis];
		return 0;
	}
	if (mode == MOVENT_SET) {
		if (entity->type == ENTTYPE_ROTATE) {
			entity->angle = step;
			Identity(entity->rotation);
			switch (entity->axis) {
			case 0:
				Mat3_RotateX(entity->rotation, entity->angle);
				break;
			case 1:
				Mat3_RotateY(entity->rotation, entity->angle);
				break;
			case 2:
				Mat3_RotateZ(entity->rotation, entity->angle);
				break;
			}
			*position = entity->angle;
		} else {
			model->origin[entity->axis] = step;
			*position = model->origin[entity->axis];
		}
		return 0;
	}
	flags = 0;
	motion[0] = motion[1] = motion[2] = 0;
	if (entity->type != ENTTYPE_ROTATE) {
		if (entity->maxmove >= 0) {
			if (mode == MOVENT_OPEN) {
				motion[entity->axis] = step;
				if (model->origin[entity->axis] + motion[entity->axis] >= entity->maxmove) {
					motion[entity->axis] = entity->maxmove - model->origin[entity->axis];
					flags = MOVENT_OPENED;
				}
			} else if (mode == MOVENT_CLOSE) {
				motion[entity->axis] = -step;
				if (model->origin[entity->axis] + motion[entity->axis] <= 0) {
					motion[entity->axis] = -model->origin[entity->axis];
					flags = MOVENT_CLOSED;
				}
			}
		} else {
			if (mode == MOVENT_OPEN) {
				motion[entity->axis] = -step;
				if (model->origin[entity->axis] + motion[entity->axis] <= entity->maxmove) {
					motion[entity->axis] = entity->maxmove - model->origin[entity->axis];
					flags = MOVENT_OPENED;
				}
			} else if (mode == MOVENT_CLOSE) {
				motion[entity->axis] = step;
				if (model->origin[entity->axis] + motion[entity->axis] >= 0) {
					motion[entity->axis] = -model->origin[entity->axis];
					flags = MOVENT_CLOSED;
				}
			}
		}
		*position = model->origin[entity->axis];
	} else {
		if (entity->maxmove == ANGLE_360) {
			motion[entity->axis] = step;
			wrap = 1;
		} else if (entity->maxmove == -ANGLE_360) {
			motion[entity->axis] = -step;
			wrap = 1;
		} else if (entity->maxmove >= 0) {
			if (mode == MOVENT_OPEN) {
				motion[entity->axis] = step;
				if (entity->angle + motion[entity->axis] >= entity->maxmove) {
					motion[entity->axis] = entity->maxmove - entity->angle;
					flags = MOVENT_OPENED;
				}
			} else if (mode == MOVENT_CLOSE) {
				motion[entity->axis] = -step;
				if (entity->angle + motion[entity->axis] <= 0) {
					motion[entity->axis] = -entity->angle;
					flags = MOVENT_CLOSED;
				}
			}
		} else {
			if (mode == MOVENT_OPEN) {
				motion[entity->axis] = -step;
				if (entity->angle + motion[entity->axis] <= entity->maxmove) {
					motion[entity->axis] = entity->maxmove - entity->angle;
					flags = MOVENT_OPENED;
				}
			} else if (mode == MOVENT_CLOSE) {
				motion[entity->axis] = step;
				if (entity->angle + motion[entity->axis] >= 0) {
					motion[entity->axis] = -entity->angle;
					flags = MOVENT_CLOSED;
				}
			}
		}
		motion[entity->axis] = floor(motion[entity->axis] + 0.5);
		if (motion[entity->axis] == 0)
			return flags;
		*position = entity->angle;
	}
	VectorAdd(cliphull_size[hull][0], model->mins, bounds[0]);
	VectorAdd(cliphull_size[hull][1], model->maxs, bounds[1]);
	bounds[0][entity->axis] += model->origin[entity->axis];
	bounds[1][entity->axis] += model->origin[entity->axis];
	if (motion[entity->axis] > 0)
		bounds[1][entity->axis] += motion[entity->axis];
	else
		bounds[0][entity->axis] += motion[entity->axis];
	VectorAdd(bounds[0], cliphull_pad[0], bounds[0]);
	VectorAdd(bounds[1], cliphull_pad[1], bounds[1]);
	VectorSubtract(model->maxs, model->mins, center);
	VectorScale(center, 0.5f, center);
	VectorAdd(model->mins, center, center);
	Bsp2WorldTrans(bsp, center, center);
	Identity(matrix);
	switch (entity->axis) {
	case 0:
		Mat3_RotateX(matrix, motion[entity->axis]);
		break;
	case 1:
		Mat3_RotateY(matrix, motion[entity->axis]);
		break;
	case 2:
		Mat3_RotateZ(matrix, motion[entity->axis]);
		break;
	}
	s_numentOList = 0;
	Ent_RecordObjPositions(cx, cz, center);
	VectorCopy(center, g_entCenter);
	OListXZ(center, &cx, &cz);
	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			object = OListHeadXZ(x, z);
			for (next = object; next; next = next->oNext)
				next->link = 0;
			while (object) {
				if (object->link)
					goto nextObject;
				if (object->model->radius < 1)
					goto nextObject;
				if (object->flags & OBJF_FIXED)
					goto nextObject;
				object->link = object;
				if (entity->type == ENTTYPE_ROTATE) {
					Identity(matrix);
					switch (entity->axis) {
					case 0:
						Mat3_RotateX(matrix, motion[entity->axis]);
						break;
					case 1:
						Mat3_RotateY(matrix, motion[entity->axis]);
						break;
					case 2:
						Mat3_RotateZ(matrix, motion[entity->axis]);
						break;
					}
					Mat3_TransposeCopy(matrix, inverse);
					id = object->objID & OBJID_INDEX;
					if (object->objID & OBJID_MONSTER) {
						if (!gMonster[id].active)
							goto nextObject;
						if (gMonster[id].status >= STATUS_DEAD)
							goto nextObject;
						if (gMonster[id].mount != -1)
							goto nextObject;
						height = gMonster[id].height / BSP_SCALE;
						isMonster = 1;
						VectorCopy(gMonster[id].position, pos);
						World2BspTrans(bsp, pos, start);
					} else {
						if (!(object->objID & OBJID_ITEM) && !(object->objID & OBJID_PROP))
							goto nextObject;
						isMonster = 0;
						VectorCopy(object->position, pos);
						World2BspTrans(bsp, pos, start);
						height = 0;
					}
					VectorSubtract(start, entity->pivot, dir);
					asm_rotate_vec(dir, dir, inverse);
					VectorAdd(dir, entity->pivot, dir);
					VectorSubtract(dir, start, dir);
					VectorCopy(start, oldstart);
					hit = entobj_hitmodel(bsp, model, start, dir, height, hull, entity->type);
					if (hit <= ENTHIT_NONE)
						goto nextObject;
					if (hit == ENTHIT_MIDDLE) {
						if (isMonster) {
							gMonster[id].flags |= MONF_CRUSHED;
							if (!(gMonster[id].flags & MONF_FAUNA))
								g_EntityStopFlag = 1;
						} else {
							g_EntityStopFlag = 1;
						}
					}
					g_collSkipModel = entity->model_index;
					VectorSubtract(start, entity->pivot, push);
					asm_rotate_vec(push, push, matrix);
					VectorAdd(entity->pivot, push, push);
					VectorSubtract(push, start, push);
					Bsp2WorldTrans(bsp, push, push);
					if (!rotpush_r(object, push)) {
						g_collSkipModel = -1;
						if (isMonster) {
							gMonster[id].flags |= MONF_CRUSHED;
							if (!(gMonster[id].flags & MONF_FAUNA))
								g_EntityStopFlag = 1;
						} else {
							g_EntityStopFlag = 1;
						}
						return flags;
					}
					g_collSkipModel = -1;
				} else {
					id = object->objID & OBJID_INDEX;
					if (object->objID & OBJID_MONSTER) {
						if (!gMonster[id].active)
							goto nextObject;
						if (gMonster[id].status >= STATUS_DEAD)
							goto nextObject;
						if (gMonster[id].mount != -1)
							goto nextObject;
						height = gMonster[id].height / BSP_SCALE;
						isMonster = 1;
						VectorCopy(gMonster[id].position, pos);
						World2BspTrans(bsp, pos, start);
					} else {
						if (!(object->objID & OBJID_ITEM) && !(object->objID & OBJID_PROP))
							goto nextObject;
						isMonster = 0;
						VectorCopy(object->position, pos);
						World2BspTrans(bsp, pos, start);
						height = 0;
					}
					if (!entobj_inbounds(start, height, bounds))
						goto nextObject;
					VectorCopy(start, oldstart);
					dir[0] = dir[2] = 0;
					dir[1] = -1;
					hit = entobj_hitmodel(bsp, model, start, dir, 0.0f, hull, entity->type);
					VectorCopy(oldstart, start);
					if (hit > ENTHIT_NONE) {
						g_collSkipModel = entity->model_index;
						amount = motion[entity->axis] * BSP_SCALE;
						if (!liftpush_r(object, entity->axis, amount)) {
							Ent_RestoreObjPositions();
							g_collSkipModel = -1;
							if (isMonster) {
								gMonster[id].flags |= MONF_CRUSHED;
								if (!(gMonster[id].flags & MONF_FAUNA))
									g_EntityStopFlag = 1;
							} else {
								g_EntityStopFlag = 1;
							}
							return flags;
						}
						g_collSkipModel = -1;
					} else {
						for (i = 0; i < 3; i++)
							dir[i] = -motion[i];
						hit = entobj_hitmodel(bsp, model, start, dir, height, hull, entity->type);
						if (hit <= ENTHIT_NONE)
							goto nextObject;
						g_collSkipModel = entity->model_index;
						amount = motion[entity->axis] - (oldstart[entity->axis] - start[entity->axis]);
						amount *= BSP_SCALE;
						if (!liftpush_r(object, entity->axis, amount)) {
							Ent_RestoreObjPositions();
							g_collSkipModel = -1;
							if (isMonster) {
								gMonster[id].flags |= MONF_CRUSHED;
								if (!(gMonster[id].flags & MONF_FAUNA))
									g_EntityStopFlag = 1;
							} else {
								g_EntityStopFlag = 1;
							}
							return flags;
						}
						g_collSkipModel = -1;
					}
				}
nextObject:
				object = FindOListNext(object);
			}
		}
	}
	if (entity->type == ENTTYPE_ROTATE) {
		model->origin[0] = model->origin[1] = model->origin[2] = 0;
		entity->angle += motion[entity->axis];
		if (wrap)
			entity->angle = (int)entity->angle & ANGLE_MASK;
		Mat3_Identity(entity->rotation);
		switch (entity->axis) {
		case 0:
			Mat3_RotateX(entity->rotation, entity->angle);
			break;
		case 1:
			Mat3_RotateY(entity->rotation, entity->angle);
			break;
		case 2:
			Mat3_RotateZ(entity->rotation, entity->angle);
			break;
		}
		*position = entity->angle;
	} else {
		model->origin[entity->axis] += motion[entity->axis];
		*position = model->origin[entity->axis];
	}
	return flags;
}

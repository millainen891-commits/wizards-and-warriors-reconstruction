#include <stddef.h>
#include <math.h>
#include <stdlib.h>
#include "graphobj.h"
#include "aset.h"
#include "palette.h"
#include "asets.h"
#include "atqlist.h"
#include "bspobj.h"
#include "collide.h"
#include "combat.h"
#include "d6glob.h"
#include "deep6.h"
#include "frate.h"
#include "globals.h"
#include "olist.h"
#include "scenload.h"
#include "smcoll.h"
#include "terrain.h"
#include "treasure.h"
#include "vector.h"
#include "trig.h"
#include "missile.h"

u8 ArrowPnt[4][3] = {{3, 4, 14}, {6, 6, 14}, {0, 1, 14}, {5, 5, 14}};
Missile gMissile[MAX_MISSILES];
extern int Random(int);

int Missile_TargetAttachDest(vec3_t position, int target, int variant)
{
	int angle;

	angle = VecAngle(position[0], position[2], gMonster[target].position[0],
	    gMonster[target].position[2]) & ANGLE_MASK;
	angle = ((int)(angle - gMonster[target].rotation[1] + 128.0f) & ANGLE_MASK) / ANGLE_90;
	return ArrowPnt[angle][variant];
}

void Missile_Track(Missile *m)
{
	int attach, yaw, pitch, desired, facing;
	double alignment;
	vec3_t forward, pos, toward, dest;

	VectorCopy(m->gObj->position, pos);
	attach = Missile_TargetAttachDest(pos, m->target, m->variant);
	if (GraphObj_ValidAttach(gMonster[m->target].object, attach))
		GraphObj_CalcAttachBase(gMonster[m->target].object, attach, dest);
	else {
		VectorCopy(gMonster[m->target].object->collBase, dest);
	}
	if (m->target != m->source) {
		facing = -VecVAngle(pos, dest) & ANGLE_MASK;
		desired = VecAngle(pos[0], pos[2], dest[0], dest[2]) & ANGLE_MASK;
		pitch = VecAngleDif(facing, m->pitch);
		yaw = VecAngleDif(desired, m->yaw);
	} else {
		Vec3_SubVec3Copy(dest, pos, toward);
		Vec3_MulScalarCopy(m->direction[2], 32.0, forward);
		forward[1] = toward[1] = 0;
		facing = VecAngle(0, 0, forward[0], forward[2]) & ANGLE_MASK;
		desired = VecAngle(0, 0, toward[0], toward[2]) & ANGLE_MASK;
		Vec3_Normalize(toward);
		Vec3_Normalize(forward);
		alignment = toward[0] * forward[0] + toward[2] * forward[2];
		if (alignment > 0.8 || desired - facing < 0)
			yaw = pitch = 0;
		else
			yaw = pitch = 65;
	}
	if (abs(pitch) < 64 && abs(yaw) < 64) {
		VecBaseToDestDirMat(pos, dest, m->direction);
		m->missed = 0;
		m->tracking = 1;
	} else if (m->target != m->source) {
		m->tracking = 0;
		m->missed = 1;
	} else {
		toward[0] = 100.0 * sin(g_frameMS * 0.008);
		toward[1] = 0;
		toward[2] = 100.0 * cos(g_frameMS * 0.008);
		Vec3_MulMat3(toward, m->direction);
		Vec3_AddVec3Copy(m->gObj->position, toward, dest);
		dest[1] = pos[1];
		VecBaseToDestDirMat(pos, dest, m->direction);
		m->tracking = 1;
		m->missed = 0;
	}
	VectorInverseCopy(m->direction[2], m->normal);
	m->distance = DotProduct(dest, m->normal);
}

void Missile_MoveZ(Missile *m, float step)
{
	vec3_t delta, pos;

	RemOList(m->gObj, m->gObj->position);
	delta[0] = 0;
	delta[1] = 0;
	delta[2] = step;
	Vec3_MulMat3(delta, m->direction);
	VectorAdd(m->gObj->position, delta, pos);
	if (CameraHit(gTerrain, m->gObj->position, pos, 1, 0, 0) & COLLIDE_HIT) {
		m->collision = MISSILEHIT_WORLD;
		m->missed = 1;
	}
	VectorCopy(pos, m->gObj->position);
	GraphObj_CalcCollBase(m->gObj, m->gObj->position);
	Terrain_MoveObject(gTerrain, m->gObj, m->gObj->position);
	AddOList(m->gObj, m->gObj->position);
}

void Missile_Launch(int source, int target, int item, GraphObj *object, int phase,
	vec3_t origin, int quantity, float speed, int track, int weapon, int ammo,
	int penetration, int hitBonus, int enchantLevel, Dice damage)
{
	Missile *m;
	int slot, attach, missed;
	vec3_t dest, angles;
	long index;

	for (index = 0; index < MAX_MISSILES; index++)
		if (!gMissile[index].active)
			break;
	if (index == MAX_MISSILES)
		return;
	m = &gMissile[index];
	m->variant = Random(2);
	m->item = weapon;
	m->ammo = ammo;
	m->penetration = penetration;
	m->hitBonus = hitBonus;
	m->enchantLevel = enchantLevel;
	m->damage = damage;
	missed = 0;
	if (gMonster[target].status == STATUS_INANIMATE) {
		VectorCopy(gMonster[target].position, dest);
		dest[1] += 0.75 * gMonster[target].height;
		track = 0;
		missed = 2;
	} else {
		attach = Missile_TargetAttachDest(origin, target, m->variant);
		if (GraphObj_ValidAttach(gMonster[target].object, attach))
			GraphObj_CalcAttachBase(gMonster[target].object, attach, dest);
		else {
			VectorCopy(gMonster[target].object->collBase, dest);
		}
	}
	angles[0] = -VecVAngle(origin, dest) & ANGLE_MASK;
	angles[1] = VecAngle(origin[0], origin[2], dest[0], dest[2]) & ANGLE_MASK;
	angles[2] = 0;
	m->pitch = angles[0];
	m->yaw = angles[1];
	m->gObj = object;
	if (!m->gObj) {
		slot = CreateItemObject(item, origin, angles, 0);
		m->gObj = gTerrObj[slot];
		NetMsg_NEWITEM(slot);
	} else {
		VectorCopy(angles, m->gObj->rotation);
		GraphObj_UpdateMatrix(m->gObj);
	}
	VecBaseToDestDirMat(m->gObj->position, dest, m->direction);
	m->source = source;
	m->target = target;
	m->quantity = quantity;
	m->missed = missed;
	m->speed = speed * 0.001;
	m->active = 1;
	m->collision = MISSILEHIT_NONE;
	m->phase = phase;
	m->tracking = target == -1 ? 0 : track;
	m->lastHit = -1;
	VectorInverseCopy(m->direction[2], m->normal);
	m->distance = DotProduct(dest, m->normal);
	NetMsg_NEWMISSILE(m->gObj->objID & OBJID_INDEX, 1);
	Missile_MoveZ(m, 512.0);
	NetMsg_MSLMOVE(m->gObj->objID & OBJID_INDEX);
}

int Missile_Move(Missile *m, float vertical)
{
	float distance, desiredY;
	int collision;
	int hit = -1;
	int attach;
	int track = 1;
	int returning;
	vec3_t aim, old, step, position;

	RemOList(m->gObj, m->gObj->position);
	if (m->item)
		returning = Item[m->item].flags & ITEM_RETURNS;
	else
		returning = 0;
	step[1] = step[0] = 0;
	step[2] = g_frameMS * m->speed;
	Vec3_MulMat3(step, m->direction);
	if (vertical != 0)
		step[1] = vertical * 0.001 * g_frameMS;
	VectorAdd(m->gObj->position, step, position);
	desiredY = position[1];
	collision = CameraHit(gTerrain, m->gObj->position, position, 1, 0, 0);
	m->missed = 0;
	if ((collision & COLLIDE_HIT) || position[1] != desiredY) {
		m->collision = MISSILEHIT_WORLD;
		m->missed = 1;
		track = 0;
	} else if (m->target != m->source) {
		distance = DotProduct(m->gObj->position, m->normal);
		distance -= m->distance;
		if (distance <= 0.0f) {
			m->missed = 1;
			m->collision = MISSILEHIT_NONE;
		}
	}
	if (m->collision != MISSILEHIT_WORLD && m->active) {
		VectorCopy(position, step);
		VectorCopy(m->gObj->position, old);
		collision = SM_Model_Collide(m->gObj, old, step, m->source, m->target, 0);
		if (collision >= 0) {
			hit = collision;
			m->collision = MISSILEHIT_ACTOR;
			if (returning && m->target == collision) {
				VectorCopy(m->gObj->position, old);
				attach = Missile_TargetAttachDest(old, m->target, m->variant);
				if (GraphObj_ValidAttach(gMonster[collision].object, attach))
					GraphObj_CalcAttachBase(gMonster[collision].object, attach, aim);
				else {
					VectorCopy(gMonster[collision].object->collBase, aim);
				}
				VectorCopy(aim, position);
				track = 0;
			}
		} else if (collision == -2) {
			m->collision = MISSILEHIT_WORLD;
			m->missed = 1;
			VectorCopy(step, position);
			track = 0;
		} else {
			hit = -1;
			m->collision = MISSILEHIT_NONE;
		}
	}
	VectorCopy(position, m->gObj->position);
	if (m->tracking && track)
		Missile_Track(m);
	GraphObj_CalcCollBase(m->gObj, m->gObj->position);
	Terrain_MoveObject(gTerrain, m->gObj, m->gObj->position);
	AddOList(m->gObj, m->gObj->position);
	NetMsg_MSLMOVE(m->gObj->objID & OBJID_INDEX);
	return hit;
}

void Missile_Attach(Missile *m, vec3_t approach)
{
	int target, attach, slot;

	m->active = 0;
	target = m->target;
	if (target == -1)
		return;
	attach = Missile_TargetAttachDest(approach, target, m->variant);
	slot = m->gObj->objID & OBJID_INDEX;
	if (gMonster[target].object->attachments[attach] || !GraphObj_ValidAttach(gMonster[target].object, attach)) {
		m->gObj->flags &= ~OBJF_NOPHYSICS;
		NetMsg_NEWMISSILE(slot, 0);
		AddWorldItemList(slot);
		NetMsg_MSLMOVE(slot);
	} else {
		m->gObj->objID = gTerrObjData[slot] + OBJID_ATTACH;
		gTerrObj[slot] = NULL;
		gTerrObjData[slot] = 0;
		m->gObj->ext = gTerrObjExt[slot];
		gTerrObjExt[slot] = NULL;
		RemOList(m->gObj, m->gObj->position);
		if (m->gObj->leaf != -1 && m->gObj->area != -1)
			bsp_remove_object(bspListBSP[m->gObj->area], m->gObj);
		if (m->gObj->tileX != -1 && m->gObj->tileY != -1)
			Tile_RemoveObject(gTerrain, m->gObj);
		GraphObj_AttachObject(gMonster[target].object, attach, m->gObj);
		NetMsg_MSLATTACH(slot, target, attach);
		if (gMonster[target].status >= STATUS_DEAD)
			ATQAnimEvent(target, Anim_DeadDown(target, ASET_DEADDOWN), target, ACTION_DETACH, attach);
	}
}

void Missile_SetOrigin(Missile *m, int origin)
{
	RemOList(m->gObj, m->gObj->position);
	GraphObj_SetOrigin(m->gObj, origin);
	GraphObj_CalcCollBase(m->gObj, m->gObj->position);
	Terrain_MoveObject(gTerrain, m->gObj, m->gObj->position);
	AddOList(m->gObj, m->gObj->position);
	NetMsg_MSLORIGIN(m->gObj->objID & OBJID_INDEX, origin);
}

void Missile_ReLaunch(Missile *m, int force)
{
	vec3_t origin, dest, angles, delta;
	int attach;

	VectorCopy(m->gObj->position, origin);
	m->variant = 2;
	m->missed = 0;
	attach = Missile_TargetAttachDest(origin, m->target, m->variant);
	if (GraphObj_ValidAttach(gMonster[m->target].object, attach))
		GraphObj_CalcAttachBase(gMonster[m->target].object, attach, dest);
	else {
		VectorCopy(gMonster[m->target].object->collBase, dest);
	}
	angles[0] = -VecVAngle(origin, dest) & ANGLE_MASK;
	angles[1] = VecAngle(origin[0], origin[2], dest[0], dest[2]) & ANGLE_MASK;
	m->pitch = angles[0];
	m->yaw = angles[1];
	angles[2] = 0;
	VectorCopy(angles, m->gObj->rotation);
	GraphObj_UpdateMatrix(m->gObj);
	Vec3_SubVec3Copy(dest, origin, delta);
	if (force || VectorMagnitude(delta) < 2048.0f)
		VecBaseToDestDirMat(m->gObj->position, dest, m->direction);
	m->target = m->source;
	m->active = 1;
	m->collision = MISSILEHIT_NONE;
	m->tracking = 1;
	VectorInverseCopy(m->direction[2], m->normal);
	m->distance = DotProduct(dest, m->normal);
	NetMsg_MSLMOVE(m->gObj->objID & OBJID_INDEX);
}

void Missile_Update_Return(Missile *m)
{
	char message[256];
	int hit, result, attach;
	vec3_t dest, pos;

	switch (m->phase) {
	case MISSILEPHASE_LAUNCH:
	case 1:
		Missile_SetOrigin(m, 0);
		m->phase = MISSILEPHASE_FLY;
		break;
	case MISSILEPHASE_FLY:
	case MISSILEPHASE_FALL:
		hit = Missile_Move(m, 0);
		if (m->missed) {
			if (m->target != m->source) {
				if (m->collision == MISSILEHIT_WORLD) {
					m->target = m->source;
					Missile_ReLaunch(m, 1);
					return;
				}
				m->target = m->source;
				Missile_ReLaunch(m, 0);
			} else if (m->collision == MISSILEHIT_WORLD) {
				VectorCopy(m->gObj->position, pos);
				attach = Missile_TargetAttachDest(pos, m->target, m->variant);
				if (GraphObj_ValidAttach(gMonster[m->target].object, attach))
					GraphObj_CalcAttachBase(gMonster[m->target].object, attach, dest);
				else {
					VectorCopy(gMonster[m->target].object->collBase, dest);
				}
				result = CameraHit(gTerrain, pos, dest, 1, 0, 0) & COLLIDE_HIT;
				if (!result) {
					result = SM_Model_Collide(m->gObj, pos, dest, m->source, m->target, 0);
					if (result != -2)
						result = 0;
				}
				if (!result) {
					m->target = m->source;
					Missile_ReLaunch(m, 1);
					return;
				}
				m->active = 0;
				NetMsg_NEWMISSILE(m->gObj->objID & OBJID_INDEX, 0);
				m->gObj->flags &= ~OBJF_NOPHYSICS;
				AddWorldItemList(m->gObj->objID & OBJID_INDEX);
				NetMsg_MSLMOVE(m->gObj->objID & OBJID_INDEX);
			}
		}
		if (hit == -1)
			return;
		if (m->source == m->target && hit == m->target) {
			m->active = 0;
			NetMsg_NEWMISSILE(m->gObj->objID & OBJID_INDEX, 0);
			m->gObj->flags &= ~OBJF_NOPHYSICS;
			NetMsg_MSLMOVE(m->gObj->objID & OBJID_INDEX);
			if (!gMultiPlayer || gController)
				OpReturnItem(m->source, m->gObj->objID);
			return;
		}
		if (m->lastHit == hit)
			return;
		m->lastHit = hit;
		result = ExecMissile(m->source, hit, message, m->missed, m->item, m->ammo,
		    m->penetration, m->hitBonus, m->enchantLevel, m->damage);
		if (result) {
			CombatMessage(0, message, 1000, COLOR_WHITE);
			OutputRDMsg();
		}
		if (m->collision != MISSILEHIT_WORLD && hit == m->target) {
			m->target = m->source;
			if (result == MISSILERES_HIT)
				Missile_ReLaunch(m, 1);
			else
				Missile_ReLaunch(m, 0);
		}
		break;
	}
}

void Missile_Update_Normal(Missile *m)
{
	char message[256];
	vec3_t pos;
	int hit, result;

	switch (m->phase) {
	case MISSILEPHASE_LAUNCH:
	case 1:
		Missile_SetOrigin(m, 0);
		m->phase = MISSILEPHASE_FLY;
		return;
	case MISSILEPHASE_FLY:
	case MISSILEPHASE_FALL:
		break;
	default:
		return;
	}
	VectorCopy(m->gObj->position, pos);
	if (m->phase == MISSILEPHASE_FLY)
		hit = Missile_Move(m, 0);
	else
		hit = Missile_Move(m, -1024);
	if (hit >= 0 && m->lastHit == hit)
		return;
	if (m->collision) {
		m->lastHit = hit;
		if (Item[m->ammo].attackKind & WEAPON_BOMB)
			result = ExecMissileBomb(m->ammo, m->source, m->target, m->gObj->position, &m->direction);
		else {
			result = ExecMissile(m->source, m->target, message, m->missed, m->item, m->ammo,
			    m->penetration, m->hitBonus, m->enchantLevel, m->damage);
			if (result) {
				CombatMessage(0, message, 1000, COLOR_WHITE);
				OutputRDMsg();
			}
		}
		if (result == MISSILERES_EXPLODED) {
			m->active = 0;
			NetMsg_NEWMISSILE(m->gObj->objID & OBJID_INDEX, 0);
			m->phase = MISSILEPHASE_FALL;
			m->gObj->flags &= ~OBJF_NOPHYSICS;
			NetMsg_DELTERROBJ(m->gObj->objID & OBJID_INDEX);
		} else if (m->collision == MISSILEHIT_WORLD) {
			m->active = 0;
			NetMsg_NEWMISSILE(m->gObj->objID & OBJID_INDEX, 0);
			m->gObj->flags &= ~OBJF_NOPHYSICS;
			AddWorldItemList(m->gObj->objID & OBJID_INDEX);
			NetMsg_MSLMOVE(m->gObj->objID & OBJID_INDEX);
		} else if (result > MISSILERES_MISSED) {
			Missile_Attach(m, pos);
			m->active = 0;
			m->collision = MISSILEHIT_ATTACHED;
		} else {
			m->gObj->rotation[0] = 0;
			GraphObj_UpdateMatrix(m->gObj);
			NetMsg_MSLMOVE(m->gObj->objID & OBJID_INDEX);
			m->tracking = 0;
			m->missed = 1;
			m->phase = MISSILEPHASE_FALL;
		}
	}
	if (m->missed) {
		m->tracking = 0;
		m->phase = MISSILEPHASE_FALL;
	}
}

void Missile_Update(void)
{
	int i, item;

	if (gMultiPlayer && !gController)
		return;
	for (i = 0; i < MAX_MISSILES; i++) {
		if (!gMissile[i].active)
			continue;
		item = gMissile[i].item;
		if (item)
			item = Item[item].flags;
		if (item & ITEM_RETURNS)
			Missile_Update_Return(&gMissile[i]);
		else
			Missile_Update_Normal(&gMissile[i]);
	}
}

void Missile_Init(void)
{
	int i;

	for (i = 0; i < MAX_MISSILES; i++)
		gMissile[i].active = 0;
}

void Missile_Done(void)
{
	int i;

	for (i = 0; i < MAX_MISSILES; i++)
		gMissile[i].active = 0;
}

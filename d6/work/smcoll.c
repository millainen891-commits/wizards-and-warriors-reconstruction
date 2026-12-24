#include <stddef.h>
#include <string.h>
#include "graphobj.h"
#include "model.h"
#include "spells.h"
#include "terrain.h"
#include "effect.h"
#include "missile.h"
#include "olist.h"
#include <assert.h>
#include "collide.h"
#include "collisio.h"
#include "d6glob.h"
#include "deep6.h"
#include "obj_phys.h"
#include "vector.h"
#include "particle.h"
#include "smcoll.h"
















float FSquare(float a)
{
	return a * a;
}
















int Box_Sphere_Intersect(const vec3_t a, const vec3_t b, const vec3_t center, float radius)
{
	vec3_t low, high;
	int axis;
	float sum = 0.0f;






	for (axis = 0; axis < 3; axis++) {
		if (a[axis] < b[axis]) {
			low[axis] = a[axis];
			high[axis] = b[axis];
		} else {
			high[axis] = a[axis];
			low[axis] = b[axis];
		}
	}


	for (axis = 0; axis < 3; axis++) {
		if (center[axis] < low[axis])
			sum += FSquare(center[axis] - low[axis]);
		else if (center[axis] > high[axis])
			sum += FSquare(center[axis] - high[axis]);
	}


	return sum <= radius * radius;
}
















extern int InBSPArea(const vec3_t);
















int Effect_GObj_Collide_Valid(Effect *effect, GraphObj *targetObj)
{
	int id = -1;






	assert(effect);
	assert(targetObj);


	if (!(targetObj->objID & OBJID_MONSTER))
		return -1;

	if (effect->object) {
		if (targetObj == effect->object)
			return -1;

		if (targetObj->model->radius < 1.0f)
			return -1;
	}




	if (targetObj->objID & OBJID_MONSTER) {
		id = targetObj->objID & OBJID_INDEX;

		if (!gMonster[id].active)
			return -1;

		if (id == effect->target)
			return id;

		if (gMonster[id].status >= STATUS_DEAD || gMonster[id].mount != -1)
			return -1;
	}




	if (id == effect->owner)
		return -1;
	return id;
}





















int Missile_GObj_Collide_Valid(Missile *missile, GraphObj *targetObj)
{
	int id;








	assert(missile);
	assert(targetObj);


	if (missile->gObj && targetObj == missile->gObj)
		return -1;


	if (!(targetObj->objID & OBJID_MONSTER))
		return -2;
	id = targetObj->objID & OBJID_INDEX;


	if (id == missile->target)
		return id;

	if (targetObj->objID & OBJID_MONSTER) {
		if (!gMonster[id].active || gMonster[id].status >= STATUS_DEAD ||
			gMonster[id].mount != -1) return -1;
	}




	if (missile->source == id && !(Item[missile->item].flags & ITEM_RETURNS))
		return -1;
	return id;
}

























int Particle_GObj_Collide_Valid(ParticleTrail *pt, GraphObj *targetObj)
{
	int id = -1, spell;









	assert(pt);
	assert(targetObj);


	if (!(targetObj->objID & OBJID_MONSTER))
		return -1;


	if (targetObj->objID & OBJID_MONSTER) {
		id = targetObj->objID & OBJID_INDEX;

		if (!gMonster[id].active)
			return -1;

		if (id == pt->target)
			return id;

		if (gMonster[id].mount != -1)
			return -1;

		if (gMonster[id].status >= STATUS_DEAD) {
			spell = pt->spell < SPELL_SPECIAL ? gSpellData[pt->spell].id : pt->spell;

			if (spell != SPELL_RESURRECT && spell != SPELL_REBIRTH)
				return -1;
		}



		if (id == pt->owner)
			return -1;
	}



	return id;
}


















void Effect_Build_Bounding_Box(GraphObj *targetObj, vec3_t lo, vec3_t hi, float scale)
{
	vec3_t origin;







	VectorCopy(targetObj->position, origin);
	assert(targetObj);
	lo[0] = origin[0] - scale * targetObj->model->radius;
	lo[1] = origin[1];
	lo[2] = origin[2] - scale * targetObj->model->radius;
	hi[0] = origin[0] + scale * targetObj->model->radius;
	hi[1] = origin[1] + 2.0f * targetObj->model->height;
	hi[2] = origin[2] + scale * targetObj->model->radius;
}












int SM_TreeWall_Collide(vec3_t position)
{
	vec3_t pos;
	int area;




	VectorCopy(position, pos);
	area = InBSPArea(pos);
	if (area == -1)
		area = InBSPBounds(gTerrain, pos);
	if (area == -1 && Terrain_XYToTile(gTerrain, (int)pos[0] >> TILE_SHIFT,
		(int)pos[2] >> TILE_SHIFT)->flags) return 1;
	return 0;
}












extern int Effect_Model_Collide(Effect *);












int Effect_Line_Model_Collide(Effect *effect)
{
	vec3_t origin, current, delta, step;
	int hit;
	float traveled;
	Effect sample;




	assert(effect);

	if (effect->flags & EFXF_NOCOLLIDE)
		return -1;
	memcpy(&sample, effect, sizeof(sample));
	VectorCopy(effect->direction, step);
	Vec3_MulScalar(step, 64.0f);
	VectorCopy(effect->position, origin);
	VectorCopy(origin, current);
	traveled = 0;

	while (traveled <= effect->maxDistance) {
		Vec3_SubVec3Copy(current, origin, delta);
		traveled = VectorMagnitude(delta);
		Vec3_AddVec3(current, step);
		VectorCopy(current, sample.position);
		hit = Effect_Model_Collide(&sample);
		if (hit != -1) {
			VectorCopy(gMonster[hit].position, delta);
			delta[1] += gMonster[hit].height * 0.75;
			Vec3_SubVec3(delta, effect->position);
			traveled = VectorMagnitude(delta);
			effect->maxDistance = traveled;
			effect->distance = traveled;
			return hit;
		}
	}


	return -1;
}












int Effect_Model_Collide(Effect *effect)
{
	int cx, cz;
	int hit = -1;
	int x, id, z;
	vec3_t lo, hi, position, target, delta;
	GraphObj *object;





	assert(effect);


	if (effect->target != -1 && effect->owner != -1) {
		Vec3_SubVec3Copy(gMonster[effect->target].position, gMonster[effect->owner].position, target);
		Vec3_SubVec3Copy(effect->position, gMonster[effect->owner].position, delta);


		if (VectorMagnitude(target) * 0.3 > VectorMagnitude(delta))
			return -1;
	}




	VectorCopy(effect->position, position);
	OListXZ(position, &cx, &cz);


	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z > OLIST_SIZE)
			continue;


		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x > OLIST_SIZE)
				continue;


			for (object = OListHeadXZ(x, z); object; object = FindOListNext(object)) {
				id = Effect_GObj_Collide_Valid(effect, object);


				if (id != -1) {
					if (id == effect->target || effect->owner == -1)
						Effect_Build_Bounding_Box(object, lo, hi, 1.0f);
					else
						Effect_Build_Bounding_Box(object, lo, hi, 0.33f);


					if (Box_Sphere_Intersect(lo, hi, effect->position, 1.0f))
						hit = id;
				}
			}
		}
	}




	return hit;
}

























int Missile_Model_Collide_Helper(Missile *missile, vec3_t point)
{
	int x, cx, z, cz, id;
	int hit = -1;
	vec3_t lo, hi, position, target, delta;
	GraphObj *object;









	assert(missile);
	assert(missile->gObj);



	if (missile->target != -1 && missile->source != -1 && missile->target != missile->source) {
		Vec3_SubVec3Copy(gMonster[missile->target].position, gMonster[missile->source].position, target);
		Vec3_SubVec3Copy(point, gMonster[missile->source].position, delta);



		if (VectorMagnitude(target) * 0.3 > VectorMagnitude(delta))
			return -1;
	}






	VectorCopy(point, position);
	OListXZ(position, &cx, &cz);



	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z > OLIST_SIZE)
			continue;



		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x > OLIST_SIZE)
				continue;



			for (object = OListHeadXZ(x, z); object; object = FindOListNext(object)) {
				id = Missile_GObj_Collide_Valid(missile, object);


				if (id != -1) {
					if (id == missile->target || missile->source == -1) {
						if (missile->item && (Item[missile->item].flags & ITEM_RETURNS))
							Effect_Build_Bounding_Box(object, lo, hi, 1.5f);
						else
							Effect_Build_Bounding_Box(object, lo, hi, 1.0f);
					} else if (id == -2)
						Effect_Build_Bounding_Box(object, lo, hi, 1.0f);
					else
						Effect_Build_Bounding_Box(object, lo, hi, 0.33f);


					if (missile->item && (Item[missile->item].flags & ITEM_RETURNS)) {
						if (Box_Sphere_Intersect(lo, hi, point, 64.0f))
							hit = id;
					} else if (Box_Sphere_Intersect(lo, hi, point, 1.0f))
						hit = id;
				}
			}
		}
	}






	return hit;
}




































int Missile_Model_Collide(Missile *pMissile, vec3_t dest)
{
	float traveled, distance;
	vec3_t current, point, delta, step, origin;
	int hit;
	Missile sample;













	assert(pMissile);
	memcpy(&sample, pMissile, sizeof(sample));
	VectorCopy(pMissile->direction[2], step);
	Vec3_MulScalar(step, 64.0f);
	VectorCopy(pMissile->gObj->position, origin);
	VectorCopy(origin, current);
	Vec3_SubVec3Copy(pMissile->gObj->position, dest, delta);
	distance = VectorMagnitude(delta);
	traveled = 0;

	while (traveled <= distance) {
		Vec3_SubVec3Copy(current, origin, delta);
		traveled = VectorMagnitude(delta);
		Vec3_AddVec3(current, step);
		VectorCopy(current, point);
		hit = Missile_Model_Collide_Helper(&sample, point);

		if (hit != -1) {
			VectorCopy(point, dest);
			return hit;
		}



		if (SM_TreeWall_Collide(point)) {
			Vec3_MulScalarCopy(pMissile->direction[2], 1024.0f, delta);
			Vec3_SubVec3(point, delta);
			return -2;
		}
	}


	return -1;
}

















int Particle_Model_Collide(ParticleTrail *pt)
{
	vec3_t position, delta, target, lo, hi;
	int x;
	int hit = -1;
	int z, cx, cz, id;
	GraphObj *object;







	assert(pt);


	if (pt->target != -1 && pt->owner != -1) {
		Vec3_SubVec3Copy(gMonster[pt->target].position, gMonster[pt->owner].position, target);
		Vec3_SubVec3Copy(pt->position, gMonster[pt->owner].position, delta);


		if (VectorMagnitude(target) * 0.3 > VectorMagnitude(delta))
			return -1;
	}



	VectorCopy(pt->position, position);
	OListXZ(position, &cx, &cz);

	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z > OLIST_SIZE)
			continue;

		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x > OLIST_SIZE)
				continue;

			for (object = OListHeadXZ(x, z); object; object = FindOListNext(object)) {
				id = Particle_GObj_Collide_Valid(pt, object);

				if (id != -1) {
					if (id == pt->target || pt->owner == -1)
						Effect_Build_Bounding_Box(object, lo, hi, 1.0f);
					else
						Effect_Build_Bounding_Box(object, lo, hi, 0.7f);

					if (Box_Sphere_Intersect(lo, hi, pt->position, 1.0f))
						hit = id;
				}
			}
		}
	}



	return hit;
}



















int Find_Closest_Monster(vec3_t position)
{
	int x, z, cx, cz, closest = -1, id;
	float distance;
	vec3_t delta;
	GraphObj *obj;







	OListXZ(position, &cx, &cz);

	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z > OLIST_SIZE)
			continue;

		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x > OLIST_SIZE)
				continue;
			obj = OListHeadXZ(x, z);

			while (obj) {
				DeltaVec(delta, position, obj->position);

				if (closest == -1 || VectorMagnitude(delta) < distance) {
					if (obj->objID & OBJID_MONSTER) {
						id = obj->objID & OBJID_INDEX;

						if (!gMonster[id].active) {
							closest = id;
							distance = VectorMagnitude(delta);
						}
					}



					obj = FindOListNext(obj);
				}
			}
		}
	}



	return closest;
}



















int AI_SM_GObj_Collide_Valid(GraphObj *obj, GraphObj *targetObj)
{
	u32 tag;
	int id;







	assert(targetObj);
	tag = targetObj->objID;


	if (obj == targetObj)
		return 0;

	if (tag & OBJID_ITEM)
		return 0;

	if (tag & OBJID_MONSTER) {
		id = tag & OBJID_INDEX;

		if (!gMonster[id].active || gMonster[id].status >= STATUS_DEAD ||
			(gMonster[id].flags & MONF_FOLLOWER) || gMonster[id].mount != -1) return 0;
	}




	return tag;
}





















int AI_SM_Model_Collide(GraphObj *self, vec3_t pPosition)
{
	vec3_t lo, hi, pos;
	int cx, cz, x, z, tag, hit = 0;
	GraphObj *object;








	assert(pPosition);
	VectorCopy(pPosition, pos);
	OListXZ(pos, &cx, &cz);


	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z > OLIST_SIZE)
			continue;


		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x > OLIST_SIZE)
				continue;

			for (object = OListHeadXZ(x, z); object; object = FindOListNext(object)) {
				if (object != self) {
					tag = AI_SM_GObj_Collide_Valid(self, object);

					if (tag) {
						Effect_Build_Bounding_Box(object, lo, hi, 1.0f);

						if (Box_Sphere_Intersect(lo, hi, pPosition, 1.0f))
							hit = tag;
					}
				}
			}
		}
	}




	return hit;
}























int AI_SM_Model_Seg_Collide(GraphObj *self, vec3_t pBase, vec3_t pDest)
{
	vec3_t pos, step, delta;
	float traveled = 0, distance;
	int hit;









	assert(pBase);
	assert(pDest);
	Vec3_SubVec3Copy(pDest, pBase, step);
	VectorNormalize(step);
	Vec3_MulScalar(step, 64.0f);
	Vec3_SubVec3Copy(pBase, pDest, delta);
	distance = VectorMagnitude(delta);
	VectorCopy(pBase, pos);
	while (traveled <= distance) {
		Vec3_SubVec3Copy(pos, pBase, delta);
		traveled = VectorMagnitude(delta);
		Vec3_AddVec3(pos, step);
		hit = AI_SM_Model_Collide(self, pos);
		if (hit) {
			VectorCopy(pos, pDest);
			return hit;
		}
	}
	return 0;
}

int AI_SM_Line_Collide(GraphObj *self, vec3_t base, vec3_t dest)
{
	CameraHit(gTerrain, base, dest, 0, 0, 0);
	return AI_SM_Model_Seg_Collide(self, base, dest);
}

extern int Random(int);
int smcoll_bHit = 0;

int SM_Model_Collide(GraphObj *obj, vec3_t base, vec3_t dest, int source, int target, int flags)
{
	int outside, area, tag, id, pick, i, member;

	smcoll_bHit = 0;
	area = InBSPArea(base);
	if (area == -1)
		area = InBSPBounds(gTerrain, base);
	outside = area == -1;
	tag = SM_ObjectCollision_nof(obj, base, dest, 1.0f, 1.0f, outside, source, target, flags);
	if ((tag & OBJID_MONSTER) && tag != -1) {
		id = tag & OBJID_INDEX;
		if (id >= 0 && id < MAX_PC) {
			pick = -1;
			for (i = 0; i < gPartyN; i++) {
				member = gPartyI[i];
				if (gMonster[member].active && gMonster[member].status < STATUS_DEAD &&
					pc[member].orderOps.banner == pc[id].orderOps.banner && (!Random(gPartyN) || pick == -1))
					pick = member;
			}
			if (!gMonster[id].active)
				id = pick;
			if (target >= 0 && target < MAX_PC && pc[target].orderOps.banner == pc[id].orderOps.banner)
				id = target;
			else
				id = pick;
		}
		smcoll_bHit = 1;
	} else if (tag == -1) {
		id = -2;
		smcoll_bHit = 1;
	} else {
		if (tag)
			smcoll_bHit = 1;
		id = -1;
	}
	return id;
}

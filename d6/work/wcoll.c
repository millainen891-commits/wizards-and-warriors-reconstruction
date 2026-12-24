#include <stdlib.h>
#include <math.h>
#include "events.h"
#include "graphobj.h"
#include "model.h"
#include "rotobj.h"
#include "bsp.h"
#include "bsp_phys.h"
#include "collide.h"
#include "collisio.h"
#include "d6glob.h"
#include "deep6.h"
#include "frate.h"
#include "globals.h"
#include "nav_sys.h"
#include "obj_phys.h"
#include "objext.h"
#include "olist.h"
#include "pccreate.h"
#include "pushy.h"
#include "scenload.h"
#include "terrain.h"
#include "wcoll.h"

#define MAX_CLIMBSKILL (512)

static GraphObj *s_prop;
static Monster *s_pmonster;

static vec3_t s_nullvec[3] = { 0, 0, 0 };
GraphObj *g_latchptr = NULL;
float pl_gravity = 300.0f;
float pl_swimsink = 500.0f;
float pl_jumpvel = 3500.0f;
float pl_wgtpull = 10.0f;
int g_bSpecialHit = 0;

extern vec3_t g_vSpecialDir;
extern int InBSPArea(const vec3_t);

void DragMBody(GraphObj *object, vec3_t position)
{
	MoveRequest request;
	int index;

	index = object->objID & OBJID_INDEX;
	if (!gMonster[index].active)
		return;

	VectorCopy(gMonster[index].position, request.old);
	request.object = object;
	g_latchptr = object;
	VectorCopy(position, gMonster[index].position);
	request.flags = MOVEF_SLIDE;
	request.stepHeight = MOVE_STEPHEIGHT;
	world_move(&request);
	g_latchptr = 0;
	if (gMultiPlayer && gController)
		NetMsg_PUSHPACK(g_pushlist);
	CheckPushyExtObjects(g_pushlist);
}

void DragProp(GraphObj *object, vec3_t target, int lift)
{
	MoveRequest request;
	int id;
	float y;

	id = object->objID & OBJID_INDEX;
	if (!gTerrObj[id])
		return;

	if (lift) {
		y = target[1];
		request.object = object;
		VectorCopy(object->position, request.old);
		g_latchptr = object;
		object->position[1] += 512.0f;
		request.stepHeight = 0;
		request.flags = 0;
		world_move(&request);

		request.object = object;
		VectorCopy(object->position, request.old);
		g_latchptr = object;
		object->position[0] = target[0];
		object->position[2] = target[2];
		request.stepHeight = 0;
		request.flags = MOVEF_SLIDE;
		world_move(&request);
		g_latchptr = 0;
	} else {
		request.object = object;
		VectorCopy(object->position, request.old);
		g_latchptr = object;
		VectorCopy(target, object->position);
		request.stepHeight = 0;
		request.flags = MOVEF_SLIDE;
		world_move(&request);
		g_latchptr = 0;
	}
	if (lift && (Prop[gTerrObjData[id]]->flags & PROPF_STACK) && request.contact > 0 &&
		(request.contact & OBJID_PROP) &&
		(Prop[gTerrObjData[request.contact & OBJID_INDEX]]->flags & PROPF_STACK)) {
		request.object = object;
		VectorCopy(object->position, request.old);
		g_latchptr = object;
		object->position[1] = gMonster[gPCaop].height + gMonster[gPCaop].position[1] - 64.0f;
		request.stepHeight = MOVE_STEPHEIGHT;
		request.flags = 0;
		world_move(&request);

		request.object = object;
		VectorCopy(object->position, request.old);
		g_latchptr = object;
		object->position[0] = target[0];
		object->position[2] = target[2];
		request.stepHeight = MOVE_STEPHEIGHT;
		request.flags = MOVEF_SLIDE;
		world_move(&request);

		request.object = object;
		VectorCopy(object->position, request.old);
		g_latchptr = object;
		object->position[1] -= gMonster[gPCaop].height;
		request.stepHeight = 0;
		request.flags = 0;
		world_move(&request);
		g_latchptr = 0;
	} else if (lift) {
		request.object = object;
		VectorCopy(object->position, request.old);
		g_latchptr = object;
		object->position[1] = y;
		request.stepHeight = 0;
		request.flags = 0;
		world_move(&request);
		g_latchptr = 0;
	}
	push_addpushlist(object);
	if (gMultiPlayer && gController)
		NetMsg_PUSHPACK(g_pushlist);
	CheckPushyExtObjects(g_pushlist);
}

static vec3_t s_gravDir;
int g_clipflags;

void HandlePropPhysics(void)
{
	PropRec *prop;
	GraphObj *object, *link;
	int i, moving;
	MoveRequest request;
	vec3_t old, ground;
	vec4_t delta;

	for (i = gFirstTerrObject; i < gTerrObjN; i++) {
		if (!gTerrObj[i])
			continue;
		object = gTerrObj[i];
		if (!(object->objID & OBJID_PROP))
			continue;
		if (object->flags & OBJF_SKIPPHYSICS) {
			object->flags &= ~OBJF_SKIPPHYSICS;
			continue;
		}
		if (object->flags & OBJF_LATCHED)
			continue;
		prop = Prop[gTerrObjData[object->objID & OBJID_INDEX]];
		if (prop->weight != 0) {
			if (object->velocity == 0 && !(object->physFlags & PHYSF_FLOATING)) {
				VectorCopy(object->position, ground);
				ground[1] -= 16.0;
				collide_seg2world(gTerrain, object->position, ground, 1, 0, 0);
				if (fabs(object->position[1] - ground[1]) < 1.0)
					moving = 0;
				else
					moving = 1;
			} else {
				moving = 1;
			}
			if (moving) {
				request.object = object;
				VectorCopy(object->position, request.old);
				VectorCopy(object->position, old);
				request.stepHeight = 0;
				request.flags = MOVEF_PHYSICS;
				if (!(object->flags & OBJF_STACKED))
					request.flags |= MOVEF_SLIDE;
				world_move(&request);
				DeltaVec(delta, object->position, old);
				if (fabs(delta[3]) > 0.5) {
					push_addpushlist(object);
				} else if (g_pushlist == object) {
					g_pushlist = object->pushNext;
				} else {
					for (link = g_pushlist; link; link = link->pushNext) {
						if (link->pushNext == object) {
							link->pushNext = object->pushNext;
							break;
						}
					}
				}
				if (gMultiPlayer && gController)
					NetMsg_PUSHPACK(g_pushlist);
				CheckPushyExtObjects(g_pushlist);
			}
		}
		object->flags &= ~OBJF_STACKED;
	}
}

void HandleItemPhysics(void)
{
	MoveRequest request;
	GraphObj *object;
	vec3_t ground;
	int i, moving;

	for (i = gFirstTerrObject; i < gTerrObjN; i++) {
		if (!gTerrObj[i])
			continue;
		object = gTerrObj[i];
		if (!(object->objID & OBJID_ITEM) || (object->flags & OBJF_NOPHYSICS))
			continue;
		if (object->velocity == 0) {
			VectorCopy(object->position, ground);
			ground[1] -= 128.0f;
			collide_seg2world(gTerrain, object->position, ground, 1, 0, 0);
			if (fabs(object->position[1] - ground[1]) < 2.0)
				moving = 0;
			else
				moving = 1;
		} else {
			moving = 1;
		}
		if (moving) {
			request.object = object;
			VectorCopy(object->position, request.old);
			request.stepHeight = 0;
			request.flags = MOVEF_PHYSICS;
			if (!(object->flags & OBJF_STACKED))
				request.flags |= MOVEF_SLIDE;
			world_move(&request);
		}
		object->flags &= ~OBJF_STACKED;
	}
}

int classify_graphobj(GraphObj *object)
{
	int id;

	s_pmonster = 0;
	id = object->objID & OBJID_INDEX;
	if (object->objID & OBJID_MONSTER) {
		s_pmonster = &gMonster[id];
		return OBJID_MONSTER;
	}
	if (object->objID & OBJID_PROP)
		return OBJID_PROP;
	if (object->objID & OBJID_ITEM)
		return OBJID_ITEM;
	return -1;
}

int CanClimbWall(MoveRequest *request, float base)
{
	vec3_t start, end, dir, local;
	float reach;
	int index, skill, area;

	VectorSubtract(s_pmonster->position, request->old, dir);
	dir[1] = 0;
	VectorNormalize(dir);
	if (VectorCompare(dir, s_nullvec))
		return 0;

	VectorScale(dir, request->object->model->radius + 256.0, dir);
	reach = s_pmonster->height;
	index = request->object->objID & OBJID_INDEX;
	if (index < MAX_PC) {
		skill = SkillLevel(&pc[index], SKILL_ATHLETICS) * 64;
		if (skill > MAX_CLIMBSKILL)
			skill = MAX_CLIMBSKILL;
		reach += skill;
		reach += pc[index].ability[ABILITY_STRENGTH] * 20.0;
		reach -= pc[index].weight;
		if (pc[index].clan == CLAN_OMPHAAZ)
			reach *= 0.6;
		else if (pc[index].clan == CLAN_GOURK)
			reach *= 0.75;
	} else {
		reach -= s_pmonster->definition->weight;
	}
	if (reach < request->object->model->height)
		reach = request->object->model->height;
	else if (reach > s_pmonster->height + 256.0)
		reach = s_pmonster->height + 256.0;
	if (reach < 768.0)
		reach = 768.0;
	if (reach > 1750.0)
		reach = 1750.0;

	area = InBSPArea(request->old);
	if (area == -1)
		return 0;
	if (request->object->physFlags & PHYSF_ONGROUND) {
		VectorCopy(request->old, start);
		start[1] = base + 128.0;
		VectorAdd(dir, request->old, end);
		end[1] = start[1];
		World2BspTrans(bspListBSP[area], start, local);
		if (!ValidBSPPoint(bspListBSP[area], local, 0, 0))
			return 0;
		if (bsp_cansee(bspListBSP[area], start, end))
			return 0;
	}
	VectorCopy(request->old, start);
	start[1] = reach + base;
	VectorAdd(dir, request->old, end);
	end[1] = start[1];
	World2BspTrans(bspListBSP[area], start, local);
	if (!ValidBSPPoint(bspListBSP[area], local, 0, 0))
		return 0;
	if (bsp_cansee(bspListBSP[area], start, end))
		return 1;
	return 0;
}

int Prop_CanClimbWall(MoveRequest *request, float base)
{
	vec3_t start, dir, end, local;
	int area;
	float reach;

	VectorSubtract(s_pmonster->position, request->object->position, dir);
	dir[1] = 0;
	VectorNormalize(dir);
	if (VectorCompare(dir, s_nullvec))
		return 0;

	VectorScale(dir, request->object->model->radius + 256.0, dir);
	reach = s_pmonster->height;
	if (reach < request->object->model->height)
		reach = request->object->model->height;

	area = InBSPArea(request->old);
	if (area == -1)
		return 0;
	if (request->object->physFlags & PHYSF_ONGROUND) {
		VectorCopy(request->old, start);
		start[1] = base + 128.0;
		VectorAdd(dir, request->old, end);
		end[1] = start[1];
		World2BspTrans(bspListBSP[area], start, local);
		if (!ValidBSPPoint(bspListBSP[area], local, 0, 0))
			return 0;
		if (bsp_cansee(bspListBSP[area], start, end))
			return 0;
	}
	VectorCopy(request->old, start);
	start[1] = reach + base;
	VectorAdd(dir, request->old, end);
	end[1] = start[1];
	World2BspTrans(bspListBSP[area], start, local);
	if (!ValidBSPPoint(bspListBSP[area], local, 0, 0))
		return 0;
	if (bsp_cansee(bspListBSP[area], start, end))
		return 1;
	return 0;
}

static void phys_setYmotion(vec3_t old, vec3_t position)
{
	vec3_t local, delta;
	float length, dist;

	VectorSubtract(position, old, delta);
	length = VectorMagnitude(delta);
	VectorCopy(old, local);
	local[1] -= 32.0;
	collide_seg2world(gTerrain, old, local, 0, 0, 0);
	if (!g_floorType)
		return;
	if (g_floorVec[1] == 1.0 || g_floorVec[1] == -1.0) {
		position[1] = old[1];
		return;
	}
	World2BspTrans(bspListBSP[g_floorBSP], position, local);
	dist = DotProduct(local, g_floorVec);
	dist -= g_floorDist;
	VectorScale(g_floorVec, -dist, delta);
	VectorAdd(local, delta, local);
	Bsp2WorldTrans(bspListBSP[g_floorBSP], local, local);
	position[1] = local[1];
	VectorSubtract(position, old, delta);
	VectorNormalize(delta);
	VectorScale(delta, length, delta);
	VectorAdd(old, delta, position);
	VectorCopy(g_floorVec, s_gravDir);
	if (s_gravDir[1] > 0) {
		s_gravDir[0] = -s_gravDir[0];
		s_gravDir[1] = -s_gravDir[1];
		s_gravDir[2] = -s_gravDir[2];
	}
}

static float Calc_LadderVelocity(Monster *monster, vec3_t old)
{
	vec3_t delta;
	float velocity;

	VectorSubtract(monster->position, old, delta);
	if (VectorCompare(delta, s_nullvec))
		return 0;

	VectorSubtract(monster->position, old, delta);
	VectorNormalize(delta);
	delta[1] += 0.33f;
	if (delta[1] > 1.0f)
		delta[1] = 1.0f;
	if (delta[1] > 0) {
		velocity = delta[1] * 16000.0f;
		if (velocity > 4000.0f)
			velocity = 4000.0f;
	} else {
		velocity = 0;
	}
	return velocity;
}

void world_physics(MoveRequest *request)
{
	int flyHeight, area;
	float startY, waterY, gravity, drop, dist, fall;
	vec3_t impulse, top, delta;
	float itemGravity, oldY, velocity;
	int height, contents = -1;
	vec3_t base;

	s_gravDir[2] = 0;
	s_gravDir[0] = 0;
	s_gravDir[1] = -1.0f;
	switch (classify_graphobj(request->object)) {
	case OBJID_MONSTER:
		if ((int)(request->object->objID & OBJID_INDEX) < MAX_PC) {
			if (RotObjectLadder(s_pmonster, request->old, &velocity)) {
				s_pmonster->position[1] += velocity * g_sysframetime;
				request->object->velocity = 0;
				return;
			}
			if (s_pmonster->motion & MOTION_LADDER) {
				velocity = Calc_LadderVelocity(s_pmonster, request->old);
				s_pmonster->position[1] += velocity * g_sysframetime;
				request->object->velocity = 0;
				s_pmonster->motion &= ~MOTION_LADDER;
				return;
			}
		}

		oldY = s_pmonster->position[1];
		g_SlopeCorrect = 0;
		if (!(s_pmonster->motion & MOTION_FLY) && !(s_pmonster->motion & MOTION_NOGRAVITY) &&
			!(s_pmonster->motion & MOTION_UNDERWATER)) {
			phys_setYmotion(request->old, s_pmonster->position);
			g_SlopeCorrect = 1;
		}
		startY = s_pmonster->position[1];
		if (s_pmonster->affliction[AFFLICT_ASLEEP] || s_pmonster->affliction[AFFLICT_PARALYZED] || s_pmonster->status) {
			s_pmonster->unk_026C = 0;
			if (request->object->physFlags & PHYSF_FLOATING) {
				request->object->velocity = 0;
				if (s_pmonster->position[1] < s_pmonster->waterLevel + 16.0f)
					s_pmonster->position[1] = s_pmonster->waterLevel + 16.0f;
			} else if (request->object->velocity != 0) {
				if (s_pmonster->motion & MOTION_CRASH)
					s_pmonster->position[1] -= 2.0f * pl_swimsink * g_sysframetime;
				else
					s_pmonster->position[1] -= pl_gravity * 100.0f * request->object->velocity *
						request->object->velocity * g_sysframetime;
			} else {
				s_pmonster->position[1] += -8.0f;
			}
		} else if (!(s_pmonster->motion & MOTION_FLY) && !(s_pmonster->motion & MOTION_NOGRAVITY) &&
			!(s_pmonster->motion & MOTION_WATER)) {
			if (request->object->velocity != 0) {
				if (s_pmonster->motion & MOTION_CRASH) {
					s_pmonster->position[1] = startY - 2.0f * pl_swimsink * g_sysframetime;
				} else {
					if (s_pmonster->motion & MOTION_JUMP)
						fall = pl_gravity * 20.0f * request->object->velocity *
							request->object->velocity * g_sysframetime;
					else
						fall = pl_gravity * 100.0f * request->object->velocity *
							request->object->velocity * g_sysframetime;
					VectorScale(s_gravDir, fall, delta);
					VectorAdd(s_pmonster->position, delta, s_pmonster->position);
				}
			} else {
				if ((request->object->physFlags & PHYSF_JUMP) || (s_pmonster->motion & MOTION_JUMP))
					fall = 8.0f;
				else
					fall = 8.0f;
				VectorScale(s_gravDir, fall, delta);
				VectorAdd(s_pmonster->position, delta, s_pmonster->position);
			}
		} else if (!(s_pmonster->motion & MOTION_FLY) && !(s_pmonster->motion & MOTION_NOGRAVITY) &&
			!(request->object->physFlags & PHYSF_FLOATING) && (s_pmonster->motion & MOTION_WATER)) {
			if (!(s_pmonster->motion & MOTION_PROPEL))
				s_pmonster->position[1] -= pl_swimsink * g_sysframetime;
			request->object->velocity = 0;
			if (!(s_pmonster->motion & MOTION_DESCEND)) {
				height = 0.8 * s_pmonster->height;
				if (oldY + s_pmonster->height >= s_pmonster->waterLevel) {
					if (s_pmonster->position[1] < s_pmonster->waterLevel - height)
						s_pmonster->position[1] = s_pmonster->waterLevel - height;
				}
			}
		} else if (!(s_pmonster->motion & MOTION_FLY) && !(s_pmonster->motion & MOTION_NOGRAVITY) &&
			(request->object->physFlags & PHYSF_FLOATING)) {
			request->object->velocity = 0;
			if (s_pmonster->position[1] < s_pmonster->waterLevel + 16.0f)
				s_pmonster->position[1] = s_pmonster->waterLevel + 16.0f;
		} else if (s_pmonster->motion & MOTION_FLY) {
			if (request->object->physFlags & PHYSF_FLOATING) {
				request->object->velocity = 0;
				if (s_pmonster->position[1] < s_pmonster->waterLevel + 16.0f)
					s_pmonster->position[1] = s_pmonster->waterLevel + 16.0f;
				s_pmonster->unk_026C = 0;
			} else if (!(s_pmonster->motion & MOTION_JUMP)) {
				if (s_pmonster->mode == MODE_READY || s_pmonster->mode == MODE_WAIT) {
					flyHeight = 0;
					if (s_pmonster->definition)
						flyHeight = s_pmonster->definition->flyHeight;
					if (flyHeight <= 0)
						flyHeight = 1536;
					VectorCopy(s_pmonster->position, base);
					D6_AdjustBase(gTerrain, base, flyHeight);
					if (s_pmonster->position[1] > base[1]) {
						s_pmonster->position[1] -= pl_swimsink * g_sysframetime;
						if (s_pmonster->position[1] < base[1])
							s_pmonster->position[1] = base[1];
					}
				}
				request->object->velocity = 0;
				if ((s_pmonster->motion & MOTION_WATER) || s_pmonster->affliction[AFFLICT_ASLEEP] ||
					s_pmonster->affliction[AFFLICT_PARALYZED] || s_pmonster->status)
					s_pmonster->unk_026C = 0;
				else
					s_pmonster->unk_026C = 0;
			}
		}

		if (!(s_pmonster->motion & MOTION_FLY) && !(s_pmonster->motion & MOTION_WATER)) {
			if (request->object->physFlags & PHYSF_JUMPING) {
				s_pmonster->position[1] += pl_jumpvel * g_sysframetime;
				if (request->object->physFlags & PHYSF_JUMPUP) {
					s_pmonster->position[0] = request->old[0];
					s_pmonster->position[2] = request->old[2];
				}
			} else if ((request->object->physFlags & PHYSF_ONGROUND) && (request->object->physFlags & PHYSF_JUMP)) {
				if (request->object->physFlags & PHYSF_SLOPE)
					request->object->physFlags |= PHYSF_JUMPUP;
				request->object->physFlags |= PHYSF_JUMPING;
				s_pmonster->position[1] += pl_jumpvel * g_sysframetime;
				if (request->object->physFlags & PHYSF_JUMPUP) {
					s_pmonster->position[0] = request->old[0];
					s_pmonster->position[2] = request->old[2];
				}
			}
		}
		if (!(s_pmonster->motion & MOTION_FLY) && (request->object->physFlags & PHYSF_WALL) &&
			CanClimbWall(request, startY)) {
			s_pmonster->position[1] = startY + 512.0 * g_sysframetime;
			if (s_pmonster->definition && s_pmonster->definition->type == MONTYPE_FISH &&
				(s_pmonster->motion & MOTION_WATER)) {
				height = 0.8 * s_pmonster->height;
				if (s_pmonster->position[1] > s_pmonster->waterLevel - height)
					s_pmonster->position[1] = s_pmonster->waterLevel - height;
				if (s_pmonster->position[1] < oldY)
					s_pmonster->position[1] = oldY;
			}
		}
		request->object->physFlags &= ~PHYSF_JUMP;
		if (s_pmonster->motion & MOTION_JUMP) {
			dist = s_pmonster->impulseSpeed * g_sysframetime;
			VectorScale(s_pmonster->impulse, dist, impulse);
			VectorAdd(s_pmonster->position, impulse, s_pmonster->position);
			s_pmonster->impulseSpeed -= 2.0f * dist;
			if (s_pmonster->impulseSpeed * g_sysframetime < 16.0f) {
				s_pmonster->motion &= ~MOTION_JUMP;
				s_pmonster->impulseSpeed = 0;
				s_pmonster->impulse[0] = 0;
				s_pmonster->impulse[1] = 0;
				s_pmonster->impulse[2] = 0;
			}
		}
		break;

	case OBJID_PROP:
		s_prop = request->object;
		if (s_prop->flags & OBJF_LATCHED)
			return;
		s_prop->physFlags &= ~PHYSF_FLOATING;
		area = InBSPArea(s_prop->position);
		if (area != -1) {
			VectorCopy(s_prop->position, top);
			top[1] += s_prop->model->height;
			contents = bsp_getleafcontents(bspListBSP[area], top);
			if (contents == CONTENTS_LAVA) {
				s_prop->physFlags |= PHYSF_FLOATING;
				waterY = Collide_BspWaterY(top);
				waterY -= s_prop->model->height;
			} else if (contents == CONTENTS_WATER &&
				(Prop[gTerrObjData[s_prop->objID & OBJID_INDEX]]->flags & PROPF_FLOAT) &&
				!(s_prop->flags & OBJF_LATCHED)) {
				s_prop->physFlags |= PHYSF_FLOATING;
				waterY = Collide_BspWaterY(top);
				waterY -= s_prop->model->height;
			}
		} else {
			VectorCopy(s_prop->position, top);
			top[1] += s_prop->model->height;
			if (Terrain_IsUnderwater(gTerrain, top, &waterY) &&
				(Prop[gTerrObjData[s_prop->objID & OBJID_INDEX]]->flags & PROPF_FLOAT)) {
				s_prop->physFlags |= PHYSF_FLOATING;
				waterY -= s_prop->model->height;
			}
		}

		gravity = pl_gravity * 100.0f;
		drop = gravity * g_sysframetime * g_sysframetime * g_sysframetime;
		if (s_prop->physFlags & PHYSF_FLOATING) {
			if (!(s_prop->flags & OBJF_LATCHED)) {
				if (request->object->velocity != 0)
					s_prop->position[1] += gravity * request->object->velocity *
						request->object->velocity * g_sysframetime;
				else
					s_prop->position[1] += drop;
			}
			if (s_prop->position[1] > waterY) {
				s_prop->position[1] = waterY;
				request->object->velocity = 0;
			}
		} else if (!(s_prop->flags & OBJF_LATCHED)) {
			if (request->object->velocity != 0)
				s_prop->position[1] -= gravity * request->object->velocity *
					request->object->velocity * g_sysframetime;
			else
				s_prop->position[1] -= drop;
		}
		break;

	case OBJID_ITEM:
		s_prop = request->object;
		area = InBSPArea(s_prop->position);
		if (area != -1) {
			VectorCopy(s_prop->position, top);
			top[1] += -32.0f;
			contents = bsp_getleafcontents(bspListBSP[area], top);
			if (contents == CONTENTS_LAVA) {
				s_prop->position[1] = Collide_BspWaterY(top) + 16.0f;
				s_prop->physFlags |= PHYSF_FLOATING;
			}
		}
		if (contents != CONTENTS_LAVA) {
			itemGravity = pl_gravity * 100.0f;
			if (request->object->velocity != 0)
				s_prop->position[1] -= itemGravity * request->object->velocity *
					request->object->velocity * g_sysframetime;
			else
				s_prop->position[1] -= itemGravity * g_sysframetime * g_sysframetime * g_sysframetime;
		} else {
			request->object->velocity = 0;
		}
		break;
	}
}

static void move_NormalRot(MoveRequest *request)
{
	vec3_t move, pos;

	RemOList(request->object, request->old);
	if (request->object->rot->flags & ROTOBJ_NORMAL) {
		VectorSubtract(s_pmonster->position, request->old, move);
		if (VectorCompare(s_nullvec, move)) {
			VectorCopy(request->old, s_pmonster->position);
			VectorCopy(request->old, request->object->position);
			GraphObj_CalcCollBase(request->object, s_pmonster->position);
			AddOList(request->object, s_pmonster->position);
		} else {
			VectorCopy(request->old, pos);
			g_pushlist = 0;
			if (Move_RotObj(request->object->rot, move, 1, pos)) {
				VectorCopy(pos, s_pmonster->position);
				VectorCopy(pos, request->object->position);
			} else {
				VectorCopy(request->old, s_pmonster->position);
				VectorCopy(request->old, request->object->position);
			}
			GraphObj_CalcCollBase(request->object, s_pmonster->position);
			AddOList(request->object, s_pmonster->position);
		}
	}
}

static void move_Warship(MoveRequest *request)
{
	vec3_t pos, move;
	int index;

	RemOList(request->object, request->old);
	if (request->object->rot->flags & ROTOBJ_WARSHIP) {
		index = request->object->objID & OBJID_INDEX;
		if (gMonster[index].definition) {
			RotObj_SetPhysics(request->object->rot);
			if (gMonster[index].definition->flags & MONREC_WARSHIP)
				s_pmonster->position[1] = request->object->rot->bob;
			else if (gMonster[index].definition->flags & MONREC_RAFT)
				s_pmonster->position[1] = 96.0f;
		}
	}
	VectorSubtract(s_pmonster->position, request->old, move);
	if (VectorCompare(s_nullvec, move)) {
		VectorCopy(request->old, s_pmonster->position);
		VectorCopy(request->old, request->object->position);
		GraphObj_CalcCollBase(request->object, s_pmonster->position);
		AddOList(request->object, s_pmonster->position);
	} else {
		VectorCopy(request->old, pos);
		g_pushlist = 0;
		if (Move_RotObj(request->object->rot, move, 1, pos)) {
			VectorCopy(pos, s_pmonster->position);
			VectorCopy(pos, request->object->position);
		} else {
			VectorCopy(request->old, s_pmonster->position);
			VectorCopy(request->old, request->object->position);
		}
		GraphObj_CalcCollBase(request->object, s_pmonster->position);
		AddOList(request->object, s_pmonster->position);
	}
}

void move_RObj(MoveRequest *request)
{
	if (request->object->rot->flags & ROTOBJ_WARSHIP)
		move_Warship(request);
	else if (request->object->rot->flags & ROTOBJ_NORMAL)
		move_NormalRot(request);
}

static int wColl_FixWallHang(MoveRequest *request, Monster *monster)
{
	vec3_t start, end, delta, topStart, topEnd, topDelta;
	float dist, topDist;
	int useBottom;

	if (!(request->flags & MOVEF_SLIDE))
		return 1;

	g_bSpecialHit = 1;
	VectorCopy(request->old, start);
	VectorCopy(monster->position, end);
	VectorCopy(start, topStart);
	topStart[1] += monster->height;
	VectorCopy(end, topEnd);
	topEnd[1] += monster->height;

	collide_seg2world(gTerrain, start, end, 1, 0, 0);
	VectorSubtract(end, start, delta);
	dist = VectorMagnitude(delta);
	VectorScale(g_vSpecialDir, 16.0f, delta);

	collide_seg2world(gTerrain, topStart, topEnd, 1, 0, 0);
	VectorSubtract(topEnd, topStart, topDelta);
	topDist = VectorMagnitude(topDelta);
	VectorScale(g_vSpecialDir, 16.0f, topDelta);
	g_bSpecialHit = 0;

	useBottom = dist <= topDist;
	if (useBottom) {
		g_fakeplane = 1;
		VectorCopy(end, start);
		VectorAdd(end, delta, end);
		collide_seg2world(gTerrain, start, end, 1, 0, 0);
		g_fakeplane = 0;
		VectorCopy(end, topEnd);
		topEnd[1] += s_pmonster->height;
		if (!(collide_seg2world(gTerrain, end, topEnd, 0, 0, 0) & COLLIDE_HIT)) {
			VectorCopy(end, monster->position);
			return 1;
		}
	} else {
		g_fakeplane = 1;
		VectorCopy(topEnd, topStart);
		VectorAdd(topEnd, topDelta, topEnd);
		collide_seg2world(gTerrain, topStart, topEnd, 1, 0, 0);
		g_fakeplane = 0;
		VectorCopy(topEnd, end);
		end[1] -= monster->height;
		if (!(collide_seg2world(gTerrain, topEnd, end, 0, 0, 0) & COLLIDE_HIT)) {
			VectorCopy(end, monster->position);
			return 1;
		}
	}
	return 0;
}

void world_move(MoveRequest *request)
{
	int hit, wall, kind, latched = 0, prop = 0;
	vec3_t start, oldBase, top, position, move, baseOffset;

	g_SlopeCorrect = 0;
	kind = classify_graphobj(request->object);
	if (kind == OBJID_MONSTER && s_pmonster->definition) {
		if (s_pmonster->definition->flags & MONREC_SHIPWRECK)
			return;
		if ((s_pmonster->definition->flags & MONREC_WARSHIP) ||
			(s_pmonster->definition->flags & MONREC_RAFT)) {
			move_RObj(request);
			return;
		}
	}
	if (request->flags & MOVEF_PHYSICS)
		world_physics(request);
	RemOList(request->object, request->old);
	if (!(request->flags & MOVEF_KEEPLIST))
		g_pushlist = 0;

	switch (kind) {
	case OBJID_MONSTER:
		{
			float stepHeight;

			VectorCopy(s_pmonster->position, position);
			VectorSubtract(s_pmonster->position, request->old, move);
			if ((request->object->physFlags & PHYSF_ONGROUND) && !(request->object->physFlags & PHYSF_SLOPE))
				stepHeight = request->stepHeight;
			else
				stepHeight = 0;
			request->status = collide_seg2world(gTerrain, request->old, s_pmonster->position,
				request->flags & MOVEF_SLIDE, 0, stepHeight);
			hit = g_clipflags;

			VectorCopy(s_pmonster->position, top);
			top[1] += s_pmonster->height;
			if (collide_seg2world(gTerrain, s_pmonster->position, top, 0, 0, 0) & COLLIDE_HIT) {
				VectorCopy(position, s_pmonster->position);
				s_pmonster->position[1] = request->old[1];
				if (!wColl_FixWallHang(request, s_pmonster)) {
					request->object->physFlags &= ~PHYSF_JUMPING;
					request->object->physFlags &= ~PHYSF_JUMP;
					if (s_pmonster->motion & MOTION_FLY) {
						VectorCopy(request->old, start);
						start[1] += s_pmonster->height;
						VectorSubtract(s_pmonster->position, request->old, top);
						VectorAdd(start, top, top);
						collide_seg2world(gTerrain, start, top, request->flags & MOVEF_SLIDE, 0, 0);
						VectorCopy(top, start);
						start[1] -= s_pmonster->height;
						wall = collide_seg2world(gTerrain, top, start, 0, 0, 0);
						if (!(wall & COLLIDE_HIT))
							goto moved;
					}
					g_fakeplane = 1;
					VectorCopy(request->old, start);
					start[1] += s_pmonster->height;
					VectorSubtract(s_pmonster->position, request->old, top);
					VectorAdd(start, top, top);
					collide_seg2world(gTerrain, start, top, request->flags & MOVEF_SLIDE, 0, 0);
					g_fakeplane = 0;
					VectorCopy(top, start);
					start[1] -= s_pmonster->height;
					wall = collide_seg2world(gTerrain, top, start, 0, 0, 0);
moved:
					if (!(wall & COLLIDE_HIT)) {
						VectorCopy(start, s_pmonster->position);
					} else {
						VectorCopy(request->old, s_pmonster->position);
					}
				}
			}

			VectorCopy(request->object->collBase, oldBase);
			GraphObj_CalcCollBase(request->object, s_pmonster->position);
			VectorSubtract(request->object->collBase, s_pmonster->position, baseOffset);
			g_ohit_top = 0;
			request->contact = ObjectCollision_f(request->object, oldBase, request->object->tileX >= 0);
			if (g_ohit_top)
				hit |= CLIP_FLOOR;
			if (request->contact) {
				if (request->contact == -1)
					request->contact = 0;
				if (request->contact == -2) {
					VectorCopy(oldBase, request->object->collBase);
					VectorCopy(request->old, s_pmonster->position);
					request->contact = 0;
					AddOList(request->object, s_pmonster->position);
					if (!(request->flags & MOVEF_KEEPLIST))
						g_pushlist = 0;
					break;
				}
				VectorSubtract(request->object->collBase, baseOffset, s_pmonster->position);
				request->status = collide_seg2world(gTerrain, request->old, s_pmonster->position, 0, 0, 0);
				VectorCopy(s_pmonster->position, top);
				top[1] += s_pmonster->height;
				if (collide_seg2world(gTerrain, s_pmonster->position, top, 0, 0, 0) & COLLIDE_HIT) {
					VectorCopy(request->old, s_pmonster->position);
				}
				VectorAdd(s_pmonster->position, baseOffset, request->object->collBase);
			}
			AddOList(request->object, s_pmonster->position);
			if ((hit & CLIP_FLOOR) && s_pmonster && (s_pmonster->motion & MOTION_CRASH)) {
				s_pmonster->motion |= MOTION_CRASHED;
				s_pmonster->motion &= ~MOTION_CRASH;
			}
			if (!(request->flags & MOVEF_KEEPLIST))
				g_pushlist = 0;
			if (request->flags & MOVEF_PUSH)
				PushObjects(request->object, request->velocity);
			else if (request->contact && !(request->flags & MOVEF_NOPUSH))
				PushObjects(request->object, move);
			break;
		}

	case OBJID_PROP:
		{
			float stepHeight;

			prop = 1;
			if (request->object->flags & OBJF_LATCHED)
				latched = 1;
			VectorSubtract(request->object->position, request->old, move);
			stepHeight = request->stepHeight;
			request->status = collide_seg2world(gTerrain, request->old, request->object->position,
				request->flags & MOVEF_SLIDE, 0, stepHeight);
			hit = g_clipflags;
			VectorCopy(request->object->collBase, oldBase);
			GraphObj_CalcCollBase(request->object, request->object->position);
			VectorSubtract(request->object->collBase, request->object->position, baseOffset);
			request->contact = ObjectCollision_f(request->object, oldBase, request->object->tileX >= 0);
			if (request->contact) {
				if (request->contact == -1)
					request->contact = 0;
				if (request->contact == -2) {
					VectorCopy(oldBase, request->object->collBase);
					VectorCopy(request->old, request->object->position);
					request->contact = 0;
					Terrain_MoveObject(gTerrain, request->object, request->object->position);
					AddOList(request->object, request->object->position);
					if (!(request->flags & MOVEF_KEEPLIST))
						g_pushlist = 0;
					break;
				}
				VectorSubtract(request->object->collBase, baseOffset, request->object->position);
				request->status = collide_seg2world(gTerrain, request->old, request->object->position, 0, 0, 0);
				VectorAdd(request->object->position, baseOffset, request->object->collBase);
			}
			Terrain_MoveObject(gTerrain, request->object, request->object->position);
			AddOList(request->object, request->object->position);
			if (!(request->flags & MOVEF_KEEPLIST))
				g_pushlist = 0;
			if (request->flags & MOVEF_PUSH)
				PushObjects(request->object, request->velocity);
			else if (request->contact && !(request->flags & MOVEF_NOPUSH))
				PushObjects(request->object, move);
			break;
		}

	case OBJID_ITEM:
		{
			float stepHeight;

			request->object->position[1] -= 128.0f;
			stepHeight = request->stepHeight;
			request->status = collide_seg2world(gTerrain, request->old, request->object->position,
				request->flags & MOVEF_SLIDE, 0, stepHeight);
			request->object->position[1] += 128.0f;
			hit = g_clipflags;
			VectorCopy(request->object->collBase, oldBase);
			GraphObj_CalcCollBase(request->object, request->object->position);
			VectorSubtract(request->object->collBase, request->object->position, baseOffset);
			request->contact = ObjectCollision_f(request->object, oldBase, request->object->tileX >= 0);
			if (request->contact) {
				if (request->contact == -1)
					request->contact = 0;
				if (request->contact == -2) {
					VectorCopy(oldBase, request->object->collBase);
					VectorCopy(request->old, request->object->position);
					request->contact = 0;
					Terrain_MoveObject(gTerrain, request->object, request->object->position);
					AddOList(request->object, request->object->position);
					if (!(request->flags & MOVEF_KEEPLIST))
						g_pushlist = 0;
					break;
				}
				VectorSubtract(request->object->collBase, baseOffset, request->object->position);
				request->status = collide_seg2world(gTerrain, request->old, request->object->position, 0, 0, 0);
				VectorAdd(request->object->position, baseOffset, request->object->collBase);
			}
			Terrain_MoveObject(gTerrain, request->object, request->object->position);
			AddOList(request->object, request->object->position);
			if (!(request->flags & MOVEF_KEEPLIST))
				g_pushlist = 0;
			break;
		}
	}

	if (hit & CLIP_WALL)
		request->object->physFlags |= PHYSF_WALL;
	else
		request->object->physFlags &= ~PHYSF_WALL;
	if (!latched) {
		if (hit & CLIP_ENTITY)
			request->object->physFlags |= PHYSF_ENTITY;
		else
			request->object->physFlags &= ~PHYSF_ENTITY;
		if (hit & CLIP_FLOOR) {
			request->object->physFlags |= PHYSF_ONGROUND;
			request->object->physFlags &= ~PHYSF_JUMPING;
			request->object->physFlags &= ~PHYSF_JUMPUP;
			if (!prop) {
				request->object->velocity = 0;
			} else if (!(request->object->physFlags & PHYSF_FLOATING)) {
				request->object->velocity = 0;
			} else {
				request->object->physFlags &= ~PHYSF_ONGROUND;
				request->object->velocity += g_sysframetime;
			}
		} else {
			request->object->physFlags &= ~PHYSF_ONGROUND;
			request->object->velocity += g_sysframetime;
		}
		if (hit & CLIP_SLOPE) {
			request->object->physFlags |= PHYSF_SLOPE;
			request->object->physFlags &= ~PHYSF_JUMPING;
			request->object->physFlags &= ~PHYSF_JUMPUP;
			request->object->physFlags &= ~PHYSF_JUMP;
			if (!prop)
				request->object->velocity = 0;
			else if (request->object->physFlags & PHYSF_FLOATING)
				request->object->physFlags &= ~PHYSF_SLOPE;
			else
				request->object->velocity = 0;
		} else {
			request->object->physFlags &= ~PHYSF_SLOPE;
		}
	} else {
		request->object->physFlags &= ~PHYSF_ENTITY;
		request->object->physFlags &= ~PHYSF_ONGROUND;
		request->object->velocity = 0;
	}
}

void BlastMonster(int index, vec3_t dir, float power)
{
	Monster *monster;
	i16 weight;
	float force;
	vec3_t delta, down;

	monster = &gMonster[index];
	if (index < MAX_PC)
		weight = pc[index].weight;
	else
		weight = monster->definition->weight;
	force = power - power * 0.1 * (weight * 0.02);
	if (force > 0.1 && !(monster->motion & MOTION_JUMP)) {
		VectorCopy(dir, delta);
		down[0] = 0;
		down[1] = -768.0;
		down[2] = 0;
		VectorSubtract(delta, down, monster->impulse);
		VectorNormalize(monster->impulse);
		if (monster->impulse[1] > 0)
			force -= force * 0.9 * monster->impulse[1];
		monster->impulseSpeed = force;
		monster->motion |= MOTION_JUMP;
	}
}

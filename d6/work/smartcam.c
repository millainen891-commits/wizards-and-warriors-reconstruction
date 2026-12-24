#include <math.h>
#include "camera.h"
#include "graphobj.h"
#include "model.h"
#include "spoke.h"
#include "trig.h"
#include "bsp.h"
#include "collide.h"
#include "d6glob.h"
#include "deep6.h"
#include "frate.h"
#include "newcam.h"
#include "obj_phys.h"
#include "terrain.h"
#include "thirdeye.h"
#include "vector.h"
#include "smartcam.h"

#define SCAM_MINSPEED (16)
#define SCAM_MAXSPEED (8192)
#define SCAM_GOALPITCH (220)
#define SCAM_MAXPITCH (230)
#define SCAM_LOWPITCH (80)
#define SCAM_LOWPITCH_FLY (32)
#define SCAM_HEADHEIGHT (1487.0f)
#define SCAM_LOWHEIGHT (1024.0f)

typedef struct SmartCam SmartCam;
struct SmartCam {
	vec3_t position;
	vec3_t rotation;
	vec3_t goalPosition;
	vec3_t goalRotation;
	vec3_t orbitRotation;
	GraphObj *target;
	GraphObj *lastTarget;
	int unk_0044;
	vec3_t velocity;
	float speed;
	u32 unk_0058;
	vec3_t focus;
	Camera *view;
	int mode;
	void (*behavior)(SmartCam *);
};

SmartCam g_SmartCam;
extern void scam_BehaviorNavigate(SmartCam *);
extern void scam_BehaviorCombat(SmartCam *);

float g_scnavMaxFocusLength = 5000.0f;
float g_scnavMaxSideRot = 130.0f;
float g_scnavMinSideRot = 90.0f;
float g_scnavMinFollowDist = 2500.0f;
float g_scnavMinCamHeight = 1500.0f;
float g_scpMaxVelDist = 4096.0f;
float g_scpMaxVel = 125.0f;
static vec3_t s_nullvec = {0, 0, 0};
float g_scpMaxFollowDist = 8192.0f;
float g_sccomMinCamDist = 2048.0f;
float g_sccomMaxCamDist = 4096.0f;
extern i16 InBSPArea(const vec3_t);

void scam_SetBehavior(int kind)
{
	switch (kind) {
	case SCAM_NAVIGATE:
		g_SmartCam.behavior = scam_BehaviorNavigate;
		break;
	case SCAM_COMBAT:
		g_SmartCam.behavior = scam_BehaviorCombat;
		break;
	case 2:
		break;
	case 3:
		break;
	}
}

void scam_Init(Camera *view, GraphObj *target)
{
	g_SmartCam.lastTarget = g_SmartCam.target;
	g_SmartCam.view = view;
	g_SmartCam.target = target;
	g_SmartCam.unk_0044 = 0;
	if (!g_SmartCam.behavior)
		g_SmartCam.behavior = scam_BehaviorNavigate;
}

void scam_Process(void)
{
	g_SmartCam.behavior(&g_SmartCam);
}

Monster *scam_FetchMonster(GraphObj *obj)
{
	if (obj->objID & OBJID_MONSTER)
		return &gMonster[obj->objID & OBJID_INDEX];
	return 0;
}

int Get_X_Angle(const vec3_t direction)
{
	vec3_t flat;
	int angle;
	float y;

	VectorCopy(direction, flat);
	y = -flat[1];
	flat[1] = 0;
	angle = atan(y / VectorMagnitude(flat)) / 6.283185 * 1024.0;
	return angle % ANGLE_360;
}

void scam_FindRotations(const vec3_t from, const vec3_t to, vec3_t rotation)
{
	vec3_t delta;
	int pitch;

	VectorSubtract(to, from, delta);
	rotation[1] = Get_Y_Angle(delta);
	pitch = Get_X_Angle(delta);
	if (pitch > SCAM_GOALPITCH)
		pitch = SCAM_GOALPITCH;
	if (pitch < -SCAM_GOALPITCH)
		pitch = -SCAM_GOALPITCH;
	rotation[0] = pitch;
	rotation[2] = 0;
}

void scam_Physics(SmartCam *cam, float dt)
{
	float distance;
	float fraction;
	float speed;
	int i;
	int snap = 0;
	vec3_t move;
	vec3_t turn;
	vec3_t check;

	VectorSubtract(cam->goalPosition, cam->position, move);
	distance = VectorMagnitude(move);
	if (distance < 16.0f) {
		cam->speed = 0;
		VectorCopy(s_nullvec, cam->velocity);
	} else if (distance > g_scpMaxFollowDist) {
		cam->speed = 0;
		VectorCopy(s_nullvec, cam->velocity);
		VectorCopy(cam->goalPosition, cam->position);
		snap = 1;
	} else {
		if (distance > g_scpMaxVelDist)
			cam->speed = g_scpMaxVel;
		else {
			fraction = distance / g_scpMaxVelDist;
			cam->speed = g_scpMaxVel * fraction;
		}
		VectorNormalize(move);
		speed = cam->speed * cam->speed;
		if (speed < SCAM_MINSPEED)
			speed = SCAM_MINSPEED;
		VectorScale(move, speed, move);
		VectorAdd(move, cam->velocity, cam->velocity);
		speed = VectorMagnitude(cam->velocity);
		if (speed > SCAM_MAXSPEED)
			speed = SCAM_MAXSPEED;
		speed *= 0.8f;
		if (speed < 0.05) {
			cam->speed = 0;
			VectorCopy(s_nullvec, cam->velocity);
		} else {
			VectorNormalize(cam->velocity);
			VectorCopy(cam->velocity, move);
			VectorScale(cam->velocity, speed, cam->velocity);
			speed *= dt;
			if (speed < SCAM_MINSPEED)
				speed = SCAM_MINSPEED;
			VectorScale(move, speed, move);
			VectorAdd(cam->position, move, check);
			VectorSubtract(check, cam->position, check);
			speed = VectorMagnitude(check);
			VectorSubtract(cam->goalPosition, cam->position, check);
			if (VectorMagnitude(check) < speed) {
				VectorCopy(cam->goalPosition, cam->position);
				VectorCopy(s_nullvec, cam->velocity);
				cam->speed = 0;
			} else {
				VectorAdd(cam->position, move, cam->position);
			}
		}
	}
	VectorCopy(cam->position, cam->view->position);
	if (!snap) {
		turn[0] = VecAngleDif(cam->goalRotation[0], cam->rotation[0]);
		turn[1] = VecAngleDif(cam->goalRotation[1], cam->rotation[1]);
		turn[2] = 0;
		for (i = 0; i < 2; i++) {
			if (turn[i]) {
				turn[i] *= dt * 2.5;
				if (turn[i] < 0)
					turn[i] = floor(turn[i]);
				else
					turn[i] = ceil(turn[i]);
			}
		}
		VectorAdd(turn, cam->rotation, cam->rotation);
	} else {
		VectorCopy(cam->goalRotation, cam->rotation);
	}
	VectorCopy(cam->rotation, cam->view->angle);
	Camera_UpdateMatrix(cam->view);
}

void scam_BehaviorNavigate(SmartCam *cam)
{
	vec3_t first;
	int area;
	vec3_t rotation;
	mat3_t basis;
	vec3_t delta;
	BSPFile *bsp;
	int low;
	vec3_t point;
	BSPFile *section;
	float firstDistance;
	Monster *actor;
	vec3_t second;
	float ratio, range;
	vec3_t head;

	if (!cam)
		return;
	if (cam->mode != SCAM_NAVIGATE)
		cam->mode = SCAM_NAVIGATE;
	if (!cam->target)
		return;
	g_FrustChange = 1;
	g_FrustChangeVal = 8;
	actor = scam_FetchMonster(cam->target);
	actor->object->visible = 1;
	low = 0;
	VectorCopy(cam->view->angle, rotation);
	rotation[0] = (int)rotation[0] & ANGLE_MASK;
	if (rotation[0] > ANGLE_180)
		rotation[0] -= ANGLE_360;
	if (rotation[0] > SCAM_MAXPITCH)
		rotation[0] = SCAM_MAXPITCH;
	else if (rotation[0] < -SCAM_MAXPITCH)
		rotation[0] = -SCAM_MAXPITCH;
	if (!(actor->motion & MOTION_FLY) && !(actor->motion & MOTION_NOGRAVITY) && !(actor->motion & MOTION_UNDERWATER)) {
		if (rotation[0] < -SCAM_LOWPITCH)
			low = 1;
	} else if (rotation[0] < -SCAM_LOWPITCH_FLY)
		low = 1;
	Mat3_Copy(basis, cam->view->basis);
	Mat3_Identity(basis);
	Mat3_RotateY(basis, rotation[1]);
	Mat3_RotateZ(basis, rotation[2]);
	Mat3_RotateX(basis, rotation[0]);
	VectorCopy(actor->position, head);
	head[1] += SCAM_HEADHEIGHT;
	VectorScale(basis[2], g_scnavMaxFocusLength, point);
	VectorAdd(head, point, point);
	VectorCopy(point, cam->focus);
	VectorSubtract(cam->focus, head, delta);
	ratio = 1.0f - VectorMagnitude(delta) / g_scnavMaxFocusLength;
	range = g_scnavMaxSideRot - g_scnavMinSideRot;
	rotation[1] += g_scnavMinSideRot + range * ratio;
	Mat3_Identity(basis);
	Mat3_RotateY(basis, rotation[1]);
	Mat3_RotateZ(basis, rotation[2]);
	Mat3_RotateX(basis, rotation[0]);
	delta[0] = -basis[2][0];
	delta[1] = -basis[2][1];
	delta[2] = -basis[2][2];
	VectorScale(delta, g_scnavMinFollowDist, delta);
	VectorAdd(head, delta, point);
	if (!low) {
		if (point[1] < head[1] + g_scnavMinCamHeight)
			point[1] = head[1] + g_scnavMinCamHeight;
	} else {
		point[1] = actor->position[1] + SCAM_LOWHEIGHT;
	}
	VectorCopy(point, first);
	rotation[1] -= (g_scnavMinSideRot + range * ratio) * 2.0f;
	Mat3_Identity(basis);
	Mat3_RotateY(basis, rotation[1]);
	Mat3_RotateZ(basis, rotation[2]);
	Mat3_RotateX(basis, rotation[0]);
	delta[0] = -basis[2][0];
	delta[1] = -basis[2][1];
	delta[2] = -basis[2][2];
	VectorScale(delta, g_scnavMinFollowDist, delta);
	VectorAdd(head, delta, point);
	if (!low) {
		if (point[1] < head[1] + g_scnavMinCamHeight)
			point[1] = head[1] + g_scnavMinCamHeight;
	} else {
		point[1] = actor->position[1] + SCAM_LOWHEIGHT;
	}
	VectorCopy(point, second);
	VectorSubtract(first, cam->position, delta);
	firstDistance = VectorMagnitude(delta);
	VectorSubtract(second, cam->position, delta);
	if (VectorMagnitude(delta) > firstDistance) {
		VectorCopy(first, cam->goalPosition);
	} else {
		VectorCopy(second, cam->goalPosition);
	}
	scam_FindRotations(cam->goalPosition, cam->focus, cam->goalRotation);
	scam_FindRotations(cam->goalPosition, actor->position, delta);
	if (delta[0] > cam->goalRotation[0] && !low &&
		delta[0] - cam->goalRotation[0] > 100)
		cam->goalRotation[0] = delta[0] - 100.0;
	scam_Physics(cam, g_sysframetime);
	if (gSpokeNumber == SPOKE_OUTDOOR0 || gSpokeNumber == SPOKE_OUTDOOR1 || gSpokeNumber == SPOKE_OUTDOOR2) {
		s_quitrecursion = 0;
		area = InBSPArea(actor->position);
		if (area != -1) {
			VectorCopy(actor->position, cam->view->position);
			bsp = bspListBSP[area];
			World2BspTrans(bsp, actor->position, bsp_cambase);
			bsp_find_current_leaf(bsp, cam->view, bsp->dmodels->headnode[0]);
			VectorCopy(cam->position, cam->view->position);
		}
		VectorCopy(cam->position, delta);
		if (CameraHit(gTerrain, head, delta, 0, 0, 0)) {
			VectorSubtract(delta, cam->position, delta);
			g_FrustChange = 1;
			g_FrustChangeVal += VectorMagnitude(delta);
		}
		Point2TreeWall(actor->object, head, cam->position, actor->object->tileX >= 0);
	} else {
		VectorCopy(actor->position, cam->view->position);
		s_quitrecursion = 0;
		section = bspListBSP[InBSPArea(actor->position)];
		World2BspTrans(section, actor->position, bsp_cambase);
		bsp_find_current_leaf(section, cam->view, section->dmodels->headnode[0]);
		VectorCopy(cam->position, cam->view->position);
		VectorCopy(cam->position, delta);
		if (nc_CameraHit(gTerrain, head, delta, 0, HITTYPE_EMPTY2SOLID)) {
			VectorCopy(cam->position, delta);
			nc_CameraHit(gTerrain, head, delta, 0, HITTYPE_HULL);
			VectorSubtract(delta, cam->position, delta);
			g_FrustChange = 1;
			g_FrustChangeVal += VectorMagnitude(delta);
		}
	}
}

void scam_BehaviorCombat(SmartCam *cam)
{
	Monster *actor;
	i16 area;
	mat3_t basis;
	vec3_t look, offset, current, head;
	float distance;
	BSPFile *bsp;
	int low = 0;
	int pitch, yaw;

	if (!cam || !cam->target)
		return;
	g_FrustChange = 1;
	g_FrustChangeVal = 8;
	actor = scam_FetchMonster(cam->target);
	actor->object->visible = 1;
	VectorCopy(actor->position, head);
	head[1] += SCAM_HEADHEIGHT;
	Mat3_Identity(basis);
	Mat3_RotateY(basis, cam->view->angle[1]);
	Mat3_RotateZ(basis, 0);
	Mat3_RotateX(basis, 0);
	VectorScale(basis[2], 512.0f, look);
	VectorAdd(head, look, look);
	VectorCopy(cam->position, current);
	if (cam->mode != SCAM_COMBAT || cam->target != cam->lastTarget) {
		VectorSubtract(head, current, offset);
		yaw = Get_Y_Angle(offset);
		pitch = cam->view->angle[0];
		cam->goalRotation[0] = pitch;
		cam->goalRotation[2] = 0;
		cam->goalRotation[1] = yaw;
		VectorCopy(cam->goalRotation, cam->orbitRotation);
		cam->mode = SCAM_COMBAT;
	}
	cam->goalRotation[0] = cam->view->angle[0];
	cam->orbitRotation[0] = cam->view->angle[0];
	if (cam->orbitRotation[0] > ANGLE_90)
		cam->orbitRotation[0] = ANGLE_90;
	if (cam->orbitRotation[0] < -ANGLE_90)
		cam->orbitRotation[0] = -ANGLE_90;
	cam->orbitRotation[1] += g_CC_MouseAdj[1];
	VectorCopy(cam->orbitRotation, cam->goalRotation);
	offset[0] = (int)cam->goalRotation[0] & ANGLE_MASK;
	if (offset[0] > ANGLE_180)
		offset[0] -= ANGLE_360;
	if (offset[0] > SCAM_MAXPITCH)
		offset[0] = SCAM_MAXPITCH;
	else if (offset[0] < -SCAM_MAXPITCH)
		offset[0] = -SCAM_MAXPITCH;
	cam->goalRotation[0] = offset[0];
	if (!(actor->motion & MOTION_FLY) && !(actor->motion & MOTION_NOGRAVITY) && !(actor->motion & MOTION_UNDERWATER)) {
		if (offset[0] < -SCAM_LOWPITCH)
			low = 1;
	} else if (offset[0] < -SCAM_LOWPITCH_FLY)
		low = 1;
	offset[0] = current[0] - head[0];
	offset[2] = current[2] - head[2];
	offset[1] = 0;
	distance = VectorMagnitude(offset);
	if (distance < g_sccomMinCamDist)
		distance = g_sccomMinCamDist;
	if (distance > g_sccomMaxCamDist)
		distance = g_sccomMaxCamDist;
	Mat3_Identity(basis);
	Mat3_RotateY(basis, cam->goalRotation[1]);
	Mat3_RotateZ(basis, cam->goalRotation[2]);
	Mat3_RotateX(basis, cam->goalRotation[0]);
	VectorCopy(basis[2], offset);
	VectorInverse(offset);
	VectorScale(offset, distance, offset);
	VectorAdd(offset, head, offset);
	if (!low) {
		if (offset[1] < head[1] + g_scnavMinCamHeight)
			offset[1] = head[1] + g_scnavMinCamHeight;
	} else {
		offset[1] = actor->position[1] + SCAM_LOWHEIGHT;
	}
	VectorCopy(offset, cam->goalPosition);
	scam_FindRotations(cam->goalPosition, look, cam->goalRotation);
	scam_FindRotations(cam->goalPosition, actor->position, offset);
	if (offset[0] > cam->goalRotation[0] && !low &&
		offset[0] - cam->goalRotation[0] > 100)
		cam->goalRotation[0] = offset[0] - 100.0;
	scam_Physics(cam, g_sysframetime);
	if (gSpokeNumber == SPOKE_OUTDOOR0 || gSpokeNumber == SPOKE_OUTDOOR1 || gSpokeNumber == SPOKE_OUTDOOR2) {
		s_quitrecursion = 0;
		area = InBSPArea(actor->position);
		if (area != -1) {
			VectorCopy(actor->position, cam->view->position);
			bsp = bspListBSP[area];
			World2BspTrans(bsp, actor->position, bsp_cambase);
			bsp_find_current_leaf(bsp, cam->view, bsp->dmodels->headnode[0]);
			VectorCopy(cam->position, cam->view->position);
		}
		VectorCopy(cam->position, offset);
		if (CameraHit(gTerrain, head, offset, 0, 0, 0)) {
			VectorSubtract(offset, cam->position, offset);
			g_FrustChange = 1;
			g_FrustChangeVal += VectorMagnitude(offset);
		}
		Point2TreeWall(actor->object, head, cam->position, actor->object->tileX >= 0);
	} else {
		VectorCopy(actor->position, cam->view->position);
		s_quitrecursion = 0;
		bsp = bspListBSP[InBSPArea(actor->position)];
		World2BspTrans(bsp, actor->position, bsp_cambase);
		bsp_find_current_leaf(bsp, cam->view, bsp->dmodels->headnode[0]);
		VectorCopy(cam->position, cam->view->position);
		VectorCopy(cam->position, offset);
		if (nc_CameraHit(gTerrain, head, offset, 0, HITTYPE_EMPTY2SOLID)) {
			VectorCopy(cam->position, offset);
			nc_CameraHit(gTerrain, head, offset, 0, HITTYPE_HULL);
			VectorSubtract(offset, cam->position, offset);
			g_FrustChange = 1;
			g_FrustChangeVal += VectorMagnitude(offset);
		}
	}
}

int scam_ObjTooClose(GraphObj *obj)
{
	vec3_t delta;
	float y, distance;

	VectorSubtract(g_SmartCam.position, obj->collBase, delta);
	y = fabs(delta[1]);
	delta[1] = 0;
	distance = VectorMagnitude(delta);
	if (distance < obj->model->radius && y < obj->model->height)
		return 1;
	return 0;
}

int scam_TreeSpriteTooClose(const vec3_t position)
{
	vec3_t delta;

	VectorSubtract(g_SmartCam.position, position, delta);
	return VectorMagnitude(delta) < 2048.0f;
}

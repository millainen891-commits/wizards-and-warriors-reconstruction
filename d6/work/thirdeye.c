#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "camera.h"
#include "graphobj.h"
#include "model.h"
#include "bsp.h"
#include "collide.h"
#include "d6glob.h"
#include "deep6.h"
#include "frate.h"
#include "obj_phys.h"
#include "scenload.h"
#include "tnew.h"
#include "vector.h"
#include "trig.h"
#include "thirdeye.h"

#define NUM_SKIRTS (32)
#define SKIRT_ANGLE (1024 / NUM_SKIRTS)

#define CCMODE_NONE (0)
#define CCMODE_START (1)
#define CCMODE_SWING (2)
#define CCMODE_LOCKED (4)
#define CCMODE_RELEASE (8)

#define HEAD_HEIGHT (1487)

typedef struct {
	int active;
	int mode;
	float pitch;
	float yaw;
	float roll;
	vec3_t position;
	float savedPitch;
	int unk_0024;
	float releaseTime;
	int unk_002C;
	float currentPitch;
	float desiredPitch;
	float currentYaw;
	float desiredYaw;
	float side;
} CameraPlayer;

CameraPlayer g_CC_players[6];
float g_Xskirt[NUM_SKIRTS], g_skirt[NUM_SKIRTS];
int g_CC_destrot;
int g_CC_rolldown = 0, g_CC_status = 0, g_CC_p = 0, g_CC_id = 0;
GraphObj *g_CC_tObj = NULL;
Monster *g_CC_tMon = NULL;
int g_CC_upswing = 0;
float g_CC_curupswing = 0, g_CC_curpos[3] = { 0, 0, 0 }, g_CC_curhead = 0;
int g_third_lock = 0;
float s_lastY = 0;
int third_I_left = 0, third_I_right = 0, g_Yr_offset = 0;
float g_maxCamDist = 2560, g_swingdelay = 0.2f;
int g_angle_offset = 0, g_chaseflag = 0;
float g_chasevel = 0;
int g_Y_rubberband = 0;
float g_rubbertime = 0, g_rubberpos = 0, g_rubberpos_last = 0;
static int s_forcereset = 0;
int g_Y_chase = 0;
float g_Y_last = 0, g_Y_accel = 0;
int g_CC_reset = 0, g_CC_lastID = 0, g_CC_newcalc = 0;
static float s_monDiff = 0, s_monAccel = 0;
extern int InBSPArea(const vec3_t);

i16 CC_YLook(const vec3_t origin, const vec3_t to)
{
	vec3_t delta;
	float offset, x, z, angle;

	VectorSubtract(to, origin, delta);
	x = delta[0];
	z = delta[2];
	if (delta[0] >= 0 && delta[2] > 0) {
		offset = 0;
	} else if (x > 0 && z <= 0) {
		x = -z;
		z = x;
		offset = ANGLE_90;
	} else if (x <= 0 && z < 0) {
		x = -x;
		z = -z;
		offset = ANGLE_180;
	} else if (x < 0 && z >= 0) {
		x = z;
		z = -z;
		offset = ANGLE_270;
	} else
		return 0;
	angle = atan(x / z) / 6.283185 * 1024.0;
	return (int)(angle + offset) % ANGLE_360;
}

void SetCamSkirt(Camera *camera, const vec3_t origin, GraphObj *context)
{
	mat3_t m;
	vec3_t start, end, delta;
	int i, terrainHit, staticHit;
	float distance;

	for (i = 0; i < NUM_SKIRTS; i++) {
		distance = g_maxCamDist;
		Mat3_Identity(m);
		Mat3_RotateY(m, i * SKIRT_ANGLE);
		Mat3_RotateZ(m, (int)camera->angle[2]);
		Mat3_RotateX(m, (int)camera->angle[0]);
		VectorCopy(origin, start);
		VectorScale(m[2], -distance, end);
		VectorAdd(start, end, end);
		terrainHit = CameraHit(gTerrain, start, end, 0, 0, 0);
		staticHit = Point2StaticObj(context, start, end, context->tileX >= 0);
		if ((terrainHit & COLLIDE_HIT) || staticHit) {
			VectorSubtract(end, start, delta);
			distance = VectorMagnitude(delta) - 96.0;
		}
		if (distance < 256.0f)
			distance = 256;
		g_skirt[i] = distance;
	}
}

void SetXCamSkirt(Camera *camera, const vec3_t origin, GraphObj *context, int yaw)
{
	mat3_t m;
	vec3_t start, end, delta;
	int i, angle, terrainHit, staticHit;
	float distance;

	for (i = 0, angle = 0; i < NUM_SKIRTS; i++, angle += SKIRT_ANGLE) {
		distance = g_maxCamDist;
		Mat3_Identity(m);
		Mat3_RotateY(m, yaw);
		Mat3_RotateZ(m, (int)camera->angle[2]);
		Mat3_RotateX(m, angle);
		VectorCopy(origin, start);
		VectorScale(m[2], -distance, end);
		VectorAdd(start, end, end);
		terrainHit = CameraHit(gTerrain, start, end, 0, 0, 0);
		staticHit = Point2StaticObj(context, start, end, context->tileX >= 0);
		if ((terrainHit & COLLIDE_HIT) || staticHit) {
			VectorSubtract(end, start, delta);
			distance = VectorMagnitude(delta) - 96.0;
		}
		if (distance < 256.0f)
			distance = 256;
		g_Xskirt[i] = distance;
	}
}

float GetCurSkirtDist(int yaw, int pitch)
{
	int i, pitchDiff, next, index, yawDiff;
	float scale, fraction, xDist, yDist, distanceStep;

	index = yaw / SKIRT_ANGLE;
	next = (index + 1) & (NUM_SKIRTS - 1);
	fraction = yaw & 31;
	distanceStep = (g_skirt[next] - g_skirt[index]) / 32.0f;
	yDist = distanceStep * fraction + g_skirt[index];
	for (i = 0; i < NUM_SKIRTS; i++) {
		if (g_skirt[i] < yDist) {
			yawDiff = i * SKIRT_ANGLE - yaw;
			if (yawDiff > ANGLE_180)
				yawDiff -= ANGLE_360;
			else if (yawDiff < -ANGLE_180)
				yawDiff += ANGLE_360;
			yawDiff = abs(yawDiff);
			if (yawDiff <= 128) {
				scale = 1.0 - yawDiff / 128.0;
				yDist += scale * (g_skirt[i] - yDist);
			}
		}
	}
	pitch &= ANGLE_MASK;
	index = pitch / SKIRT_ANGLE;
	next = (index + 1) & (NUM_SKIRTS - 1);
	fraction = pitch & 31;
	distanceStep = (g_Xskirt[next] - g_Xskirt[index]) / 32.0f;
	xDist = distanceStep * fraction + g_Xskirt[index];
	if (yDist < xDist)
		xDist = yDist;
	for (i = 0; i < NUM_SKIRTS; i++) {
		if (g_Xskirt[i] < xDist) {
			pitchDiff = i * SKIRT_ANGLE - pitch;
			if (pitchDiff > ANGLE_180)
				pitchDiff -= ANGLE_360;
			else if (pitchDiff < -ANGLE_180)
				pitchDiff += ANGLE_360;
			pitchDiff = abs(pitchDiff);
			if (pitchDiff <= 128) {
				scale = 1.0 - pitchDiff / 128.0;
				xDist += scale * (g_Xskirt[i] - xDist);
			}
		}
	}
	return xDist;
}

void ResetRemoteCamera(Camera *camera)
{
	ClearMouseFilter();
}

float GetCurrentDelay(void)
{
	float ms = g_sysframetime * 1000.0f;
	float delay;

	if (ms <= 125.0f)
		delay = g_swingdelay;
	else if (ms >= 2000.0f)
		delay = 0.0f;
	else {
		ms = (1.0f - (ms - 125.0f) / 1875.0f) * g_swingdelay;
		delay = ms;
	}
	return delay;
}

int CamPointUnderwater(const vec3_t point)
{
	WaterTable *params;
	int area = InBSPArea(point), x, y, type;
	int contents;

	if (area != -1) {
		contents = bsp_getleafcontents(bspListBSP[area], point);
		if (contents == CONTENTS_WATER || contents == CONTENTS_LAVA)
			return 1;
		return 0;
	}
	x = (int)point[0] >> TILE_SHIFT;
	y = (int)point[2] >> TILE_SHIFT;
	if (x < 0 || x >= gTerrain->width || y < 0 || y >= gTerrain->height)
		return 0;
	type = Terrain_XYToTile(gTerrain, x, y)->water;
	if (type == 0)
		return 0;
	if (type < MAX_WATER_TABLES)
		params = &gWaterTables[type];
	else
		params = &gWaterTables[1];
	if (params->base >= point[1])
		return 1;
	return 0;
}

void CC_UpdateXrot(Camera *camera, Monster *actor, int index)
{
	GraphObj *object;
	Monster *monster;
	int adjusted, angle, targetIndex, bearing;
	vec3_t point, diff, cameraOffset, origin, head;
	float yaw, amount, horizontal, distance, pitch;

	g_CC_tObj = NULL;
	g_CC_tMon = NULL;
	if (!g_CC_status)
		return;
	if (!g_CC_id) {
		g_CC_status = 0;
		g_third_lock = 1;
		g_CC_players[index].active = 0;
		if (g_CC_players[index].mode)
			g_CC_players[index].mode = CCMODE_RELEASE;
		return;
	}
	targetIndex = g_CC_id & OBJID_INDEX;
	if (g_CC_id & OBJID_MONSTER) {
		g_CC_tMon = &gMonster[targetIndex];
		g_CC_tObj = g_CC_tMon->object;
		if (!g_CC_tMon->active || !g_CC_tObj) {
			g_CC_tObj = NULL;
			g_CC_tMon = NULL;
			g_CC_status = 0;
			g_CC_players[index].active = 0;
			if (g_CC_players[index].mode)
				g_CC_players[index].mode = CCMODE_RELEASE;
			g_third_lock = 1;
			return;
		}
	} else if (g_CC_id & (OBJID_PROP | OBJID_ITEM)) {
		g_CC_tMon = NULL;
		g_CC_tObj = gTerrObj[targetIndex];
		if (!g_CC_tObj) {
			g_CC_tObj = NULL;
			g_CC_tMon = NULL;
			g_CC_status = 0;
			g_CC_players[index].active = 0;
			if (g_CC_players[index].mode)
				g_CC_players[index].mode = CCMODE_RELEASE;
			g_third_lock = 1;
			return;
		}
	} else {
		g_CC_tObj = NULL;
		g_CC_tMon = NULL;
		g_CC_status = 0;
		g_CC_players[index].active = 0;
		if (g_CC_players[index].mode)
			g_CC_players[index].mode = CCMODE_RELEASE;
		g_third_lock = 1;
		return;
	}

	VectorCopy(camera->position, origin);
	if (g_CC_tMon) {
		monster = g_CC_tMon;
		VectorCopy(monster->position, point);
		point[1] += monster->height - 227.0f;
	} else {
		object = g_CC_tObj;
		VectorCopy(object->collBase, point);
		point[1] += object->model->height;
	}

	VectorSubtract(point, origin, diff);
	amount = -diff[1];
	diff[1] = 0;
	horizontal = VectorMagnitude(diff);
	angle = (int)(atan(amount / horizontal) / 6.283185 * 1024.0);
	angle %= ANGLE_360;
	pitch = angle;
	if (pitch > 200)
		pitch = 200;
	if (pitch < 0)
		pitch = 0;
	if (fabs(pitch - g_CC_players[index].desiredPitch) > 16.0) {
		if (camera->angle[0] < pitch)
			g_CC_players[index].desiredPitch = pitch;
		else
			g_CC_players[index].desiredPitch = camera->angle[0];
		if (g_CC_players[index].currentPitch != g_CC_players[index].desiredPitch &&
		    g_CC_players[index].mode == CCMODE_LOCKED)
			g_CC_players[index].mode = CCMODE_SWING;
	}

	VectorSubtract(g_CC_tObj->collBase, actor->object->collBase, diff);
	bearing = Get_Y_Angle(diff);
	distance = VectorMagnitude(diff);
	VectorCopy(actor->position, head);
	g_CC_destrot = (int)(256.0 - distance * 192.0 / 10240.0);
	g_CC_destrot = (int)(g_CC_destrot * (1.0f - pitch / 200));
	head[1] += HEAD_HEIGHT;
	VectorSubtract(head, camera->position, cameraOffset);
	distance = VectorMagnitude(cameraOffset);
	if (distance < 1200.0f) {
		if (distance > 512.0f) {
			amount = 1.0 - (1200.0 - distance) / 688.0;
			g_CC_destrot *= amount;
		} else {
			g_CC_destrot = 0;
		}
	}

	adjusted = (int)((double)bearing + g_CC_players[index].side * g_CC_destrot);
	yaw = adjusted;
	angle = (int)(yaw - g_CC_players[index].desiredYaw);
	if (abs(angle) >= 16) {
		g_CC_players[index].desiredYaw = adjusted;
		if (g_CC_players[index].currentYaw != g_CC_players[index].desiredYaw &&
		    g_CC_players[index].mode == CCMODE_LOCKED)
			g_CC_players[index].mode = CCMODE_SWING;
	}
}

int Get_Y_Angle(const vec3_t direction)
{
	vec3_t v;
	float num, den;
	int quadrant, angle, offset;

	VectorCopy(direction, v);
	v[1] = 0;
	VectorNormalize(v);
	if (v[2] > 0 && v[0] >= 0)
		quadrant = 0;
	else if (v[0] > 0 && v[2] <= 0)
		quadrant = 1;
	else if (v[2] < 0 && v[0] <= 0)
		quadrant = 2;
	else if (v[0] < 0 && v[2] >= 0)
		quadrant = 3;
	else
		return 0;
	VectorScale(v, 100, v);
	switch (quadrant) {
	case 0:
		num = fabs(v[0]);
		den = fabs(v[2]);
		offset = 0;
		break;
	case 1:
		num = fabs(v[2]);
		den = fabs(v[0]);
		offset = ANGLE_90;
		break;
	case 2:
		num = fabs(v[0]);
		den = fabs(v[2]);
		offset = ANGLE_180;
		break;
	case 3:
		num = fabs(v[2]);
		den = fabs(v[0]);
		offset = ANGLE_270;
		break;
	}
	if (!den)
		return 0;
	angle = ((int)(atan(num / den) / 6.283185 * 1024.0) + offset) % ANGLE_360;
	return angle > ANGLE_180 ? angle - ANGLE_360 : angle;
}

void SetCombatCamera(int index, int target, int status)
{
	g_CC_reset = 1;
	if (target != g_CC_lastID && status == 1)
		g_CC_newcalc = 1;
	if (status != g_CC_status && status == 1) {
		g_CC_upswing = 0;
		g_CC_curupswing = 0;
		if (g_CC_players[index].mode == CCMODE_RELEASE)
			g_CC_reset = 0;
		g_CC_players[index].mode = CCMODE_START;
		g_CC_players[index].savedPitch = 0;
		g_CC_players[index].unk_0024 = 0;
		g_CC_players[index].releaseTime = 0;
		g_CC_players[index].unk_002C = 0;
	}
	g_CC_p = index;
	g_CC_id = target;
	if (!status) {
		g_CC_id = 0;
		if (status != g_CC_status) {
			g_third_lock = 1;
			g_CC_players[index].mode = CCMODE_RELEASE;
			g_CC_destrot = 0;
			g_CC_players[index].unk_002C = 1;
			g_CC_players[index].releaseTime = 0;
		}
	}
	g_CC_status = status;
	g_CC_lastID = target;
	g_CC_players[index].active = status;
}

void CC_GetVantage(Camera *camera, Monster *actor, int index)
{
	int temp, bearing, heading, taper;
	float distance, rise, pitch;
	GraphObj *target;
	vec3_t head, point, origin, cameraOffset, diff;

	g_CC_tObj = NULL;
	g_CC_tMon = NULL;
	g_CC_rolldown = 1;
	if (g_CC_players[index].mode == CCMODE_RELEASE)
		g_CC_players[index].releaseTime += g_sysframetime;
	g_CC_players[index].pitch = camera->angle[0];
	g_CC_players[index].yaw = camera->angle[1];
	g_CC_players[index].roll = camera->angle[2];
	VectorCopy(camera->position, g_CC_players[index].position);

	if (!g_CC_status)
		return;
	if (!g_CC_id) {
		g_CC_status = 0;
		g_third_lock = 1;
		g_CC_players[index].active = 0;
		if (g_CC_players[index].mode)
			g_CC_players[index].mode = CCMODE_RELEASE;
		return;
	}
	temp = g_CC_id & OBJID_INDEX;
	if (g_CC_id & OBJID_MONSTER) {
		g_CC_tMon = &gMonster[temp];
		g_CC_tObj = g_CC_tMon->object;
		if (!g_CC_tMon->active || !g_CC_tObj) {
			g_CC_tObj = NULL;
			g_CC_tMon = NULL;
			g_CC_status = 0;
			g_CC_players[index].active = 0;
			if (g_CC_players[index].mode)
				g_CC_players[index].mode = CCMODE_RELEASE;
			g_third_lock = 1;
			return;
		}
	} else if (g_CC_id & (OBJID_PROP | OBJID_ITEM)) {
		g_CC_tObj = gTerrObj[temp];
		g_CC_tMon = NULL;
		if (!g_CC_tObj) {
			g_CC_tObj = NULL;
			g_CC_tMon = NULL;
			g_CC_status = 0;
			g_CC_players[index].active = 0;
			if (g_CC_players[index].mode)
				g_CC_players[index].mode = CCMODE_RELEASE;
			g_third_lock = 1;
			return;
		}
	} else {
		g_CC_tObj = NULL;
		g_CC_tMon = NULL;
		g_CC_status = 0;
		g_CC_players[index].active = 0;
		if (g_CC_players[index].mode)
			g_CC_players[index].mode = CCMODE_RELEASE;
		g_third_lock = 1;
		return;
	}

	VectorCopy(g_CC_curpos, origin);
	target = g_CC_tObj;
	VectorCopy(target->collBase, point);
	point[1] += target->model->height;
	VectorSubtract(point, origin, diff);
	rise = -diff[1];
	diff[1] = 0;
	temp = (int)(atan(rise / VectorMagnitude(diff)) / 6.283185 * 1024.0) % ANGLE_360;
	pitch = temp;
	if (pitch > 200)
		pitch = 200;
	if (pitch < 0)
		pitch = 0;
	g_CC_upswing = (int)pitch;

	VectorSubtract(g_CC_tObj->collBase, actor->object->collBase, diff);
	bearing = Get_Y_Angle(diff);
	distance = VectorMagnitude(diff);
	VectorCopy(actor->position, head);
	g_CC_destrot = (int)(256.0 - distance * 192.0 / 10240.0);
	g_CC_destrot = (int)(g_CC_destrot * (1.0f - (int)(g_CC_upswing / 200.0f)));
	head[1] += HEAD_HEIGHT;
	VectorSubtract(head, camera->position, cameraOffset);
	distance = VectorMagnitude(cameraOffset);
	if (distance < 1200.0f) {
		if (distance > 512.0f) {
			taper = (int)(1.0 - (1200.0 - distance) / 688.0);
			g_CC_destrot *= taper;
		} else {
			g_CC_destrot = 0;
		}
	}

	if (g_CC_players[index].mode == CCMODE_START || g_CC_newcalc) {
		if (g_CC_tMon) {
			heading = Get_Y_Angle(camera->basis[2]);
			VectorSubtract(g_CC_tMon->position, camera->position, diff);
			temp = Get_Y_Angle(diff) - heading;
			if (temp > ANGLE_180)
				temp -= ANGLE_360;
			else if (temp < -511)
				temp += ANGLE_360;
			if (temp >= 0)
				g_CC_players[index].side = -1;
			else
				g_CC_players[index].side = 1;
		} else {
			temp = (int)camera->angle[1] + g_Yr_offset;
			heading = VecAngleDif(g_angle_offset, temp & ANGLE_MASK);
			if (heading > 0)
				g_CC_players[index].side = 1;
			else
				g_CC_players[index].side = -1;
		}
	}

	if (g_CC_players[index].mode == CCMODE_START) {
		if (camera->angle[0] < pitch)
			g_CC_players[index].desiredPitch = pitch;
		else
			g_CC_players[index].desiredPitch = camera->angle[0];
		g_CC_players[index].desiredYaw = bearing + g_CC_destrot * g_CC_players[index].side;
		g_CC_players[index].mode = CCMODE_SWING;
		if (g_CC_reset) {
			g_CC_players[index].currentPitch = camera->angle[0];
			g_CC_players[index].currentYaw = (int)camera->angle[1] % ANGLE_360;
			if (g_CC_players[index].currentYaw > ANGLE_180)
				g_CC_players[index].currentYaw -= ANGLE_360;
			else if (g_CC_players[index].currentYaw < -511)
				g_CC_players[index].currentYaw += ANGLE_360;
		}
	}

	if (g_CC_newcalc) {
		if (camera->angle[0] < pitch)
			g_CC_players[index].desiredPitch = pitch;
		else
			g_CC_players[index].desiredPitch = camera->angle[0];
		g_CC_players[index].desiredYaw = bearing + g_CC_destrot * g_CC_players[index].side;
		g_CC_players[index].mode = CCMODE_SWING;
	}
	g_CC_newcalc = 0;
}

void CC_Copy(int src, int dest)
{
	memcpy(&g_CC_players[dest], &g_CC_players[src], sizeof(g_CC_players[src]));
}

void SetRemoteCamera(Camera *camera, Monster *actor)
{
	float headHeight, dy;
	vec3_t from;
	int slot, pitch, type, fromAngle, desired, water, toAngle;
	mat3_t skirt;
	float raise, stepy, sy, height, length, weight, dx, sx, stepx, top, goal;
	vec3_t impact, anchor, direction, to;
	float nextAccel, advance, angle, step;
	int gap;
	vec3_t right, up;
	int i, hit, other;

	slot = (int)(actor->object->objID & OBJID_INDEX) % 6;
	VectorCopy(actor->position, camera->position);
	if (!g_Y_chase)
		g_Y_accel = 0;
	for (i = 0; i < 3; i++) {
		camera->angle[i] = (int)camera->angle[i] & ANGLE_MASK;
		if (camera->angle[i] > ANGLE_180)
			camera->angle[i] -= ANGLE_360;
	}

	if (!g_CC_players[slot].mode) {
		g_CC_curhead = HEAD_HEIGHT;
	} else {
		headHeight = HEAD_HEIGHT;
		nextAccel = g_Y_accel + g_sysframetime;
		if (g_CC_curhead > headHeight) {
			g_Y_chase = 1;
			g_Y_accel = nextAccel;
			if (g_Y_accel > 8)
				g_Y_accel = 8;
			advance = g_sysframetime * 2000.0 * g_Y_accel;
			if (advance > 128)
				advance = 128;
			g_CC_curhead -= advance;
			if (g_CC_curhead <= headHeight) {
				g_CC_curhead = headHeight;
				g_Y_chase = 0;
			}
		} else if (g_CC_curhead < headHeight) {
			g_Y_chase = 1;
			g_Y_accel = nextAccel;
			if (g_Y_accel > 8)
				g_Y_accel = 8;
			advance = g_sysframetime * 2000.0 * g_Y_accel;
			if (advance > 128)
				advance = 128;
			g_CC_curhead += advance;
			if (g_CC_curhead >= headHeight) {
				g_CC_curhead = headHeight;
				g_Y_chase = 0;
			}
		} else {
			g_Y_chase = 0;
		}
	}

	if ((actor->motion & MOTION_FLY) || (actor->motion & MOTION_WATER)) {
		VectorCopy(actor->position, camera->position);
		camera->position[1] += g_CC_curhead;
	} else {
		VectorCopy(actor->position, from);
		VectorCopy(from, to);
		to[1] -= 2048;
		hit = CameraHit(gTerrain, from, to, 0, 0, 1);
		other = Point2StaticObj(actor->object, from, to, actor->object->tileX >= 0);
		if ((hit & COLLIDE_HIT) || (other && !s_forcereset)) {
			to[1] += g_CC_curhead;
			VectorCopy(to, camera->position);
			if (camera->position[1] != s_lastY) {
				VectorCopy(camera->position, from);
				if (camera->position[1] > s_lastY) {
					goal = s_lastY + g_sysframetime * 2000.0;
					if (goal > camera->position[1])
						goal = camera->position[1];
					camera->position[1] = goal;
				} else {
					length = s_lastY - g_sysframetime * 2000.0;
					if (length < camera->position[1])
						length = camera->position[1];
					camera->position[1] = length;
				}
				CameraHit(gTerrain, from, camera->position, 0, 0, 1);
				Point2StaticObj(actor->object, from, camera->position, actor->object->tileX >= 0);
			}
		} else {
			VectorCopy(actor->position, camera->position);
			camera->position[1] += g_CC_curhead;
		}
	}
	s_lastY = camera->position[1];
	if (CameraHit(gTerrain, actor->position, camera->position, 0, 0, 0) & COLLIDE_HIT)
		camera->position[1] -= 32;
	water = CamPointUnderwater(camera->position);
	VectorCopy(camera->position, anchor);
	camera->angle[1] = (int)camera->angle[1] & ANGLE_MASK;
	if (camera->angle[1] > ANGLE_180)
		camera->angle[1] -= ANGLE_360;
	else if (camera->angle[1] < -511)
		camera->angle[1] += ANGLE_360;

	switch (g_CC_players[slot].mode) {
	case CCMODE_SWING:
		dx = fabs(g_CC_players[slot].desiredPitch - g_CC_players[slot].currentPitch);
		dy = fabs(g_CC_players[slot].desiredYaw - g_CC_players[slot].currentYaw);
		if (dx > dy) {
			sx = 128;
			sy = dy / dx * 128.0;
			if (sy < 16)
				sy = 16;
		} else {
			sy = 128;
			sx = dx / dy * 128.0;
			if (sx < 16)
				sx = 16;
		}

		toAngle = (int)g_CC_players[slot].desiredPitch & ANGLE_MASK;
		fromAngle = (int)g_CC_players[slot].currentPitch & ANGLE_MASK;
		gap = VecAngleDif(toAngle, fromAngle);
		stepx = sx * g_sysframetime;
		if (gap < 0) {
			angle = ceil(stepx);
			g_CC_players[slot].currentPitch -= angle;
			if (gap + (int)angle >= 0)
				g_CC_players[slot].currentPitch = g_CC_players[slot].desiredPitch;
		} else if (gap > 0) {
			angle = ceil(stepx);
			g_CC_players[slot].currentPitch += angle;
			if (gap - (int)angle <= 0)
				g_CC_players[slot].currentPitch = g_CC_players[slot].desiredPitch;
		}

		toAngle = (int)g_CC_players[slot].desiredYaw & ANGLE_MASK;
		fromAngle = (int)g_CC_players[slot].currentYaw & ANGLE_MASK;
		gap = VecAngleDif(toAngle, fromAngle);
		stepy = sy * g_sysframetime;
		if (gap < 0) {
			angle = ceil(stepy);
			g_CC_players[slot].currentYaw -= angle;
			if (gap + (int)angle >= 0)
				g_CC_players[slot].currentYaw = g_CC_players[slot].desiredYaw;
		} else if (gap > 0) {
			angle = ceil(stepy);
			g_CC_players[slot].currentYaw += angle;
			if (gap - (int)angle <= 0)
				g_CC_players[slot].currentYaw = g_CC_players[slot].desiredYaw;
		}

		if (g_CC_players[slot].currentPitch == g_CC_players[slot].desiredPitch &&
		    g_CC_players[slot].currentYaw == g_CC_players[slot].desiredYaw) {
			g_CC_players[slot].mode = CCMODE_LOCKED;
			g_CC_players[slot].savedPitch = camera->angle[0];
		}
		break;
	case CCMODE_RELEASE:
		if (g_CC_rolldown) {
			toAngle = (int)camera->angle[0] & ANGLE_MASK;
			fromAngle = (int)g_CC_players[slot].currentPitch & ANGLE_MASK;
			gap = VecAngleDif(toAngle, fromAngle);
			step = g_CC_players[slot].releaseTime * 6.0 * g_sysframetime * fabs(gap);
			if (step < 3)
				step = 3;
			if (gap < 0) {
				g_CC_players[slot].currentPitch -= step;
				if (gap + (int)step >= 0)
					g_CC_players[slot].currentPitch = camera->angle[0];
			} else if (gap > 0) {
				g_CC_players[slot].currentPitch += step;
				if (gap - (int)step <= 0)
					g_CC_players[slot].currentPitch = camera->angle[0];
			}

			toAngle = (int)camera->angle[1] & ANGLE_MASK;
			fromAngle = (int)g_CC_players[slot].currentYaw & ANGLE_MASK;
			gap = VecAngleDif(toAngle, fromAngle);
			step = g_CC_players[slot].releaseTime * 6.0 * g_sysframetime * fabs(gap);
			if (step < 3)
				step = 3;
			if (gap < 0) {
				g_CC_players[slot].currentYaw -= step;
				if (gap + (int)step >= 0)
					g_CC_players[slot].currentYaw = camera->angle[1];
			} else if (gap > 0) {
				g_CC_players[slot].currentYaw += step;
				if (gap - (int)step <= 0)
					g_CC_players[slot].currentYaw = camera->angle[1];
			}

			if (g_CC_players[slot].currentPitch == camera->angle[0] &&
			    g_CC_players[slot].currentYaw == camera->angle[1]) {
				g_CC_players[slot].savedPitch = 0;
				g_CC_players[slot].releaseTime = 0;
				g_CC_rolldown = 0;
				g_CC_players[slot].mode = CCMODE_NONE;
			}
		}
		break;
	case CCMODE_LOCKED:
		g_CC_players[slot].currentYaw += g_CC_MouseAdj[1];
		g_CC_players[slot].currentPitch += g_CC_MouseAdj[0];
		break;
	}

	CC_GetVantage(camera, actor, slot);
	if (g_third_lock) {
		if (!g_Yr_offset)
			g_third_lock = 0;
		if (g_Yr_offset > ANGLE_180) {
			g_Yr_offset += (int)ceil(256.0 * g_sysframetime);
			if (g_Yr_offset >= ANGLE_360)
				g_Yr_offset = 0;
			else
				g_Yr_offset &= ANGLE_MASK;
		} else {
			g_Yr_offset -= (int)ceil(256.0 * g_sysframetime);
			if (g_Yr_offset <= 0)
				g_Yr_offset = 0;
			else
				g_Yr_offset &= ANGLE_MASK;
		}
	}
	SetCamSkirt(camera, anchor, actor->object);

	if (g_CC_players[slot].mode)
		desired = (int)(g_CC_players[slot].currentYaw + g_Yr_offset) & ANGLE_MASK;
	else
		desired = ((int)camera->angle[1] + g_Yr_offset) & ANGLE_MASK;
	gap = VecAngleDif(g_angle_offset, desired);
	if (!g_CC_players[slot].mode) {
		if (actor->velocity[0] != 0 || actor->velocity[2] != 0) {
			if (!g_chaseflag)
				g_chasevel = 0;
			g_chaseflag = 1;
		}
		if (gap > 100) {
			if (!g_chaseflag)
				g_chasevel = 0;
			g_chaseflag = 1;
		} else if (gap < -100) {
			if (!g_chaseflag)
				g_chasevel = 0;
			g_chaseflag = 1;
		}
	}
	if (gap > 150)
		gap = 150;
	if (gap < -150)
		gap = -150;
	if (!g_CC_players[slot].mode) {
		if (g_chaseflag) {
			g_chasevel += 0.1;
			if (g_chasevel > 1)
				g_chasevel = 1;
			step = g_chasevel * 3.0 * g_sysframetime * fabs(gap);
			if (step < 3)
				step = 3;
			if (gap > 0) {
				gap -= (int)step;
				if (gap < 0)
					gap = g_chaseflag = 0;
			} else {
				gap += (int)step;
				if (gap > 0)
					gap = g_chaseflag = 0;
			}
			if (g_CC_status == 1) {
				float rise;

				rise = g_chasevel * 3.0 * g_sysframetime * fabs(g_CC_upswing);
				g_CC_curupswing += (int)rise;
				if (g_CC_curupswing > g_CC_upswing)
					g_CC_curupswing = g_CC_upswing;
			}
		}
		g_angle_offset = (desired + gap) & ANGLE_MASK;
	} else {
		g_angle_offset = desired;
		g_chaseflag = 0;
	}
	if (g_CC_players[slot].mode)
		camera->angle[0] = g_CC_players[slot].currentPitch;
	pitch = (int)camera->angle[0];
	if (pitch < -150)
		pitch = -150;

	camera->angle[1] = desired;
	Mat3_Identity(camera->basis);
	Mat3_RotateY(camera->basis, (int)camera->angle[1]);
	Mat3_RotateZ(camera->basis, (int)camera->angle[2]);
	Mat3_RotateX(camera->basis, (int)camera->angle[0]);
	Mat3_Identity(skirt);
	Mat3_RotateY(skirt, g_angle_offset);
	Mat3_RotateZ(skirt, (int)camera->angle[2]);
	Mat3_RotateX(skirt, pitch);
	SetXCamSkirt(camera, anchor, actor->object, g_angle_offset);
	angle = GetCurSkirtDist(g_angle_offset, pitch);
	VectorCopy(camera->position, from);
	VectorScale(skirt[2], -angle, to);
	VectorAdd(from, to, to);
	CameraHit(gTerrain, from, to, 0, 0, 0);
	VectorSubtract(to, from, direction);
	direction[1] = 0;
	length = VectorMagnitude(direction);
	if (pitch < 0 && length < 450) {
		VectorNormalize(direction);
		VectorScale(direction, 450, direction);
		VectorAdd(from, direction, direction);
		to[0] = direction[0];
		to[2] = direction[2];
	}

	VectorSubtract(to, from, direction);
	length = VectorMagnitude(direction);
	if (length < 1280) {
		top = camera->position[1] + 512;
		if (length > 512)
			height = top + (length - 512) / 768.0f * (to[1] - top);
		else
			height = top;
		weight = (height - to[1]) / (top - to[1]);
		if (height < anchor[1] + 16.0) {
			weight = 0;
		} else if (anchor[1] + 300.0 > height) {
			float ratio = (height - (anchor[1] + 16.0)) / ((anchor[1] + 300.0) - (anchor[1] + 16.0));

			weight *= ratio * ratio;
		}
		to[1] = height;
		CameraHit(gTerrain, from, to, 0, 0, 0);
		VectorCopy(to, from);
		VectorCopy(camera->basis[0], right);
		up[0] = 0;
		up[1] = 1;
		up[2] = 0;
		CrossProduct(right, up, direction);
		VectorNormalize(direction);
		VectorScale(direction, 512, direction);
		VectorAdd(direction, from, direction);
		VectorSubtract(direction, to, direction);
		direction[1] = 0;
		length = VectorMagnitude(direction);
		if (length != 0) {
			VectorNormalize(direction);
			VectorScale(direction, weight * length, direction);
			VectorAdd(to, direction, to);
		}
	}

	hit = CameraHit(gTerrain, from, to, 0, 0, 0);
	actor->object->visible = 1;
	if (!(hit & COLLIDE_HIT)) {
		VectorSubtract(to, camera->position, impact);
		length = VectorMagnitude(impact);
		VectorNormalize(impact);
		VectorCopy(to, camera->position);
	} else {
		VectorSubtract(to, camera->position, impact);
		length = VectorMagnitude(impact);
		length -= 32.0;
		if (length < 0) {
			actor->object->visible = 0;
			VectorCopy(anchor, camera->position);
			return;
		}
		VectorNormalize(impact);
		VectorScale(impact, length, direction);
		VectorAdd(camera->position, direction, camera->position);
	}

	if (g_CC_players[slot].mode) {
		g_SkipObj = g_CC_tObj;
		g_oskip = 1;
	}
	VectorCopy(camera->position, from);
	AvoidMonsters(actor->object, camera->position);
	g_oskip = 0;
	g_SkipObj = NULL;
	raise = camera->position[1] - from[1];
	if (raise < s_monDiff) {
		s_monAccel += g_sysframetime;
		s_monDiff -= g_sysframetime * 1024.0 * s_monAccel;
		if (s_monDiff < raise)
			s_monDiff = raise;
	} else {
		s_monDiff = raise;
		s_monAccel = 0;
	}
	camera->position[1] = from[1] + s_monDiff;
	CameraHit(gTerrain, from, camera->position, 0, 0, 0);
	VectorCopy(camera->position, from);
	VectorCopy(from, to);
	to[1] -= 256.0;
	if (CameraHit(gTerrain, from, to, 0, 0, 0) & COLLIDE_HIT) {
		to[1] = from[1] + (256.0 - (from[1] - to[1]));
		CameraHit(gTerrain, from, to, 0, 0, 0);
		VectorCopy(to, camera->position);
	}
	VectorCopy(camera->position, from);
	VectorCopy(from, to);
	to[1] += 68.0;
	if (CameraHit(gTerrain, from, to, 0, 0, 0) & COLLIDE_HIT) {
		to[1] = from[1] - (68.0 - (to[1] - from[1]));
		CameraHit(gTerrain, from, to, 0, 0, 0);
		VectorCopy(to, camera->position);
	}

	VectorCopy(camera->position, direction);
	direction[1] += 128;
	CameraHit(gTerrain, camera->position, direction, 0, 0, 0);
	type = CamPointUnderwater(direction);
	if (type == water) {
		VectorCopy(camera->position, direction);
		direction[1] -= 128;
		CameraHit(gTerrain, camera->position, direction, 0, 0, 0);
		type = CamPointUnderwater(direction);
		if (type != water)
			VectorCopy(direction, camera->position);
	} else {
		VectorCopy(direction, camera->position);
	}
	if (type != water) {
		switch (water) {
		case 0:
			VectorCopy(anchor, from);
			VectorCopy(camera->position, to);
			CameraHitWater(gTerrain, from, to, 0, 0, 0, camera->waterHeight);
			VectorCopy(to, from);
			to[1] += 128;
			CameraHit(gTerrain, from, to, 0, 0, 0);
			break;
		case 1:
			VectorCopy(anchor, from);
			VectorCopy(camera->position, to);
			CameraHitAir(gTerrain, from, to, 0, 0, 0, camera->waterHeight);
			VectorCopy(to, from);
			to[1] -= 128;
			CameraHit(gTerrain, from, to, 0, 0, 0);
			break;
		}
		if (!water) {
			VectorCopy(anchor, from);
			VectorSubtract(to, from, direction);
			direction[1] = 0;
			if (VectorMagnitude(direction) < 640) {
				VectorNormalize(direction);
				VectorScale(direction, 640, direction);
				VectorAdd(from, direction, direction);
				to[0] = direction[0];
				to[2] = direction[2];
				CameraHit(gTerrain, from, to, 0, 0, 0);
			}
		}
		VectorCopy(to, camera->position);
	}

	Terrain_IsUnderwater(gTerrain, camera->position, &camera->waterHeight);
	if (g_CC_players[slot].mode == CCMODE_SWING)
		CC_UpdateXrot(camera, actor, slot);
	VectorCopy(camera->position, g_CC_curpos);
}

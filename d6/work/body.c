#include <string.h>
#include "camera.h"
#include "graphobj.h"
#include "d6glob.h"
#include "frate.h"
#include "rotobj.h"
#include "body.h"

#define INERTIA_NUMOF (10)
#define BOB_NUMOF (16)
#define BOB_MIDDLE (10)
#define BODY_MS (60)
#define BOB_MS (30)

static int s_incnum, s_bobincnum;
float g_inertia_table[INERTIA_NUMOF] = { 0, 0.1, 0.2, 0.25, 0.4, 0.6, 0.8, 0.9, 0.95, 1 };
float g_lean_table[INERTIA_NUMOF] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 };
float g_bob_table[BOB_NUMOF] = { 0, 1, 2, 3.5, 5, 6.5, 7, 6, 4, 2, 0, -2, -4, -3, -2, -1 };
float g_fly_table[BOB_NUMOF] = { 0, 1, 2, 3.5, 5, 6.5, 7, 6, 4, 2, 0, -2, -4, -3, -2, -1 };
float g_fLastCamBase = 0, g_fCamCatchSpeed = 0;
int g_it_forward = 0, g_it_back = 0, g_it_right = 0, g_it_left = 0;
int g_it_up = 0, g_it_down = 0, g_it_bob = 0, g_it_fly = 0;
int body_ms_count = 0, bob_ms_count = 0;
u8 player_forward = 0, player_back = 0, player_moveright = 0, player_moveleft = 0;
u8 player_up = 0, player_down = 0, player_jump = 0;
u8 player_lookup = 0, player_lookdown = 0, player_lookright = 0, player_lookleft = 0;
u8 player_run = 0;
int vc_dobob = 0, vc_dofly = 0;

static void Body_IncrementNum(void)
{
	body_ms_count += g_frameMS;
	s_incnum = body_ms_count / BODY_MS;
	body_ms_count -= s_incnum * BODY_MS;
	bob_ms_count += g_frameMS;
	s_bobincnum = bob_ms_count / BOB_MS;
	bob_ms_count -= s_bobincnum * BOB_MS;
}

static void Body_Bob(void)
{
	if (vc_dobob) {
		if (player_forward || player_back || player_moveright || player_moveleft) {
			g_it_bob += s_bobincnum;
			g_it_bob %= BOB_NUMOF;
		}
	} else if (g_it_bob || g_it_bob != BOB_MIDDLE) {
		if (g_it_bob > 5 && g_it_bob < BOB_MIDDLE) {
			g_it_bob += s_bobincnum;
			if (g_it_bob > BOB_MIDDLE)
				g_it_bob = BOB_MIDDLE;
		} else if (g_it_bob > BOB_MIDDLE) {
			g_it_bob += s_bobincnum;
			if (g_it_bob >= BOB_NUMOF)
				g_it_bob = 0;
		} else if (g_it_bob < 6) {
			g_it_bob -= s_bobincnum;
			if (g_it_bob < 0)
				g_it_bob = 0;
		}
	}
}

static u8 Body_Forward(void)
{
	if (player_back) {
		g_it_forward -= s_incnum * 2;
		if (g_it_forward < 0)
			g_it_forward = 0;
		return 0;
	}
	if (player_forward) {
		g_it_forward += s_incnum;
		if (g_it_forward >= INERTIA_NUMOF)
			g_it_forward = INERTIA_NUMOF - 1;
	} else {
		g_it_forward -= s_incnum;
		if (g_it_forward < 0)
			g_it_forward = 0;
	}
	return 1;
}

static u8 Body_Backward(void)
{
	if (player_forward) {
		g_it_back -= s_incnum * 2;
		if (g_it_back < 0)
			g_it_back = 0;
		return 0;
	}
	if (player_back) {
		g_it_back += s_incnum;
		if (g_it_back >= INERTIA_NUMOF)
			g_it_back = INERTIA_NUMOF - 1;
	} else {
		g_it_back -= s_incnum;
		if (g_it_back < 0)
			g_it_back = 0;
	}
	return 1;
}

static u8 Body_Right(void)
{
	if (player_moveleft) {
		g_it_right -= s_incnum * 2;
		if (g_it_right < 0)
			g_it_right = 0;
		return 0;
	}
	if (player_moveright) {
		g_it_right += s_incnum;
		if (g_it_right >= INERTIA_NUMOF)
			g_it_right = INERTIA_NUMOF - 1;
	} else {
		g_it_right -= s_incnum;
		if (g_it_right < 0)
			g_it_right = 0;
	}
	return 1;
}

static u8 Body_Left(void)
{
	if (player_moveright) {
		g_it_left -= s_incnum * 2;
		if (g_it_left < 0)
			g_it_left = 0;
		return 0;
	}
	if (player_moveleft) {
		g_it_left += s_incnum;
		if (g_it_left >= INERTIA_NUMOF)
			g_it_left = INERTIA_NUMOF - 1;
	} else {
		g_it_left -= s_incnum;
		if (g_it_left < 0)
			g_it_left = 0;
	}
	return 1;
}

static u8 Body_Up(void)
{
	if (player_down) {
		g_it_up -= s_incnum * 2;
		if (g_it_up < 0)
			g_it_up = 0;
		return 0;
	}
	if (player_up) {
		g_it_up += s_incnum;
		if (g_it_up >= INERTIA_NUMOF)
			g_it_up = INERTIA_NUMOF - 1;
	} else {
		g_it_up -= s_incnum;
		if (g_it_up < 0)
			g_it_up = 0;
	}
	return 1;
}

static u8 Body_Down(void)
{
	if (player_up) {
		g_it_down -= s_incnum * 2;
		if (g_it_down < 0)
			g_it_down = 0;
		return 0;
	}
	if (player_down) {
		g_it_down += s_incnum;
		if (g_it_down >= INERTIA_NUMOF)
			g_it_down = INERTIA_NUMOF - 1;
	} else {
		g_it_down -= s_incnum;
		if (g_it_down < 0)
			g_it_down = 0;
	}
	return 1;
}

static void GraphObj2Mon(GraphObj *object, Monster **mon)
{
	*mon = 0;
	if (object->objID & OBJID_MONSTER)
		*mon = &gMonster[object->objID & OBJID_INDEX];
}

void Body_Jump(GraphObj *object)
{
	if (player_jump)
		object->physFlags |= PHYSF_JUMP;
}

void ViewCam_Walking(GraphObj *object)
{
	Monster *mon;
	vec3_t delta;
	int onboat;

	GraphObj2Mon(object, &mon);
	if (!mon)
		return;

	onboat = MountedOnBoat(mon);
	memset(delta, 0, sizeof(delta));
	if ((mon->motion & MOTION_FLY) || ((mon->motion & MOTION_UNDERWATER) && !(object->physFlags & PHYSF_WALL))) {
		if (player_jump && !(mon->motion & MOTION_JUMP)) {
			VectorScale(mon->impulse, mon->impulseSpeed, mon->impulse);
			mon->impulse[1] += 2048;
			mon->impulseSpeed = VectorMagnitude(mon->impulse);
			VectorNormalize(mon->impulse);
			mon->motion |= MOTION_JUMP;
		}
	}
	Body_IncrementNum();
	Body_Forward();
	Body_Backward();
	Body_Right();
	Body_Left();
	Body_Down();
	Body_Bob();
	Body_Up();
	Body_Jump(object);
	gCamera->angle[2] = 0;
	if (player_lookleft)
		gMoveRVec[1] -= 16.0 * time_throttle;
	if (player_lookright)
		gMoveRVec[1] += 16.0 * time_throttle;
	if (player_lookup)
		gMoveRVec[0] -= 16.0 * time_throttle;
	if (player_lookdown)
		gMoveRVec[0] += 16.0 * time_throttle;
	VectorCopy(gMoveRVec, g_CC_MouseAdj);
	gMoveTVec[2] += 128.0 * g_inertia_table[g_it_forward] * time_throttle;
	if (!onboat)
		gMoveTVec[2] -= 128.0 * g_inertia_table[g_it_back] * time_throttle;
	if (!onboat) {
		gMoveTVec[0] -= 128.0 * g_inertia_table[g_it_left] * time_throttle;
		gCamera->angle[2] -= 0.75 * g_lean_table[g_it_left];
	}
	if (!onboat) {
		gMoveTVec[0] += 128.0 * g_inertia_table[g_it_right] * time_throttle;
		gCamera->angle[2] += 0.75 * g_lean_table[g_it_right];
	}
	Camera_UpdateMatrix(gCamera);
}

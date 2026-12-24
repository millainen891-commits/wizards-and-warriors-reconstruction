#include <stddef.h>
#include <string.h>
#include <math.h>
#include "config.h"
#include "body.h"
#include "cmd.h"
#include "d6glob.h"
#include "d6iosys.h"
#include "d6spoke.h"
#include "dialog.h"
#include "frate.h"
#include "globals.h"
#include "mousetim.h"
#include "newcam.h"
#include "thirdeye.h"
#include "winmain.h"
#include "mouse.h"

extern int gProcButtons;
Point deltaacc, move;
int gMouseLeftOnLook = 2, mptrflag = 0, gLatchItem = -1, gLatchMon = -1;
float gLatchMove = 1, mfilter_value = 2;
int mfilter_oldest = 0, gMouseForward = 0;
vec3_t g_CC_MouseAdj = { 0, 0, 0 };

#define MAX_MOUSESAMPLES (8)
#define MIN_CAMDIST (1024.0f)
#define MAX_CAMDIST (12288.0f)
#define MOVEARROW_TIME (100)

struct MouseSample {
	float axis[3];
} pmouse[MAX_MOUSESAMPLES];

void Process_RepeatingKeys(void)
{
	if (g_vd_in && gViewDist > MIN_VIEWDIST) {
		gSkyType = -1;
		gResetSkyFlag = 1;
		gViewDist--;
	}
	if (g_vd_out && gViewDist < MAX_VIEWDIST) {
		gSkyType = -1;
		gResetSkyFlag = 1;
		gViewDist++;
	}
	if (third_I_left && g_ncCamDist < MAX_CAMDIST) {
		g_ncCamDist += g_sysframetime * 1024.0;
		if (g_ncCamDist > MAX_CAMDIST)
			g_ncCamDist = MAX_CAMDIST;
	}
	if (third_I_right && g_ncCamDist > 0.0f) {
		g_ncCamDist -= g_sysframetime * 1024.0;
		if (g_ncCamDist < MIN_CAMDIST)
			g_ncCamDist = MIN_CAMDIST;
	}
}

int SetMField(int x0, int y0, int x1, int y1)
{
	int i = nMouseFields;

	nMouseFields++;
	if (nMouseFields >= MAX_MOUSEFIELDS)
		D6Err("DEEP6: *ERROR* MAX_MOUSEFIELDS Exceeded!");
	nMFx0[i] = x0;
	nMFy0[i] = y0;
	nMFx1[i] = x1;
	nMFy1[i] = y1;
	return i;
}

void ClearMouseFilter(void)
{
	int i;

	for (i = 0; i < MAX_MOUSESAMPLES; i++) {
		memset(&pmouse[i], 0, sizeof(pmouse[i]));
		mfilter_oldest = 0;
	}
}

extern volatile int gMouseFreeze;

#define FILTER_MOUSE_AXIS(value, component) do { \
	if ((value) == 0) { \
		for (i = 0; i < (int)mfilter_value; ++i) \
			(value) += pmouse[i].axis[component]; \
		(value) /= mfilter_value + 1.0; \
	} else { \
		sample = previous; \
		if (sample < 0) \
			sample += (int)mfilter_value; \
		sample %= (int)mfilter_value; \
		(value) = ((value) + pmouse[sample].axis[component]) * 0.5f; \
	} \
} while (0)

int ProcessMouseIO(int mode)
{
	Point delta;
	int x, y, left, width, height, previous, i, right, bottom, sample, field, frameTime;

	gMoveRVec[0] = gMoveRVec[1] = gMoveRVec[2] = 0;
	gMoveTVec[0] = gMoveTVec[1] = gMoveTVec[2] = 0;
	g_CC_MouseAdj[0] = g_CC_MouseAdj[1] = g_CC_MouseAdj[2] = 0;
	gProcButtons = 0;
	gMouseSetFreeze = 0;
	x = gMousepos.x;
	y = gMousepos.y;
	left = GetMouseButton(MOUSEBUTT_LEFT);
	right = GetMouseButton(MOUSEBUTT_RIGHT);
	GetMouseButton(MOUSEBUTT_MIDDLE);
	if ((left & 1) || (right & 1)) {
		GetMouseDelta(&delta);
		deltaacc.x = 0;
		deltaacc.y = 0;
	}
	if (left & 1)
		gProcButtons |= PROCBUTT_LEFT;
	if (left)
		gProcButtons |= PROCBUTT_LEFTHELD;
	if (right & 1)
		gProcButtons |= PROCBUTT_RIGHT;
	if (right)
		gProcButtons |= PROCBUTT_RIGHTHELD;
	if (gWorldViewSize) {
		width = 2 * gWorldView_w;
		height = 2 * gWorldView_h;
	} else {
		width = gWorldView_w;
		height = gWorldView_h;
	}
	if (mode != IOMODE_MENU) {
		bottom = gWorldView_y + height;
		if (gDialogYSizeIndex == DIALOGSIZE_LARGE)
			bottom = 289;
		if (gMouseFreeze || (x >= gWorldView_x && x < gWorldView_x + width &&
		    y >= gWorldView_y && y < bottom)) {
			if (right || (left && !gMouseConfigType) || g_ncMouseFlag) {
				gMouseSetFreeze = 1 + (right != 0);
				GetMouseDelta(&delta);
				move.x = delta.x;
				move.y = delta.y;
				if (g_ncMouseFlag) {
					g_ncMouseRot += move.x * 0.7;
					move.x = 0;
					move.y = 0;
				}
				if (!g_mouse_Y_axis) {
					if (move.y > 0) {
						move.y -= 4;
						if (move.y < 0)
							move.y = 0;
					} else if (move.y < 0) {
						move.y += 4;
						if (move.y > 0)
							move.y = 0;
					}
				}
				if (!g_mouse_Y_axis) {
					gMoveRVec[0] = move.y * 0.8;
					if (gMoveRVec[0] > 0)
						gMoveRVec[0] = ceil(gMoveRVec[0]);
					else
						gMoveRVec[0] = floor(gMoveRVec[0]);
				} else {
					if (!player_forward && !player_back)
						gMoveTVec[2] = -move.y * 8.0;
					if (gMoveTVec[2] > 0)
						gMoveTVec[2] = ceil(gMoveTVec[2]);
					else
						gMoveTVec[2] = floor(gMoveTVec[2]);
				}
				if (!g_mouse_X_axis) {
					gMoveRVec[1] = move.x * 0.8;
					if (gMoveRVec[1] < 0)
						gMoveRVec[1] = floor(gMoveRVec[1]);
					else
						gMoveRVec[1] = ceil(gMoveRVec[1]);
				} else {
					if (!player_moveright && !player_moveleft)
						gMoveTVec[0] = move.x * 8.0;
					if (gMoveTVec[0] < 0)
						gMoveTVec[0] = floor(gMoveTVec[0]);
					else
						gMoveTVec[0] = ceil(gMoveTVec[0]);
				}
				previous = mfilter_oldest - 1;
				if (!g_mouse_Y_axis)
					FILTER_MOUSE_AXIS(gMoveRVec[0], 0);
				else
					FILTER_MOUSE_AXIS(gMoveTVec[2], 0);
				previous = mfilter_oldest - 1;
				if (!g_mouse_X_axis)
					FILTER_MOUSE_AXIS(gMoveRVec[1], 1);
				else
					FILTER_MOUSE_AXIS(gMoveTVec[0], 1);
				if (!g_mouse_Y_axis) {
					if (fabs(gMoveRVec[0]) < 0.7)
						gMoveRVec[0] = 0;
				} else if (fabs(gMoveTVec[2]) < 0.7)
					gMoveTVec[2] = 0;
				if (!g_mouse_X_axis) {
					if (fabs(gMoveRVec[1]) < 0.7)
						gMoveRVec[1] = 0;
				} else if (fabs(gMoveTVec[0]) < 0.7)
					gMoveTVec[0] = 0;
				if (mfilter_value >= 1.0) {
					if (!g_mouse_Y_axis)
						pmouse[mfilter_oldest].axis[0] = gMoveRVec[0];
					else
						pmouse[mfilter_oldest].axis[0] = gMoveTVec[2];
					if (!g_mouse_X_axis)
						pmouse[mfilter_oldest++].axis[1] = gMoveRVec[1];
					else
						pmouse[mfilter_oldest++].axis[1] = gMoveTVec[0];
					mfilter_oldest %= (int)mfilter_value;
				}
				if (gMouseConfigType) {
					if (gMouseConfigType == 2) {
						if ((left & 1) && gMouseLeftOnLook == 2) {
							if (player_forward) {
								player_forward = 0;
								gMouseForward = 0;
							} else {
								player_forward = 1;
								gMouseForward = 1;
							}
						}
					} else if (left && gMouseLeftOnLook == 2) {
						gMouseForward = 1;
						player_forward = 1;
					} else if (gMouseForward) {
						gMouseForward = 0;
						player_forward = 0;
					}
				} else if (right) {
					player_forward = 1;
					gMouseForward = 1;
				} else if (gMouseForward) {
					gMouseForward = 0;
					player_forward = 0;
				}
			} else {
				if (gMouseForward) {
					gMouseForward = 0;
					player_forward = 0;
				}
				if (gMouseFreeze) {
					gMouseFreeze = 0;
					gMouseSetFreeze = 0;
					gMouseFreezeMode = 0;
					ClearMouseFilter();
				}
			}
		} else if (gMouseForward) {
			gMouseForward = 0;
			player_forward = 0;
		}
	} else {
		if (gMouseForward) {
			gMouseForward = 0;
			player_forward = 0;
		}
		if (gMouseFreeze) {
			gMouseFreeze = 0;
			gMouseSetFreeze = 0;
			gMouseFreezeMode = 0;
			ClearMouseFilter();
		}
	}
	VectorCopy(gMoveRVec, g_CC_MouseAdj);
	for (i = 0; i < NUM_MOVEARROWS; i++) {
		frameTime = g_frameMS;
		if (gMoveArrowStatus[i] > 1) {
			gMoveArrowStatus[i] -= frameTime;
			if (gMoveArrowStatus[i] < 1)
				gMoveArrowStatus[i] = 1;
		}
	}
	if (!left || mode == IOMODE_MENU) {
		for (i = 0; i < NUM_MOVEARROWS; i++) {
			if (gMoveArrowStatus[i] == 1) {
				gMoveArrowStatus[i] = 0;
				switch (i) {
				case MOVEARROW_LOOKLEFT: player_lookleft = 0; break;
				case MOVEARROW_FORWARD: player_forward = 0; break;
				case MOVEARROW_LOOKRIGHT: player_lookright = 0; break;
				case MOVEARROW_MOVELEFT: player_moveleft = 0; break;
				case MOVEARROW_BACK: player_back = 0; break;
				case MOVEARROW_MOVERIGHT: player_moveright = 0; break;
				}
			}
		}
	}
	for (i = 0; i < nMouseFields; i++) {
		if (x < nMFx0[i] || x > nMFx1[i] || y < nMFy0[i] || y > nMFy1[i])
			continue;
		if (gMoveArrowFlag && mode != IOMODE_MENU && gMoveArrowButtN > 0) {
			if (i >= gMoveArrowButtI && i < gMoveArrowButtI + NUM_MOVEARROWS) {
				ClearTarget();
				gMouseFreeze = 0;
				gMouseSetFreeze = 0;
				gMouseFreezeMode = 0;
				if (left & 1) {
					field = i - gMoveArrowButtI;
					switch (field) {
					case MOVEARROW_LOOKLEFT:
						gMoveArrowStatus[field] = MOVEARROW_TIME;
						gMoveRVec[0] = gMoveRVec[1] = gMoveRVec[2] = 0;
						player_lookleft = 1;
						break;
					case MOVEARROW_FORWARD:
						if (mode == IOMODE_GAME) {
							player_forward = 1;
							gMoveArrowStatus[field] = MOVEARROW_TIME;
							gMoveTVec[0] = gMoveTVec[1] = gMoveTVec[2] = 0;
						}
						break;
					case MOVEARROW_LOOKRIGHT:
						player_lookright = 1;
						gMoveArrowStatus[field] = MOVEARROW_TIME;
						gMoveRVec[0] = gMoveRVec[1] = gMoveRVec[2] = 0;
						break;
					case MOVEARROW_MOVELEFT:
						if (mode == IOMODE_GAME) {
							player_moveleft = 1;
							gMoveArrowStatus[field] = MOVEARROW_TIME;
							gMoveTVec[0] = gMoveTVec[1] = gMoveTVec[2] = 0;
						}
						break;
					case MOVEARROW_BACK:
						if (mode == IOMODE_GAME) {
							gMoveArrowStatus[field] = MOVEARROW_TIME;
							gMoveTVec[0] = gMoveTVec[1] = gMoveTVec[2] = 0;
							player_back = 1;
						}
						break;
					case MOVEARROW_MOVERIGHT:
						if (mode == IOMODE_GAME) {
							gMoveArrowStatus[field] = MOVEARROW_TIME;
							gMoveTVec[0] = gMoveTVec[1] = gMoveTVec[2] = 0;
							player_moveright = 1;
						}
						break;
					}
				}
				break;
			}
			gMoveRVec[0] = gMoveRVec[1] = gMoveRVec[2] = 0;
			gMoveTVec[0] = gMoveTVec[1] = gMoveTVec[2] = 0;
			field = i + 1;
			if (left & 1)
				return field;
			return -field;
		}
		gMoveRVec[0] = gMoveRVec[1] = gMoveRVec[2] = 0;
		gMoveTVec[0] = gMoveTVec[1] = gMoveTVec[2] = 0;
		field = i + 1;
		if (left & 1)
			return field;
		return -field;
	}
	return 0;
}

#undef FILTER_MOUSE_AXIS

int ReadMouseButtons(void)
{
	int buttons = 0;

	if (GetMouseButton(MOUSEBUTT_MIDDLE) & 1)
		buttons |= 4;
	if (GetMouseButton(MOUSEBUTT_RIGHT) & 1)
		buttons |= 2;
	if (GetMouseButton(MOUSEBUTT_LEFT) & 1)
		buttons |= 1;
	return buttons;
}

void ClearMouseButtons(void)
{
	gProcButtons = 0;
	GetMouseButton(MOUSEBUTT_LEFT);
	GetMouseButton(MOUSEBUTT_RIGHT);
	GetMouseButton(MOUSEBUTT_MIDDLE);
}

void ProcessKeyboardIO(int mode)
{
	DI_FillKeyboardBuffer();
	KeyBind_Input(mode);
	if (mode != IOMODE_MENU)
		ViewCam_Walking(gMonster[gCamMan].object);
	Process_RepeatingKeys();
}

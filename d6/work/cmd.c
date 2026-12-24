#include <stdio.h>
#include <string.h>
#include "screen.h"
#include "spoke.h"
#include "camera.h"
#include "netmsg.h"
#include "body.h"
#include "cardctrl.h"
#include "config.h"
#include "conlex.h"
#include "d6glob.h"
#include "d6iosys.h"
#include "d6spoke.h"
#include "d6string.h"
#include "dialog.h"
#include "fileutil.h"
#include "frate.h"
#include "globals.h"
#include "mousetim.h"
#include "msgreq.h"
#include "newcam.h"
#include "textmsg.h"
#include "thirdeye.h"
#include "cmd.h"

double dvalue;
int ivalue;
int g_vd_in = 0, g_vd_out = 0, gBspNoCollide = 0;

void Cmd_Bind(void)
{
	char command[MAX_KEYCOMMAND], word[36];
	int i;
	u8 key;

	if (Cmd_argc < 3 || !(key = KeyBind_FindVKey(Cmd_argv[1])))
		return;
	command[0] = 0;
	for (i = 2; i < Cmd_argc; i++) {
		sprintf(word, "%s ", Cmd_argv[i]);
		strcat(command, word);
	}
	command[strlen(command) - 1] = 0;
	if (command[0] == '+')
		KeyBind_Add(key, command, 1);
	else
		KeyBind_Add(key, command, 0);
}

void Cmd_UnbindAll(void)
{
	KeyBind_Wipe();
}

void Cmd_Unbind(void)
{
	char command[MAX_KEYCOMMAND];
	u8 key;

	if (Cmd_argc >= 2 && (key = KeyBind_FindVKey(Cmd_argv[1])) != 0 &&
	    KeyBind_Query(key, command))
		KeyBind_Delete(key);
}

void Cmd_Exec(void)
{
	char path[1024], c, command[128], line[128];
	FILE *stream;
	int i, n, length;

	if (Cmd_argc < 2)
		return;
	strcpy(path, Cmd_argv[1]);
	StripExtension(path);
	DefaultExtension(path, ".kbd");
	stream = fopen(path, "rt");
	if (!stream)
		return;
	while (fgets(line, 255, stream)) {
		command[0] = 0;
		length = strlen(line);
		for (i = n = 0; i < length; i++) {
			c = line[i];
			if (c == '#')
				break;
			if (c == '\r' || c == '\n')
				continue;
			if (c == '\t')
				command[n++] = ' ';
			else
				command[n++] = c;
		}
		command[n] = 0;
		if (n)
			ConLex_Process(command, 0);
	}
	fclose(stream);
}

void Cmd_Forward(void)
{
	if (g_keymode != IOMODE_MENU)
		player_forward = 1;
}

void Cmd_NoForward(void)
{
	player_forward = 0;
}

void Cmd_Back(void)
{
	if (g_keymode != IOMODE_MENU)
		player_back = 1;
}

void Cmd_NoBack(void)
{
	player_back = 0;
}

void Cmd_MoveRight(void)
{
	if (g_keymode != IOMODE_MENU)
		player_moveright = 1;
}

void Cmd_NoMoveRight(void)
{
	player_moveright = 0;
}

void Cmd_MoveLeft(void)
{
	if (g_keymode != IOMODE_MENU)
		player_moveleft = 1;
}

void Cmd_NoMoveLeft(void)
{
	player_moveleft = 0;
}

void Cmd_Jump(void)
{
	if (g_keymode != IOMODE_MENU)
		player_jump = 1;
}

void Cmd_NoJump(void)
{
	player_jump = 0;
}

void Cmd_LookUp(void)
{
	if (g_keymode != IOMODE_MENU)
		player_lookup = 1;
}

void Cmd_NoLookUp(void)
{
	player_lookup = 0;
}

void Cmd_LookDown(void)
{
	if (g_keymode != IOMODE_MENU)
		player_lookdown = 1;
}

void Cmd_NoLookDown(void)
{
	player_lookdown = 0;
}

void Cmd_LookRight(void)
{
	if (g_keymode != IOMODE_MENU)
		player_lookright = 1;
}

void Cmd_NoLookRight(void)
{
	player_lookright = 0;
}

void Cmd_LookLeft(void)
{
	if (g_keymode != IOMODE_MENU)
		player_lookleft = 1;
}

void Cmd_NoLookLeft(void)
{
	player_lookleft = 0;
}

void Cmd_CenterView(void)
{
	if (g_keymode != IOMODE_MENU)
		gResetRotationFlag = 1;
}

void Cmd_ViewRes(void)
{
	if (gGamePLoc != PLOC_SPOKE || g_CardFlag || gCMDOpsDisable || g_keymode == IOMODE_MENU)
		return;
	if (gWorldViewSize) {
		gWorldView_w = WORLDVIEW_WIDTH;
		gWorldView_h = WORLDVIEW_HEIGHT;
	} else {
		gWorldView_w = WORLDVIEW_WIDTH / 2;
		gWorldView_h = WORLDVIEW_HEIGHT / 2;
	}
	gCanvas->clip.left = gWorldView_x;
	gCanvas->clip.top = gWorldView_y;
	gCanvas->clip.right = gWorldView_x + gWorldView_w;
	gCanvas->clip.bottom = gWorldView_y + gWorldView_h;
	Camera_UpdateFrustum(gCamera);
	gCanvas->clip.left = 0;
	gCanvas->clip.top = 0;
	gCanvas->clip.right = SCREEN_WIDTH;
	gCanvas->clip.bottom = SCREEN_HEIGHT;
	gWorldViewSize ^= 1;
}

void Cmd_Mouse_X_Axis(void)
{
	if (Cmd_argc < 2)
		return;
	strlwr(Cmd_argv[1]);
	if (strcmp(Cmd_argv[1], "move") == 0)
		g_mouse_X_axis = MOUSEAXIS_MOVE;
	else if (strcmp(Cmd_argv[1], "look") == 0)
		g_mouse_X_axis = MOUSEAXIS_LOOK;
}

void Cmd_Mouse_Y_Axis(void)
{
	if (Cmd_argc < 2)
		return;
	strlwr(Cmd_argv[1]);
	if (strcmp(Cmd_argv[1], "move") == 0)
		g_mouse_Y_axis = MOUSEAXIS_MOVE;
	else if (strcmp(Cmd_argv[1], "look") == 0)
		g_mouse_Y_axis = MOUSEAXIS_LOOK;
}

void Cmd_HK_Fight(void)
{
	if (!gCMDOpsDisable && g_keymode != IOMODE_MENU && gGamePLoc == PLOC_SPOKE)
		hotkeyMODE = HOTKEY_FIGHT;
}

void Cmd_HK_Spell(void)
{
	if (!gCMDOpsDisable && g_keymode != IOMODE_MENU && gGamePLoc == PLOC_SPOKE)
		hotkeyMODE = HOTKEY_SPELL;
}

void Cmd_HK_Thief(void)
{
	if (!gCMDOpsDisable && g_keymode != IOMODE_MENU && gGamePLoc == PLOC_SPOKE)
		hotkeyMODE = HOTKEY_THIEF;
}

void Cmd_HK_Use(void)
{
	if (!gCMDOpsDisable && g_keymode != IOMODE_MENU && gGamePLoc == PLOC_SPOKE)
		hotkeyMODE = HOTKEY_USE;
}

void Cmd_HK_Talk(void)
{
	if (!gCMDOpsDisable && g_keymode != IOMODE_MENU && gGamePLoc == PLOC_SPOKE)
		hotkeyMODE = HOTKEY_TALK;
}

void Cmd_HK_Give(void)
{
	if (!gCMDOpsDisable && g_keymode != IOMODE_MENU && gGamePLoc == PLOC_SPOKE)
		hotkeyMODE = HOTKEY_USE;
}

void Cmd_HK_Orders(void)
{
	if (!gCMDOpsDisable && g_keymode != IOMODE_MENU && gGamePLoc == PLOC_SPOKE)
		hotkeyMODE = HOTKEY_ORDERS;
}

void Cmd_HK_Drag(void)
{
	if (!gCMDOpsDisable && g_keymode != IOMODE_MENU && gGamePLoc == PLOC_SPOKE)
		hotkeyMODE = HOTKEY_DRAG;
}

void Cmd_HK_Sneak(void)
{
}

void Cmd_TogglePhaseClock(void)
{
	float previous;

	if (gMultiPlayer || gGamePLoc != PLOC_SPOKE || gCMDOpsDisable || g_keymode == IOMODE_MENU)
		return;
	previous = UserPhaseMult;
	if (UserPhaseClock != MAX_PHASECLOCK) {
		UserPhaseClock = MAX_PHASECLOCK;
		UserPhaseMult = 1000000.0f;
		strcpy(zStr, commandstr[0]);
		QueueCombatMsg(zStr, 1000, COLOR_WHITE);
	} else {
		UserPhaseClock = g_CFGPhaseClock;
		UserPhaseMult = (float)UserPhaseClock * UserPhaseClock;
		strcpy(zStr, commandstr[1]);
		QueueCombatMsg(zStr, 1000, COLOR_WHITE);
	}
	ModifyPhaseClock(previous);
}

void Cmd_Pass(void)
{
	if (gGamePLoc == PLOC_SPOKE && !gCMDOpsDisable && g_keymode != IOMODE_MENU)
		gPCPassFlag = 1;
}

void Cmd_DevStats(void)
{
}

void Cmd_MoveArrows(void)
{
	if (gGamePLoc == PLOC_SPOKE && !gCMDOpsDisable && g_keymode != IOMODE_MENU)
		gMoveArrowFlag ^= 1;
}

void Cmd_CameraToggle(void)
{
}

void Cmd_Pause(void)
{
	if (gGamePLoc == PLOC_SPOKE && !gCMDOpsDisable && g_keymode != IOMODE_MENU && !gMultiPlayer) {
		g_CardForceOverlay = 1;
		g_CardDupBackBuffer = 1;
		D6Warn(commandstr[2]);
		g_CardForceOverlay = 0;
		InitTimeThrottleClock(g_frameMS);
	}
}

void Cmd_NoViewDistIn(void)
{
	g_vd_in = 0;
}

void Cmd_ViewDistIn(void)
{
	g_vd_in = 1;
}

void Cmd_NoViewDistOut(void)
{
	g_vd_out = 0;
}

void Cmd_ViewDistOut(void)
{
	g_vd_out = 1;
}

void Cmd_Fly(void)
{
}

void Cmd_RemoteCyc(void)
{
}

void Cmd_RemoteOff(void)
{
}

void Cmd_Weather(void)
{
}

void Cmd_Debug(void)
{
}

void Cmd_Kill(void)
{
}

void Cmd_GenEnc(void)
{
}

void Cmd_MonFreeze(void)
{
}

void Cmd_Passive(void)
{
	if (gGamePLoc == PLOC_SPOKE && !gCMDOpsDisable && g_keymode != IOMODE_MENU)
		StopAllPCActions();
}

void Cmd_WizardEyeToggle(void)
{
	if (gGamePLoc == PLOC_SPOKE && !gCMDOpsDisable && g_keymode != IOMODE_MENU &&
	    gPCReadyMode[gPCaop] != ACTION_DISARM && gDialogYSizeIndex != DIALOGSIZE_TRAP) {
		if (gDialogYSizeIndex > 0)
			SetDialogWindow(DIALOGSIZE_SMALL);
		else
			SetDialogWindow(DIALOGSIZE_LARGE);
	}
}

void Cmd_ToggleY(void)
{
	g_mouse_Y_axis = g_mouse_Y_axis != MOUSEAXIS_MOVE;
	ClearMouseFilter();
}

void Cmd_ToggleX(void)
{
	g_mouse_X_axis = g_mouse_X_axis != MOUSEAXIS_MOVE;
	ClearMouseFilter();
}

void Cmd_SwingLeft(void)
{
	third_I_left = 1;
}

void Cmd_NoSwingLeft(void)
{
	third_I_left = 0;
}

void Cmd_SwingRight(void)
{
	third_I_right = 1;
}

void Cmd_NoSwingRight(void)
{
	third_I_right = 0;
}

void Cmd_SwingLock(void)
{
	g_third_lock = 1;
}

void Cmd_ToggleModelMipOff(void)
{
	g_modelmip_on = 0;
}

void Cmd_ToggleModelMipOn(void)
{
	g_modelmip_on = 1;
}

void Cmd_RunMove(void)
{
	player_run = 1;
}

void Cmd_NoRunMove(void)
{
	player_run = 0;
}

void Cmd_SafeModeOverride(void)
{
	gSafeModeOverride = 1;
}

void Cmd_NoSafeModeOverride(void)
{
	gSafeModeOverride = 0;
}

void Cmd_CamMove(void)
{
	Point delta;

	g_ncMouseFlag = 1;
	GetMouseDelta(&delta);
}

void Cmd_NoCamMove(void)
{
	g_ncMouseFlag = 0;
}

void Cmd_CamZoomIn(void)
{
	g_ncMouseZoomIn_Flag = 1;
}

void Cmd_NoCamZoomIn(void)
{
	g_ncMouseZoomIn_Flag = 0;
}

void Cmd_CamZoomOut(void)
{
	g_ncMouseZoomOut_Flag = 1;
}

void Cmd_NoCamZoomOut(void)
{
	g_ncMouseZoomOut_Flag = 0;
}

void Cmd_JHPTest0(void)
{
}

void Cmd_JHPTest1(void)
{
}

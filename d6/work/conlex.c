#include <string.h>
#include "cmd.h"
#include "conlex.h"

#define NUM_COMMANDS (57)
#define MAX_CMDTOKEN (48)

typedef struct {
	char name[32];
	void (*down)(void);
	void (*up)(void);
} CmdLex;

int g_numlex = NUM_COMMANDS;
CmdLex g_cmdlex[NUM_COMMANDS] = {
	{ "bind", Cmd_Bind, 0 },
	{ "unbind", Cmd_Unbind, 0 },
	{ "unbindall", Cmd_UnbindAll, 0 },
	{ "exec", Cmd_Exec, 0 },
	{ "+forward", Cmd_Forward, Cmd_NoForward },
	{ "+back", Cmd_Back, Cmd_NoBack },
	{ "+moveleft", Cmd_MoveLeft, Cmd_NoMoveLeft },
	{ "+moveright", Cmd_MoveRight, Cmd_NoMoveRight },
	{ "+jump", Cmd_Jump, Cmd_NoJump },
	{ "+lookup", Cmd_LookUp, Cmd_NoLookUp },
	{ "+lookdown", Cmd_LookDown, Cmd_NoLookDown },
	{ "+lookleft", Cmd_LookLeft, Cmd_NoLookLeft },
	{ "+lookright", Cmd_LookRight, Cmd_NoLookRight },
	{ "mouse_X_axis", Cmd_Mouse_X_Axis, 0 },
	{ "mouse_Y_axis", Cmd_Mouse_Y_Axis, 0 },
	{ "centerview", Cmd_CenterView, 0 },
	{ "hotkey_talk", Cmd_HK_Talk, 0 },
	{ "realtime_turnbase", Cmd_TogglePhaseClock, 0 },
	{ "cam_toggle", Cmd_CameraToggle, 0 },
	{ "pause", Cmd_Pause, 0 },
	{ "devstats", Cmd_DevStats, 0 },
	{ "viewres", Cmd_ViewRes, 0 },
	{ "pass", Cmd_Pass, 0 },
	{ "fly", Cmd_Fly, 0 },
	{ "remote_cyc", Cmd_RemoteCyc, 0 },
	{ "remote_off", Cmd_RemoteOff, 0 },
	{ "mon_passive", Cmd_Passive, 0 },
	{ "weather", Cmd_Weather, 0 },
	{ "debug", Cmd_Debug, 0 },
	{ "pc_kill", Cmd_Kill, 0 },
	{ "genenc", Cmd_GenEnc, 0 },
	{ "mon_freeze", Cmd_MonFreeze, 0 },
	{ "+viewdistin", Cmd_ViewDistIn, Cmd_NoViewDistIn },
	{ "+viewdistout", Cmd_ViewDistOut, Cmd_NoViewDistOut },
	{ "+X_axis_toggle", Cmd_ToggleX, Cmd_ToggleX },
	{ "+Y_axis_toggle", Cmd_ToggleY, Cmd_ToggleY },
	{ "movearrows_on", Cmd_MoveArrows, 0 },
	{ "+cam_swingleft", Cmd_SwingLeft, Cmd_NoSwingLeft },
	{ "+cam_swingright", Cmd_SwingRight, Cmd_NoSwingRight },
	{ "cam_swinglock", Cmd_SwingLock, 0 },
	{ "wizardeye", Cmd_WizardEyeToggle, 0 },
	{ "hotkey_fight", Cmd_HK_Fight, 0 },
	{ "hotkey_spell", Cmd_HK_Spell, 0 },
	{ "hotkey_use", Cmd_HK_Use, 0 },
	{ "hotkey_give", Cmd_HK_Give, 0 },
	{ "hotkey_drag", Cmd_HK_Drag, 0 },
	{ "hotkey_thief", Cmd_HK_Thief, 0 },
	{ "hotkey_sneak", Cmd_HK_Sneak, 0 },
	{ "hotkey_orders", Cmd_HK_Orders, 0 },
	{ "+d_modelmip", Cmd_ToggleModelMipOff, Cmd_ToggleModelMipOn },
	{ "+run", Cmd_RunMove, Cmd_NoRunMove },
	{ "+safemode_override", Cmd_SafeModeOverride, Cmd_NoSafeModeOverride },
	{ "+cam_move", Cmd_CamMove, Cmd_NoCamMove },
	{ "+cam_zoomin", Cmd_CamZoomIn, Cmd_NoCamZoomIn },
	{ "+cam_zoomout", Cmd_CamZoomOut, Cmd_NoCamZoomOut },
	{ "jhp0", Cmd_JHPTest0, 0 },
	{ "jhp1", Cmd_JHPTest1, 0 },
};

char Cmd_argv[MAX_CMDARGS][MAX_CMDARG];
int Cmd_argc;

static CmdLex *ConLex_Find(const char *s)
{
	CmdLex *lex;
	int i;

	for (i = 0; i < g_numlex; i++) {
		lex = &g_cmdlex[i];
		if (!strcmp(s, lex->name))
			return lex;
	}
	return NULL;
}

void ConLex_Process(const char *line, int release)
{
	char strBuff[1024], *token;
	const char *delim = " \t\"";
	CmdLex *lex;
	int i;

	strcpy(strBuff, line);
	token = strtok(strBuff, delim);
	if (!token)
		return;

	memset(Cmd_argv[0], 0, sizeof(Cmd_argv[0]));
	strcpy(Cmd_argv[0], token);
	Cmd_argc = 1;
	lex = ConLex_Find(Cmd_argv[0]);
	if (!lex)
		return;
	if (release && !lex->up)
		return;

	for (i = 1; i < MAX_CMDARGS; i++) {
		token = strtok(NULL, delim);
		if (!token)
			break;
		if (strlen(token) <= MAX_CMDTOKEN) {
			memset(Cmd_argv[i], 0, sizeof(Cmd_argv[i]));
			strcpy(Cmd_argv[i], token);
			Cmd_argc++;
		}
	}
	if (!release)
		lex->down();
	else
		lex->up();
}

int ConLex_GetString(const char *line, char *out)
{
	char strBuff[1024], *token;
	CmdLex *lex;

	strcpy(strBuff, line);
	token = strtok(strBuff, " \t\"");
	if (!token)
		return 0;

	memset(Cmd_argv[0], 0, sizeof(Cmd_argv[0]));
	strcpy(Cmd_argv[0], token);
	Cmd_argc = 1;
	lex = ConLex_Find(Cmd_argv[0]);
	if (!lex)
		return 0;

	strcpy(out, lex->name);
	return 1;
}

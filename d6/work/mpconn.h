#ifndef WW_MPCONN_H
#define WW_MPCONN_H

#include "netmsg.h"
#include "network.h"

#define MAX_SELECTIONS (16)
#define MAX_MRUENTRIES (5)
#define MAX_QUERYTEXT (64)

#define SCREENF_GAME (0x01)
#define SCREENF_HOSTGAME (0x02)
#define SCREENF_DONE (0x04)
#define SCREENF_INFOBUTTON (0x08)
#define SCREENF_GAMEINFO (0x10)

#define SCREEN_BACK (-1)
#define SCREEN_FAILED (0)
#define SCREEN_NEXT (1)
#define SCREEN_INFO (2)

#define SCREENFIELD_BACK (1)
#define SCREENFIELD_NEXT (2)
#define SCREENFIELD_TITLE (3)
#define SCREENFIELD_ITEMS (4)

#define NAVBUTT_NEXT (0)
#define NAVBUTT_BACK (1)
#define NUM_NAVBUTTS (2)

#define NAVBUTT_BACK_X (431)
#define NAVBUTT_NEXT_X (527)
#define NAVBUTT_Y (408)
#define NAVBUTT_WIDTH (83)
#define NAVBUTT_HEIGHT (18)

#define SCREEN_COLUMN_X (522)
#define SCREEN_COLUMN_WIDTH (180)
#define SCREEN_LIST_Y (86)
#define SCREEN_HELP_Y (233)
#define SCREEN_LINE_HEIGHT (14)

#define BUTTON_TIME (200)
#define CURSOR_TIME (200)
#define SESSION_TIME (300)

#define MPC_PROVIDER (0)
#define MPC_USERNAME (1)
#define MPC_HOSTJOIN (2)
#define MPC_ADDRESS (3)
#define MPC_PHONENUMBER (4)
#define MPC_CONNECT (5)
#define MPC_SESSIONS (6)
#define MPC_GAMEINFO (7)

#define PREGAME_DEATHMATCH (1)
#define PREGAME_PCGUARD (2)
#define PREGAME_PROTECTED (3)
#define PREGAME_SAFE (4)
#define PREGAME_VALEIA (5)
#define PREGAME_ISHADNHA (6)
#define PREGAME_BRIMLOCH (7)
#define PREGAME_START (8)
#define PREGAME_EXIT (9)
#define PREGAME_DIFFICULTY (10)
#define PREGAME_ENCOUNTERS (11)

#define PREGAMEDRAG_NONE (0)
#define PREGAMEDRAG_DIFFICULTY (1)
#define PREGAMEDRAG_ENCOUNTERS (2)

#define PREGAME_CANCELLED (7)

#define PREGAME_SLIDER_X0 (518)
#define PREGAME_SLIDER_X1 (637)
#define DIFFICULTY_Y0 (242)
#define DIFFICULTY_Y1 (269)
#define DIFFICULTY_EASY_X1 (558)
#define DIFFICULTY_NORMAL_X1 (600)
#define ENCOUNTERS_Y0 (281)
#define ENCOUNTERS_Y1 (307)
#define ENCOUNTERS_0_X1 (549)
#define ENCOUNTERS_1_X1 (577)
#define ENCOUNTERS_2_X1 (608)

typedef struct {
	u8 flags;
	int selected;
	char title[64];
	int count;
	char *labels[MAX_SELECTIONS];
	int helpCount;
	char *help[MAX_SELECTIONS];
	char *done;
} SelectionScreen;

typedef struct {
	u8 flags;
	char title[64];
	char input[MAX_QUERYTEXT];
	char *recent[MAX_MRUENTRIES];
	char *help;
	char *done;
} QueryScreen;

extern JoinInfo *gGameJoinInfo;
extern GameOptions g_gameOptions;

void MPC_DoWizard(void);

#endif

#include <winsock.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dpcon.h"
#include "gamestat.h"
#include "wbutton.h"
#include "bmp16.h"
#include "cardctrl.h"
#include "d6glob.h"
#include "d6iosys.h"
#include "d6string.h"
#include "d6win95.h"
#include "deep6.h"
#include "globals.h"
#include "menu.h"
#include "mousetim.h"
#include "msgreq.h"
#include "screen.h"
#include "winmain.h"
#include "mpconn.h"

JoinInfo *gGameJoinInfo = NULL;
char g_SaveNickName[8] = {0}, g_SavePassword[8] = {0};
GameOptions g_gameOptions;
char g_NickName[64], g_Password[16];
int g_iPwdEncrypted = 1;
int g_iLobbyNum = -1;
int g_iChannelLevel = 0;
Button *gNavButtons[NUM_NAVBUTTS] = {NULL, NULL};
int gWOLAPI = 0;
int g_iChatTreeLevel = 0;

void *g_pBuffer;

extern char gSessionName[][16];

extern GUID gGuid, gDPDriverGUID[];
extern char *gDPDriverDesc[];
extern int IsEqualGuid(LPCGUID, LPCGUID);

int DoGameInfoScreen(int index);
int DoSessionScreen(int *selection);
int GetLocalTCPIPAddress(char *out);
int GetTCPIPAddress(char *out);
int GetPhoneNumberString(char *out);
int GetModemString(char *out);
int GetComPortSettings(char *out);
void DrawTextCentered(const char *text, int x, int y, int font, int color);
SelectionScreen *CreateSelectionScreen(void);
void DestroySelectionScreen(SelectionScreen *screen);
u8 AddSelectionToScreen(SelectionScreen *screen, const char *text);
u8 AddHelpStringToScreen(SelectionScreen *screen, const char *text);
void SetSelectionTitle(SelectionScreen *screen, const char *text);
int DoSelectionScreen(SelectionScreen *screen, int *selection);
void DrawSelectionScreen(SelectionScreen *screen);
void SetSelectionDoneText(SelectionScreen *screen, const char *text);
QueryScreen *CreateQueryScreen(void);
void DestroyQueryScreen(QueryScreen *screen);
void SaveMRUEntries(QueryScreen *screen, const char *path);
void LoadMRUEntries(QueryScreen *screen, const char *path);
void SetQueryTitle(QueryScreen *screen, const char *text);
void SetQueryBoxText(QueryScreen *screen, const char *text);
void SetQueryHelpContext(QueryScreen *screen, const char *text);
int DoQueryScreen(QueryScreen *screen, char *text);
void DrawQueryScreen(QueryScreen *screen);
void SetQueryDoneText(QueryScreen *screen, const char *text);

void LoadNavButtons(void)
{
	gNavButtons[NAVBUTT_NEXT] = Button_Create("wolai/mpmain/nextup.bmp", "wolai/mpmain/nextdwn.bmp");
	gNavButtons[NAVBUTT_BACK] = Button_Create("wolai/mpmain/backup.bmp", "wolai/mpmain/backdwn.bmp");
}

int CheckForRegEntries(void)
{
	return 1;
}

void ReleaseNavButtons(void)
{
	Button_Destroy(gNavButtons[NAVBUTT_NEXT]);
	Button_Destroy(gNavButtons[NAVBUTT_BACK]);
}

void DrawButtons(void)
{
	Point pos;

	pos.x = NAVBUTT_BACK_X;
	pos.y = NAVBUTT_Y;
	Button_SetPosition(gNavButtons[NAVBUTT_BACK], pos);
	Button_Draw(gNavButtons[NAVBUTT_BACK]);
	pos.x = NAVBUTT_NEXT_X;
	pos.y = NAVBUTT_Y;
	Button_SetPosition(gNavButtons[NAVBUTT_NEXT], pos);
	Button_Draw(gNavButtons[NAVBUTT_NEXT]);
}

void ButtonClick(int back)
{
	Point pos;

	if (back) {
		pos.x = NAVBUTT_BACK_X;
		pos.y = NAVBUTT_Y;
		Button_SetState(gNavButtons[NAVBUTT_BACK], BUTTON_DOWN);
		Button_SetPosition(gNavButtons[NAVBUTT_BACK], pos);
		Button_Draw(gNavButtons[NAVBUTT_BACK]);
		Screen_Update();
		Sleep(BUTTON_TIME);
		Button_SetState(gNavButtons[NAVBUTT_BACK], BUTTON_UP);
		Button_Draw(gNavButtons[NAVBUTT_BACK]);
	} else {
		pos.x = NAVBUTT_NEXT_X;
		pos.y = NAVBUTT_Y;
		Button_SetState(gNavButtons[NAVBUTT_NEXT], BUTTON_DOWN);
		Button_SetPosition(gNavButtons[NAVBUTT_NEXT], pos);
		Button_Draw(gNavButtons[NAVBUTT_NEXT]);
		Screen_Update();
		Sleep(BUTTON_TIME);
		Button_SetState(gNavButtons[NAVBUTT_NEXT], BUTTON_UP);
		Button_Draw(gNavButtons[NAVBUTT_NEXT]);
	}
	Screen_Update();
}

int MPC_AnyReady(void)
{
	int i;

	for (i = 0; i < MAX_PLAYERS; i++)
		if (gPlayerIds[i] && g_gameOptions.playerReady[i])
			return 1;
	return 0;
}

int DoGameCreation_NoWOL(void)
{
	ChatWindow *chat;
	u32 players[MAX_PLAYERS];
	GameOptions saved;
	u8 done = 0;
	int all, towns[3], dirty = 1;
	Button *mode[4], *exitButton;
	TextBox *entry;
	Bmp16 *background, *slider;
	Point pos;
	Size size;
	Button *town[3], *start;
	u8 key;
	int state, i, result = 0, drag = PREGAMEDRAG_NONE;

	memset(towns, 1, sizeof(towns));
	entry = TextBox_Create(256);
	pos.x = 14;
	pos.y = 435;
	TextBox_SetPosition(entry, pos);
	size.width = 389;
	size.height = 18;
	TextBox_SetSize(entry, size);
	size.width = 46;
	size.height = 20;
	chat = ChatWindow_Create(size, NULL);
	pos.x = 16;
	pos.y = 83;
	ChatWindow_SetPosition(chat, pos);
	memset(&g_gameOptions, 0, sizeof(g_gameOptions));
	g_gameOptions.startTown = STARTTOWN_VALEIA;
	g_gameOptions.encounterFrequency = 1;
	g_gameOptions.monsterDifficulty = DIFFICULTY_NORMAL;
	g_gameOptions.playerKills = SAFEMODE_PCGUARD;
	memcpy(&saved, &g_gameOptions, sizeof(saved));
	background = Bmp16_LoadFromBMP("wolai/pregame/pregame.bmp");
	slider = Bmp16_LoadFromBMP("wolai/pregame/skull slider.bmp");
	exitButton = Button_Create("wolai/pregame/exit up.bmp", "wolai/pregame/exit down.bmp");
	mode[0] = Button_Create("wolai/pregame/check-off.bmp", "wolai/pregame/check-on.bmp");
	mode[1] = Button_Create("wolai/pregame/check-off.bmp", "wolai/pregame/check-on.bmp");
	mode[2] = Button_Create("wolai/pregame/check-off.bmp", "wolai/pregame/check-on.bmp");
	mode[3] = Button_Create("wolai/pregame/check-off.bmp", "wolai/pregame/check-on.bmp");
	if (towns[0])
		town[0] = Button_Mask_Create("ictown0u.bmp", "ictown0d.bmp", BMP_COLORKEY);
	else
		town[0] = NULL;
	if (towns[1])
		town[1] = Button_Mask_Create("ictown1u.bmp", "ictown1d.bmp", BMP_COLORKEY);
	else
		town[1] = NULL;
	if (towns[2])
		town[2] = Button_Mask_Create("ictown2u.bmp", "ictown2d.bmp", BMP_COLORKEY);
	else
		town[2] = NULL;
	start = Button_Create("wolai/pregame/start up.bmp", "wolai/pregame/start down.bmp");
	ClearKeyStates();
	MyKBClear(1);
	if (!gController) {
		NetMsg_REQALLGAMEOPTS();
		gLocalAckno = ACKNO_WAIT;
		WaitForNetAcknoTimeout(10000);
	}
	while (!done) {
		if (g_CardFlag)
			Card_InitScene();
		if (memcmp(&g_gameOptions, &saved, sizeof(saved)) ||
		    memcmp(players, gPlayerIds, sizeof(players))) {
			if (g_gameOptions.playerKills == SAFEMODE_DEATHMATCH) {
				Button_SetState(mode[0], BUTTON_DOWN);
				Button_SetState(mode[1], BUTTON_UP);
				Button_SetState(mode[2], BUTTON_UP);
				Button_SetState(mode[3], BUTTON_UP);
			} else if (g_gameOptions.playerKills == SAFEMODE_PCGUARD) {
				Button_SetState(mode[0], BUTTON_UP);
				Button_SetState(mode[1], BUTTON_DOWN);
				Button_SetState(mode[2], BUTTON_UP);
				Button_SetState(mode[3], BUTTON_UP);
			} else if (g_gameOptions.playerKills == SAFEMODE_PROTECTED) {
				Button_SetState(mode[0], BUTTON_UP);
				Button_SetState(mode[1], BUTTON_UP);
				Button_SetState(mode[2], BUTTON_DOWN);
				Button_SetState(mode[3], BUTTON_UP);
			} else if (g_gameOptions.playerKills == SAFEMODE_SAFE) {
				Button_SetState(mode[0], BUTTON_UP);
				Button_SetState(mode[1], BUTTON_UP);
				Button_SetState(mode[2], BUTTON_UP);
				Button_SetState(mode[3], BUTTON_DOWN);
			}
			if (g_gameOptions.startTown == STARTTOWN_VALEIA) {
				Button_SetState(town[0], BUTTON_DOWN);
				Button_SetState(town[1], BUTTON_UP);
				Button_SetState(town[2], BUTTON_UP);
			} else if (g_gameOptions.startTown == STARTTOWN_ISHADNHA) {
				Button_SetState(town[0], BUTTON_UP);
				Button_SetState(town[1], BUTTON_DOWN);
				Button_SetState(town[2], BUTTON_UP);
			} else if (g_gameOptions.startTown == STARTTOWN_BRIMLOCH) {
				Button_SetState(town[0], BUTTON_UP);
				Button_SetState(town[1], BUTTON_UP);
				Button_SetState(town[2], BUTTON_DOWN);
			}
			dirty = 1;
			if (strlen(g_gameOptions.pregameMessage)) {
				ChatWindow_AddLine(chat, g_gameOptions.pregameMessage);
				strcpy(g_gameOptions.pregameMessage, "");
			}
			memcpy(&saved, &g_gameOptions, sizeof(saved));
			memcpy(players, gPlayerIds, sizeof(players));
		}
		if (dirty) {
			nMouseFields = 0;
			pos.x = 0;
			pos.y = 0;
			D6_Bitmap_Draw16(background, gCanvas, pos);
			pos.x = 447;
			pos.y = 30;
			for (i = 0; i < MAX_PLAYERS; i++) {
				if (gPlayerIds[i]) {
					if (g_gameOptions.playerReady[i])
						Text_FGSTR(6, dpconstr[49], pos.x, pos.y, 0);
					Text_FGSTR(6, gPlayerName[i], 501, pos.y, 0);
					pos.y += 22;
				}
			}
			pos.x = 443;
			pos.y = 343;
			Button_SetPosition(mode[0], pos);
			Button_Draw(mode[0]);
			SetMField(pos.x, pos.y, 461, pos.y + 18);
			pos.x = 443;
			pos.y = 365;
			Button_SetPosition(mode[1], pos);
			Button_Draw(mode[1]);
			SetMField(pos.x, pos.y, 461, pos.y + 18);
			pos.x = 443;
			pos.y = 387;
			Button_SetPosition(mode[2], pos);
			Button_Draw(mode[2]);
			SetMField(pos.x, pos.y, 461, pos.y + 18);
			pos.x = 443;
			pos.y = 409;
			Button_SetPosition(mode[3], pos);
			Button_Draw(mode[3]);
			SetMField(pos.x, pos.y, 461, pos.y + 18);
			Text_FGSTR(6, dpconstr[50], 477, 345, 0);
			Text_FGSTR(6, dpconstr[51], 477, 366, 0);
			Text_FGSTR(6, dpconstr[52], 477, 387, 0);
			Text_FGSTR(6, dpconstr[53], 477, 408, 0);
			pos.x = 448;
			pos.y = 169;
			Button_SetPosition(town[0], pos);
			Button_XDraw(town[0]);
			SetMField(pos.x, pos.y, pos.x + 40, pos.y + 40);
			pos.x = 514;
			pos.y = 169;
			Button_SetPosition(town[1], pos);
			Button_XDraw(town[1]);
			SetMField(pos.x, pos.y, pos.x + 40, pos.y + 40);
			pos.x = 580;
			pos.y = 169;
			Button_SetPosition(town[2], pos);
			Button_XDraw(town[2]);
			SetMField(pos.x, pos.y, pos.x + 40, pos.y + 40);
			pos.x = 541;
			pos.y = 440;
			Button_SetPosition(start, pos);
			Button_Draw(start);
			SetMField(pos.x, pos.y, 629, 462);
			pos.x = 441;
			pos.y = 440;
			Button_SetPosition(exitButton, pos);
			Button_Draw(exitButton);
			SetMField(pos.x, pos.y, 529, 462);
			if (g_gameOptions.monsterDifficulty == DIFFICULTY_EASY) {
				pos.x = 523;
				pos.y = 245;
			} else if (g_gameOptions.monsterDifficulty == DIFFICULTY_NORMAL) {
				pos.x = 568;
				pos.y = 245;
			} else if (g_gameOptions.monsterDifficulty == DIFFICULTY_HARD) {
				pos.x = 613;
				pos.y = 245;
			}
			D6_Bitmap_XDraw16(slider, gCanvas, pos);
			SetMField(PREGAME_SLIDER_X0, DIFFICULTY_Y0, PREGAME_SLIDER_X1, DIFFICULTY_Y1);
			if (g_gameOptions.encounterFrequency == 0) {
				pos.x = 523;
				pos.y = 283;
			} else if (g_gameOptions.encounterFrequency == 1) {
				pos.x = 553;
				pos.y = 283;
			} else if (g_gameOptions.encounterFrequency == 2) {
				pos.x = 583;
				pos.y = 283;
			} else if (g_gameOptions.encounterFrequency == 3) {
				pos.x = 613;
				pos.y = 283;
			}
			D6_Bitmap_XDraw16(slider, gCanvas, pos);
			SetMField(PREGAME_SLIDER_X0, ENCOUNTERS_Y0, PREGAME_SLIDER_X1, ENCOUNTERS_Y1);
			TextBox_Draw(entry);
			ChatWindow_Draw(chat);
			Screen_Update();
			dirty = 0;
		}
		if (MyKBHit()) {
			key = MyKBGet();
			switch (key) {
			case VK_RETURN:
				sprintf(zStr, "%s> %s", g_NickName, entry->buffer);
				ChatWindow_AddLine(chat, zStr);
				dirty = 1;
				if (gMultiPlayer)
					NetMsg_PREGAMEMSG(entry->buffer);
				TextBox_Clear(entry);
				break;
			case VK_BACK:
				TextBox_Backspace(entry);
				dirty = 1;
				break;
			case VK_CLEAR:
				dirty = 1;
				break;
			case VK_ESCAPE:
				dirty = 1;
				break;
			default:
				if (Font_StrWidth(6, entry->buffer) < 389) {
					TextBox_AddChar(entry, key);
					dirty = 1;
				}
			}
		}
		switch (ProcessMouseIO(IOMODE_MENU)) {
		case PREGAME_DEATHMATCH:
			if (gController) {
				if (MPC_AnyReady()) {
					D6Warn(dpconstr[55]);
					break;
				}
				if (!Button_GetState(mode[0])) {
					if (gMultiPlayer)
						NetMsg_PKILLS(SAFEMODE_DEATHMATCH);
					g_gameOptions.playerKills = SAFEMODE_DEATHMATCH;
				}
			} else {
				D6Warn(dpconstr[56]);
			}
			dirty = 1;
			break;
		case PREGAME_PCGUARD:
			if (gController) {
				if (MPC_AnyReady()) {
					D6Warn(dpconstr[55]);
					break;
				}
				if (!Button_GetState(mode[1])) {
					if (gMultiPlayer)
						NetMsg_PKILLS(SAFEMODE_PCGUARD);
					g_gameOptions.playerKills = SAFEMODE_PCGUARD;
				}
			} else {
				D6Warn(dpconstr[56]);
			}
			dirty = 1;
			break;
		case PREGAME_PROTECTED:
			if (gController) {
				if (MPC_AnyReady()) {
					D6Warn(dpconstr[55]);
					break;
				}
				if (!Button_GetState(mode[2])) {
					if (gMultiPlayer)
						NetMsg_PKILLS(SAFEMODE_PROTECTED);
					g_gameOptions.playerKills = SAFEMODE_PROTECTED;
				}
			} else {
				D6Warn(dpconstr[56]);
			}
			dirty = 1;
			break;
		case PREGAME_SAFE:
			if (gController) {
				if (MPC_AnyReady()) {
					D6Warn(dpconstr[55]);
					break;
				}
				if (!Button_GetState(mode[3])) {
					if (gMultiPlayer)
						NetMsg_PKILLS(SAFEMODE_SAFE);
					g_gameOptions.playerKills = SAFEMODE_SAFE;
				}
			} else {
				D6Warn(dpconstr[56]);
			}
			dirty = 1;
			break;
		case PREGAME_VALEIA:
			if (gController) {
				if (MPC_AnyReady()) {
					D6Warn(dpconstr[55]);
					break;
				}
				if (gMultiPlayer)
					NetMsg_STARTTOWN(STARTTOWN_VALEIA);
				g_gameOptions.startTown = STARTTOWN_VALEIA;
			} else {
				D6Warn(dpconstr[56]);
			}
			dirty = 1;
			break;
		case PREGAME_ISHADNHA:
			if (gController) {
				if (MPC_AnyReady()) {
					D6Warn(dpconstr[55]);
					break;
				}
				if (gMultiPlayer)
					NetMsg_STARTTOWN(STARTTOWN_ISHADNHA);
				g_gameOptions.startTown = STARTTOWN_ISHADNHA;
			} else {
				D6Warn(dpconstr[56]);
			}
			dirty = 1;
			break;
		case PREGAME_BRIMLOCH:
			if (gController) {
				if (MPC_AnyReady()) {
					D6Warn(dpconstr[55]);
					break;
				}
				if (gMultiPlayer)
					NetMsg_STARTTOWN(STARTTOWN_BRIMLOCH);
				g_gameOptions.startTown = STARTTOWN_BRIMLOCH;
			} else {
				D6Warn(dpconstr[56]);
			}
			dirty = 1;
			break;
		case PREGAME_START:
			if (gController) {
				g_gameOptions.playerReady[0] = 1;
				for (i = 0; i < 5; i++)
					;
				Button_SetState(start, BUTTON_DOWN);
				Button_Draw(start);
				Screen_Update();
				Sleep(BUTTON_TIME);
				Button_SetState(start, BUTTON_UP);
				Button_Draw(start);
				Screen_Update();
				NetMsg_ALLPLAYERSREADY(g_gameOptions.playerReady);
				done = dirty = 1;
			} else {
				state = Button_GetState(start);
				if (gMultiPlayer)
					NetMsg_PLAYERREADY(!state);
				gLocalAckno = ACKNO_WAIT;
				WaitForNetAcknoTimeout(5000);
				if (gLocalAckno == ACKNO_OK) {
					g_gameOptions.playerReady[PlayerIndex(gLocalPlayer)] = !state;
					Button_SetState(start, !state);
				}
				dirty = 1;
			}
			break;
		case PREGAME_EXIT:
			Button_SetState(exitButton, BUTTON_DOWN);
			Button_Draw(exitButton);
			Screen_Update();
			Sleep(BUTTON_TIME);
			Button_SetState(exitButton, BUTTON_UP);
			Button_Draw(exitButton);
			Screen_Update();
			dirty = done = 1;
			if (gController) {
				memset(g_gameOptions.playerReady, 0, sizeof(g_gameOptions.playerReady));
				NetMsg_LEAVEPREGAME();
				do {
					all = 1;
					for (i = 1; i < MAX_PLAYERS; i++)
						if (gPlayerIds[i] && !g_gameOptions.playerReady[i])
							all = 0;
					if (g_CardFlag)
						Card_InitScene();
					CheckW95Msg();
					if (g_CardFlag)
						Card_CompleteScene(SCENE_NOVIEW);
				} while (!all);
			}
			result = PREGAME_CANCELLED;
			break;
		case PREGAME_DIFFICULTY:
			if (gController) {
				if (MPC_AnyReady()) {
					D6Warn(dpconstr[55]);
					break;
				}
				drag = PREGAMEDRAG_DIFFICULTY;
				if (gMousepos.x <= DIFFICULTY_EASY_X1)
					g_gameOptions.monsterDifficulty = DIFFICULTY_EASY;
				else if (gMousepos.x > DIFFICULTY_NORMAL_X1)
					g_gameOptions.monsterDifficulty = DIFFICULTY_HARD;
				else
					g_gameOptions.monsterDifficulty = DIFFICULTY_NORMAL;
				if (gMultiPlayer)
					NetMsg_MONSTERDIFF(g_gameOptions.monsterDifficulty);
			} else {
				D6Warn(dpconstr[56]);
			}
			break;
		case PREGAME_ENCOUNTERS:
			if (gController) {
				if (MPC_AnyReady()) {
					D6Warn(dpconstr[55]);
					break;
				}
				drag = PREGAMEDRAG_ENCOUNTERS;
				if (gMousepos.x <= ENCOUNTERS_0_X1)
					g_gameOptions.encounterFrequency = 0;
				else if (gMousepos.x > ENCOUNTERS_0_X1 && gMousepos.x <= ENCOUNTERS_1_X1)
					g_gameOptions.encounterFrequency = 1;
				else if (gMousepos.x > ENCOUNTERS_1_X1 && gMousepos.x <= ENCOUNTERS_2_X1)
					g_gameOptions.encounterFrequency = 2;
				else if (gMousepos.x > ENCOUNTERS_2_X1)
					g_gameOptions.encounterFrequency = 3;
				if (gMultiPlayer)
					NetMsg_ENCFREQ(g_gameOptions.encounterFrequency);
			} else {
				D6Warn(dpconstr[56]);
			}
			break;
		}
		if (g_DImouseButtons[0]) {
			switch (drag) {
			case PREGAMEDRAG_DIFFICULTY:
				if (gMousepos.y < DIFFICULTY_Y0 || gMousepos.y > DIFFICULTY_Y1)
					drag = PREGAMEDRAG_NONE;
				if (gMousepos.x <= DIFFICULTY_EASY_X1)
					g_gameOptions.monsterDifficulty = DIFFICULTY_EASY;
				else if (gMousepos.x > DIFFICULTY_NORMAL_X1)
					g_gameOptions.monsterDifficulty = DIFFICULTY_HARD;
				else
					g_gameOptions.monsterDifficulty = DIFFICULTY_NORMAL;
				if (g_gameOptions.monsterDifficulty != saved.monsterDifficulty)
					NetMsg_MONSTERDIFF(g_gameOptions.monsterDifficulty);
				break;
			case PREGAMEDRAG_ENCOUNTERS:
				if (gMousepos.y < ENCOUNTERS_Y0 || gMousepos.y > PREGAME_SLIDER_X1)
					drag = PREGAMEDRAG_NONE;
				if (gMousepos.x <= ENCOUNTERS_0_X1)
					g_gameOptions.encounterFrequency = 0;
				else if (gMousepos.x > ENCOUNTERS_0_X1 && gMousepos.x <= ENCOUNTERS_1_X1)
					g_gameOptions.encounterFrequency = 1;
				else if (gMousepos.x > ENCOUNTERS_1_X1 && gMousepos.x <= ENCOUNTERS_2_X1)
					g_gameOptions.encounterFrequency = 2;
				else if (gMousepos.x > ENCOUNTERS_2_X1)
					g_gameOptions.encounterFrequency = 3;
				if (g_gameOptions.encounterFrequency != saved.encounterFrequency)
					NetMsg_ENCFREQ(g_gameOptions.encounterFrequency);
				break;
			}
		} else {
			drag = PREGAMEDRAG_NONE;
		}
		if (g_gameOptions.playerReady[0] && !gController) {
			dirty = done = 1;
			result = 0;
		}
		CheckW95Msg();
		if (!gController && (g_gameOptions.leavePregame || !gPlayerIds[0])) {
			D6Warn(dpconstr[58]);
			done = dirty = 1;
			result = PREGAME_CANCELLED;
		}
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	Button_Destroy(mode[0]);
	Button_Destroy(mode[1]);
	Button_Destroy(mode[2]);
	Button_Destroy(mode[3]);
	Button_Destroy(town[0]);
	Button_Destroy(town[1]);
	Button_Destroy(town[2]);
	Button_Destroy(start);
	Button_Destroy(exitButton);
	Bitmap_Free(slider);
	Bitmap_Free(background);
	TextBox_Destroy(entry);
	ChatWindow_Destroy(chat);
	MyKBClear(0);
	ClearKeyStates();
	switch (g_gameOptions.playerKills) {
	case SAFEMODE_DEATHMATCH: gSafeMode = SAFEMODE_DEATHMATCH; break;
	case SAFEMODE_PCGUARD: gSafeMode = SAFEMODE_PCGUARD; break;
	case SAFEMODE_PROTECTED: gSafeMode = SAFEMODE_PROTECTED; break;
	case SAFEMODE_SAFE: gSafeMode = SAFEMODE_SAFE; break;
	default: gSafeMode = SAFEMODE_PCGUARD; break;
	}
	switch (g_gameOptions.startTown) {
	case STARTTOWN_VALEIA: gTownNumber = TOWN_VALEIA; break;
	case STARTTOWN_ISHADNHA: gTownNumber = TOWN_ISHADNHA; break;
	case STARTTOWN_BRIMLOCH: gTownNumber = TOWN_BRIMLOCH; break;
	default: gTownNumber = TOWN_VALEIA; break;
	}
	switch (g_gameOptions.encounterFrequency) {
	case 0:
		break;
	case 1:
		break;
	case 2:
		break;
	case 3:
		break;
	}
	return result;
}

void MPC_DoWizard(void)
{
	QueryScreen *query;
	int admitted = 0, choice = -1, finished = 0;
	int result, i;
	char text[128], provider[32], phone[32];
	SelectionScreen *menu;
	u8 stage;

	LoadNavButtons();
	stage = MPC_PROVIDER;
	if (gMenuBack) {
		free(gMenuBack);
		gMenuBack = NULL;
	}
	strcpy(provider, "");
	strcpy(phone, "");
	while (!finished) {
		switch (stage) {
		case MPC_PROVIDER:
			strcpy(text, "");
			Network_GetGUIDS();
			menu = CreateSelectionScreen();
			SetSelectionTitle(menu, dpconstr[16]);
			for (i = 0; i < gDPDriverCount; i++) {
				AddSelectionToScreen(menu, gDPDriverDesc[i]);
				if (IsEqualGuid(&gDPDriverGUID[i], &DPSPGUID_TCPIP))
					AddHelpStringToScreen(menu, dpconstr[20]);
				else if (IsEqualGuid(&gDPDriverGUID[i], &DPSPGUID_MODEM))
					AddHelpStringToScreen(menu, dpconstr[21]);
				else if (!IsEqualGuid(&gDPDriverGUID[i], &DPSPGUID_IPX) &&
				         IsEqualGuid(&gDPDriverGUID[i], &DPSPGUID_SERIAL))
					AddHelpStringToScreen(menu, dpconstr[22]);
				else
					AddHelpStringToScreen(menu, " ");
			}
			result = DoSelectionScreen(menu, &choice);
			if (result == SCREEN_NEXT) {
				Network_SetGUIDS(choice);
				stage = MPC_USERNAME;
			} else if (result == SCREEN_BACK) {
				gGameState = GS_MAIN;
				admitted = 0;
				finished = 1;
			} else if (!result) {
				gGameState = GS_MAIN;
				admitted = 0;
				finished = 1;
			}
			DestroySelectionScreen(menu);
			break;
		case MPC_USERNAME:
			query = CreateQueryScreen();
			SetQueryTitle(query, dpconstr[17]);
			LoadMRUEntries(query, "MRUName.dat");
			SetQueryHelpContext(query, dpconstr[81]);
			result = DoQueryScreen(query, text);
			if (result == SCREEN_NEXT) {
				strcpy(gLocalName, text);
				SaveMRUEntries(query, "MRUName.dat");
				stage = MPC_HOSTJOIN;
			} else if (result == SCREEN_BACK) {
				stage = MPC_PROVIDER;
			} else if (!result) {
				gGameState = GS_MAIN;
				admitted = 0;
				finished = 1;
			}
			DestroyQueryScreen(query);
			break;
		case MPC_HOSTJOIN:
			menu = CreateSelectionScreen();
			SetSelectionTitle(menu, dpconstr[18]);
			AddSelectionToScreen(menu, dpconstr[82]);
			AddHelpStringToScreen(menu, dpconstr[83]);
			AddSelectionToScreen(menu, dpconstr[84]);
			AddHelpStringToScreen(menu, dpconstr[85]);
			SetSelectionDoneText(menu, dpconstr[86]);
			result = DoSelectionScreen(menu, &choice);
			DestroySelectionScreen(menu);
			if (result == SCREEN_BACK) {
				stage = MPC_USERNAME;
			} else if (result == SCREEN_FAILED) {
				gGameState = GS_MAIN;
				admitted = 0;
				finished = 1;
			} else if (result == SCREEN_NEXT) {
				if (!choice) {
					gClient = 0;
					controllerIDidx = 0;
					gServer = 1;
					gController = 1;
					gMultiPlayer = 1;
				} else {
					gClient = 1;
					gServer = 0;
					gController = 0;
					gMultiPlayer = 1;
				}
				stage = MPC_ADDRESS;
			}
			break;
		case MPC_ADDRESS:
			if (IsEqualGuid(&gGuid, &DPSPGUID_TCPIP)) {
				if (!gController)
					result = GetTCPIPAddress(provider);
				else
					result = SCREEN_NEXT;
				if (!result) {
					D6Warn(dpconstr[87]);
					ReleaseNavButtons();
					gGameState = GS_MAIN;
					admitted = 0;
					finished = 1;
				} else if (result == SCREEN_BACK) {
					stage = MPC_HOSTJOIN;
				} else if (result == SCREEN_NEXT) {
					stage = MPC_CONNECT;
				}
			} else if (IsEqualGuid(&gGuid, &DPSPGUID_MODEM)) {
				result = GetModemString(provider);
				if (!result) {
					D6Warn(dpconstr[88]);
					ReleaseNavButtons();
					gGameState = GS_MAIN;
					admitted = 0;
					finished = 1;
				} else if (result == SCREEN_BACK) {
					stage = MPC_HOSTJOIN;
				} else if (result == SCREEN_NEXT) {
					if (!gController)
						stage = MPC_PHONENUMBER;
					else
						stage = MPC_CONNECT;
				}
			} else if (IsEqualGuid(&gGuid, &DPSPGUID_IPX)) {
				stage = MPC_CONNECT;
			} else if (IsEqualGuid(&gGuid, &DPSPGUID_SERIAL)) {
				result = GetComPortSettings(provider);
				if (!result) {
					D6Warn(dpconstr[89]);
					ReleaseNavButtons();
					gGameState = GS_MAIN;
					admitted = 0;
					finished = 1;
				} else if (result == SCREEN_BACK) {
					stage = MPC_HOSTJOIN;
				} else if (result == SCREEN_NEXT) {
					stage = MPC_CONNECT;
				}
			}
			break;
		case MPC_PHONENUMBER:
			if (IsEqualGuid(&gGuid, &DPSPGUID_MODEM)) {
				result = GetPhoneNumberString(phone);
				if (!result) {
					D6Warn(dpconstr[90]);
					gGameState = GS_MAIN;
					admitted = 0;
					finished = 1;
				} else if (result == SCREEN_NEXT) {
					stage = MPC_CONNECT;
				} else if (result == SCREEN_BACK) {
					if (g_iModemStringCount > 1)
						stage = MPC_ADDRESS;
					else
						stage = MPC_HOSTJOIN;
				}
			} else {
				stage = MPC_ADDRESS;
			}
			break;
		case MPC_CONNECT:
			if (!DPInitConnection(provider, phone)) {
				D6Warn(dpconstr[91]);
				gGameState = GS_MAIN;
				admitted = 0;
				finished = 1;
				break;
			}
			if (!gController) {
				stage = MPC_SESSIONS;
				break;
			}
			query = CreateQueryScreen();
			if (IsEqualGuid(&gGuid, &DPSPGUID_TCPIP)) {
				GetLocalTCPIPAddress(provider);
				sprintf(text, dpconstr[23], provider);
			} else {
				strcpy(text, dpconstr[24]);
			}
			SetQueryHelpContext(query, text);
			SetQueryTitle(query, dpconstr[92]);
			sprintf(text, dpconstr[93], gLocalName);
			SetQueryBoxText(query, text);
			strcpy(text, "");
			query->flags |= SCREENF_GAME;
			LoadMRUEntries(query, "MRUGame.dat");
			result = DoQueryScreen(query, text);
			if (!result) {
				D6Warn(dpconstr[94]);
				gGameState = GS_MAIN;
				admitted = 0;
				finished = 1;
			} else if (result == SCREEN_NEXT) {
				SaveMRUEntries(query, "MRUGame.dat");
				if (!Network_InitServer(text)) {
					D6Warn(dpconstr[95]);
					gGameState = GS_MAIN;
					admitted = 0;
					finished = 1;
				} else {
					admitted = 1;
					gGameState = GS_TOWN;
					finished = 1;
				}
			} else if (result == SCREEN_BACK) {
				stage = MPC_HOSTJOIN;
				admitted = 0;
			}
			DestroyQueryScreen(query);
			break;
		case MPC_SESSIONS:
			result = DoSessionScreen(&choice);
			if (!result) {
				D6Warn(dpconstr[97]);
				gGameState = GS_MAIN;
				admitted = 0;
				finished = 1;
			} else if (result == SCREEN_BACK) {
				if (IsEqualGuid(&gGuid, &DPSPGUID_MODEM) && !gController)
					stage = MPC_PHONENUMBER;
				else if (IsEqualGuid(&gGuid, &DPSPGUID_SERIAL))
					stage = MPC_ADDRESS;
				else if (IsEqualGuid(&gGuid, &DPSPGUID_TCPIP) && !gController)
					stage = MPC_ADDRESS;
				else if (IsEqualGuid(&gGuid, &DPSPGUID_MODEM) && g_iModemStringCount > 1)
					stage = MPC_ADDRESS;
				else
					stage = MPC_HOSTJOIN;
			} else if (result == SCREEN_NEXT) {
				gLocalAckno = ACKNO_WAIT;
				if (Network_InitClient(choice)) {
					WaitForNetAckno();
					if (gLocalAckno == ACKNO_OK) {
						gGameState = GS_TOWN;
						admitted = 1;
						finished = 1;
					}
				} else {
					D6Warn(dpconstr[98]);
					gGameState = GS_MAIN;
					admitted = 0;
					finished = 1;
				}
			} else if (result == SCREEN_INFO) {
				stage = MPC_GAMEINFO;
			}
			break;
		case MPC_GAMEINFO:
			result = DoGameInfoScreen(choice);
			if (!result) {
				D6Warn(dpconstr[99]);
				gGameState = GS_MAIN;
				admitted = 0;
				finished = 1;
			} else if (result == SCREEN_NEXT) {
				gLocalAckno = ACKNO_WAIT;
				if (Network_InitClient(choice)) {
					WaitForNetAckno();
					if (gLocalAckno == ACKNO_OK) {
						gGameState = GS_TOWN;
						admitted = 1;
						finished = 1;
					}
				} else {
					D6Warn(dpconstr[100]);
					gGameState = GS_MAIN;
					admitted = 0;
					finished = 1;
				}
			} else if (result == SCREEN_BACK) {
				stage = MPC_SESSIONS;
			}
			break;
		}
	}
	if (gMenuBack)
		free(gMenuBack);
	gMenuBack = Bmp16_LoadFromBMP("logo.bmp");
	ReleaseNavButtons();
	if (admitted) {
		if (DoGameCreation_NoWOL() == PREGAME_CANCELLED)
			gGameState = GS_MAIN;
	} else {
		gWOLAPI = 0;
	}
}

void BuildGameInfoScreen(SelectionScreen *screen)
{
	char (*name)[MAX_PLAYERNAME];
	int i, x, y, player;

	DrawSelectionScreen(screen);
	y = 100;
	for (i = 0; i < gGameJoinInfo->playerCount; i++, y += 16)
		DrawTextCentered(gGameJoinInfo->names[i], SCREEN_COLUMN_X, y, 6, COLOR_YELLOW);
	x = 100;
	y = 164;
	for (i = 0; i < gGameJoinInfo->partyCount; i++, x += 100) {
		DrawTextCentered(gGameJoinInfo->party[i].name, x, y, 6, COLOR_YELLOW);
		y += 16;
		sprintf(zStr, dpconstr[101], gGameJoinInfo->party[i].level);
		DrawTextCentered(zStr, x, y, 6, COLOR_YELLOW);
		y += 16;
		sprintf(zStr, "%s", clanstr[gGameJoinInfo->party[i].clan]);
		DrawTextCentered(zStr, x, y, 6, COLOR_YELLOW);
		y += 16;
		sprintf(zStr, "%s", rolestr[gGameJoinInfo->party[i].role]);
		DrawTextCentered(zStr, x, y, 6, COLOR_YELLOW);
		y += 16;
		sprintf(zStr, "%s", gendstr[gGameJoinInfo->party[i].gender]);
		DrawTextCentered(zStr, x, y, 6, COLOR_YELLOW);
		y += 16;
		player = gGameJoinInfo->party[i].player;
		name = gGameJoinInfo->names;
		name += player;
		sprintf(zStr, dpconstr[102], *name);
		DrawTextCentered(zStr, x, y, 6, COLOR_YELLOW);
		y = 164;
	}
	Screen_Update();
}

int DoGameInfoScreen(int index)
{
	SelectionScreen *screen;
	int done, result, mouse;

	Network_InitQuerySession(index);
	result = done = 0;
	while (!gGameJoinInfo) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	screen = CreateSelectionScreen();
	sprintf(zStr, "%s", gSessionName[index]);
	SetSelectionTitle(screen, zStr);
	screen->flags |= SCREENF_GAMEINFO;
	BuildGameInfoScreen(screen);
	while (!done) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		mouse = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (mouse && !abs(mouse > SCREENFIELD_NEXT)) {
			switch (mouse) {
			case -SCREENFIELD_BACK:
				break;
			case -SCREENFIELD_NEXT:
				break;
			case SCREENFIELD_BACK:
				ButtonClick(NAVBUTT_BACK);
				done = 1;
				result = SCREEN_BACK;
				break;
			case SCREENFIELD_NEXT:
				ButtonClick(NAVBUTT_NEXT);
				screen->flags |= SCREENF_DONE;
				BuildGameInfoScreen(screen);
				done = 1;
				result = SCREEN_NEXT;
				break;
			}
		}
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	DestroySelectionScreen(screen);
	if (gGameJoinInfo) {
		free(gGameJoinInfo);
		gGameJoinInfo = NULL;
	}
	Network_Close();
	return result;
}

int DoSessionScreen(int *selection)
{
	int mouse, i, now, done = 0, result = 0;
	int deadline = MMClockTicks() + SESSION_TIME;
	SelectionScreen *screen = CreateSelectionScreen();

	SetSelectionTitle(screen, dpconstr[19]);
	screen->flags |= SCREENF_GAME | SCREENF_INFOBUTTON;
	*selection = screen->selected;
	DrawSelectionScreen(screen);
	while (!done) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		now = MMClockTicks();
		if (now > deadline) {
			Network_FreeSessionList();
			deadline = now + SESSION_TIME;
			for (i = 0; i < screen->count; i++)
				if (screen->labels[i]) {
					free(screen->labels[i]);
					screen->labels[i] = NULL;
				}
			screen->count = 0;
			if (!Network_GetSessions())
				return SCREEN_FAILED;
			for (i = 0; i < gSessionCount; i++)
				AddSelectionToScreen(screen, gSessionName[i]);
			DrawSelectionScreen(screen);
		}
		mouse = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (mouse) {
			if (abs(mouse > SCREENFIELD_NEXT)) {
				if (mouse > 0 && mouse <= screen->count) {
					screen->selected = *selection = mouse - SCREENFIELD_ITEMS;
					DrawSelectionScreen(screen);
				} else if (mouse == screen->count + SCREENFIELD_ITEMS) {
					*selection = screen->selected;
					if (*selection >= 0) {
						BlinkOPButt(2);
						return SCREEN_INFO;
					}
				} else
					DrawSelectionScreen(screen);
			} else {
				switch (mouse) {
				case SCREENFIELD_BACK:
					ButtonClick(NAVBUTT_BACK);
					done = 1;
					result = SCREEN_BACK;
					break;
				case -SCREENFIELD_BACK:
					break;
				case -SCREENFIELD_NEXT:
					break;
				case SCREENFIELD_NEXT:
					*selection = screen->selected;
					if (*selection >= 0) {
						ButtonClick(NAVBUTT_NEXT);
						done = 1;
						result = SCREEN_NEXT;
						screen->flags |= SCREENF_DONE;
						DrawSelectionScreen(screen);
					}
					break;
				}
			}
		}
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	DestroySelectionScreen(screen);
	return result;
}

int GetLocalTCPIPAddress(char *out)
{
	WSADATA data;
	char hostname[256], part[8];
	struct hostent *host;
	u32 address;

	WSAStartup(MAKEWORD(1, 1), &data);
	gethostname(hostname, sizeof(hostname));
	host = gethostbyname(hostname);
	address = *(u32 *)host->h_addr_list[0];
	strcpy(out, "");
	itoa(address & 0xff, part, 10);
	strcat(out, part);
	address >>= 8;
	while (address) {
		strcat(out, ".");
		itoa(address & 0xff, part, 10);
		strcat(out, part);
		address >>= 8;
	}
	WSACleanup();
	return 1;
}

int GetTCPIPAddress(char *out)
{
	int result;
	QueryScreen *s = CreateQueryScreen();

	SetQueryTitle(s, dpconstr[103]);
	LoadMRUEntries(s, "MRUTCPIP.dat");
	SetQueryDoneText(s, dpconstr[104]);
	result = DoQueryScreen(s, out);
	SaveMRUEntries(s, "MRUTCPIP.dat");
	DestroyQueryScreen(s);
	return result;
}

int GetPhoneNumberString(char *out)
{
	int result;
	QueryScreen *s = CreateQueryScreen();

	SetQueryTitle(s, dpconstr[105]);
	LoadMRUEntries(s, "MRUphone.dat");
	SetQueryDoneText(s, dpconstr[106]);
	result = DoQueryScreen(s, out);
	SaveMRUEntries(s, "MRUphone.dat");
	DestroyQueryScreen(s);
	return result;
}

int GetModemInitString(char *out)
{
	int result;
	QueryScreen *s = CreateQueryScreen();

	SetQueryTitle(s, dpconstr[107]);
	LoadMRUEntries(s, "MRUMStr.dat");
	result = DoQueryScreen(s, out);
	SaveMRUEntries(s, "MRUMStr.dat");
	DestroyQueryScreen(s);
	return result;
}

int GetModemString(char *out)
{
	int i, choice = 0, result;
	char label[128];
	SelectionScreen *s;

	GetModemStrings();
	if (!g_iModemStringCount) {
		D6Warn(dpconstr[108]);
		return 0;
	}
	if (g_iModemStringCount == 1) {
		choice = 0;
		result = 1;
	} else {
		s = CreateSelectionScreen();
		SetSelectionTitle(s, dpconstr[109]);
		for (i = 0; i < g_iModemStringCount; i++)
			if (gModemStrings[i]) {
				strcpy(label, gModemStrings[i]);
				AddSelectionToScreen(s, label);
			}
		result = DoSelectionScreen(s, &choice);
		DestroySelectionScreen(s);
	}
	lstrcpy(out, gModemStrings[choice]);
	for (i = 0; i < g_iModemStringCount; i++)
		if (gModemStrings[i]) {
			free(gModemStrings[i]);
			gModemStrings[i] = NULL;
		}
	return result;
}

int GetComPortSettings(char *out)
{
	int result;
	QueryScreen *s = CreateQueryScreen();

	SetQueryTitle(s, dpconstr[110]);
	SetQueryBoxText(s, "");
	SetQueryDoneText(s, dpconstr[111]);
	result = DoQueryScreen(s, out);
	DestroyQueryScreen(s);
	return result;
}

void DrawCommonScreenElements(const char *title, int mode)
{
	Point pos;

	nMouseFields = 0;
	pos.x = 0;
	pos.y = 0;
	if (!gMenuBack)
		gMenuBack = Bmp16_LoadFromBMP("wolai/mpmain/multiplayer01.bmp");
	D6_Bitmap_Draw16(gMenuBack, gCanvas, pos);
	SetMField(NAVBUTT_BACK_X, NAVBUTT_Y, NAVBUTT_BACK_X + NAVBUTT_WIDTH, NAVBUTT_Y + NAVBUTT_HEIGHT);
	SetMField(NAVBUTT_NEXT_X, NAVBUTT_Y, NAVBUTT_NEXT_X + NAVBUTT_WIDTH, NAVBUTT_Y + NAVBUTT_HEIGHT);
	DrawButtons();
	DrawTextCentered(title, SCREEN_COLUMN_X, 20, 6, 0);
}

void DrawTextCentered(const char *text, int x, int y, int font, int color)
{
	int half = Font_StrWidth(font, text) / 2;
	int left = x - 200;
	int height = gFont[font]->height + 8;

	Text_FGSTR(font, text, x - half, y + 1, color);
	SetMField(left, y - 8, x + 200, y - 8 + height);
}

void DrawTextBlock(const char *text, int x, int y, int width, int font, int color)
{
	char buffer[256], line[64];
	char separators[] = " ";
	char *word;
	int at, current, row;

	strcpy(line, "");
	strcpy(buffer, text);
	at = x;
	row = y;
	word = strtok(buffer, separators);
	while (word) {
		current = Font_StrWidth(font, line);
		if (current + Font_StrWidth(font, word) > width) {
			DrawTextCentered(line, at, row, font, color);
			row += SCREEN_LINE_HEIGHT;
			at = x;
			strcpy(line, word);
			strcat(line, " ");
		} else {
			strcat(line, word);
			strcat(line, " ");
		}
		word = strtok(NULL, separators);
	}
	DrawTextCentered(line, at, row, font, color);
}

int QueryInputString(char *text, int x, int y, int font, int color, int maximum)
{
	int length, mouse, now, dirty, deadline, result, done, cursor;
	Point pos;
	Size size;
	u8 key;

	done = 0;
	dirty = 1;
	cursor = 1;
	deadline = 0;
	result = 0;
	size.height = gFont[font]->height + 3;
	pos.x = x - 87;
	size.width = 174;
	pos.y = y;
	if ((int)strlen(text) >= maximum)
		return -1;
	ClearKeyStates();
	MyKBClear(1);
	do {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		mouse = ProcessMouseIO(IOMODE_MENU);
		if (mouse > 0) {
			result = mouse;
			break;
		}
		length = strlen(text);
		now = MMClockTicks();
		if (now > deadline) {
			cursor ^= 1;
			deadline = now + CURSOR_TIME;
			dirty = 1;
		}
		if (MyKBHit()) {
			dirty = 1;
			key = MyKBGet();
			switch (key) {
			case VK_RETURN:
				cursor = 0;
				done = dirty = 1;
				break;
			case VK_BACK:
				if (length > 0)
					text[length - 1] = 0;
				break;
			case VK_CLEAR:
				strcpy(text, "");
				break;
			case VK_ESCAPE:
				cursor = 0;
				done = dirty = 1;
				result = -1;
				break;
			default:
				if (key && length < maximum) {
					text[length + 1] = 0;
					text[length] = key;
				}
			}
		}
		if (dirty) {
			D6_Canvas_FillArea(gCanvas, pos.x, pos.y, size.width, size.height, COLOR_BLACK);
			Text_FGSTR(font, text, pos.x, y + 2, COLOR_YELLOW);
			if (cursor)
				Text_CHXY(font, '-', pos.x + Font_StrWidth(font, text), y + 5);
			Screen_UpdateArea(pos, size);
			dirty = 0;
		}
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!done);
	MyKBClear(0);
	ClearKeyStates();
	return result;
}

SelectionScreen *CreateSelectionScreen(void)
{
	int i;
	SelectionScreen *screen = malloc(sizeof(*screen));

	if (!screen)
		D6Err("MPCONN: Out of memory!");
	for (i = 0; i < MAX_SELECTIONS; i++) {
		screen->labels[i] = NULL;
		screen->help[i] = NULL;
	}
	screen->count = 0;
	screen->helpCount = 0;
	screen->selected = -1;
	screen->flags = 0;
	screen->done = NULL;
	strcpy(screen->title, "");
	return screen;
}

void DestroySelectionScreen(SelectionScreen *screen)
{
	int i;

	if (screen) {
		for (i = 0; i < screen->count; i++)
			if (screen->labels[i]) {
				free(screen->labels[i]);
				screen->labels[i] = NULL;
			}
		for (i = 0; i < screen->helpCount; i++)
			if (screen->help[i]) {
				free(screen->help[i]);
				screen->help[i] = NULL;
			}
		if (screen->done)
			free(screen->done);
		free(screen);
	}
}

u8 AddSelectionToScreen(SelectionScreen *screen, const char *text)
{
	if (screen->labels[screen->count]) {
		D6Debug("Selection string being added to existing!", 1);
		return 0;
	}
	if (screen->count == MAX_SELECTIONS) {
		D6Debug("Maximum selection strings reached!", 1);
		return 0;
	}
	screen->labels[screen->count] = malloc(strlen(text) + 1);
	strcpy(screen->labels[screen->count], text);
	if (++screen->count == 1 && screen->selected == -1)
		screen->selected = 0;
	return 1;
}

u8 AddHelpStringToScreen(SelectionScreen *screen, const char *text)
{
	if (screen->help[screen->helpCount]) {
		D6Debug("Help selection string being added to existing!", 1);
		return 0;
	}
	if (screen->helpCount == MAX_SELECTIONS) {
		D6Debug("Maximum help selection strings reached!", 1);
		return 0;
	}
	screen->help[screen->helpCount] = malloc(strlen(text) + 1);
	strcpy(screen->help[screen->helpCount], text);
	screen->helpCount++;
	return 1;
}

void SetSelectionTitle(SelectionScreen *screen, const char *text)
{
	strcpy(screen->title, text);
}

int DoSelectionScreen(SelectionScreen *screen, int *selection)
{
	int done = 0, mouse, result = 0;

	*selection = screen->selected;
	DrawSelectionScreen(screen);
	while (!done) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		mouse = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (mouse) {
			if (abs(mouse > SCREENFIELD_NEXT)) {
				if (mouse > 0) {
					screen->selected = *selection = mouse - SCREENFIELD_ITEMS;
					DrawSelectionScreen(screen);
				} else
					DrawSelectionScreen(screen);
			} else {
				switch (mouse) {
				case SCREENFIELD_BACK:
					ButtonClick(NAVBUTT_BACK);
					done = 1;
					result = SCREEN_BACK;
					break;
				case -SCREENFIELD_BACK:
					break;
				case -SCREENFIELD_NEXT:
					break;
				case SCREENFIELD_NEXT:
					ButtonClick(NAVBUTT_NEXT);
					screen->flags |= SCREENF_DONE;
					DrawSelectionScreen(screen);
					done = 1;
					result = SCREEN_NEXT;
					break;
				}
			}
		}
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	return result;
}

void DrawSelectionScreen(SelectionScreen *screen)
{
	int i, y, color, font, mode = 0, x;

	if ((screen->flags & SCREENF_HOSTGAME) && screen->selected == 0)
		mode = 1;
	else if (screen->flags & SCREENF_GAMEINFO)
		mode = 2;
	else if (screen->flags & SCREENF_GAME)
		mode = 1;
	DrawCommonScreenElements(screen->title, mode);
	x = SCREEN_COLUMN_X;
	for (i = 0, y = SCREEN_LIST_Y; i < screen->count; y += SCREEN_LINE_HEIGHT, i++) {
		if (i == screen->selected) {
			color = COLOR_WHITE;
			font = 6;
			D6_Canvas_WhiteArea16(gCanvas, x - 92, y + 3, SCREEN_COLUMN_WIDTH, SCREEN_LINE_HEIGHT);
		} else {
			color = COLOR_YELLOW;
			font = 6;
		}
		DrawTextCentered(screen->labels[i], x, y, font, color);
	}
	if (!(screen->flags & SCREENF_DONE)) {
		if (screen->selected >= 0 && screen->help[screen->selected])
			DrawTextBlock(screen->help[screen->selected], SCREEN_COLUMN_X, SCREEN_HELP_Y,
			    SCREEN_COLUMN_WIDTH, 6, COLOR_YELLOW);
	} else if (screen->done) {
		DrawTextBlock(screen->done, SCREEN_COLUMN_X, SCREEN_HELP_Y, 300, 6, COLOR_YELLOW);
	}
	if (screen->flags & SCREENF_INFOBUTTON)
		MakeOPButt(2, dpconstr[112], 300, 350);
	Screen_Update();
}

void SetSelectionDoneText(SelectionScreen *screen, const char *text)
{
	if (screen->done) {
		free(screen->done);
		screen->done = NULL;
	}
	screen->done = malloc(strlen(text) + 1);
	strcpy(screen->done, text);
}

QueryScreen *CreateQueryScreen(void)
{
	int i;
	QueryScreen *screen = malloc(sizeof(*screen));

	if (!screen)
		D6Err("MPCONN: Out of memory!");
	for (i = 0; i < MAX_MRUENTRIES; i++)
		screen->recent[i] = NULL;
	screen->help = NULL;
	strcpy(screen->title, "");
	strcpy(screen->input, "");
	screen->flags = 0;
	screen->done = NULL;
	return screen;
}

void DestroyQueryScreen(QueryScreen *screen)
{
	if (screen) {
		if (screen->help) {
			free(screen->help);
			screen->help = NULL;
		}
		if (screen->done)
			free(screen->done);
		free(screen);
	}
}

void SaveMRUEntries(QueryScreen *screen, const char *path)
{
	int i;
	FILE *f = fopen(path, "wt");

	if (f) {
		if (screen->input)
			fprintf(f, "%s\n", screen->input);
		for (i = 0; i < MAX_MRUENTRIES; i++)
			if (screen->recent[i])
				fprintf(f, "%s\n", screen->recent[i]);
		fclose(f);
	}
}

void ClearMRUEntries(QueryScreen *screen)
{
	int i;

	for (i = 0; i < MAX_MRUENTRIES; i++)
		if (screen->recent[i]) {
			free(screen->recent[i]);
			screen->recent[i] = NULL;
		}
}

void LoadMRUEntries(QueryScreen *screen, const char *path)
{
	FILE *f;
	int i, unique, j;
	int count = 0;
	char text[MAX_QUERYTEXT];

	ClearMRUEntries(screen);
	f = fopen(path, "rt");
	if (f) {
		for (i = 0; i < MAX_MRUENTRIES; i++) {
			if (feof(f))
				continue;
			strcpy(text, "");
			if (fgets(text, sizeof(text) - 1, f))
				text[strlen(text) - 1] = 0;
			unique = 1;
			for (j = 0; j < MAX_MRUENTRIES; j++)
				if (screen->recent[j] && !strcmp(text, screen->recent[j]))
					unique = 0;
			if (unique && text) {
				screen->recent[count] = malloc(strlen(text) + 1);
				strcpy(screen->recent[count], text);
				count++;
			}
		}
		if (screen->recent[0])
			strcpy(screen->input, screen->recent[0]);
		fclose(f);
	}
}

void AddMRUEntry(QueryScreen *screen, const char *text)
{
	int i;

	if (screen->recent[MAX_MRUENTRIES - 1]) {
		free(screen->recent[MAX_MRUENTRIES - 1]);
		screen->recent[MAX_MRUENTRIES - 1] = NULL;
	}
	for (i = MAX_MRUENTRIES - 2; i >= 0; i--)
		screen->recent[i + 1] = screen->recent[i];
	screen->recent[0] = malloc(strlen(text) + 1);
	strcpy(screen->recent[0], text);
}

void SetQueryTitle(QueryScreen *screen, const char *text)
{
	strcpy(screen->title, text);
}

void SetQueryBoxText(QueryScreen *screen, const char *text)
{
	strcpy(screen->input, text);
}

void SetQueryHelpContext(QueryScreen *screen, const char *text)
{
	if (screen->help) {
		free(screen->help);
		screen->help = NULL;
	}
	screen->help = malloc(strlen(text) + 1);
	strcpy(screen->help, text);
}

int DoQueryScreen(QueryScreen *screen, char *text)
{
	int pending, mouse, result, done, historyCount;

	done = 0;
	result = 0;
	strcpy(text, screen->input);
	DrawQueryScreen(screen);
	pending = QueryInputString(text, SCREEN_COLUMN_X, SCREEN_LIST_Y, 6, COLOR_YELLOW, MAX_QUERYTEXT);
	historyCount = 0;
	while (screen->recent[historyCount] && historyCount < MAX_MRUENTRIES)
		historyCount++;
	for (;;) {
		if (done)
			break;
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		if (pending > 0) {
			mouse = pending;
			pending = -1;
		} else {
			mouse = ProcessMouseIO(IOMODE_MENU);
		}
		ProcessKeyboardIO(IOMODE_MENU);
		if (mouse) {
			if (abs(mouse > SCREENFIELD_TITLE)) {
				if (mouse > 0 && mouse < historyCount + SCREENFIELD_ITEMS) {
					if (screen->recent[mouse - SCREENFIELD_ITEMS]) {
						strcpy(text, screen->recent[mouse - SCREENFIELD_ITEMS]);
						pending = QueryInputString(text, SCREEN_COLUMN_X, SCREEN_LIST_Y, 6, COLOR_YELLOW,
						    MAX_QUERYTEXT);
					}
				} else if (mouse == historyCount + SCREENFIELD_ITEMS)
					pending = QueryInputString(text, SCREEN_COLUMN_X, SCREEN_LIST_Y, 6, COLOR_YELLOW, MAX_QUERYTEXT);
			} else {
				switch (mouse) {
				case SCREENFIELD_BACK:
					ButtonClick(NAVBUTT_BACK);
					done = 1;
					result = SCREEN_BACK;
					break;
				case -SCREENFIELD_BACK:
					break;
				case -SCREENFIELD_NEXT:
					break;
				case SCREENFIELD_NEXT:
					SetQueryBoxText(screen, text);
					ButtonClick(NAVBUTT_NEXT);
					done = 1;
					screen->flags |= SCREENF_DONE;
					result = SCREEN_NEXT;
					DrawQueryScreen(screen);
					break;
				}
			}
		}
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	return result;
}

void DrawQueryScreen(QueryScreen *screen)
{
	int i, y = SCREEN_LIST_Y + 2 * SCREEN_LINE_HEIGHT;

	DrawCommonScreenElements(screen->title, screen->flags & SCREENF_GAME);
	for (i = 0; i < MAX_MRUENTRIES; i++, y += SCREEN_LINE_HEIGHT)
		if (screen->recent[i])
			DrawTextCentered(screen->recent[i], SCREEN_COLUMN_X, y, 6, COLOR_YELLOW);
	if (!(screen->flags & SCREENF_DONE)) {
		if (screen->help)
			DrawTextBlock(screen->help, SCREEN_COLUMN_X, SCREEN_HELP_Y, SCREEN_COLUMN_WIDTH, 6, COLOR_YELLOW);
	} else if (screen->done) {
		DrawTextBlock(screen->done, SCREEN_COLUMN_X, SCREEN_HELP_Y, 300, 6, COLOR_YELLOW);
	}
	SetMField(240, 96, 400, 99 + gFont[6]->height);
	Screen_Update();
}

void SetQueryDoneText(QueryScreen *screen, const char *text)
{
	if (screen->done)
		free(screen->done);
	screen->done = malloc(strlen(text) + 1);
	strcpy(screen->done, text);
}

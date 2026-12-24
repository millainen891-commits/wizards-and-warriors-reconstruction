#include <string.h>
#include <stdio.h>
#include <dinput.h>
#include "screen.h"
#include "conlex.h"
#include "globals.h"
#include "menu.h"
#include "d6iosys.h"

#define DINPUT_BUFFERSIZE (256)
#define KEY_PRESSED (0x01)
#define KEY_DOWN (0x80)

typedef struct {
	char name[16];
	u8 key;
} KeyName;

extern HINSTANCE g_hInstance;
extern HWND gHWnd;

int g_mouse_X_axis = MOUSEAXIS_LOOK, g_mouse_Y_axis = MOUSEAXIS_LOOK;
static int g_gamemouse[3] = {0, 0, 1};
LPDIRECTINPUT g_DI = NULL;
LPDIRECTINPUTDEVICE g_DIkb = NULL, g_DImouse = NULL;
Point g_DImouseMove = {0, 0};
u8 g_DImouseButtons[NUM_MOUSEBUTTS] = {0, 0, 0};
Binding *cmd_bindings = NULL;
int g_keymode = IOMODE_GAME;
KeyName bindtrans[MAX_KEYNAMES] = {
	{"MOUSE1", K_MOUSE1},
	{"MOUSE2", K_MOUSE2},
	{"MOUSE3", K_MOUSE3},
	{"K_BACKSPACE", DIK_BACK},
	{"K_TAB", DIK_TAB},
	{"K_LSHIFT", DIK_LSHIFT},
	{"K_RSHIFT", DIK_RSHIFT},
	{"K_RETURN", DIK_RETURN},
	{"K_SPACE", DIK_SPACE},
	{"K_PGUP", DIK_PRIOR},
	{"K_PGDN", DIK_NEXT},
	{"K_END", DIK_END},
	{"K_HOME", DIK_HOME},
	{"K_LEFT", DIK_LEFT},
	{"K_UP", DIK_UP},
	{"K_RIGHT", DIK_RIGHT},
	{"K_DOWN", DIK_DOWN},
	{"K_INS", DIK_INSERT},
	{"K_DEL", DIK_DELETE},
	{"K_NUMPAD0", DIK_NUMPAD0},
	{"K_NUMPAD1", DIK_NUMPAD1},
	{"K_NUMPAD2", DIK_NUMPAD2},
	{"K_NUMPAD3", DIK_NUMPAD3},
	{"K_NUMPAD4", DIK_NUMPAD4},
	{"K_NUMPAD5", DIK_NUMPAD5},
	{"K_NUMPAD6", DIK_NUMPAD6},
	{"K_NUMPAD7", DIK_NUMPAD7},
	{"K_NUMPAD8", DIK_NUMPAD8},
	{"K_NUMPAD9", DIK_NUMPAD9},
	{"K_SUBTRACT", DIK_SUBTRACT},
	{"K_ADD", DIK_ADD},
	{"K_MULTIPLY", DIK_MULTIPLY},
	{"K_DECIMAL", DIK_DECIMAL},
	{"K_DIVIDE", DIK_DIVIDE},
	{"K_F1", DIK_F1},
	{"K_F2", DIK_F2},
	{"K_F3", DIK_F3},
	{"K_F4", DIK_F4},
	{"K_F5", DIK_F5},
	{"K_F6", DIK_F6},
	{"K_F7", DIK_F7},
	{"K_F8", DIK_F8},
	{"K_F9", DIK_F9},
	{"K_F10", DIK_F10},
	{"K_F11", DIK_F11},
	{"K_F12", DIK_F12},
	{"K_RCONTROL", DIK_RCONTROL},
	{"K_LCONTROL", DIK_LCONTROL},
	{"a", DIK_A},
	{"A", DIK_A},
	{"b", DIK_B},
	{"B", DIK_B},
	{"c", DIK_C},
	{"C", DIK_C},
	{"d", DIK_D},
	{"D", DIK_D},
	{"e", DIK_E},
	{"E", DIK_E},
	{"f", DIK_F},
	{"F", DIK_F},
	{"g", DIK_G},
	{"G", DIK_G},
	{"h", DIK_H},
	{"H", DIK_H},
	{"i", DIK_I},
	{"I", DIK_I},
	{"j", DIK_J},
	{"J", DIK_J},
	{"k", DIK_K},
	{"K", DIK_K},
	{"l", DIK_L},
	{"L", DIK_L},
	{"m", DIK_M},
	{"M", DIK_M},
	{"n", DIK_N},
	{"N", DIK_N},
	{"o", DIK_O},
	{"O", DIK_O},
	{"p", DIK_P},
	{"P", DIK_P},
	{"q", DIK_Q},
	{"Q", DIK_Q},
	{"r", DIK_R},
	{"R", DIK_R},
	{"s", DIK_S},
	{"S", DIK_S},
	{"t", DIK_T},
	{"T", DIK_T},
	{"u", DIK_U},
	{"U", DIK_U},
	{"v", DIK_V},
	{"V", DIK_V},
	{"w", DIK_W},
	{"W", DIK_W},
	{"x", DIK_X},
	{"X", DIK_X},
	{"y", DIK_Y},
	{"Y", DIK_Y},
	{"z", DIK_Z},
	{"Z", DIK_Z},
	{"1", DIK_1},
	{"!", DIK_1},
	{"2", DIK_2},
	{"@", DIK_2},
	{"3", DIK_3},
	{"#", DIK_3},
	{"4", DIK_4},
	{"$", DIK_4},
	{"5", DIK_5},
	{"%", DIK_5},
	{"6", DIK_6},
	{"^", DIK_6},
	{"7", DIK_7},
	{"&", DIK_7},
	{"8", DIK_8},
	{"*", DIK_8},
	{"9", DIK_9},
	{"(", DIK_9},
	{"0", DIK_0},
	{")", DIK_0},
	{"-", DIK_MINUS},
	{"_", DIK_MINUS},
	{"=", DIK_EQUALS},
	{"+", DIK_EQUALS},
	{"K_ENTER", DIK_NUMPADENTER},
	{"?", DIK_SLASH},
	{"K_QUESTION", DIK_SLASH},
	{"K_SLASH", DIK_SLASH},
	{"K_BACKSLASH", DIK_BACKSLASH},
	{"K_CAPSLOCK", DIK_CAPITAL}
};

u8 g_kbdata[NUM_KEYS];
Binding binding_pool[MAX_BINDINGS];
static u32 biteme;
static int g_originalmouse[3];

int SetGameMouseParams(void)
{
	SystemParametersInfo(SPI_GETMOUSE, 0, g_originalmouse, 0);
	return SystemParametersInfo(SPI_SETMOUSE, 0, g_gamemouse, 0);
}

int RestoreSystemMouseParams(void)
{
	return SystemParametersInfo(SPI_SETMOUSE, 0, g_originalmouse, 0);
}

void DI_Kill(void)
{
	if (!g_DI)
		return;
	if (g_DIkb) {
		g_DIkb->lpVtbl->Unacquire(g_DIkb);
		g_DIkb->lpVtbl->Release(g_DIkb);
		g_DIkb = NULL;
	}
	if (g_DImouse) {
		g_DImouse->lpVtbl->Unacquire(g_DImouse);
		g_DImouse->lpVtbl->Release(g_DImouse);
		g_DImouse = NULL;
	}
	g_DI->lpVtbl->Release(g_DI);
	g_DI = NULL;
}

int DI_Init(void)
{
	HRESULT hr;

	hr = DirectInputCreate(g_hInstance, DIRECTINPUT_VERSION, &g_DI, NULL);
	if (hr != DI_OK) {
		if (hr == DIERR_BETADIRECTINPUTVERSION)
			biteme = hr;
		if (hr == DIERR_INVALIDPARAM)
			biteme = hr;
		if (hr == DIERR_OLDDIRECTINPUTVERSION)
			biteme = hr;
		if (hr == DIERR_OUTOFMEMORY)
			biteme = hr;
		DI_Kill();
		return 0;
	}
	return 1;
}

int IO_KeyDown(int key)
{
	int previous;

	if (key > NUM_KEYS - 1 || key < 0)
		return 0;
	previous = g_kbdata[key];
	g_kbdata[key] &= ~KEY_PRESSED;
	return previous;
}

void DI_FlushKeyboardBuffer(void)
{
	int hr, i;
	DWORD dwElements;
	DIDEVICEOBJECTDATA od;

	do {
		dwElements = 1;
		hr = g_DIkb->lpVtbl->GetDeviceData(g_DIkb, sizeof(DIDEVICEOBJECTDATA), &od, &dwElements, 0);
		if (hr == DIERR_INPUTLOST || hr == DIERR_NOTACQUIRED) {
			hr = g_DIkb->lpVtbl->Acquire(g_DIkb);
			if (hr)
				return;
		}
	} while (SUCCEEDED(hr) && dwElements);
	for (i = 0; i < NUM_KEYS; i++)
		g_kbdata[i] = 0;
}

int DI_FillKeyboardBuffer(void)
{
	u8 pressed;
	int hr;
	DWORD dwElements;
	DIDEVICEOBJECTDATA od;

	if (!g_DIkb)
		return 0;
	for (;;) {
		dwElements = 1;
		hr = g_DIkb->lpVtbl->GetDeviceData(g_DIkb, sizeof(DIDEVICEOBJECTDATA), &od, &dwElements, 0);
		if (hr == DIERR_INPUTLOST || hr == DIERR_NOTACQUIRED) {
			hr = g_DIkb->lpVtbl->Acquire(g_DIkb);
			if (hr)
				return 0;
		}
		if (FAILED(hr) || dwElements == 0)
			break;
		pressed = od.dwData & KEY_DOWN;
		if (od.dwOfs < NUM_KEYS) {
			if (pressed)
				g_kbdata[od.dwOfs] |= KEY_DOWN | KEY_PRESSED;
			else
				g_kbdata[od.dwOfs] &= ~KEY_DOWN;
		}
	}
	return 1;
}

int DI_InitKeyboard(void)
{
	DIPROPDWORD dipdw;

	if (!g_DI)
		return 0;
	if (g_DI->lpVtbl->CreateDevice(g_DI, &GUID_SysKeyboard, &g_DIkb, NULL)) {
		DI_Kill();
		return 0;
	}
	g_DIkb->lpVtbl->SetDataFormat(g_DIkb, &c_dfDIKeyboard);
	if (g_DIkb->lpVtbl->SetCooperativeLevel(g_DIkb, gHWnd, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE)) {
		DI_Kill();
		return 0;
	}
	memset(&dipdw, 0, sizeof(dipdw));
	dipdw.diph.dwSize = sizeof(DIPROPDWORD);
	dipdw.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	dipdw.diph.dwObj = 0;
	dipdw.diph.dwHow = DIPH_DEVICE;
	dipdw.dwData = DINPUT_BUFFERSIZE;
	if (g_DIkb->lpVtbl->SetProperty(g_DIkb, DIPROP_BUFFERSIZE, &dipdw.diph) < 0) {
		DI_Kill();
		return 0;
	}
	g_DIkb->lpVtbl->Acquire(g_DIkb);
	return 1;
}

int GetMouseButton(int button)
{
	int state;

	if (button > MOUSEBUTT_MIDDLE || button < MOUSEBUTT_LEFT)
		return 0;
	if (gScreenType == SCREENTYPE_GDI) {
		switch (button) {
		case MOUSEBUTT_LEFT:
			state = GetAsyncKeyState(VK_LBUTTON);
			break;
		case MOUSEBUTT_RIGHT:
			state = GetAsyncKeyState(VK_RBUTTON);
			break;
		case MOUSEBUTT_MIDDLE:
			state = GetAsyncKeyState(VK_MBUTTON);
			break;
		}
	} else {
		state = g_DImouseButtons[button];
		g_DImouseButtons[button] &= ~KEY_PRESSED;
	}
	return state;
}

int DI_ParseMouseBuffer(void)
{
	u8 pressed;
	int hr;
	DWORD dwElements;
	DIDEVICEOBJECTDATA od;

	if (!g_DImouse)
		return 0;
	memset(&g_DImouseMove, 0, sizeof(g_DImouseMove));
	for (;;) {
		dwElements = 1;
		hr = g_DImouse->lpVtbl->GetDeviceData(g_DImouse, sizeof(DIDEVICEOBJECTDATA), &od, &dwElements, 0);
		if (hr == DIERR_INPUTLOST || hr == DIERR_NOTACQUIRED) {
			hr = g_DImouse->lpVtbl->Acquire(g_DImouse);
			if (hr)
				return 0;
		}
		if (FAILED(hr) || dwElements == 0)
			break;
		switch (od.dwOfs) {
		case DIMOFS_X:
			g_DImouseMove.x += od.dwData;
			break;
		case DIMOFS_Y:
			g_DImouseMove.y += od.dwData;
			break;
		case DIMOFS_BUTTON0:
			pressed = od.dwData & KEY_DOWN;
			if (pressed)
				g_DImouseButtons[MOUSEBUTT_LEFT] |= KEY_DOWN | KEY_PRESSED;
			else
				g_DImouseButtons[MOUSEBUTT_LEFT] &= ~KEY_DOWN;
			break;
		case DIMOFS_BUTTON1:
			pressed = od.dwData & KEY_DOWN;
			if (pressed)
				g_DImouseButtons[MOUSEBUTT_RIGHT] |= KEY_DOWN | KEY_PRESSED;
			else
				g_DImouseButtons[MOUSEBUTT_RIGHT] &= ~KEY_DOWN;
			break;
		case DIMOFS_BUTTON2:
			pressed = od.dwData & KEY_DOWN;
			if (pressed)
				g_DImouseButtons[MOUSEBUTT_MIDDLE] |= KEY_DOWN | KEY_PRESSED;
			else
				g_DImouseButtons[MOUSEBUTT_MIDDLE] &= ~KEY_DOWN;
			break;
		}
	}
	return 1;
}

int DI_InitMouse(void)
{
	DIPROPDWORD dipdw;

	if (!g_DI)
		return 0;
	if (g_DI->lpVtbl->CreateDevice(g_DI, &GUID_SysMouse, &g_DImouse, NULL)) {
		DI_Kill();
		return 0;
	}
	g_DImouse->lpVtbl->SetDataFormat(g_DImouse, &c_dfDIMouse);
	if (g_DImouse->lpVtbl->SetCooperativeLevel(g_DImouse, gHWnd, DISCL_EXCLUSIVE | DISCL_FOREGROUND)) {
		DI_Kill();
		return 0;
	}
	memset(&dipdw, 0, sizeof(dipdw));
	dipdw.diph.dwSize = sizeof(DIPROPDWORD);
	dipdw.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	dipdw.diph.dwObj = 0;
	dipdw.diph.dwHow = DIPH_DEVICE;
	dipdw.dwData = DINPUT_BUFFERSIZE;
	if (g_DImouse->lpVtbl->SetProperty(g_DImouse, DIPROP_BUFFERSIZE, &dipdw.diph) < 0) {
		DI_Kill();
		return 0;
	}
	memset(&dipdw, 0, sizeof(dipdw));
	dipdw.diph.dwSize = sizeof(DIPROPDWORD);
	dipdw.diph.dwHeaderSize = sizeof(DIPROPHEADER);
	dipdw.diph.dwObj = 0;
	dipdw.diph.dwHow = DIPH_DEVICE;
	dipdw.dwData = DINPUT_BUFFERSIZE;
	if (g_DImouse->lpVtbl->SetProperty(g_DImouse, DIPROP_BUFFERSIZE, &dipdw.diph) < 0) {
		DI_Kill();
		return 0;
	}
	g_DImouse->lpVtbl->Acquire(g_DImouse);
	return 1;
}

void Init_Bindings(void)
{
	memset(binding_pool, 0, sizeof(binding_pool));
	cmd_bindings = NULL;
}

void KeyBind_Delete(u8 key)
{
	Binding *b, *prev;

	if (!cmd_bindings)
		return;
	b = cmd_bindings;
	if (b->key == key) {
		cmd_bindings = b->next;
		b->command[0] = 0;
		b->key = 0;
		b->mode = 0;
		b->next = NULL;
		return;
	}
	prev = b;
	while (prev->next) {
		b = prev->next;
		if (b->key == key) {
			prev->next = b->next;
			b->command[0] = 0;
			b->key = 0;
			b->mode = 0;
			b->next = NULL;
			return;
		}
		prev = b;
	}
}

void KeyBind_Wipe(void)
{
	cmd_bindings = NULL;
	Init_Bindings();
}

void KeyBind_Add(u8 key, const char *name, u8 mode)
{
	Binding *b, *old, *candidate;
	long i;

	if (!*name)
		return;
	for (b = cmd_bindings; b; b = b->next)
		if (b->key == key)
			break;
	if (b) {
		strcpy(b->command, name);
		b->mode = mode;
		return;
	}
	for (i = 0; i < MAX_BINDINGS; i++) {
		candidate = &binding_pool[i];
		if (!candidate->command[0]) {
			b = candidate;
			break;
		}
	}
	if (b) {
		old = cmd_bindings;
		b->mode = mode;
		b->key = key;
		strcpy(b->command, name);
		b->next = old;
		cmd_bindings = b;
	}
}

void KeyBind_Input(int mode)
{
	Binding *b;
	char command[MAX_KEYCOMMAND], tokens[MAX_KEYTOKENS][MAX_KEYCOMMAND];
	char *token;
	int i, count, active;

	g_keymode = mode;
	for (b = cmd_bindings; b; b = b->next) {
		active = 0;
		if (b->key < K_MOUSE1) {
			if (gKeyBuffer && b->key != DIK_LEFT && b->key != DIK_RIGHT && b->key != DIK_UP &&
				b->key != DIK_DOWN && b->key != DIK_HOME && b->key != DIK_END && b->key != DIK_PRIOR &&
				b->key != DIK_NEXT && b->key != DIK_INSERT && b->key != DIK_DELETE && b->key != DIK_NUMPAD0 &&
				b->key != DIK_NUMPAD1 && b->key != DIK_NUMPAD2 && b->key != DIK_NUMPAD3 && b->key != DIK_NUMPAD4 &&
				b->key != DIK_NUMPAD5 && b->key != DIK_NUMPAD6 && b->key != DIK_NUMPAD7 && b->key != DIK_NUMPAD8 &&
				b->key != DIK_NUMPAD9 && b->key != DIK_MULTIPLY && b->key != DIK_SUBTRACT && b->key != DIK_ADD &&
				b->key != DIK_DECIMAL && b->key != DIK_DIVIDE && b->key != DIK_NUMPADENTER && b->key != DIK_NUMPADCOMMA)
				continue;
			if (IO_KeyDown(b->key))
				active = 1;
		} else {
			switch (b->key) {
			case K_MOUSE1:
				if (g_DImouseButtons[MOUSEBUTT_LEFT])
					active = 1;
				break;
			case K_MOUSE2:
				if (g_DImouseButtons[MOUSEBUTT_RIGHT])
					active = 1;
				break;
			case K_MOUSE3:
				if (g_DImouseButtons[MOUSEBUTT_MIDDLE])
					active = 1;
				break;
			default:
				active = 0;
				break;
			}
		}
		if (active) {
			if (!b->state) {
				count = 0;
				strcpy(command, b->command);
				token = strtok(command, ";");
				if (token) {
					do {
					strcpy(tokens[count++], token);
						token = strtok(NULL, ";");
					} while (token);
				}
				for (i = 0; i < count; i++)
					ConLex_Process(tokens[i], 0);
			}
			b->state = 1;
		} else {
			if (b->mode && b->state) {
				strcpy(command, b->command);
				token = strtok(command, ";");
				if (!token)
					continue;
				ConLex_Process(token, 1);
			}
			b->state = 0;
		}
	}
}

void KeyBind_FindKeyName(u8 key, char *out)
{
	int i;

	out[0] = 0;
	for (i = 0; i < MAX_KEYNAMES; i++)
		if (bindtrans[i].key == key) {
			strcpy(out, bindtrans[i].name);
			return;
		}
	if (!strlen(out)) {
		out[1] = 0;
		out[0] = TranslateKey[key][0];
	}
}

int FetchKeyName(u8 key, char *out)
{
	int i;

	out[0] = 0;
	for (i = 0; i < MAX_KEYNAMES; i++)
		if (bindtrans[i].key == key) {
			strcpy(out, bindtrans[i].name);
			return 1;
		}
	return 0;
}

u8 KeyBind_FindVKey(const char *name)
{
	int i;

	for (i = 0; i < MAX_KEYNAMES; i++)
		if (!strcmp(name, bindtrans[i].name))
			return bindtrans[i].key;
	return 0;
}

int KeyBind_Query(u8 key, char *out)
{
	Binding *b;

	for (b = cmd_bindings; b; b = b->next)
		if (b->key == key)
			break;
	if (!b)
		return 0;
	strcpy(out, b->command);
	return 1;
}

void WriteConfigKBD(void)
{
	FILE *file = fopen("default.kbd", "wt");
	Binding *b;
	char key[32], line[128];

	if (!file)
		return;
	fprintf(file, "#\n");
	fprintf(file, "# Default Config File\n");
	fprintf(file, "#\n");
	fprintf(file, "\n");
	for (b = cmd_bindings; b; b = b->next) {
		line[0] = 0;
		KeyBind_FindKeyName(b->key, key);
		if (!strcmp(b->command, "devstats") || !strcmp(b->command, "remote_off") ||
			!strcmp(b->command, "remote_cyc") || !strcmp(b->command, "mon_passive") ||
			!strcmp(b->command, "weather") || !strcmp(b->command, "debug") ||
			!strcmp(b->command, "pc_kill") || !strcmp(b->command, "genenc") ||
			!strcmp(b->command, "mon_freeze") || !strcmp(b->command, "+d_modelmip") ||
			!strcmp(b->command, "fly") || !strcmp(b->command, "cam_toggle") ||
			!strcmp(b->command, "cam_swinglock") || !strcmp(b->command, "+cam_swingleft") ||
			!strcmp(b->command, "+cam_swingright") || !strcmp(b->command, "+cam_move") ||
			!strcmp(b->command, "+cam_zoomin") || !strcmp(b->command, "+cam_zoomout"))
			continue;
		sprintf(line, "bind %s \"%s\"", key, b->command);
		fprintf(file, "%s\n", line);
	}
	fprintf(file, "\n\n");
	if (g_mouse_X_axis == MOUSEAXIS_MOVE)
		fprintf(file, "mouse_X_axis \"MOVE\"\n");
	else
		fprintf(file, "mouse_X_axis \"LOOK\"\n");
	if (g_mouse_Y_axis == MOUSEAXIS_MOVE)
		fprintf(file, "mouse_Y_axis \"MOVE\"\n");
	else
		fprintf(file, "mouse_Y_axis \"LOOK\"\n");
	fprintf(file, "\n");
	fprintf(file, "\n");
	fclose(file);
}

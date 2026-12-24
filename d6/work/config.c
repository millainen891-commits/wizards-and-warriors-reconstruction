#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dinput.h>
#include "wbutton.h"
#include "netmsg.h"
#include "soundfx.h"
#include "spoke.h"
#include "screen.h"
#include "audioc.h"
#include "bmp16.h"
#include "cardctrl.h"
#include "compass.h"
#include "conlex.h"
#include "d6glob.h"
#include "d6iosys.h"
#include "d6spoke.h"
#include "d6string.h"
#include "d6win95.h"
#include "deep6.h"
#include "dialog.h"
#include "frate.h"
#include "globals.h"
#include "lmouse.h"
#include "menu.h"
#include "mousetim.h"
#include "msgreq.h"
#include "pccreate.h"
#include "soundefx.h"
#include "swcache.h"
#include "window.h"
#include "config.h"

Slider gConSlider[NUM_SLIDERS];
int gConFButtN, gConFButtI;
Button *gConFButt[NUM_CONFOPS];

KeyBinding gKeyList[NUM_KEYOPS];
int ConFOpPress[NUM_CONFOPS];
int gSlidingOffset[2];
extern void GraphicsOptions_Update(void);
extern void GameOptions_Update(void), SoundOptions_Update(void);

int gCMDOpsDisable = 0;
int g_CurSet = 0;
int g_WarnIsOk = 0;
int gKeyPressLoop = 0;
int gKeyPressOp = 0;
int gKeyCurScreen = 0;
Bmp16 *gKeyDlg = 0;
int gMouseSliding = 0;
int gSlidingCtrl = 0;
int g_CFGPhaseClock = MAX_PHASECLOCK;
Bmp16 *gConFDrop = 0;
int gCurFDrop = CONFPAGE_GAME;
int gLoadedCurFDrop = -1;
Bmp16 *gConSliderBmp = 0;
Bmp16 *gConSliderBoxBmp = 0;
Bmp16 *gConBorder_V = 0, *gConBorder_H = 0;
int gDropChoice = 0;
int gActiveDropList = -1;
int gDropFirstPress = 0;
int gDropFirstRelease = 0;
volatile int gSliderMBoundOn = 0;
volatile int gSliderMBound_MaxX = 0;
volatile int gSliderMBound_MinX = 0;
volatile int gSliderMBound_YHold = 0;

static int s_lastSound[NUM_VOLUMES], s_curSound[NUM_VOLUMES];

static int s_curGraphics[NUM_GFXOPTS], s_lastGraphics[NUM_GFXOPTS], s_lastGame[NUM_GAMEOPTS], s_curGame[NUM_GAMEOPTS];

int bForceDriver = 0;
int iForceDriverNum = 0;
static int s_defSound[NUM_VOLUMES] = { 100, 75, 100, 100, 100 };
static int s_defGameHigh[NUM_GAMEOPTS] = { 2, 2, 2, 2, 0, 1, 150, 0 };
static int s_defGameMedium[NUM_GAMEOPTS] = { 1, 1, 1, 2, 0, 1, 150, 0 };
static int s_defGameLow[NUM_GAMEOPTS] = { 0, 0, 0, 0, 1, 1, 150, 0 };
static int s_defGraphicsHigh[NUM_GFXOPTS] = {
	SETTING_HIGH, RESOLUTION_HIGH, DRIVER_SOFTWARE, 1, LIGHTING_HIGH,
	SETTING_HIGH, POLYGONS_HIGH, SETTING_HIGH, 0, 100
};

static int s_defGraphicsMedium[NUM_GFXOPTS] = {
	SETTING_MEDIUM, RESOLUTION_HIGH, DRIVER_SOFTWARE, 1, LIGHTING_LOW,
	SETTING_MEDIUM, POLYGONS_MEDIUM, SETTING_MEDIUM, 0, 50
};

static int s_defGraphicsLow[NUM_GFXOPTS] = {
	SETTING_LOW, RESOLUTION_LOW, DRIVER_SOFTWARE, 1, LIGHTING_LOW,
	SETTING_LOW, POLYGONS_LOW, SETTING_LOW, 0, 25
};

static int s_exitFlag = 0;
static int s_GammaSave = 0;
static KeyItem s_keyitems[NUM_KEYITEMS] = {
	{ "TAB", DIK_TAB },
	{ "LSHIFT", DIK_LSHIFT },
	{ "RSHIFT", DIK_RSHIFT },
	{ "RETURN", DIK_RETURN },
	{ "ENTER", DIK_NUMPADENTER },
	{ "SPACE", DIK_SPACE },
	{ "PGUP", DIK_PRIOR },
	{ "PGDN", DIK_NEXT },
	{ "END", DIK_END },
	{ "HOME", DIK_HOME },
	{ "LEFT", DIK_LEFT },
	{ "UP", DIK_UP },
	{ "RIGHT", DIK_RIGHT },
	{ "DOWN", DIK_DOWN },
	{ "INS", DIK_INSERT },
	{ "DEL", DIK_DELETE },
	{ "NUMPAD0", DIK_NUMPAD0 },
	{ "NUMPAD1", DIK_NUMPAD1 },
	{ "NUMPAD2", DIK_NUMPAD2 },
	{ "NUMPAD3", DIK_NUMPAD3 },
	{ "NUMPAD4", DIK_NUMPAD4 },
	{ "NUMPAD5", DIK_NUMPAD5 },
	{ "NUMPAD6", DIK_NUMPAD6 },
	{ "NUMPAD7", DIK_NUMPAD7 },
	{ "NUMPAD8", DIK_NUMPAD8 },
	{ "NUMPAD9", DIK_NUMPAD9 },
	{ "SUBTRACT", DIK_SUBTRACT },
	{ "ADD", DIK_ADD },
	{ "MULTIPLY", DIK_MULTIPLY },
	{ "DECIMAL", DIK_DECIMAL },
	{ "DIVIDE", DIK_DIVIDE },
	{ "F1", DIK_F1 },
	{ "F2", DIK_F2 },
	{ "F3", DIK_F3 },
	{ "F4", DIK_F4 },
	{ "F5", DIK_F5 },
	{ "F6", DIK_F6 },
	{ "F7", DIK_F7 },
	{ "F8", DIK_F8 },
	{ "F9", DIK_F9 },
	{ "F10", DIK_F10 },
	{ "F11", DIK_F11 },
	{ "F12", DIK_F12 },
	{ "RCTRL", DIK_RCONTROL },
	{ "LCTRL", DIK_LCONTROL },
	{ "A", DIK_A },
	{ "B", DIK_B },
	{ "C", DIK_C },
	{ "D", DIK_D },
	{ "E", DIK_E },
	{ "F", DIK_F },
	{ "G", DIK_G },
	{ "H", DIK_H },
	{ "I", DIK_I },
	{ "J", DIK_J },
	{ "K", DIK_K },
	{ "L", DIK_L },
	{ "M", DIK_M },
	{ "N", DIK_N },
	{ "O", DIK_O },
	{ "P", DIK_P },
	{ "Q", DIK_Q },
	{ "R", DIK_R },
	{ "S", DIK_S },
	{ "T", DIK_T },
	{ "U", DIK_U },
	{ "V", DIK_V },
	{ "W", DIK_W },
	{ "X", DIK_X },
	{ "Y", DIK_Y },
	{ "Z", DIK_Z },
	{ "1", DIK_1 },
	{ "2", DIK_2 },
	{ "3", DIK_3 },
	{ "4", DIK_4 },
	{ "5", DIK_5 },
	{ "6", DIK_6 },
	{ "7", DIK_7 },
	{ "8", DIK_8 },
	{ "9", DIK_9 },
	{ "0", DIK_0 },
	{ "-", DIK_MINUS },
	{ "=", DIK_EQUALS },
	{ "/", DIK_SLASH },
	{ "\\", DIK_BACKSLASH },
};

static double soundScale = 20.0;

DropList *gConDroplist[NUM_DROPLISTS];
extern int gStatusPCIdx;

Bmp16 *gConArrows[2];

extern int gProcButtons, gWVFlag, gStatusPCCameraIdx;

void ConfigOptions_Write(void)
{
	FILE *stream = fopen("gameopt.dat", "wb");

	if (stream) {
		fwrite(&gGarethFlag, sizeof(gGarethFlag), 1, stream);
		fwrite(s_curGraphics, sizeof(s_curGraphics), 1, stream);
		fwrite(s_curGame, sizeof(s_curGame), 1, stream);
		fwrite(s_curSound, sizeof(s_curSound), 1, stream);
		fclose(stream);
		WriteConfigKBD();
	}
}

#define READ_GAME_OPTIONS(stream) do { \
	fread(&gGarethFlag, sizeof(gGarethFlag), 1, (stream)); \
	fread(s_curGraphics, sizeof(s_curGraphics), 1, (stream)); \
	fread(s_curGame, sizeof(s_curGame), 1, (stream)); \
	fread(s_curSound, sizeof(s_curSound), 1, (stream)); \
} while (0)

#define RESET_CARD_MODE() do { \
	if (!bDirect3DCapable) { \
		if (s_curGraphics[GFXOPT_DRIVER]) { \
			memcpy(s_curGraphics, s_defGraphicsMedium, sizeof(s_curGraphics)); \
			s_curGraphics[GFXOPT_DRIVER] = DRIVER_SOFTWARE; \
			if (s_curGraphics[GFXOPT_MIPDETAIL] > SETTING_MEDIUM) \
				s_curGraphics[GFXOPT_MIPDETAIL] = SETTING_MEDIUM; \
			s_curGraphics[GFXOPT_TEXTURES] = SETTING_HIGH; \
		} \
		iForceDriverNum = 0; \
	} \
} while (0)

void ConfigOptions_Load(void)
{
	FILE *stream;

	g_CurSet = 0;
	memset(s_lastGame, 666, sizeof(s_lastGame));
	memset(s_lastGraphics, 666, sizeof(s_lastGraphics));
	memset(s_lastSound, 666, sizeof(s_lastSound));
	stream = fopen("gameopt.dat", "rb");
	if (!stream) {
		gGarethFlag = 1;
		memcpy(s_curGame, s_defGameMedium, sizeof(s_curGame));
		memcpy(s_curGraphics, s_defGraphicsMedium, sizeof(s_curGraphics));
		s_curGraphics[GFXOPT_TEXTURES] = SETTING_HIGH;
		memcpy(s_curSound, s_defSound, sizeof(s_curSound));
	} else {
		READ_GAME_OPTIONS(stream);
	}
	gConSlider[VOLUME_MASTER].value = s_curSound[VOLUME_MASTER];
	gConSlider[VOLUME_MUSIC].value = s_curSound[VOLUME_MUSIC];
	gConSlider[VOLUME_SPEECH].value = s_curSound[VOLUME_SPEECH];
	gConSlider[VOLUME_EFFECTS].value = s_curSound[VOLUME_EFFECTS];
	gConSlider[VOLUME_AMBIENT].value = s_curSound[VOLUME_AMBIENT];
	RESET_CARD_MODE();
	if (bForceDriver) {
		if (!iForceDriverNum) {
			if (s_curGraphics[GFXOPT_DRIVER]) {
				memcpy(s_curGraphics, s_defGraphicsMedium, sizeof(s_curGraphics));
				if (s_curGraphics[GFXOPT_MIPDETAIL] > SETTING_MEDIUM)
					s_curGraphics[GFXOPT_MIPDETAIL] = SETTING_MEDIUM;
				s_curGraphics[GFXOPT_TEXTURES] = SETTING_HIGH;
			}
			s_curGraphics[GFXOPT_DRIVER] = DRIVER_SOFTWARE;
		} else {
			if (s_curGraphics[GFXOPT_DRIVER] != DRIVER_D3D640) {
				memcpy(s_curGraphics, s_defGraphicsHigh, sizeof(s_curGraphics));
				s_curGraphics[GFXOPT_MIPDETAIL] = SETTING_HIGH;
			}
			s_curGraphics[GFXOPT_DRIVER] = DRIVER_D3D640;
		}
	}
	if (g_CardFlag)
		s_curGraphics[GFXOPT_RESOLUTION] = RESOLUTION_HIGH;
	gConSlider[SLIDER_GAMMA].value = s_curGraphics[GFXOPT_GAMMA];
	gConSlider[SLIDER_VIEWDIST].value = s_curGraphics[GFXOPT_VIEWDIST];
	gConSlider[SLIDER_GAMESPEED].value = s_curGame[GAMEOPT_SPEED];
	GraphicsOptions_Update();
	GameOptions_Update();
	SoundOptions_Update();
	g_CurSet = 1;
	fclose(stream);
}

#define SET_CARD_RESOLUTION(id, scale, width, height) do { \
	g_CardResolution = (id); \
	g_CardResScale = (scale); \
	g_CardWidth = (width); \
	g_CardHeight = (height); \
	g_CardClip[0] = g_CardWidth - 0.5f; \
	g_CardClip[1] = g_CardHeight - 0.5f; \
} while (0)

void ConfigGamma_Load(void)
{
	FILE *stream;

	g_CurSet = 0;
	stream = fopen("gameopt.dat", "rb");
	if (!stream)
		return;
	READ_GAME_OPTIONS(stream);
	RESET_CARD_MODE();
	gConSlider[SLIDER_GAMMA].value = s_curGraphics[GFXOPT_GAMMA];
	s_GammaSave = s_curGraphics[GFXOPT_GAMMA];
	g_GammaVal = s_curGraphics[GFXOPT_GAMMA];
	if (bForceDriver) {
		if (iForceDriverNum == 0)
			g_CardFlag = 0;
		else
			g_CardFlag = 1;
	} else if (!s_curGraphics[GFXOPT_DRIVER]) {
		g_CardFlag = 0;
		g_CardWidth = 640;
		g_CardHeight = 480;
	} else {
		g_CardFlag = 1;
		switch (s_curGraphics[GFXOPT_DRIVER]) {
		case DRIVER_D3D640:
			SET_CARD_RESOLUTION(CARDRES_640, 1.0f, SCREEN_WIDTH, SCREEN_HEIGHT);
			break;
		case DRIVER_D3D800:
			SET_CARD_RESOLUTION(CARDRES_800, 1.25f, 800, 600);
			break;
		case DRIVER_D3D1024:
			SET_CARD_RESOLUTION(CARDRES_1024, 1.6f, 1024, 768);
			break;
		default:
			SET_CARD_RESOLUTION(CARDRES_640, 1.0f, SCREEN_WIDTH, SCREEN_HEIGHT);
			break;
		}
	}
	fclose(stream);
}

void DrawSliderBoxData(Point pos, int index, double scale, int base)
{
	double value = (gConSlider[index].x - gConSlider[index].start) / 96.0 * 100.0;

	value = floor(value * scale + 0.5);
	gConSlider[index].value = (int)value;
	gConSlider[index].value += base;
	D6_Bitmap_Draw16(gConSliderBoxBmp, gCanvas, pos);
	sprintf(zStr, "%d", gConSlider[index].value);
	if (gConSlider[index].value < 10)
		Text_FGSTR(1, zStr, pos.x + 12, pos.y + 4, COLOR_WHITE);
	else if (gConSlider[index].value < 100)
		Text_FGSTR(1, zStr, pos.x + 10, pos.y + 4, COLOR_WHITE);
	else
		Text_FGSTR(1, zStr, pos.x + 7, pos.y + 4, COLOR_WHITE);
}

int SetSliderByPct(Slider *slider, int value, double scale, int base)
{
	int offset;
	double position;

	slider->value = value - base;
	position = slider->value / scale * 0.01 * 96.0;
	position = floor(position + 0.5);
	offset = (int)position;
	return slider->x = slider->start + offset;
}

void GrabSlider(int index)
{
	gMouseSliding = 1;
	gSlidingCtrl = index;
	gSlidingOffset[0] = gMousepos.x - gConSlider[index].x;
	gSlidingOffset[1] = gMousepos.y - gConSlider[index].y;
	gSliderMBoundOn = 1;
	gSliderMBound_MinX = gConSlider[index].start + gSlidingOffset[0];
	gSliderMBound_MaxX = gConSlider[index].start + gSlidingOffset[0] + 96;
	gSliderMBound_YHold = gMousepos.y;
	gSlidingOffset[0] = gConSlider[index].x - gMousepos.x;
	gSlidingOffset[1] = gConSlider[index].y - gMousepos.y;
}

int GetKeyItemNum(u8 key)
{
	int i;

	for (i = 0; i < NUM_KEYITEMS; i++)
		if (s_keyitems[i].key == key)
			return i;
	return -1;
}

DropList *CreateDropList(Point labelAt, Size labelSize, Point buttonAt, Size buttonSize,
						 Size size, Bmp16 *pressed,
						 Bmp16 *bitmap, int font, int direction)
{
	DropList *list = malloc(sizeof(*list));

	if (!list)
		return NULL;
	list->label.pos.x = labelAt.x;
	list->label.pos.y = labelAt.y;
	list->label.size.width = labelSize.width;
	list->label.size.height = labelSize.height;
	list->button.pos.x = buttonAt.x;
	list->button.pos.y = buttonAt.y;
	list->button.size.width = buttonSize.width;
	list->button.size.height = buttonSize.height;
	list->size.width = size.width;
	list->size.height = size.height;
	list->pressed = pressed;
	list->bitmap = bitmap;
	list->font = font;
	list->selection = 0;
	list->count = list->selection;
	list->open = 0;
	list->direction = direction;
	return list;
}

void FreeDropList(DropList *list)
{
	free(list);
}

void ReCalcDropListSize(DropList *list)
{
	int i, text, width = list->count == 0 ? 48 : 0;

	for (i = 0; i < list->count; i++) {
		text = Font_StrWidth(list->font, list->items[i].label);
		if (text > width)
			width = text;
	}
	list->label.size.width = width + 8 + list->bitmap->size.width;
	list->label.size.height = list->bitmap->size.height;
	list->button.pos.x = list->label.pos.x + width + 8;
	list->button.pos.y = list->label.pos.y;
	list->button.size.width = list->bitmap->size.width;
	list->button.size.height = list->bitmap->size.height;
}

int AddDropListItem(DropList *list, char *text, int value)
{
	if (list->count >= MAX_DROPITEMS)
		return 0;
	if ((int)strlen(text) >= MAX_DROPLABEL)
		text[MAX_DROPLABEL - 1] = 0;
	memset(list->items[list->count].label, 0, MAX_DROPLABEL);
	strcpy(list->items[list->count].label, text);
	list->items[list->count].value = value;
	list->count++;
	ReCalcDropListSize(list);
	return 1;
}

void SetKeyboardBoxText(int field, char *text)
{
	char second[32];
	int item;

	text[0] = 0;
	if (gKeyList[field].active[0]) {
		item = GetKeyItemNum(gKeyList[field].key[0]);
		if (item != -1)
			sprintf(text, "%s", s_keyitems[item].label);
		if (gKeyList[field].active[1]) {
			item = GetKeyItemNum(gKeyList[field].key[1]);
			if (item != -1) {
				sprintf(second, ", %s", s_keyitems[item].label);
				strcat(text, second);
			}
		}
	} else
		strcpy(text, configstr[0]);
}

void DrawKeyboardItem(int index)
{
	KeyBinding *key = &gKeyList[index];
	char text[64];
	int labelY;

	D6_Canvas_FillArea(gCanvas, key->x, key->y, 140, 12, COLOR_BLACK);
	D6_Bitmap_DrawArea16(gConBorder_H, 10, 0, 140, 1, gCanvas, key->x, key->y);
	D6_Bitmap_DrawArea16(gConBorder_H, 10, 0, 140, 1, gCanvas, key->x, key->y + 11);
	D6_Bitmap_DrawArea16(gConBorder_V, 0, 10, 1, 12, gCanvas, key->x + 139, key->y);
	D6_Bitmap_DrawArea16(gConBorder_V, 0, 10, 1, 12, gCanvas, key->x, key->y);
	labelY = key->y + 2;
	Text_FGSTR(3, key->label, key->x - 112, labelY, COLOR_GOLD);
	SetKeyboardBoxText(index, text);
	Text_FGSTR(3, text, key->x + 2, labelY, COLOR_WHITE);
}

void DrawDropListLabel(DropList *list, char *label)
{
	Text_FGSTR(list->font, label, list->label.pos.x - 80, list->label.pos.y + 7, COLOR_GOLD);
}

#define DRAW_LIST_BORDER(x, y, width, height) { \
	D6_Bitmap_DrawArea16(gConBorder_H, 10, 0, (width), 1, gCanvas, (x), (y)); \
	D6_Bitmap_DrawArea16(gConBorder_H, 10, 0, (width), 1, gCanvas, (x), (y) + (height) - 1); \
	D6_Bitmap_DrawArea16(gConBorder_V, 0, 10, 1, (height), gCanvas, (x) + (width) - 1, (y)); \
	D6_Bitmap_DrawArea16(gConBorder_V, 0, 10, 1, (height), gCanvas, (x), (y)); \
}

#define DRAW_LIST_HEADER(list, items, bitmap) do { \
	D6_Canvas_FillArea(gCanvas, (list)->label.pos.x, (list)->label.pos.y, \
	                   (list)->label.size.width, (list)->label.size.height, COLOR_BLACK); \
	D6_Bitmap_Draw16((bitmap), gCanvas, (list)->button.pos); \
	DRAW_LIST_BORDER((list)->label.pos.x, (list)->label.pos.y, (list)->label.size.width, (list)->label.size.height); \
	Text_FGSTR((list)->font, (items)[(list)->selection].label, \
	           (list)->label.pos.x + 4, (list)->label.pos.y + 7, COLOR_WHITE); \
} while (0)

void DrawDropList(DropList *list)
{
	DropItem *items;
	int highlightWidth, highlightX, i;
	Size menuSize;
	Point menuAt;

	items = list->items;
	if (!list->open) {
		DRAW_LIST_HEADER(list, items, list->bitmap);
		return;
	}
	if (!list->direction) {
		DRAW_LIST_HEADER(list, items, list->pressed);
		menuSize.height = list->count * 12 + 2;
		menuSize.width = list->label.size.width;
		menuAt.y = list->label.pos.y + list->label.size.height;
		menuAt.x = list->label.pos.x;
		D6_Canvas_FillArea(gCanvas, menuAt.x, menuAt.y, menuSize.width, menuSize.height, COLOR_BLACK);
		DRAW_LIST_BORDER(menuAt.x, menuAt.y, menuSize.width, menuSize.height);
		menuAt.y++;
		for (i = 0; i < list->count; i++, menuAt.y += 12) {
			highlightWidth = menuSize.width - 2;
			if (i == gDropChoice) {
				D6_Canvas_FillArea(gCanvas, menuAt.x + 1, menuAt.y, highlightWidth, 12, COLOR_RED);
				Text_FGSTR(list->font, items[i].label, menuAt.x + 4, menuAt.y + 3, COLOR_WHITE);
			} else
				Text_FGSTR(list->font, items[i].label, menuAt.x + 4, menuAt.y + 3, COLOR_MIDGRAY);
		}
	} else {
		DRAW_LIST_HEADER(list, items, list->pressed);
		menuSize.height = list->count * 12 + 2;
		menuAt.x = list->label.pos.x;
		menuSize.width = list->label.size.width;
		menuAt.y = list->label.pos.y - menuSize.height;
		D6_Canvas_FillArea(gCanvas, menuAt.x, menuAt.y, menuSize.width, menuSize.height, COLOR_BLACK);
		DRAW_LIST_BORDER(menuAt.x, menuAt.y, menuSize.width, menuSize.height);
		menuAt.y++;
		for (i = 0; i < list->count; i++, menuAt.y += 12) {
			highlightX = menuAt.x + 1;
			highlightWidth = menuSize.width - 2;
			if (i == gDropChoice) {
				D6_Canvas_FillArea(gCanvas, highlightX, menuAt.y, highlightWidth, 12, COLOR_RED);
				Text_FGSTR(list->font, items[i].label, menuAt.x + 4, menuAt.y + 3, COLOR_WHITE);
			} else
				Text_FGSTR(list->font, items[i].label, menuAt.x + 4, menuAt.y + 3, COLOR_MIDGRAY);
		}
	}
}

int SetDropListFields(int field, int index, int menu, int button)
{
	DropList *list;
	int height, top;
	Point at;

	if (gActiveDropList == -1 || index == gActiveDropList) {
		list = gConDroplist[index];
		at.x = list->button.pos.x;
		buttX[field] = at.x;
		at.y = list->button.pos.y;
		buttY[field] = at.y;
		buttVal[field] = button;
		SetMField(buttX[field], buttY[field], buttX[field] + list->button.size.width,
		          buttY[field] + list->button.size.height);
		field++;
	}
	if (gActiveDropList == index) {
		list = gConDroplist[gActiveDropList];
		if (!list->direction) {
			buttX[field] = list->label.pos.x;
			buttY[field] = list->label.pos.y + list->label.size.height;
			buttVal[field] = menu;
			SetMField(buttX[field], buttY[field], buttX[field] + list->label.size.width,
			          buttY[field] + list->count * 12 + 2);
		} else {
			height = list->count * 12;
			buttX[field] = list->label.pos.x;
			height += 2;
			top = list->label.pos.y - height;
			buttVal[field] = menu;
			buttY[field] = top;
			SetMField(buttX[field], buttY[field], buttX[field] + list->label.size.width,
			          height + top);
		}
		field++;
	}
	return field;
}

int HandleDropListButton(int index)
{
	DropList *list = gConDroplist[index];
	int changed = 0;

	if (list->open) {
		list->open = 0;
		changed = 1;
		gActiveDropList = -1;
	} else {
		gDropChoice = list->selection;
		list->open = 1;
		gDropFirstPress = 1;
		gDropFirstRelease = 0;
		gActiveDropList = index;
		changed = 1;
	}
	return changed;
}

int HandleDropListWindow(int index)
{
	gConDroplist[index]->open = 0;
	gConDroplist[index]->selection = gDropChoice;
	gActiveDropList = -1;
	return gDropChoice;
}

int HandleDropListSelect(int index)
{
	int i, changed, height, count;
	DropList *list;
	Point pos;
	Size size;

	list = gConDroplist[index];
	changed = 0;

	if (!list->direction) {
		pos.x = list->label.pos.x;
		pos.y = list->label.pos.y;
		size.height = list->label.size.height;
		pos.y += size.height;
		pos.y++;
		count = list->count;
		size.width = list->label.size.width;

		for (i = 0; i < count; i++, pos.y += 12) {
			if (gMousepos.x >= pos.x - 1 &&
			    gMousepos.x <= pos.x - 1 + size.width - 2 &&
			    gMousepos.y >= pos.y && gMousepos.y <= pos.y + 12 &&
			    i != gDropChoice) {
				gDropChoice = i;
				changed = 1;
			}
			count = list->count;
		}
	} else {
		height = list->count * 12 + 2;
		pos.x = list->label.pos.x;
		pos.y = list->label.pos.y - height;
		size.width = list->label.size.width;

		for (i = 0; i < list->count; i++, pos.y += 12) {
			if (gMousepos.x >= pos.x - 1 &&
			    gMousepos.x <= pos.x - 1 + size.width - 2 &&
			    gMousepos.y >= pos.y && gMousepos.y <= pos.y + 12 &&
			    i != gDropChoice) {
				gDropChoice = i;
				changed = 1;
			}
		}
	}

	if (gDropFirstRelease) {
		list->open = 0;
		list->selection = gDropChoice;
		gActiveDropList = -1;
		changed = 1;
	}
	return changed;
}

#define CREATE_DROPLIST(idx, px, py, up) { \
	labelAt.x = (px); \
	labelAt.y = (py); \
	labelSize.width = 128; \
	labelSize.height = 23; \
	buttonAt.x = 372; \
	buttonAt.y = 244; \
	buttonSize.width = 23; \
	buttonSize.height = 23; \
	size.width = 240; \
	size.height = 20; \
	gConDroplist[idx] = CreateDropList(labelAt, labelSize, buttonAt, buttonSize, size, \
	        gConArrows[0], gConArrows[1], 3, up); \
}

void InitConFigBook(void)
{
	Point labelAt;
	Size labelSize;
	Point buttonAt;
	Size buttonSize;
	Size size;

	gConFDrop = 0;
	gLoadedCurFDrop = -1;
	gKeyDlg = Bmp16_LoadFromBMP("config/keydlg.BMP");
	gConFButt[CONFOP_DEFAULTS] = Button_Create("config/dflt_up.bmp", "config/dflt_dn.bmp");
	gConFButt[CONFOP_RESETADVENTURES] = Button_Create("config/radv_up.bmp", "config/radv_dn.bmp");
	gConFButt[CONFOP_NEXTSCREEN] = Button_Mask_Create("icrarrwu.bmp", "icrarrwd.bmp", BMP_COLORKEY);
	gConFButt[CONFOP_PREVSCREEN] = Button_Mask_Create("iclarrwu.bmp", "iclarrwd.bmp", BMP_COLORKEY);
	gConFButt[CONFOP_EXIT] = Button_Mask_Create("icquitu.bmp", "icquitd.bmp", BMP_COLORKEY);
	gConArrows[0] = Bmp16_LoadFromBMP("config/adown_dn.BMP");
	gConArrows[1] = Bmp16_LoadFromBMP("config/adown_up.BMP");
	gConBorder_V = Bmp16_LoadFromBMP("config/gborderv.BMP");
	gConBorder_H = Bmp16_LoadFromBMP("config/gborderh.BMP");
	CREATE_DROPLIST(DROPLIST_RESOLUTION, 434, 159, DROPLIST_DOWN);
	AddDropListItem(gConDroplist[DROPLIST_RESOLUTION], configstr[1], 0);
	AddDropListItem(gConDroplist[DROPLIST_RESOLUTION], configstr[2], 1);
	CREATE_DROPLIST(DROPLIST_QUALITY, 205, 160, DROPLIST_DOWN);
	AddDropListItem(gConDroplist[DROPLIST_QUALITY], configstr[3], 0);
	AddDropListItem(gConDroplist[DROPLIST_QUALITY], configstr[4], 1);
	AddDropListItem(gConDroplist[DROPLIST_QUALITY], configstr[5], 2);
	CREATE_DROPLIST(DROPLIST_DRIVER, 205, 192, DROPLIST_DOWN);
	AddDropListItem(gConDroplist[DROPLIST_DRIVER], configstr[6], 0);
	if (bDirect3DCapable) {
		AddDropListItem(gConDroplist[DROPLIST_DRIVER], configstr[7], 1);
		AddDropListItem(gConDroplist[DROPLIST_DRIVER], configstr[46], 2);
		AddDropListItem(gConDroplist[DROPLIST_DRIVER], configstr[47], 3);
	}
	CREATE_DROPLIST(DROPLIST_MIPMAPS, 205, 238, DROPLIST_DOWN);
	AddDropListItem(gConDroplist[DROPLIST_MIPMAPS], configstr[8], 0);
	AddDropListItem(gConDroplist[DROPLIST_MIPMAPS], configstr[9], 1);
	CREATE_DROPLIST(DROPLIST_LIGHTING, 434, 239, DROPLIST_DOWN);
	AddDropListItem(gConDroplist[DROPLIST_LIGHTING], configstr[10], 0);
	AddDropListItem(gConDroplist[DROPLIST_LIGHTING], configstr[11], 1);
	CREATE_DROPLIST(DROPLIST_MIPDETAIL, 205, 269, DROPLIST_DOWN);
	AddDropListItem(gConDroplist[DROPLIST_MIPDETAIL], configstr[12], 0);
	AddDropListItem(gConDroplist[DROPLIST_MIPDETAIL], configstr[13], 1);
	AddDropListItem(gConDroplist[DROPLIST_MIPDETAIL], configstr[14], 2);
	CREATE_DROPLIST(DROPLIST_POLYGONS, 204, 316, DROPLIST_UP);
	AddDropListItem(gConDroplist[DROPLIST_POLYGONS], configstr[15], 0);
	AddDropListItem(gConDroplist[DROPLIST_POLYGONS], configstr[16], 1);
	AddDropListItem(gConDroplist[DROPLIST_POLYGONS], configstr[17], 2);
	AddDropListItem(gConDroplist[DROPLIST_POLYGONS], configstr[18], 3);
	CREATE_DROPLIST(DROPLIST_TEXTURES, 434, 316, DROPLIST_UP);
	AddDropListItem(gConDroplist[DROPLIST_TEXTURES], configstr[19], 0);
	AddDropListItem(gConDroplist[DROPLIST_TEXTURES], configstr[20], 1);
	AddDropListItem(gConDroplist[DROPLIST_TEXTURES], configstr[21], 2);
	CREATE_DROPLIST(DROPLIST_SETTING, 233, 138, DROPLIST_DOWN);
	AddDropListItem(gConDroplist[DROPLIST_SETTING], configstr[22], 0);
	AddDropListItem(gConDroplist[DROPLIST_SETTING], configstr[23], 1);
	AddDropListItem(gConDroplist[DROPLIST_SETTING], configstr[24], 2);
	CREATE_DROPLIST(DROPLIST_SPAWNFREQ, 233, 177, DROPLIST_DOWN);
	AddDropListItem(gConDroplist[DROPLIST_SPAWNFREQ], configstr[25], 0);
	AddDropListItem(gConDroplist[DROPLIST_SPAWNFREQ], configstr[26], 1);
	AddDropListItem(gConDroplist[DROPLIST_SPAWNFREQ], configstr[27], 2);
	CREATE_DROPLIST(DROPLIST_DIFFICULTY, 233, 212, DROPLIST_DOWN);
	AddDropListItem(gConDroplist[DROPLIST_DIFFICULTY], configstr[28], 0);
	AddDropListItem(gConDroplist[DROPLIST_DIFFICULTY], configstr[29], 1);
	AddDropListItem(gConDroplist[DROPLIST_DIFFICULTY], configstr[30], 2);
	CREATE_DROPLIST(DROPLIST_SAFEGUARD, 233, 246, DROPLIST_DOWN);
	AddDropListItem(gConDroplist[DROPLIST_SAFEGUARD], configstr[31], 0);
	AddDropListItem(gConDroplist[DROPLIST_SAFEGUARD], configstr[32], 1);
	AddDropListItem(gConDroplist[DROPLIST_SAFEGUARD], configstr[33], 2);
	AddDropListItem(gConDroplist[DROPLIST_SAFEGUARD], configstr[34], 3);
	CREATE_DROPLIST(DROPLIST_MOVEARROWS, 466, 177, DROPLIST_DOWN);
	AddDropListItem(gConDroplist[DROPLIST_MOVEARROWS], configstr[35], 0);
	AddDropListItem(gConDroplist[DROPLIST_MOVEARROWS], configstr[36], 1);
	CREATE_DROPLIST(DROPLIST_HELPCURSORS, 466, 212, DROPLIST_DOWN);
	AddDropListItem(gConDroplist[DROPLIST_HELPCURSORS], configstr[37], 0);
	AddDropListItem(gConDroplist[DROPLIST_HELPCURSORS], configstr[38], 1);
	CREATE_DROPLIST(DROPLIST_XAXIS, 230, 138, DROPLIST_DOWN);
	AddDropListItem(gConDroplist[DROPLIST_XAXIS], configstr[39], 0);
	AddDropListItem(gConDroplist[DROPLIST_XAXIS], configstr[40], 1);
	CREATE_DROPLIST(DROPLIST_YAXIS, 450, 138, DROPLIST_DOWN);
	AddDropListItem(gConDroplist[DROPLIST_YAXIS], configstr[39], 0);
	AddDropListItem(gConDroplist[DROPLIST_YAXIS], configstr[40], 1);
	gConSliderBmp = Bmp16_MaskLoadFromBMP("config/slider.bmp", BMP_COLORKEY);
	gConSliderBoxBmp = Bmp16_LoadFromBMP("config/slid_box.bmp");
}

void DoneConFigBook(void)
{
	if (gConFDrop) {
		Bitmap_Free(gConFDrop);
		gConFDrop = 0;
	}
	gLoadedCurFDrop = -1;
	if (gKeyDlg)
		Bitmap_Free(gKeyDlg);
	if (gConArrows[0])
		Bitmap_Free(gConArrows[0]);
	if (gConArrows[1])
		Bitmap_Free(gConArrows[1]);
	if (gConBorder_V)
		Bitmap_Free(gConBorder_V);
	if (gConBorder_H)
		Bitmap_Free(gConBorder_H);
	if (gConSliderBmp)
		Bitmap_Free(gConSliderBmp);
	if (gConSliderBoxBmp)
		Bitmap_Free(gConSliderBoxBmp);
	gConSliderBmp = 0;
	gConSliderBoxBmp = 0;
	gConArrows[0] = 0;
	gConArrows[1] = 0;
	gConBorder_V = 0;
	gConBorder_H = 0;
	gKeyDlg = 0;
	Button_Destroy(gConFButt[CONFOP_DEFAULTS]);
	Button_Destroy(gConFButt[CONFOP_RESETADVENTURES]);
	Button_Destroy(gConFButt[CONFOP_NEXTSCREEN]);
	Button_Destroy(gConFButt[CONFOP_PREVSCREEN]);
	Button_Destroy(gConFButt[CONFOP_EXIT]);
	FreeDropList(gConDroplist[DROPLIST_RESOLUTION]);
	FreeDropList(gConDroplist[DROPLIST_QUALITY]);
	FreeDropList(gConDroplist[DROPLIST_DRIVER]);
	FreeDropList(gConDroplist[DROPLIST_MIPMAPS]);
	FreeDropList(gConDroplist[DROPLIST_LIGHTING]);
	FreeDropList(gConDroplist[DROPLIST_MIPDETAIL]);
	FreeDropList(gConDroplist[DROPLIST_POLYGONS]);
	FreeDropList(gConDroplist[DROPLIST_TEXTURES]);
	FreeDropList(gConDroplist[DROPLIST_SETTING]);
	FreeDropList(gConDroplist[DROPLIST_SPAWNFREQ]);
	FreeDropList(gConDroplist[DROPLIST_DIFFICULTY]);
	FreeDropList(gConDroplist[DROPLIST_SAFEGUARD]);
	FreeDropList(gConDroplist[DROPLIST_MOVEARROWS]);
	FreeDropList(gConDroplist[DROPLIST_HELPCURSORS]);
	FreeDropList(gConDroplist[DROPLIST_XAXIS]);
	FreeDropList(gConDroplist[DROPLIST_YAXIS]);
}

void SoundOptions_Init(void)
{
	gConSlider[VOLUME_MASTER].x = 307;
	gConSlider[VOLUME_MASTER].y = 153;
	gConSlider[VOLUME_MASTER].start = 259;
	gConSlider[VOLUME_MUSIC].x = 197;
	gConSlider[VOLUME_MUSIC].y = 216;
	gConSlider[VOLUME_MUSIC].start = 150;
	gConSlider[VOLUME_SPEECH].x = 200;
	gConSlider[VOLUME_SPEECH].y = 290;
	gConSlider[VOLUME_SPEECH].start = 152;
	gConSlider[VOLUME_EFFECTS].x = 414;
	gConSlider[VOLUME_EFFECTS].y = 216;
	gConSlider[VOLUME_EFFECTS].start = 366;
	gConSlider[VOLUME_AMBIENT].x = 415;
	gConSlider[VOLUME_AMBIENT].y = 291;
	gConSlider[VOLUME_AMBIENT].start = 367;
}

void SoundOptions_SetToCurrent(void)
{
	SetSliderByPct(&gConSlider[VOLUME_MASTER], s_curSound[VOLUME_MASTER], 1.0, 0);
	SetSliderByPct(&gConSlider[VOLUME_MUSIC], s_curSound[VOLUME_MUSIC], 1.0, 0);
	SetSliderByPct(&gConSlider[VOLUME_SPEECH], s_curSound[VOLUME_SPEECH], 1.0, 0);
	SetSliderByPct(&gConSlider[VOLUME_EFFECTS], s_curSound[VOLUME_EFFECTS], 1.0, 0);
	SetSliderByPct(&gConSlider[VOLUME_AMBIENT], s_curSound[VOLUME_AMBIENT], 1.0, 0);
}

void SoundOptions_Query(void)
{
	memcpy(s_lastSound, s_curSound, sizeof(s_lastSound));
}

#define UPDATE_VOLUME(slot) do { \
	s_curSound[slot] = gConSlider[slot].value; \
	if (s_curSound[slot] != s_lastSound[slot]) { \
		if (!s_curSound[slot]) \
			gSoundVolumeControl[slot] = DSBVOLUME_MIN; \
		else \
			gSoundVolumeControl[slot] = (int)(s_curSound[slot] * soundScale - 2000.0); \
	} \
} while (0)

void SoundOptions_Update(void)
{
	UPDATE_VOLUME(VOLUME_MASTER);
	s_curSound[VOLUME_MUSIC] = gConSlider[VOLUME_MUSIC].value;
	if (s_curSound[VOLUME_MUSIC] != s_lastSound[VOLUME_MUSIC])
		gSoundVolumeControl[VOLUME_MUSIC] = s_curSound[VOLUME_MUSIC];
	UPDATE_VOLUME(VOLUME_SPEECH);
	UPDATE_VOLUME(VOLUME_EFFECTS);
	UPDATE_VOLUME(VOLUME_AMBIENT);
	SoundOptions_Query();
	SoundOptions_SetToCurrent();
	ConfigOptions_Write();
}

void SoundOptions_SetDefaults(void)
{
	memcpy(s_curSound, s_defSound, sizeof(s_curSound));
	SetSliderByPct(&gConSlider[VOLUME_MASTER], s_curSound[VOLUME_MASTER], 1.0, 0);
	SetSliderByPct(&gConSlider[VOLUME_MUSIC], s_curSound[VOLUME_MUSIC], 1.0, 0);
	SetSliderByPct(&gConSlider[VOLUME_SPEECH], s_curSound[VOLUME_SPEECH], 1.0, 0);
	SetSliderByPct(&gConSlider[VOLUME_EFFECTS], s_curSound[VOLUME_EFFECTS], 1.0, 0);
	SetSliderByPct(&gConSlider[VOLUME_AMBIENT], s_curSound[VOLUME_AMBIENT], 1.0, 0);
	SoundOptions_Update();
}

void GraphicsOptions_Init(void)
{
	gConSlider[SLIDER_GAMMA].x = 474;
	gConSlider[SLIDER_GAMMA].y = 194;
	gConSlider[SLIDER_GAMMA].start = 426;
	gConSlider[SLIDER_VIEWDIST].x = 474;
	gConSlider[SLIDER_VIEWDIST].y = 272;
	gConSlider[SLIDER_VIEWDIST].start = 426;
}

void GraphicsOptions_SetToCurrent(void)
{
	if (g_CurSet) {
		gConDroplist[DROPLIST_QUALITY]->selection = s_curGraphics[GFXOPT_QUALITY];
		gConDroplist[DROPLIST_RESOLUTION]->selection = s_curGraphics[GFXOPT_RESOLUTION];
		gConDroplist[DROPLIST_DRIVER]->selection = s_curGraphics[GFXOPT_DRIVER];
		gConDroplist[DROPLIST_MIPMAPS]->selection = s_curGraphics[GFXOPT_MIPMAPS];
		gConDroplist[DROPLIST_LIGHTING]->selection = s_curGraphics[GFXOPT_LIGHTING];
		gConDroplist[DROPLIST_MIPDETAIL]->selection = s_curGraphics[GFXOPT_MIPDETAIL];
		gConDroplist[DROPLIST_POLYGONS]->selection = s_curGraphics[GFXOPT_POLYGONS];
		gConDroplist[DROPLIST_TEXTURES]->selection = s_curGraphics[GFXOPT_TEXTURES];
	}
	SetSliderByPct(&gConSlider[SLIDER_GAMMA], s_curGraphics[GFXOPT_GAMMA], 1.0, 0);
	SetSliderByPct(&gConSlider[SLIDER_VIEWDIST], s_curGraphics[GFXOPT_VIEWDIST], 1.0, 0);
}

void GraphicsOptions_Query(void)
{
	if (gWorldViewSize)
		s_curGraphics[GFXOPT_RESOLUTION] = RESOLUTION_LOW;
	else
		s_curGraphics[GFXOPT_RESOLUTION] = RESOLUTION_HIGH;
	{
		int distance = gViewDist - MIN_VIEWDIST;
		s_curGraphics[GFXOPT_VIEWDIST] = 100.0 * (distance / 8.0);
	}
	memcpy(s_lastGraphics, s_curGraphics, sizeof(s_lastGraphics));
}

void GraphicsOptions_Update(void)
{
	int distance;

	if (s_curGraphics[GFXOPT_RESOLUTION] != s_lastGraphics[GFXOPT_RESOLUTION] && gCanvas && gCamera) {
		if (s_curGraphics[GFXOPT_RESOLUTION] == RESOLUTION_LOW && !g_CardFlag) {
			gWorldView_w = WORLDVIEW_WIDTH / 2;
			gWorldView_h = WORLDVIEW_HEIGHT / 2;
			gWorldViewSize = 1;
		} else if (s_curGraphics[GFXOPT_RESOLUTION] == RESOLUTION_HIGH || g_CardFlag) {
			gWorldView_w = WORLDVIEW_WIDTH;
			gWorldView_h = WORLDVIEW_HEIGHT;
			gWorldViewSize = 0;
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
	}
	if (s_curGraphics[GFXOPT_LIGHTING] != s_lastGraphics[GFXOPT_LIGHTING]) {
		gNoSoftwareCache = 1 - s_curGraphics[GFXOPT_LIGHTING];
		if (gGamePLoc == PLOC_SPOKE && !g_CardFlag) {
			if (!gNoSoftwareCache)
				swc_ActivateCache(1);
			else
				swc_UnloadCache();
		}
	}
	if (s_curGraphics[GFXOPT_MIPMAPS] != s_lastGraphics[GFXOPT_MIPMAPS])
		gNoMIPMapping = 1 - s_curGraphics[GFXOPT_MIPMAPS];
	if (s_curGraphics[GFXOPT_MIPDETAIL] != s_lastGraphics[GFXOPT_MIPDETAIL]) {
		if (s_curGraphics[GFXOPT_MIPDETAIL] == SETTING_LOW)
			gNoHighDetail = 2;
		else if (s_curGraphics[GFXOPT_MIPDETAIL] == SETTING_MEDIUM)
			gNoHighDetail = 1;
		else if (s_curGraphics[GFXOPT_MIPDETAIL] == SETTING_HIGH)
			gNoHighDetail = 0;
	}
	s_curGraphics[GFXOPT_GAMMA] = gConSlider[SLIDER_GAMMA].value;
	if (s_curGraphics[GFXOPT_GAMMA] != s_lastGraphics[GFXOPT_GAMMA]) {
		s_GammaSave = s_curGraphics[GFXOPT_GAMMA];
		if (g_WarnIsOk)
			D6WarnSpoke(configstr[41], gStatusPCIdx, MSGREQ_STATUS);
	}
	s_curGraphics[GFXOPT_VIEWDIST] = gConSlider[SLIDER_VIEWDIST].value;
	if (s_curGraphics[GFXOPT_VIEWDIST] != s_lastGraphics[GFXOPT_VIEWDIST]) {
		distance = s_curGraphics[GFXOPT_VIEWDIST] * 0.01 * 8.0;
		distance += MIN_VIEWDIST;
		if (distance < MIN_VIEWDIST)
			distance = MIN_VIEWDIST;
		if (distance > MAX_VIEWDIST)
			distance = MAX_VIEWDIST;
		gViewDist = distance;
		gSkyType = -1;
		gResetSkyFlag = 1;
	}
	if (s_curGraphics[GFXOPT_POLYGONS] != s_lastGraphics[GFXOPT_POLYGONS]) {
		if (s_curGraphics[GFXOPT_POLYGONS] == POLYGONS_LOWEST)
			g_modelmip_detail = 3;
		else if (s_curGraphics[GFXOPT_POLYGONS] == POLYGONS_LOW)
			g_modelmip_detail = 2;
		else if (s_curGraphics[GFXOPT_POLYGONS] == POLYGONS_MEDIUM)
			g_modelmip_detail = 1;
		else if (s_curGraphics[GFXOPT_POLYGONS] == POLYGONS_HIGH)
			g_modelmip_detail = 0;
	}
	if (s_curGraphics[GFXOPT_TEXTURES] != s_lastGraphics[GFXOPT_TEXTURES]) {
		if (!g_CurSet) {
			if (!g_CardFlag) {
				if (s_curGraphics[GFXOPT_TEXTURES] == SETTING_LOW)
					g_modtexmip = 2;
				else if (s_curGraphics[GFXOPT_TEXTURES] == SETTING_MEDIUM)
					g_modtexmip = 1;
				else if (s_curGraphics[GFXOPT_TEXTURES] == SETTING_HIGH)
					g_modtexmip = 0;
			} else
				g_modtexmip = 0;
		}
		if (g_WarnIsOk)
			D6WarnSpoke(configstr[42], gStatusPCIdx, MSGREQ_STATUS);
	}
	if (s_curGraphics[GFXOPT_DRIVER] != s_lastGraphics[GFXOPT_DRIVER] && g_WarnIsOk)
		D6WarnSpoke(configstr[43], gStatusPCIdx, MSGREQ_STATUS);
	g_WarnIsOk = 0;
	GraphicsOptions_Query();
	GraphicsOptions_SetToCurrent();
	ConfigOptions_Write();
}

void GraphicsOptions_SetDefaults(unsigned preset, int driver)
{
	switch (preset) {
	case SETTING_LOW: memcpy(s_curGraphics, s_defGraphicsLow, sizeof(s_curGraphics)); break;
	case SETTING_MEDIUM: memcpy(s_curGraphics, s_defGraphicsMedium, sizeof(s_curGraphics)); break;
	case SETTING_HIGH: memcpy(s_curGraphics, s_defGraphicsHigh, sizeof(s_curGraphics)); break;
	}
	s_curGraphics[GFXOPT_DRIVER] = driver;
	if (!driver) {
		if (preset == SETTING_HIGH)
			s_curGraphics[GFXOPT_MIPDETAIL] = SETTING_MEDIUM;
		if (preset == SETTING_MEDIUM)
			s_curGraphics[GFXOPT_TEXTURES] = SETTING_HIGH;
	}
	SetSliderByPct(&gConSlider[SLIDER_GAMMA], s_curGraphics[GFXOPT_GAMMA], 1.0, 0);
	SetSliderByPct(&gConSlider[SLIDER_VIEWDIST], s_curGraphics[GFXOPT_VIEWDIST], 1.0, 0);
	GraphicsOptions_Update();
}

void GameOptions_Init(void)
{
	gConSlider[SLIDER_GAMESPEED].x = 443;
	gConSlider[SLIDER_GAMESPEED].y = 303;
	gConSlider[SLIDER_GAMESPEED].start = 395;
}

void GameOptions_SetToCurrent(void)
{
	if (g_CurSet) {
		gConDroplist[DROPLIST_SETTING]->selection = s_curGame[GAMEOPT_SETTING];
		gConDroplist[DROPLIST_SPAWNFREQ]->selection = s_curGame[GAMEOPT_SPAWNFREQ];
		gConDroplist[DROPLIST_DIFFICULTY]->selection = s_curGame[GAMEOPT_DIFFICULTY];
		gConDroplist[DROPLIST_SAFEGUARD]->selection = s_curGame[GAMEOPT_SAFEGUARD];
		gConDroplist[DROPLIST_MOVEARROWS]->selection = s_curGame[GAMEOPT_MOVEARROWS];
		gConDroplist[DROPLIST_HELPCURSORS]->selection = s_curGame[GAMEOPT_HELPCURSORS];
	}
	SetSliderByPct(&gConSlider[SLIDER_GAMESPEED], s_curGame[GAMEOPT_SPEED], 0.1, 0);
}

void GameOptions_Query(void)
{
	memcpy(s_lastGame, s_curGame, sizeof(s_lastGame));
}

void GameOptions_Update(void)
{
	float previous;
	long clock;

	if (s_curGame[GAMEOPT_HELPCURSORS] != s_lastGame[GAMEOPT_HELPCURSORS])
		gHelpCursors = s_curGame[GAMEOPT_HELPCURSORS];
	if (s_curGame[GAMEOPT_DIFFICULTY] != s_lastGame[GAMEOPT_DIFFICULTY] && !gMultiPlayer)
		gMonsterDifficulty = s_curGame[GAMEOPT_DIFFICULTY];
	if (s_curGame[GAMEOPT_SPAWNFREQ] != s_lastGame[GAMEOPT_SPAWNFREQ] && !gMultiPlayer)
		gMonsterSpawnFreq = s_curGame[GAMEOPT_SPAWNFREQ];
	if (s_curGame[GAMEOPT_SAFEGUARD] != s_lastGame[GAMEOPT_SAFEGUARD] && !gMultiPlayer)
		gSafeMode = SAFEMODE_SAFE - s_curGame[GAMEOPT_SAFEGUARD];
	if (s_curGame[GAMEOPT_MOVEARROWS] != s_lastGame[GAMEOPT_MOVEARROWS])
		gMoveArrowFlag = s_curGame[GAMEOPT_MOVEARROWS];
	s_curGame[GAMEOPT_SPEED] = gConSlider[SLIDER_GAMESPEED].value;
	if (s_curGame[GAMEOPT_SPEED] != s_lastGame[GAMEOPT_SPEED]) {
		clock = s_curGame[GAMEOPT_SPEED] * 0.1 * 900.0;
		clock += MIN_PHASECLOCK;
		if (clock < MIN_PHASECLOCK)
			clock = MIN_PHASECLOCK;
		if (clock > MAX_PHASECLOCK)
			clock = MAX_PHASECLOCK;
		g_CFGPhaseClock = clock;
		if (!gMultiPlayer) {
			previous = UserPhaseMult;
			UserPhaseMult = (float)clock * clock;
			UserPhaseClock = clock;
			if (gPCStatusFlag == 1)
				ModifyPhaseClock(previous);
		}
	}
	GameOptions_Query();
	GameOptions_SetToCurrent();
	ConfigOptions_Write();
}

void GameOptions_SetDefaults(unsigned preset)
{
	switch (preset) {
	case SETTING_LOW: memcpy(s_curGame, s_defGameLow, sizeof(s_curGame)); break;
	case SETTING_MEDIUM: memcpy(s_curGame, s_defGameMedium, sizeof(s_curGame)); break;
	case SETTING_HIGH: memcpy(s_curGame, s_defGameHigh, sizeof(s_curGame)); break;
	}
	SetSliderByPct(&gConSlider[SLIDER_GAMESPEED], s_curGame[GAMEOPT_SPEED], 0.1, 0);
	GameOptions_Update();
}

int GetKeyFieldInverse(unsigned field, char *name)
{
	switch (field) {
	case KEYOP_FORWARD: strcpy(name, "\"+forward\""); break;
	case KEYOP_BACK: strcpy(name, "\"+back\""); break;
	case KEYOP_MOVERIGHT: strcpy(name, "\"+moveright\""); break;
	case KEYOP_MOVELEFT: strcpy(name, "\"+moveleft\""); break;
	case KEYOP_LOOKRIGHT: strcpy(name, "\"+lookright\""); break;
	case KEYOP_LOOKLEFT: strcpy(name, "\"+lookleft\""); break;
	case KEYOP_LOOKUP: strcpy(name, "\"+lookup\""); break;
	case KEYOP_LOOKDOWN: strcpy(name, "\"+lookdown\""); break;
	case KEYOP_CENTERVIEW: strcpy(name, "\"centerview\""); break;
	case KEYOP_RUN: strcpy(name, "\"+run\""); break;
	case KEYOP_JUMP: strcpy(name, "\"+jump\""); break;
	case KEYOP_FLY: strcpy(name, "\"fly\""); break;
	case KEYOP_SAFEMODE: strcpy(name, "\"+safemode_override\""); break;
	case KEYOP_CAMLEFT: strcpy(name, "\"+cam_swingleft\""); break;
	case KEYOP_CAMRIGHT: strcpy(name, "\"+cam_swingright\""); break;
	case KEYOP_CAMLOCK: strcpy(name, "\"cam_swinglock\""); break;
	case KEYOP_CAMTOGGLE: strcpy(name, "\"cam_toggle\""); break;
	case KEYOP_PAUSE: strcpy(name, "\"pause\""); break;
	case KEYOP_VIEWDISTIN: strcpy(name, "\"+viewdistin\""); break;
	case KEYOP_VIEWDISTOUT: strcpy(name, "\"+viewdistout\""); break;
	case KEYOP_VIEWRES: strcpy(name, "\"viewres\""); break;
	case KEYOP_WIZARDEYE: strcpy(name, "\"wizardeye\""); break;
	case KEYOP_TURNBASE: strcpy(name, "\"realtime_turnbase\""); break;
	case KEYOP_YAXIS: strcpy(name, "\"+Y_axis_toggle\""); break;
	case KEYOP_PASS: strcpy(name, "\"pass\""); break;
	case KEYOP_TALK: strcpy(name, "\"hotkey_talk\""); break;
	case KEYOP_FIGHT: strcpy(name, "\"hotkey_fight\""); break;
	case KEYOP_SPELL: strcpy(name, "\"hotkey_spell\""); break;
	case KEYOP_THIEF: strcpy(name, "\"hotkey_thief\""); break;
	case KEYOP_USE: strcpy(name, "\"hotkey_use\""); break;
	case KEYOP_DRAG: strcpy(name, "\"hotkey_drag\""); break;
	case KEYOP_ORDERS: strcpy(name, "\"hotkey_orders\""); break;
	case KEYOP_CAMMOVE: strcpy(name, "\"+cam_move\""); break;
	case KEYOP_CAMZOOMIN: strcpy(name, "\"+cam_zoomin\""); break;
	case KEYOP_CAMZOOMOUT: strcpy(name, "\"+cam_zoomout\""); break;
	default: return 0;
	}
	return 1;
}

int GetKeyField(const char *name)
{
	if (!strcmp(name, "+forward"))
		return KEYOP_FORWARD;
	if (!strcmp(name, "+back"))
		return KEYOP_BACK;
	if (!strcmp(name, "+moveright"))
		return KEYOP_MOVERIGHT;
	if (!strcmp(name, "+moveleft"))
		return KEYOP_MOVELEFT;
	if (!strcmp(name, "+lookright"))
		return KEYOP_LOOKRIGHT;
	if (!strcmp(name, "+lookleft"))
		return KEYOP_LOOKLEFT;
	if (!strcmp(name, "+lookup"))
		return KEYOP_LOOKUP;
	if (!strcmp(name, "+lookdown"))
		return KEYOP_LOOKDOWN;
	if (!strcmp(name, "centerview"))
		return KEYOP_CENTERVIEW;
	if (!strcmp(name, "+run"))
		return KEYOP_RUN;
	if (!strcmp(name, "+jump"))
		return KEYOP_JUMP;
	if (!strcmp(name, "fly"))
		return KEYOP_FLY;
	if (!strcmp(name, "+safemode_override"))
		return KEYOP_SAFEMODE;
	if (!strcmp(name, "+cam_swingleft"))
		return KEYOP_CAMLEFT;
	if (!strcmp(name, "+cam_swingright"))
		return KEYOP_CAMRIGHT;
	if (!strcmp(name, "cam_swinglock"))
		return KEYOP_CAMLOCK;
	if (!strcmp(name, "cam_toggle"))
		return KEYOP_CAMTOGGLE;
	if (!strcmp(name, "pause"))
		return KEYOP_PAUSE;
	if (!strcmp(name, "+viewdistin"))
		return KEYOP_VIEWDISTIN;
	if (!strcmp(name, "+viewdistout"))
		return KEYOP_VIEWDISTOUT;
	if (!strcmp(name, "viewres"))
		return KEYOP_VIEWRES;
	if (!strcmp(name, "wizardeye"))
		return KEYOP_WIZARDEYE;
	if (!strcmp(name, "realtime_turnbase"))
		return KEYOP_TURNBASE;
	if (!strcmp(name, "+Y_axis_toggle"))
		return KEYOP_YAXIS;
	if (!strcmp(name, "pass"))
		return KEYOP_PASS;
	if (!strcmp(name, "hotkey_talk"))
		return KEYOP_TALK;
	if (!strcmp(name, "hotkey_fight"))
		return KEYOP_FIGHT;
	if (!strcmp(name, "hotkey_spell"))
		return KEYOP_SPELL;
	if (!strcmp(name, "hotkey_thief"))
		return KEYOP_THIEF;
	if (!strcmp(name, "hotkey_use"))
		return KEYOP_USE;
	if (!strcmp(name, "hotkey_drag"))
		return KEYOP_DRAG;
	if (!strcmp(name, "hotkey_orders"))
		return KEYOP_ORDERS;
	if (!strcmp(name, "+cam_move"))
		return KEYOP_CAMMOVE;
	if (!strcmp(name, "+cam_zoomin"))
		return KEYOP_CAMZOOMIN;
	if (!strcmp(name, "+cam_zoomout"))
		return KEYOP_CAMZOOMOUT;
	return -1;
}

#define INIT_KEY_ROW(idx, str, line) do { \
	KeyBinding *row = &gKeyList[idx]; \
	strcpy(row->label, keyfigstr[str]); \
	row->x = 290; \
	row->y = (line); \
	row->active[0] = 0; \
	row->active[1] = 0; \
} while (0)

void KeyboardOptions_Init(void)
{
	INIT_KEY_ROW(KEYOP_FORWARD, 2, 166);
	INIT_KEY_ROW(KEYOP_BACK, 3, gKeyList[KEYOP_FORWARD].y + 14);
	INIT_KEY_ROW(KEYOP_MOVERIGHT, 4, gKeyList[KEYOP_BACK].y + 14);
	INIT_KEY_ROW(KEYOP_MOVELEFT, 5, gKeyList[KEYOP_MOVERIGHT].y + 14);
	INIT_KEY_ROW(KEYOP_LOOKRIGHT, 6, gKeyList[KEYOP_MOVELEFT].y + 14);
	INIT_KEY_ROW(KEYOP_LOOKLEFT, 7, gKeyList[KEYOP_LOOKRIGHT].y + 14);
	INIT_KEY_ROW(KEYOP_LOOKUP, 8, gKeyList[KEYOP_LOOKLEFT].y + 14);
	INIT_KEY_ROW(KEYOP_LOOKDOWN, 9, gKeyList[KEYOP_LOOKUP].y + 14);
	INIT_KEY_ROW(KEYOP_CENTERVIEW, 10, gKeyList[KEYOP_LOOKDOWN].y + 14);
	INIT_KEY_ROW(KEYOP_RUN, 11, gKeyList[KEYOP_CENTERVIEW].y + 14);
	INIT_KEY_ROW(KEYOP_JUMP, 12, gKeyList[KEYOP_RUN].y + 14);
	INIT_KEY_ROW(KEYOP_SAFEMODE, 25, gKeyList[KEYOP_JUMP].y + 14);
	INIT_KEY_ROW(KEYOP_VIEWDISTIN, 18, 138);
	INIT_KEY_ROW(KEYOP_VIEWDISTOUT, 19, gKeyList[KEYOP_VIEWDISTIN].y + 14);
	INIT_KEY_ROW(KEYOP_VIEWRES, 20, gKeyList[KEYOP_VIEWDISTOUT].y + 14);
	INIT_KEY_ROW(KEYOP_YAXIS, 21, gKeyList[KEYOP_VIEWRES].y + 14);
	INIT_KEY_ROW(KEYOP_PAUSE, 22, gKeyList[KEYOP_YAXIS].y + 14);
	INIT_KEY_ROW(KEYOP_WIZARDEYE, 23, gKeyList[KEYOP_PAUSE].y + 14);
	INIT_KEY_ROW(KEYOP_TURNBASE, 24, gKeyList[KEYOP_WIZARDEYE].y + 14);
	INIT_KEY_ROW(KEYOP_PASS, 26, gKeyList[KEYOP_TURNBASE].y + 14);
	INIT_KEY_ROW(KEYOP_FIGHT, 28, 138);
	INIT_KEY_ROW(KEYOP_SPELL, 29, gKeyList[KEYOP_FIGHT].y + 14);
	INIT_KEY_ROW(KEYOP_THIEF, 30, gKeyList[KEYOP_SPELL].y + 14);
	INIT_KEY_ROW(KEYOP_TALK, 27, gKeyList[KEYOP_THIEF].y + 14);
	INIT_KEY_ROW(KEYOP_USE, 31, gKeyList[KEYOP_TALK].y + 14);
	INIT_KEY_ROW(KEYOP_DRAG, 32, gKeyList[KEYOP_USE].y + 14);
	INIT_KEY_ROW(KEYOP_ORDERS, 33, gKeyList[KEYOP_DRAG].y + 14);
}

void KeyboardOptions_SetToCurrent(void)
{
	Binding *binding;
	int item, count, field;
	char *word, commands[8][128], line[128], token[32];

	for (binding = cmd_bindings; binding; binding = binding->next) {
		if (binding->key >= K_MOUSE1)
			continue;
		strcpy(line, binding->command);
		for (count = 0, word = strtok(line, ";"); word; word = strtok(0, ";"))
			strcpy(commands[count++], word);
		if (!count || !ConLex_GetString(commands[0], token))
			continue;
		field = GetKeyField(token);
		if (field == -1)
			continue;
		item = GetKeyItemNum(binding->key);
		if (item == -1)
			continue;
		WipeKeyAssignment(binding->key);
		if (gKeyList[field].active[0]) {
			gKeyList[field].key[1] = gKeyList[field].key[0];
			gKeyList[field].active[1] = 1;
		}
		gKeyList[field].key[0] = binding->key;
		gKeyList[field].active[0] = 1;
	}
	if (!g_mouse_X_axis)
		gConDroplist[DROPLIST_XAXIS]->selection = 0;
	else
		gConDroplist[DROPLIST_XAXIS]->selection = 1;
	if (!g_mouse_Y_axis)
		gConDroplist[DROPLIST_YAXIS]->selection = 0;
	else
		gConDroplist[DROPLIST_YAXIS]->selection = 1;
}

void KeyboardOptions_Update(void)
{
	char name[128], action[128], command[256];
	KeyBinding *binding;
	int i, j;

	KeyBind_Wipe();
	ConLex_Process("exec autoexec.kbd", 0);
	for (i = 0, binding = gKeyList; i < NUM_KEYOPS; i++, binding++)
		if (GetKeyFieldInverse(i, action))
			for (j = 0; j < 2; j++)
				if (binding->active[j] && FetchKeyName(binding->key[j], name)) {
					sprintf(command, "bind %s %s", name, action);
					ConLex_Process(command, 0);
				}
	g_mouse_X_axis = gConDroplist[DROPLIST_XAXIS]->selection != 0;
	g_mouse_Y_axis = gConDroplist[DROPLIST_YAXIS]->selection != 0;
	KeyboardOptions_SetToCurrent();
	ConfigOptions_Write();
}

void KeyboardOptions_SetDefaults(void)
{
	KeyBind_Wipe();
	ConLex_Process("exec autoexec.kbd", 0);
	ConLex_Process("bind K_F2 \"hotkey_spell\"", 0);
	ConLex_Process("bind K_F1 \"hotkey_fight\"", 0);
	ConLex_Process("bind K_RETURN \"hotkey_talk\"", 0);
	ConLex_Process("bind K_F3 \"hotkey_thief\"", 0);
	ConLex_Process("bind K_F4 \"hotkey_use\"", 0);
	ConLex_Process("bind K_F5 \"hotkey_drag\"", 0);
	ConLex_Process("bind K_F6 \"hotkey_orders\"", 0);
	ConLex_Process("bind K_SPACE \"pass\"", 0);
	ConLex_Process("bind K_TAB \"+Y_axis_toggle\"", 0);
	ConLex_Process("bind t \"realtime_turnbase\"", 0);
	ConLex_Process("bind w \"wizardeye\"", 0);
	ConLex_Process("bind r \"viewres\"", 0);
	ConLex_Process("bind K_ADD \"+viewdistout\"", 0);
	ConLex_Process("bind K_SUBTRACT \"+viewdistin\"", 0);
	ConLex_Process("bind p \"pause\"", 0);
	ConLex_Process("bind K_LCONTROL \"+safemode_override\"", 0);
	ConLex_Process("bind K_RCONTROL \"+safemode_override\"", 0);
	ConLex_Process("bind K_NUMPAD0 \"+jump\"", 0);
	ConLex_Process("bind K_LSHIFT \"+run\"", 0);
	ConLex_Process("bind K_RSHIFT \"+run\"", 0);
	ConLex_Process("bind K_NUMPAD5 \"centerview\"", 0);
	ConLex_Process("bind K_PGDN \"+lookdown\"", 0);
	ConLex_Process("bind K_NUMPAD3 \"+lookdown\"", 0);
	ConLex_Process("bind K_PGUP \"+lookup\"", 0);
	ConLex_Process("bind K_NUMPAD9 \"+lookup\"", 0);
	ConLex_Process("bind K_NUMPAD4 \"+lookleft\"", 0);
	ConLex_Process("bind K_NUMPAD6 \"+lookright\"", 0);
	ConLex_Process("bind K_LEFT \"+moveleft\"", 0);
	ConLex_Process("bind K_NUMPAD7 \"+moveleft\"", 0);
	ConLex_Process("bind K_RIGHT \"+moveright\"", 0);
	ConLex_Process("bind K_NUMPAD1 \"+moveright\"", 0);
	ConLex_Process("bind K_NUMPAD2 \"+back\"", 0);
	ConLex_Process("bind K_DOWN \"+back\"", 0);
	ConLex_Process("bind K_NUMPAD8 \"+forward\"", 0);
	ConLex_Process("bind K_UP \"+forward\"", 0);
	g_mouse_X_axis = 0;
	g_mouse_Y_axis = 0;
	KeyboardOptions_SetToCurrent();
}

#define CONFIG_FIELD(action, x, y, width, height) { \
	buttX[field] = (x); \
	buttY[field] = (y); \
	buttVal[field] = (action); \
	SetMField(buttX[field], buttY[field], buttX[field] + (width), buttY[field] + (height)); \
	field++; \
}

int ConFig_SetMFields_Sound(int field)
{
	gConFButtI = field;
	CONFIG_FIELD(CONFOP_EXIT, 105, 342, 29, 29);
	CONFIG_FIELD(CONFOP_DEFAULTS, 277, 346, 88, 22);
	CONFIG_FIELD(CONFOP_GRAPHICS, 127, 54, 104, 29);
	CONFIG_FIELD(CONFOP_SOUND, 127, 86, 104, 29);
	CONFIG_FIELD(CONFOP_GAME, 258, 54, 104, 29);
	CONFIG_FIELD(CONFOP_KEYBOARD, 258, 86, 104, 29);
	CONFIG_FIELD(CONFOP_MASTERSLIDER, gConSlider[VOLUME_MASTER].x, gConSlider[VOLUME_MASTER].y, 17, 20);
	CONFIG_FIELD(CONFOP_MUSICSLIDER, gConSlider[VOLUME_MUSIC].x, gConSlider[VOLUME_MUSIC].y, 17, 20);
	CONFIG_FIELD(CONFOP_SPEECHSLIDER, gConSlider[VOLUME_SPEECH].x, gConSlider[VOLUME_SPEECH].y, 17, 20);
	CONFIG_FIELD(CONFOP_EFFECTSSLIDER, gConSlider[VOLUME_EFFECTS].x, gConSlider[VOLUME_EFFECTS].y, 17, 20);
	CONFIG_FIELD(CONFOP_AMBIENTSLIDER, gConSlider[VOLUME_AMBIENT].x, gConSlider[VOLUME_AMBIENT].y, 17, 20);
	gConFButtN = field - gConFButtI;
	return field;
}

int ConFig_SetMFields_Graphics(int field)
{
	gConFButtI = field;
	if (gActiveDropList == -1)
		CONFIG_FIELD(CONFOP_EXIT, 105, 342, 29, 29);
	if (gActiveDropList == -1)
		CONFIG_FIELD(CONFOP_DEFAULTS, 277, 346, 88, 22);
	if (gActiveDropList == -1)
		CONFIG_FIELD(CONFOP_GRAPHICS, 127, 54, 104, 29);
	if (gActiveDropList == -1)
		CONFIG_FIELD(CONFOP_SOUND, 127, 86, 104, 29);
	if (gActiveDropList == -1)
		CONFIG_FIELD(CONFOP_GAME, 258, 54, 104, 29);
	if (gActiveDropList == -1)
		CONFIG_FIELD(CONFOP_KEYBOARD, 258, 86, 104, 29);
	if (gActiveDropList == -1)
		CONFIG_FIELD(CONFOP_GAMMASLIDER, gConSlider[SLIDER_GAMMA].x, gConSlider[SLIDER_GAMMA].y, 17, 20);
	if (gActiveDropList == -1)
		CONFIG_FIELD(CONFOP_VIEWDISTSLIDER, gConSlider[SLIDER_VIEWDIST].x, gConSlider[SLIDER_VIEWDIST].y, 17, 20);
	field = SetDropListFields(field, DROPLIST_RESOLUTION, CONFOP_RESOLUTIONMENU, CONFOP_RESOLUTIONBUTTON);
	field = SetDropListFields(field, DROPLIST_QUALITY, CONFOP_QUALITYMENU, CONFOP_QUALITYBUTTON);
	field = SetDropListFields(field, DROPLIST_DRIVER, CONFOP_DRIVERMENU, CONFOP_DRIVERBUTTON);
	field = SetDropListFields(field, DROPLIST_MIPMAPS, CONFOP_MIPMAPSMENU, CONFOP_MIPMAPSBUTTON);
	field = SetDropListFields(field, DROPLIST_LIGHTING, CONFOP_LIGHTINGMENU, CONFOP_LIGHTINGBUTTON);
	field = SetDropListFields(field, DROPLIST_MIPDETAIL, CONFOP_MIPDETAILMENU, CONFOP_MIPDETAILBUTTON);
	field = SetDropListFields(field, DROPLIST_POLYGONS, CONFOP_POLYGONSMENU, CONFOP_POLYGONSBUTTON);
	field = SetDropListFields(field, DROPLIST_TEXTURES, CONFOP_TEXTURESMENU, CONFOP_TEXTURESBUTTON);
	gConFButtN = field - gConFButtI;
	return field;
}

int ConFig_SetMFields_Game(int field)
{
	gConFButtI = field;
	if (gActiveDropList == -1)
		CONFIG_FIELD(CONFOP_EXIT, 105, 342, 29, 29);
	if (gActiveDropList == -1)
		CONFIG_FIELD(CONFOP_DEFAULTS, 277, 346, 88, 22);
	if (gActiveDropList == -1)
		CONFIG_FIELD(CONFOP_GRAPHICS, 127, 54, 104, 29);
	if (gActiveDropList == -1)
		CONFIG_FIELD(CONFOP_SOUND, 127, 86, 104, 29);
	if (gActiveDropList == -1)
		CONFIG_FIELD(CONFOP_GAME, 258, 54, 104, 29);
	if (gActiveDropList == -1)
		CONFIG_FIELD(CONFOP_KEYBOARD, 258, 86, 104, 29);
	if (gActiveDropList == -1)
		CONFIG_FIELD(CONFOP_RESETADVENTURES, 418, 138, 88, 22);
	if (gActiveDropList == -1)
		CONFIG_FIELD(CONFOP_SPEEDSLIDER, gConSlider[SLIDER_GAMESPEED].x, gConSlider[SLIDER_GAMESPEED].y, 17, 20);
	field = SetDropListFields(field, DROPLIST_SETTING, CONFOP_SETTINGMENU, CONFOP_SETTINGBUTTON);
	field = SetDropListFields(field, DROPLIST_SPAWNFREQ, CONFOP_SPAWNFREQMENU, CONFOP_SPAWNFREQBUTTON);
	field = SetDropListFields(field, DROPLIST_DIFFICULTY, CONFOP_DIFFICULTYMENU, CONFOP_DIFFICULTYBUTTON);
	field = SetDropListFields(field, DROPLIST_SAFEGUARD, CONFOP_SAFEGUARDMENU, CONFOP_SAFEGUARDBUTTON);
	field = SetDropListFields(field, DROPLIST_MOVEARROWS, CONFOP_MOVEARROWSMENU, CONFOP_MOVEARROWSBUTTON);
	field = SetDropListFields(field, DROPLIST_HELPCURSORS, CONFOP_HELPCURSORSMENU, CONFOP_HELPCURSORSBUTTON);
	gConFButtN = field - gConFButtI;
	return field;
}

#define KEY_FIELD(i) CONFIG_FIELD(CONFOP_KEYS + (i), gKeyList[i].x, gKeyList[i].y, 140, 12)

int ConFig_SetMFields_Keyboard(int field)
{
	gConFButtI = field;
	if (gActiveDropList == -1) {
		CONFIG_FIELD(CONFOP_EXIT, 105, 342, 29, 29);
		CONFIG_FIELD(CONFOP_DEFAULTS, 277, 346, 88, 22);
		CONFIG_FIELD(CONFOP_GRAPHICS, 127, 54, 104, 29);
		CONFIG_FIELD(CONFOP_SOUND, 127, 86, 104, 29);
		CONFIG_FIELD(CONFOP_GAME, 258, 54, 104, 29);
		CONFIG_FIELD(CONFOP_KEYBOARD, 258, 86, 104, 29);
	}
	if (gKeyCurScreen == KEYSCREEN_MOVEMENT) {
		if (gActiveDropList == -1) {
			CONFIG_FIELD(CONFOP_NEXTSCREEN, 455, 342, 29, 29);
			KEY_FIELD(KEYOP_FORWARD);
			KEY_FIELD(KEYOP_BACK);
			KEY_FIELD(KEYOP_MOVERIGHT);
			KEY_FIELD(KEYOP_MOVELEFT);
			KEY_FIELD(KEYOP_LOOKRIGHT);
			KEY_FIELD(KEYOP_LOOKLEFT);
			KEY_FIELD(KEYOP_LOOKUP);
			KEY_FIELD(KEYOP_LOOKDOWN);
			KEY_FIELD(KEYOP_CENTERVIEW);
			KEY_FIELD(KEYOP_RUN);
			KEY_FIELD(KEYOP_JUMP);
			KEY_FIELD(KEYOP_SAFEMODE);
		}
		field = SetDropListFields(field, DROPLIST_XAXIS, CONFOP_XAXISMENU, CONFOP_XAXISBUTTON);
		field = SetDropListFields(field, DROPLIST_YAXIS, CONFOP_YAXISMENU, CONFOP_YAXISBUTTON);
	} else if (gKeyCurScreen == KEYSCREEN_VIEW) {
		if (gActiveDropList == -1) {
			CONFIG_FIELD(CONFOP_NEXTSCREEN, 455, 342, 29, 29);
			CONFIG_FIELD(CONFOP_PREVSCREEN, 415, 342, 29, 29);
			KEY_FIELD(KEYOP_PAUSE);
			KEY_FIELD(KEYOP_VIEWDISTIN);
			KEY_FIELD(KEYOP_VIEWDISTOUT);
			KEY_FIELD(KEYOP_VIEWRES);
			KEY_FIELD(KEYOP_WIZARDEYE);
			KEY_FIELD(KEYOP_TURNBASE);
			KEY_FIELD(KEYOP_YAXIS);
			KEY_FIELD(KEYOP_PASS);
		}
	} else if (gKeyCurScreen == KEYSCREEN_HOTKEYS) {
		if (gActiveDropList == -1) {
			CONFIG_FIELD(CONFOP_PREVSCREEN, 415, 342, 29, 29);
			KEY_FIELD(KEYOP_FIGHT);
			KEY_FIELD(KEYOP_SPELL);
			KEY_FIELD(KEYOP_THIEF);
			KEY_FIELD(KEYOP_TALK);
			KEY_FIELD(KEYOP_USE);
			KEY_FIELD(KEYOP_DRAG);
			KEY_FIELD(KEYOP_ORDERS);
		}
	}
	gConFButtN = field - gConFButtI;
	return field;
}

void ConFig_Draw_Backdrop(int full, int redraw)
{
	Bmp16 *bitmap;
	Point pos;

	if (!gConFDrop || gLoadedCurFDrop != gCurFDrop) {
		if (gConFDrop) {
			Bitmap_Free(gConFDrop);
			gConFDrop = 0;
		}
		switch (gCurFDrop) {
		case CONFPAGE_SOUND: gConFDrop = Bmp16_LoadFromBMP("config/cfg_snd.BMP"); break;
		case CONFPAGE_GRAPHICS: gConFDrop = Bmp16_LoadFromBMP("config/cfg_gfx.BMP"); break;
		case CONFPAGE_GAME: gConFDrop = Bmp16_LoadFromBMP("config/cfg_game.BMP"); break;
		case CONFPAGE_KEYBOARD: gConFDrop = Bmp16_LoadFromBMP("config/cfg_key.BMP"); break;
		}
		gLoadedCurFDrop = gCurFDrop;
	}
	bitmap = gConFDrop;
	if (full) {
		pos.x = 100;
		pos.y = 0;
		D6_Bitmap_Draw16(bitmap, gCanvas, pos);
	} else {
		D6_Bitmap_DrawArea16(bitmap, 0, 0, 291, 121, gCanvas, 100, 0);
		D6_Bitmap_DrawArea16(bitmap, 0, 121, 440, 253, gCanvas, 100, 121);
	}
}

#define DRAW_CONFIG_BUTTON(pos, index, left, top, draw) do { \
	(pos).x = (left); \
	(pos).y = (top); \
	Button_SetPosition(gConFButt[index], (pos)); \
	draw(gConFButt[index]); \
} while (0)

#define DRAW_CONFIG_PAGE(pos, redraw) do { \
	gMyClipL = 0; \
	gMyClipR = SCREEN_WIDTH; \
	gMyClipT = 0; \
	gMyClipB = SCREEN_HEIGHT; \
	ConFig_Draw_Backdrop(0, (redraw)); \
	DRAW_CONFIG_BUTTON(pos, CONFOP_EXIT, 105, 342, Button_XDraw); \
	DRAW_CONFIG_BUTTON(pos, CONFOP_DEFAULTS, 277, 346, Button_Draw); \
} while (0)

#define DRAW_SLIDER_THUMB(pos, index) do { \
	(pos).x = gConSlider[index].x; \
	(pos).y = gConSlider[index].y; \
	D6_Bitmap_XDraw16(gConSliderBmp, gCanvas, (pos)); \
} while (0)

#define DRAW_SLIDER_VALUE(pos, index, left, top, scale) do { \
	(pos).x = (left); \
	(pos).y = (top); \
	DrawSliderBoxData((pos), (index), (scale), 0); \
} while (0)

void ConFig_Draw_Sound(int redraw)
{
	Point pos;

	DRAW_CONFIG_PAGE(pos, redraw);
	DRAW_SLIDER_THUMB(pos, VOLUME_MASTER);
	DRAW_SLIDER_VALUE(pos, VOLUME_MASTER, 302, 179, 1.0);
	DRAW_SLIDER_THUMB(pos, VOLUME_MUSIC);
	DRAW_SLIDER_VALUE(pos, VOLUME_MUSIC, 192, 242, 1.0);
	DRAW_SLIDER_THUMB(pos, VOLUME_SPEECH);
	DRAW_SLIDER_VALUE(pos, VOLUME_SPEECH, 194, 316, 1.0);
	DRAW_SLIDER_THUMB(pos, VOLUME_EFFECTS);
	DRAW_SLIDER_VALUE(pos, VOLUME_EFFECTS, 408, 242, 1.0);
	DRAW_SLIDER_THUMB(pos, VOLUME_AMBIENT);
	DRAW_SLIDER_VALUE(pos, VOLUME_AMBIENT, 409, 317, 1.0);
}

void ConFig_Draw_Graphics(int redraw)
{
	Point pos;

	DRAW_CONFIG_PAGE(pos, redraw);
	DrawDropList(gConDroplist[DROPLIST_RESOLUTION]);
	DrawDropList(gConDroplist[DROPLIST_QUALITY]);
	DrawDropList(gConDroplist[DROPLIST_DRIVER]);
	DrawDropList(gConDroplist[DROPLIST_MIPMAPS]);
	DrawDropList(gConDroplist[DROPLIST_LIGHTING]);
	DrawDropList(gConDroplist[DROPLIST_MIPDETAIL]);
	DrawDropList(gConDroplist[DROPLIST_POLYGONS]);
	DrawDropList(gConDroplist[DROPLIST_TEXTURES]);
	DRAW_SLIDER_THUMB(pos, SLIDER_GAMMA);
	DRAW_SLIDER_THUMB(pos, SLIDER_VIEWDIST);
	if (gActiveDropList != -1)
		DrawDropList(gConDroplist[gActiveDropList]);
}

void ConFig_Draw_Game(int redraw)
{
	Point pos;
	Bmp16 *image;

	DRAW_CONFIG_PAGE(pos, redraw);
	DRAW_CONFIG_BUTTON(pos, CONFOP_RESETADVENTURES, 418, 138, Button_Draw);
	if (gPCStatusFlag || (gMultiPlayer && !gController)) {
		image = gConFButt[CONFOP_RESETADVENTURES]->image[BUTTON_UP];
		D6_GhostArea(gCanvas, pos.x + 2, pos.y + 2, image->size.width - 4, image->size.height - 4);
	}
	DrawDropList(gConDroplist[DROPLIST_SETTING]);
	DrawDropList(gConDroplist[DROPLIST_SPAWNFREQ]);
	DrawDropList(gConDroplist[DROPLIST_DIFFICULTY]);
	DrawDropList(gConDroplist[DROPLIST_SAFEGUARD]);
	DrawDropList(gConDroplist[DROPLIST_MOVEARROWS]);
	DrawDropList(gConDroplist[DROPLIST_HELPCURSORS]);
	DRAW_SLIDER_THUMB(pos, SLIDER_GAMESPEED);
	DRAW_SLIDER_VALUE(pos, SLIDER_GAMESPEED, 438, 327, 0.1);
	if (gActiveDropList != -1)
		DrawDropList(gConDroplist[gActiveDropList]);
}

void ConFig_Draw_Keyboard(int redraw)
{
	Point pos;

	DRAW_CONFIG_PAGE(pos, redraw);
	if (gKeyCurScreen == KEYSCREEN_MOVEMENT) {
		DRAW_CONFIG_BUTTON(pos, CONFOP_NEXTSCREEN, 455, 342, Button_XDraw);
		DrawKeyboardItem(KEYOP_FORWARD);
		DrawKeyboardItem(KEYOP_BACK);
		DrawKeyboardItem(KEYOP_MOVERIGHT);
		DrawKeyboardItem(KEYOP_MOVELEFT);
		DrawKeyboardItem(KEYOP_LOOKRIGHT);
		DrawKeyboardItem(KEYOP_LOOKLEFT);
		DrawKeyboardItem(KEYOP_LOOKUP);
		DrawKeyboardItem(KEYOP_LOOKDOWN);
		DrawKeyboardItem(KEYOP_CENTERVIEW);
		DrawKeyboardItem(KEYOP_RUN);
		DrawKeyboardItem(KEYOP_JUMP);
		DrawKeyboardItem(KEYOP_SAFEMODE);
		DrawDropList(gConDroplist[DROPLIST_XAXIS]);
		DrawDropListLabel(gConDroplist[DROPLIST_XAXIS], keyfigstr[0]);
		DrawDropList(gConDroplist[DROPLIST_YAXIS]);
		DrawDropListLabel(gConDroplist[DROPLIST_YAXIS], keyfigstr[1]);
	} else if (gKeyCurScreen == KEYSCREEN_VIEW) {
		DRAW_CONFIG_BUTTON(pos, CONFOP_NEXTSCREEN, 455, 342, Button_XDraw);
		DRAW_CONFIG_BUTTON(pos, CONFOP_PREVSCREEN, 415, 342, Button_XDraw);
		DrawKeyboardItem(KEYOP_PAUSE);
		DrawKeyboardItem(KEYOP_VIEWDISTIN);
		DrawKeyboardItem(KEYOP_VIEWDISTOUT);
		DrawKeyboardItem(KEYOP_VIEWRES);
		DrawKeyboardItem(KEYOP_WIZARDEYE);
		DrawKeyboardItem(KEYOP_TURNBASE);
		DrawKeyboardItem(KEYOP_YAXIS);
		DrawKeyboardItem(KEYOP_PASS);
	} else {
		DRAW_CONFIG_BUTTON(pos, CONFOP_PREVSCREEN, 415, 342, Button_XDraw);
		DrawKeyboardItem(KEYOP_FIGHT);
		DrawKeyboardItem(KEYOP_SPELL);
		DrawKeyboardItem(KEYOP_THIEF);
		DrawKeyboardItem(KEYOP_TALK);
		DrawKeyboardItem(KEYOP_USE);
		DrawKeyboardItem(KEYOP_DRAG);
		DrawKeyboardItem(KEYOP_ORDERS);
	}
	if (gKeyPressLoop) {
		pos.x = 212;
		pos.y = 189;
		D6_Bitmap_Draw16(gKeyDlg, gCanvas, pos);
	}
}

void WipeKeyAssignment(int key)
{
	int i;

	for (i = 0; i < NUM_KEYOPS; i++) {
		if (gKeyList[i].active[1] && gKeyList[i].key[1] == key)
			gKeyList[i].active[1] = 0;
		if (gKeyList[i].active[0] && gKeyList[i].key[0] == key) {
			gKeyList[i].active[0] = 0;
			if (gKeyList[i].active[1]) {
				gKeyList[i].active[1] = 0;
				gKeyList[i].key[0] = gKeyList[i].key[1];
				gKeyList[i].active[0] = 1;
			}
		}
	}
}

void HandleKeyPress(int index, int key)
{
	if (key == DIK_BACK) {
		gKeyList[index].active[1] = 0;
		gKeyList[index].active[0] = 0;
		gKeyPressLoop = 0;
		return;
	}
	if (key == DIK_ESCAPE) {
		gKeyPressLoop = 0;
		return;
	}
	WipeKeyAssignment(key);
	if (gKeyList[index].active[0]) {
		gKeyList[index].key[1] = gKeyList[index].key[0];
		gKeyList[index].active[1] = 1;
	}
	gKeyList[index].key[0] = key;
	gKeyList[index].active[0] = 1;
	gKeyPressLoop = 0;
}

int RunKeyPressLoop(void)
{
	int i;

	for (i = 0; i < NUM_KEYITEMS; i++)
		if (IO_KeyDown(s_keyitems[i].key)) {
			HandleKeyPress(gKeyPressOp, s_keyitems[i].key);
			return 1;
		}
	if (IO_KeyDown(DIK_BACK)) {
		HandleKeyPress(gKeyPressOp, DIK_BACK);
		return 1;
	}
	if (IO_KeyDown(DIK_ESCAPE)) {
		HandleKeyPress(gKeyPressOp, DIK_ESCAPE);
		return 1;
	}
	return 0;
}

int ConFig_HandleKeys(void)
{
	int changed = 0;

	if (GetMouseButton(MOUSEBUTT_LEFT) && gMouseSliding) {
		gConSlider[gSlidingCtrl].x = gMousepos.x + gSlidingOffset[0];
		if (gConSlider[gSlidingCtrl].x < gConSlider[gSlidingCtrl].start)
			gConSlider[gSlidingCtrl].x = gConSlider[gSlidingCtrl].start;
		if (gConSlider[gSlidingCtrl].x > gConSlider[gSlidingCtrl].start + 96)
			gConSlider[gSlidingCtrl].x = gConSlider[gSlidingCtrl].start + 96;
		gConSlider[gSlidingCtrl].value = (int)((gConSlider[gSlidingCtrl].x -
			gConSlider[gSlidingCtrl].start) / 96.0f * 100.0f);
		changed = 1;
	} else if (gMouseSliding) {
		gSliderMBoundOn = 0;
		gMouseSliding = 0;
		changed = 1;
	}
	if (IO_KeyDown(DIK_UP))
		changed = 1;
	if (IO_KeyDown(DIK_DOWN))
		changed = 1;
	if (IO_KeyDown(DIK_LEFT))
		changed = 1;
	if (IO_KeyDown(DIK_RIGHT))
		changed = 1;
	return changed;
}

#define UPDATE_OPTIONS() { \
	GraphicsOptions_Update(); \
	KeyboardOptions_Update(); \
	GameOptions_Update(); \
	SoundOptions_Update(); \
}

#define PRESS_BUTTON(draw) { \
	Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0); \
	Button_SetState(gConFButt[op], BUTTON_DOWN); \
	draw(gConFButt[op]); \
	ConFOpPress[op] = 200; \
}

#define CLICK_OPTION() { \
	Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0); \
	ConFOpPress[op] = 0; \
}

#define CHANGE_PAGE(page) { \
	ConFOpPress[op] = 0; \
	if (gCurFDrop != (page)) { \
		UPDATE_OPTIONS(); \
		Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0); \
		gCurFDrop = (page); \
		changed = 1; \
	} \
}

#define CLICK_SLIDER(slider) { \
	CLICK_OPTION(); \
	GrabSlider(slider); \
	changed = 1; \
}

#define CLICK_KEYFIELD(keyop) { \
	CLICK_OPTION(); \
	gKeyPressLoop = 1; \
	gKeyPressOp = (keyop); \
	changed = 1; \
}

#define CLICK_DROPLIST(list) { \
	CLICK_OPTION(); \
	changed |= HandleDropListButton(list); \
}

int ConFig_DoMouseFieldInput(int hit)
{
	int changed = 0, op, preset;

	if (!GetMouseButton(MOUSEBUTT_LEFT) && gDropFirstPress) {
		gDropFirstPress = 0;
		gDropFirstRelease = 1;
	} else
		gDropFirstRelease = 0;
	if (hit == 0) {
		if ((gProcButtons & PROCBUTT_LEFT) && gActiveDropList != -1) {
			gConDroplist[gActiveDropList]->open = 0;
			gActiveDropList = -1;
			changed = 1;
		}
	} else if (BUTT_FIELD(hit, gConFButtI, gConFButtN)) {
		if (hit > 0) {
			op = buttVal[abs(hit) - 1];
			switch (op) {
			case CONFOP_GRAPHICS: CHANGE_PAGE(CONFPAGE_GRAPHICS); break;
			case CONFOP_SOUND: CHANGE_PAGE(CONFPAGE_SOUND); break;
			case CONFOP_GAME: CHANGE_PAGE(CONFPAGE_GAME); break;
			case CONFOP_KEYBOARD: CHANGE_PAGE(CONFPAGE_KEYBOARD); break;
			case CONFOP_DEFAULTS:
				PRESS_BUTTON(Button_Draw);
				switch (gCurFDrop) {
				case CONFPAGE_SOUND:
					SoundOptions_SetDefaults();
					break;
				case CONFPAGE_GRAPHICS:
					g_WarnIsOk = 1;
					if (!s_curGraphics[GFXOPT_DRIVER])
						GraphicsOptions_SetDefaults(SETTING_MEDIUM, s_curGraphics[GFXOPT_DRIVER]);
					else
						GraphicsOptions_SetDefaults(SETTING_HIGH, s_curGraphics[GFXOPT_DRIVER]);
					break;
				case CONFPAGE_GAME:
					GameOptions_SetDefaults(SETTING_MEDIUM);
					break;
				case CONFPAGE_KEYBOARD:
					KeyboardOptions_SetDefaults();
					break;
				}
				changed = 1;
				break;
			case CONFOP_EXIT:
				PRESS_BUTTON(Button_XDraw);
				UPDATE_OPTIONS();
				s_exitFlag = 1;
				changed = 1;
				break;
			case CONFOP_NEXTSCREEN:
				PRESS_BUTTON(Button_XDraw);
				switch (gCurFDrop) {
				case CONFPAGE_KEYBOARD:
					gKeyCurScreen++;
					break;
				}
				changed = 1;
				break;
			case CONFOP_PREVSCREEN:
				PRESS_BUTTON(Button_XDraw);
				switch (gCurFDrop) {
				case CONFPAGE_KEYBOARD:
					gKeyCurScreen--;
					break;
				}
				changed = 1;
				break;
			case CONFOP_MASTERSLIDER: CLICK_SLIDER(VOLUME_MASTER); break;
			case CONFOP_MUSICSLIDER: CLICK_SLIDER(VOLUME_MUSIC); break;
			case CONFOP_SPEECHSLIDER: CLICK_SLIDER(VOLUME_SPEECH); break;
			case CONFOP_EFFECTSSLIDER: CLICK_SLIDER(VOLUME_EFFECTS); break;
			case CONFOP_AMBIENTSLIDER: CLICK_SLIDER(VOLUME_AMBIENT); break;
			case CONFOP_RESOLUTIONBUTTON: CLICK_DROPLIST(DROPLIST_RESOLUTION); break;
			case CONFOP_RESOLUTIONMENU:
				CLICK_OPTION();
				HandleDropListWindow(DROPLIST_RESOLUTION);
				s_curGraphics[GFXOPT_RESOLUTION] = gDropChoice;
				changed = 1;
				break;
			case CONFOP_QUALITYBUTTON: CLICK_DROPLIST(DROPLIST_QUALITY); break;
			case CONFOP_QUALITYMENU:
				CLICK_OPTION();
				HandleDropListWindow(DROPLIST_QUALITY);
				changed = 1;
				g_WarnIsOk = 1;
				GraphicsOptions_SetDefaults(gDropChoice, s_curGraphics[GFXOPT_DRIVER]);
				break;
			case CONFOP_DRIVERBUTTON: CLICK_DROPLIST(DROPLIST_DRIVER); break;
			case CONFOP_DRIVERMENU:
				CLICK_OPTION();
				HandleDropListWindow(DROPLIST_DRIVER);
				s_curGraphics[GFXOPT_DRIVER] = gDropChoice;
				g_WarnIsOk = 1;
				if (!s_curGraphics[GFXOPT_DRIVER]) {
					GraphicsOptions_SetDefaults(SETTING_MEDIUM, s_curGraphics[GFXOPT_DRIVER]);
					if (s_curGraphics[GFXOPT_MIPDETAIL] > SETTING_MEDIUM) {
						s_curGraphics[GFXOPT_MIPDETAIL] = SETTING_MEDIUM;
						gConDroplist[DROPLIST_MIPDETAIL]->selection = s_curGraphics[GFXOPT_MIPDETAIL];
					}
				} else {
					GraphicsOptions_SetDefaults(SETTING_HIGH, s_curGraphics[GFXOPT_DRIVER]);
					s_curGraphics[GFXOPT_MIPDETAIL] = SETTING_HIGH;
					gConDroplist[DROPLIST_MIPDETAIL]->selection = SETTING_HIGH;
				}
				s_curGraphics[GFXOPT_DRIVER] = gDropChoice;
				changed = 1;
				break;
			case CONFOP_MIPMAPSBUTTON: CLICK_DROPLIST(DROPLIST_MIPMAPS); break;
			case CONFOP_MIPMAPSMENU:
				CLICK_OPTION();
				HandleDropListWindow(DROPLIST_MIPMAPS);
				s_curGraphics[GFXOPT_MIPMAPS] = gDropChoice;
				changed = 1;
				break;
			case CONFOP_LIGHTINGBUTTON: CLICK_DROPLIST(DROPLIST_LIGHTING); break;
			case CONFOP_LIGHTINGMENU:
				CLICK_OPTION();
				HandleDropListWindow(DROPLIST_LIGHTING);
				s_curGraphics[GFXOPT_LIGHTING] = gDropChoice;
				changed = 1;
				break;
			case CONFOP_MIPDETAILBUTTON: CLICK_DROPLIST(DROPLIST_MIPDETAIL); break;
			case CONFOP_MIPDETAILMENU:
				CLICK_OPTION();
				HandleDropListWindow(DROPLIST_MIPDETAIL);
				s_curGraphics[GFXOPT_MIPDETAIL] = gDropChoice;
				changed = 1;
				break;
			case CONFOP_POLYGONSBUTTON: CLICK_DROPLIST(DROPLIST_POLYGONS); break;
			case CONFOP_POLYGONSMENU:
				CLICK_OPTION();
				HandleDropListWindow(DROPLIST_POLYGONS);
				s_curGraphics[GFXOPT_POLYGONS] = gDropChoice;
				changed = 1;
				break;
			case CONFOP_TEXTURESBUTTON: CLICK_DROPLIST(DROPLIST_TEXTURES); break;
			case CONFOP_TEXTURESMENU:
				CLICK_OPTION();
				HandleDropListWindow(DROPLIST_TEXTURES);
				g_WarnIsOk = 1;
				s_curGraphics[GFXOPT_TEXTURES] = gDropChoice;
				changed = 1;
				break;
			case CONFOP_GAMMASLIDER:
				CLICK_OPTION();
				GrabSlider(SLIDER_GAMMA);
				g_WarnIsOk = 1;
				changed = 1;
				break;
			case CONFOP_VIEWDISTSLIDER: CLICK_SLIDER(SLIDER_VIEWDIST); break;
			case CONFOP_RESETADVENTURES:
				if (!gPCStatusFlag && (!gMultiPlayer || gController)) {
					PRESS_BUTTON(Button_Draw);
					D6StatusUpdateWorldView();
					D6Warn(configstr[44]);
					changed = 1;
					if (YNReq(configstr[45])) {
						Card_SetTimerThread(CARDTIMER_START);
						ResetAdventures(1);
						Card_SetTimerThread(CARDTIMER_STOP);
					}
				} else
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
				break;
			case CONFOP_SETTINGBUTTON: CLICK_DROPLIST(DROPLIST_SETTING); break;
			case CONFOP_SETTINGMENU:
				CLICK_OPTION();
				preset = HandleDropListWindow(DROPLIST_SETTING);
				GameOptions_SetDefaults(preset);
				changed = 1;
				break;
			case CONFOP_SPAWNFREQBUTTON: CLICK_DROPLIST(DROPLIST_SPAWNFREQ); break;
			case CONFOP_SPAWNFREQMENU:
				CLICK_OPTION();
				HandleDropListWindow(DROPLIST_SPAWNFREQ);
				s_curGame[GAMEOPT_SPAWNFREQ] = gDropChoice;
				changed = 1;
				break;
			case CONFOP_DIFFICULTYBUTTON: CLICK_DROPLIST(DROPLIST_DIFFICULTY); break;
			case CONFOP_DIFFICULTYMENU:
				CLICK_OPTION();
				s_curGame[GAMEOPT_DIFFICULTY] = HandleDropListWindow(DROPLIST_DIFFICULTY);
				changed = 1;
				break;
			case CONFOP_SAFEGUARDBUTTON: CLICK_DROPLIST(DROPLIST_SAFEGUARD); break;
			case CONFOP_SAFEGUARDMENU:
				CLICK_OPTION();
				s_curGame[GAMEOPT_SAFEGUARD] = HandleDropListWindow(DROPLIST_SAFEGUARD);
				changed = 1;
				break;
			case CONFOP_MOVEARROWSBUTTON: CLICK_DROPLIST(DROPLIST_MOVEARROWS); break;
			case CONFOP_MOVEARROWSMENU:
				CLICK_OPTION();
				s_curGame[GAMEOPT_MOVEARROWS] = HandleDropListWindow(DROPLIST_MOVEARROWS);
				changed = 1;
				break;
			case CONFOP_HELPCURSORSBUTTON: CLICK_DROPLIST(DROPLIST_HELPCURSORS); break;
			case CONFOP_HELPCURSORSMENU:
				CLICK_OPTION();
				HandleDropListWindow(DROPLIST_HELPCURSORS);
				s_curGame[GAMEOPT_HELPCURSORS] = gDropChoice;
				changed = 1;
				break;
			case CONFOP_SPEEDSLIDER: CLICK_SLIDER(SLIDER_GAMESPEED); break;
			case CONFOP_KEYS + KEYOP_FORWARD: CLICK_KEYFIELD(KEYOP_FORWARD); break;
			case CONFOP_KEYS + KEYOP_BACK: CLICK_KEYFIELD(KEYOP_BACK); break;
			case CONFOP_KEYS + KEYOP_MOVERIGHT: CLICK_KEYFIELD(KEYOP_MOVERIGHT); break;
			case CONFOP_KEYS + KEYOP_MOVELEFT: CLICK_KEYFIELD(KEYOP_MOVELEFT); break;
			case CONFOP_KEYS + KEYOP_LOOKRIGHT: CLICK_KEYFIELD(KEYOP_LOOKRIGHT); break;
			case CONFOP_KEYS + KEYOP_LOOKLEFT: CLICK_KEYFIELD(KEYOP_LOOKLEFT); break;
			case CONFOP_KEYS + KEYOP_LOOKUP: CLICK_KEYFIELD(KEYOP_LOOKUP); break;
			case CONFOP_KEYS + KEYOP_LOOKDOWN: CLICK_KEYFIELD(KEYOP_LOOKDOWN); break;
			case CONFOP_KEYS + KEYOP_CENTERVIEW: CLICK_KEYFIELD(KEYOP_CENTERVIEW); break;
			case CONFOP_KEYS + KEYOP_RUN: CLICK_KEYFIELD(KEYOP_RUN); break;
			case CONFOP_KEYS + KEYOP_JUMP: CLICK_KEYFIELD(KEYOP_JUMP); break;
			case CONFOP_KEYS + KEYOP_FLY: CLICK_KEYFIELD(KEYOP_FLY); break;
			case CONFOP_KEYS + KEYOP_SAFEMODE: CLICK_KEYFIELD(KEYOP_SAFEMODE); break;
			case CONFOP_KEYS + KEYOP_CAMTOGGLE: CLICK_KEYFIELD(KEYOP_CAMTOGGLE); break;
			case CONFOP_KEYS + KEYOP_CAMRIGHT: CLICK_KEYFIELD(KEYOP_CAMRIGHT); break;
			case CONFOP_KEYS + KEYOP_CAMLEFT: CLICK_KEYFIELD(KEYOP_CAMLEFT); break;
			case CONFOP_KEYS + KEYOP_CAMLOCK: CLICK_KEYFIELD(KEYOP_CAMLOCK); break;
			case CONFOP_KEYS + KEYOP_PAUSE: CLICK_KEYFIELD(KEYOP_PAUSE); break;
			case CONFOP_KEYS + KEYOP_VIEWDISTIN: CLICK_KEYFIELD(KEYOP_VIEWDISTIN); break;
			case CONFOP_KEYS + KEYOP_VIEWDISTOUT: CLICK_KEYFIELD(KEYOP_VIEWDISTOUT); break;
			case CONFOP_KEYS + KEYOP_VIEWRES: CLICK_KEYFIELD(KEYOP_VIEWRES); break;
			case CONFOP_KEYS + KEYOP_WIZARDEYE: CLICK_KEYFIELD(KEYOP_WIZARDEYE); break;
			case CONFOP_KEYS + KEYOP_TURNBASE: CLICK_KEYFIELD(KEYOP_TURNBASE); break;
			case CONFOP_KEYS + KEYOP_YAXIS: CLICK_KEYFIELD(KEYOP_YAXIS); break;
			case CONFOP_KEYS + KEYOP_PASS: CLICK_KEYFIELD(KEYOP_PASS); break;
			case CONFOP_KEYS + KEYOP_TALK: CLICK_KEYFIELD(KEYOP_TALK); break;
			case CONFOP_KEYS + KEYOP_FIGHT: CLICK_KEYFIELD(KEYOP_FIGHT); break;
			case CONFOP_KEYS + KEYOP_SPELL: CLICK_KEYFIELD(KEYOP_SPELL); break;
			case CONFOP_KEYS + KEYOP_THIEF: CLICK_KEYFIELD(KEYOP_THIEF); break;
			case CONFOP_KEYS + KEYOP_USE: CLICK_KEYFIELD(KEYOP_USE); break;
			case CONFOP_KEYS + KEYOP_DRAG: CLICK_KEYFIELD(KEYOP_DRAG); break;
			case CONFOP_KEYS + KEYOP_ORDERS: CLICK_KEYFIELD(KEYOP_ORDERS); break;
			case CONFOP_XAXISBUTTON: CLICK_DROPLIST(DROPLIST_XAXIS); break;
			case CONFOP_XAXISMENU:
				CLICK_OPTION();
				HandleDropListWindow(DROPLIST_XAXIS);
				changed = 1;
				break;
			case CONFOP_YAXISBUTTON: CLICK_DROPLIST(DROPLIST_YAXIS); break;
			case CONFOP_YAXISMENU:
				CLICK_OPTION();
				HandleDropListWindow(DROPLIST_YAXIS);
				changed = 1;
				break;
			default:
				if (gActiveDropList != -1) {
					gConDroplist[gActiveDropList]->open = 0;
					gActiveDropList = -1;
					changed = 1;
				}
				break;
			}
		} else {
			op = buttVal[abs(hit) - 1];
			switch (op) {
			case CONFOP_RESOLUTIONMENU:
				changed |= HandleDropListSelect(DROPLIST_RESOLUTION);
				if (gDropFirstRelease) {
					s_curGraphics[GFXOPT_RESOLUTION] = gDropChoice;
				}
				break;
			case CONFOP_QUALITYMENU:
				changed |= HandleDropListSelect(DROPLIST_QUALITY);
				g_WarnIsOk = 1;
				if (gDropFirstRelease) {
					GraphicsOptions_SetDefaults(gDropChoice, s_curGraphics[GFXOPT_DRIVER]);
				}
				break;
			case CONFOP_DRIVERMENU:
				changed |= HandleDropListSelect(DROPLIST_DRIVER);
				if (gDropFirstRelease) {
					s_curGraphics[GFXOPT_DRIVER] = gDropChoice;
					g_WarnIsOk = 1;
					if (!s_curGraphics[GFXOPT_DRIVER]) {
						GraphicsOptions_SetDefaults(SETTING_MEDIUM, s_curGraphics[GFXOPT_DRIVER]);
						if (s_curGraphics[GFXOPT_MIPDETAIL] > SETTING_MEDIUM) {
							s_curGraphics[GFXOPT_MIPDETAIL] = SETTING_MEDIUM;
							gConDroplist[DROPLIST_MIPDETAIL]->selection = s_curGraphics[GFXOPT_MIPDETAIL];
						}
					} else {
						GraphicsOptions_SetDefaults(SETTING_HIGH, s_curGraphics[GFXOPT_DRIVER]);
						s_curGraphics[GFXOPT_MIPDETAIL] = SETTING_HIGH;
						gConDroplist[DROPLIST_MIPDETAIL]->selection = s_curGraphics[GFXOPT_MIPDETAIL];
					}
					s_curGraphics[GFXOPT_DRIVER] = gDropChoice;
				}
				break;
			case CONFOP_MIPMAPSMENU:
				changed |= HandleDropListSelect(DROPLIST_MIPMAPS);
				if (gDropFirstRelease) {
					s_curGraphics[GFXOPT_MIPMAPS] = gDropChoice;
				}
				break;
			case CONFOP_LIGHTINGMENU:
				changed |= HandleDropListSelect(DROPLIST_LIGHTING);
				if (gDropFirstRelease) {
					s_curGraphics[GFXOPT_LIGHTING] = gDropChoice;
				}
				break;
			case CONFOP_MIPDETAILMENU:
				changed |= HandleDropListSelect(DROPLIST_MIPDETAIL);
				if (gDropFirstRelease) {
					s_curGraphics[GFXOPT_MIPDETAIL] = gDropChoice;
				}
				break;
			case CONFOP_POLYGONSMENU:
				changed |= HandleDropListSelect(DROPLIST_POLYGONS);
				if (gDropFirstRelease) {
					s_curGraphics[GFXOPT_POLYGONS] = gDropChoice;
				}
				break;
			case CONFOP_TEXTURESMENU:
				if (gDropFirstRelease) {
					g_WarnIsOk = 1;
					s_curGraphics[GFXOPT_TEXTURES] = gDropChoice;
				}
				changed |= HandleDropListSelect(DROPLIST_TEXTURES);
				break;
			case CONFOP_SETTINGMENU:
				if (gDropFirstRelease) {
					GameOptions_SetDefaults(gDropChoice);
				}
				changed |= HandleDropListSelect(DROPLIST_SETTING);
				break;
			case CONFOP_SPAWNFREQMENU:
				if (gDropFirstRelease) {
					s_curGame[GAMEOPT_SPAWNFREQ] = gDropChoice;
				}
				changed |= HandleDropListSelect(DROPLIST_SPAWNFREQ);
				break;
			case CONFOP_DIFFICULTYMENU:
				if (gDropFirstRelease) {
					s_curGame[GAMEOPT_DIFFICULTY] = gDropChoice;
				}
				changed |= HandleDropListSelect(DROPLIST_DIFFICULTY);
				break;
			case CONFOP_SAFEGUARDMENU:
				if (gDropFirstRelease) {
					s_curGame[GAMEOPT_SAFEGUARD] = gDropChoice;
				}
				changed |= HandleDropListSelect(DROPLIST_SAFEGUARD);
				break;
			case CONFOP_MOVEARROWSMENU:
				if (gDropFirstRelease) {
					s_curGame[GAMEOPT_MOVEARROWS] = gDropChoice;
				}
				changed |= HandleDropListSelect(DROPLIST_MOVEARROWS);
				break;
			case CONFOP_HELPCURSORSMENU:
				if (gDropFirstRelease) {
					s_curGame[GAMEOPT_HELPCURSORS] = gDropChoice;
				}
				changed |= HandleDropListSelect(DROPLIST_HELPCURSORS);
				break;
			case CONFOP_XAXISMENU:
				changed |= HandleDropListSelect(DROPLIST_XAXIS);
				break;
			case CONFOP_YAXISMENU:
				changed |= HandleDropListSelect(DROPLIST_YAXIS);
				break;
			}
		}
	}
	return changed;
}

int UpdateConFOpButtons(void)
{
	int i, released = 0;

	for (i = 0; i < NUM_CONFOPS; i++) {
		if (!ConFOpPress[i])
			continue;
		if (ConFOpPress[i] > g_frameMS) {
			ConFOpPress[i] -= g_frameMS;
		} else {
			ConFOpPress[i] = 0;
			Button_SetState(gConFButt[i], BUTTON_UP);
			released = 1;
		}
	}
	return released;
}

void ConFig_Display(void *unused, int index, int camera)
{
	int first, redraw, changed, hit;

	g_CardDupBackBuffer = 1;
	Card_SetTimerThread(CARDTIMER_START);
	gCMDOpsDisable = 1;
	SetDialogWindow(DIALOGSIZE_SMALL);
	UseMousePointer(mousePtr[MPTR_HOURGLASS]);
	gStatusPCIdx = index;
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	gWVFlag = 0;
	if (gPCStatusFlag == 1) {
		gWVFlag = 1;
		gStatusPCCameraIdx = camera;
		InitWVCamera(camera);
		EFX_Camera = &WVCamera;
	}
	gNewInfoReady = 1;
	g_WarnIsOk = 0;
	SoundOptions_Init();
	GraphicsOptions_Init();
	GameOptions_Init();
	KeyboardOptions_Init();
	GraphicsOptions_Query();
	GameOptions_Query();
	SoundOptions_Query();
	InitConFigBook();
	SoundOptions_SetToCurrent();
	GraphicsOptions_SetToCurrent();
	GameOptions_SetToCurrent();
	KeyboardOptions_SetToCurrent();
	gMyClipL = 0;
	gMyClipR = SCREEN_WIDTH;
	gMyClipT = 0;
	gMyClipB = SCREEN_HEIGHT;
	memset(ConFOpPress, 0, sizeof(ConFOpPress));
	UseMousePointer(mousePtr[MPTR_POINT]);
	gSpecialPointer = 1;
	ConFig_Draw_Backdrop(1, 0);
	Card_SetTimerThread(CARDTIMER_STOP);
	first = 1;
	s_exitFlag = 0;
	do {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		if (gMultiPlayer || first) {
			if (gWVFlag) {
				if (!gMultiPlayer && first) {
					g_CardFreezeFix = 1;
					g_CardFreezeCount = 1;
				}
				ShowWorldView(0);
			}
			first = 0;
		}
		redraw = gNewInfoReady;
		ClearTarget();
		nMouseFields = 0;
		if (!gPCStatusFlag)
			LPCStatusUpdate(gStatusPCIdx, 0);
		else if (gPCStatusFlag == 1)
			PCUpdateCheck(gStatusPCIdx, 0);
		if (gPCStatusFlag == 1)
			DrawCompass(gMonster[gStatusPCIdx].rotation[1]);
		gMoveArrowButtI = 0;
		gMoveArrowButtN = 0;
		DrawMainLip();
		do {
			nMouseFields = 0;
			if (!gKeyPressLoop) {
				switch (gCurFDrop) {
				case CONFPAGE_SOUND: ConFig_SetMFields_Sound(0); break;
				case CONFPAGE_GRAPHICS: ConFig_SetMFields_Graphics(0); break;
				case CONFPAGE_GAME: ConFig_SetMFields_Game(0); break;
				case CONFPAGE_KEYBOARD: ConFig_SetMFields_Keyboard(0); break;
				}
			} else
				redraw |= RunKeyPressLoop();
			hit = ProcessMouseIO(IOMODE_MENU);
			ProcessKeyboardIO(IOMODE_MENU);
			UpdateNPCCursor();
			redraw |= UpdateConFOpButtons();
			changed = ConFig_HandleKeys();
			redraw |= changed;
			if (changed & 2)
				s_exitFlag = 1;
			changed = ConFig_DoMouseFieldInput(hit);
			redraw |= changed;
		} while (changed & 4);
		switch (gCurFDrop) {
		case CONFPAGE_SOUND: ConFig_Draw_Sound(redraw); break;
		case CONFPAGE_GRAPHICS: ConFig_Draw_Graphics(redraw); break;
		case CONFPAGE_GAME: ConFig_Draw_Game(redraw); break;
		case CONFPAGE_KEYBOARD: ConFig_Draw_Keyboard(redraw); break;
		}
		if (redraw)
			D6StatusUpdateWorldView();
		else if (gWVFlag)
			UpdateWVWindow();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!s_exitFlag);
	g_CardFreezeFix = 0;
	Card_SetTimerThread(CARDTIMER_START);
	KeyboardOptions_Update();
	GraphicsOptions_Update();
	GameOptions_Update();
	SoundOptions_Update();
	if (gPCStatusFlag == 1)
		EFX_Camera = gCamera;
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	hotkeyMODE = HOTKEY_NONE;
	DoneConFigBook();
	Card_SetTimerThread(CARDTIMER_STOP);
	gSliderMBoundOn = 0;
	gMouseSliding = 0;
	gCMDOpsDisable = 0;
}

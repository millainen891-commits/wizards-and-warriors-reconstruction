#ifndef WW_CONFIG_H
#define WW_CONFIG_H

#include "bitmap.h"
#include "rect.h"

#define CONFPAGE_SOUND (0)
#define CONFPAGE_GRAPHICS (1)
#define CONFPAGE_GAME (2)
#define CONFPAGE_KEYBOARD (3)

#define SLIDER_GAMMA (5)
#define SLIDER_VIEWDIST (6)
#define SLIDER_GAMESPEED (8)
#define NUM_SLIDERS (9)

#define DROPLIST_RESOLUTION (0)
#define DROPLIST_QUALITY (1)
#define DROPLIST_DRIVER (2)
#define DROPLIST_MIPMAPS (3)
#define DROPLIST_LIGHTING (4)
#define DROPLIST_MIPDETAIL (5)
#define DROPLIST_POLYGONS (6)
#define DROPLIST_TEXTURES (7)
#define DROPLIST_SETTING (8)
#define DROPLIST_SPAWNFREQ (9)
#define DROPLIST_DIFFICULTY (10)
#define DROPLIST_SAFEGUARD (11)
#define DROPLIST_MOVEARROWS (12)
#define DROPLIST_HELPCURSORS (13)
#define DROPLIST_XAXIS (14)
#define DROPLIST_YAXIS (15)
#define NUM_DROPLISTS (16)

#define DROPLIST_DOWN (0)
#define DROPLIST_UP (1)
#define MAX_DROPITEMS (16)
#define MAX_DROPLABEL (32)

#define GFXOPT_QUALITY (0)
#define GFXOPT_RESOLUTION (1)
#define GFXOPT_DRIVER (2)
#define GFXOPT_MIPMAPS (3)
#define GFXOPT_LIGHTING (4)
#define GFXOPT_MIPDETAIL (5)
#define GFXOPT_POLYGONS (6)
#define GFXOPT_TEXTURES (7)
#define GFXOPT_GAMMA (8)
#define GFXOPT_VIEWDIST (9)
#define NUM_GFXOPTS (10)

#define GAMEOPT_SETTING (0)
#define GAMEOPT_SPAWNFREQ (1)
#define GAMEOPT_DIFFICULTY (2)
#define GAMEOPT_SAFEGUARD (3)
#define GAMEOPT_MOVEARROWS (4)
#define GAMEOPT_HELPCURSORS (5)
#define GAMEOPT_SPEED (7)
#define NUM_GAMEOPTS (8)

#define SETTING_LOW (0)
#define SETTING_MEDIUM (1)
#define SETTING_HIGH (2)

#define RESOLUTION_LOW (0)
#define RESOLUTION_HIGH (1)

#define LIGHTING_LOW (0)
#define LIGHTING_HIGH (1)

#define POLYGONS_LOWEST (0)
#define POLYGONS_LOW (1)
#define POLYGONS_MEDIUM (2)
#define POLYGONS_HIGH (3)

#define DRIVER_SOFTWARE (0)
#define DRIVER_D3D640 (1)
#define DRIVER_D3D800 (2)
#define DRIVER_D3D1024 (3)

#define MIN_VIEWDIST (8)
#define MAX_VIEWDIST (16)
#define MIN_PHASECLOCK (100)
#define MAX_PHASECLOCK (1000)

#define KEYOP_FORWARD (0)
#define KEYOP_BACK (1)
#define KEYOP_MOVERIGHT (2)
#define KEYOP_MOVELEFT (3)
#define KEYOP_LOOKRIGHT (4)
#define KEYOP_LOOKLEFT (5)
#define KEYOP_LOOKUP (6)
#define KEYOP_LOOKDOWN (7)
#define KEYOP_CENTERVIEW (8)
#define KEYOP_RUN (9)
#define KEYOP_JUMP (10)
#define KEYOP_FLY (11)
#define KEYOP_SAFEMODE (12)
#define KEYOP_CAMRIGHT (13)
#define KEYOP_CAMLEFT (14)
#define KEYOP_CAMLOCK (15)
#define KEYOP_CAMTOGGLE (16)
#define KEYOP_PAUSE (17)
#define KEYOP_VIEWDISTIN (18)
#define KEYOP_VIEWDISTOUT (19)
#define KEYOP_VIEWRES (20)
#define KEYOP_WIZARDEYE (21)
#define KEYOP_TURNBASE (22)
#define KEYOP_YAXIS (23)
#define KEYOP_PASS (24)
#define KEYOP_TALK (25)
#define KEYOP_FIGHT (26)
#define KEYOP_SPELL (27)
#define KEYOP_THIEF (28)
#define KEYOP_USE (29)
#define KEYOP_DRAG (30)
#define KEYOP_ORDERS (31)
#define KEYOP_CAMMOVE (32)
#define KEYOP_CAMZOOMIN (33)
#define KEYOP_CAMZOOMOUT (34)
#define NUM_KEYOPS (35)

#define KEYSCREEN_MOVEMENT (0)
#define KEYSCREEN_VIEW (1)
#define KEYSCREEN_HOTKEYS (2)
#define NUM_KEYITEMS (85)

#define CONFOP_SOUND (0)
#define CONFOP_GRAPHICS (1)
#define CONFOP_GAME (2)
#define CONFOP_KEYBOARD (3)
#define CONFOP_DEFAULTS (4)
#define CONFOP_MASTERSLIDER (5)
#define CONFOP_MUSICSLIDER (6)
#define CONFOP_SPEECHSLIDER (7)
#define CONFOP_EFFECTSSLIDER (8)
#define CONFOP_AMBIENTSLIDER (9)
#define CONFOP_RESOLUTIONBUTTON (10)
#define CONFOP_RESOLUTIONMENU (11)
#define CONFOP_QUALITYBUTTON (12)
#define CONFOP_QUALITYMENU (13)
#define CONFOP_DRIVERBUTTON (14)
#define CONFOP_DRIVERMENU (15)
#define CONFOP_MIPMAPSBUTTON (16)
#define CONFOP_MIPMAPSMENU (17)
#define CONFOP_LIGHTINGBUTTON (18)
#define CONFOP_LIGHTINGMENU (19)
#define CONFOP_MIPDETAILBUTTON (20)
#define CONFOP_MIPDETAILMENU (21)
#define CONFOP_POLYGONSBUTTON (22)
#define CONFOP_POLYGONSMENU (23)
#define CONFOP_TEXTURESBUTTON (24)
#define CONFOP_TEXTURESMENU (25)
#define CONFOP_GAMMASLIDER (26)
#define CONFOP_VIEWDISTSLIDER (27)
#define CONFOP_RESETADVENTURES (28)
#define CONFOP_SETTINGBUTTON (29)
#define CONFOP_SETTINGMENU (30)
#define CONFOP_SPAWNFREQBUTTON (31)
#define CONFOP_SPAWNFREQMENU (32)
#define CONFOP_DIFFICULTYBUTTON (33)
#define CONFOP_DIFFICULTYMENU (34)
#define CONFOP_SAFEGUARDBUTTON (35)
#define CONFOP_SAFEGUARDMENU (36)
#define CONFOP_MOVEARROWSBUTTON (37)
#define CONFOP_MOVEARROWSMENU (38)
#define CONFOP_HELPCURSORSBUTTON (39)
#define CONFOP_HELPCURSORSMENU (40)
#define CONFOP_SPEEDSLIDER (42)
#define CONFOP_KEYS (43)
#define CONFOP_NEXTSCREEN (75)
#define CONFOP_PREVSCREEN (76)
#define CONFOP_XAXISBUTTON (77)
#define CONFOP_XAXISMENU (78)
#define CONFOP_YAXISBUTTON (79)
#define CONFOP_YAXISMENU (80)
#define CONFOP_EXIT (81)
#define NUM_CONFOPS (82)

typedef struct Slider {
	int x;
	int y;
	int start;
	int value;
} Slider;

typedef struct DropItem {
	char label[MAX_DROPLABEL];
	int value;
} DropItem;

typedef struct DropList {
	Area label;
	Area button;
	Size size;
	Bmp16 *pressed;
	Bmp16 *bitmap;
	int font;
	int count;
	DropItem items[MAX_DROPITEMS];
	int selection;
	int open;
	int direction;
} DropList;

typedef struct KeyItem {
	char label[16];
	int key;
} KeyItem;

typedef struct KeyBinding {
	int x;
	int y;
	char label[64];
	int active[2];
	int key[2];
} KeyBinding;

extern int gCMDOpsDisable;
extern int g_CFGPhaseClock;
extern volatile int gSliderMBoundOn;
extern volatile int gSliderMBound_MaxX;
extern volatile int gSliderMBound_MinX;
extern volatile int gSliderMBound_YHold;
extern int bForceDriver;
extern int iForceDriverNum;

void ConfigOptions_Write(void);
void ConfigOptions_Load(void);
void ConfigGamma_Load(void);
void WipeKeyAssignment(int key);
void ConFig_Display(void *unused, int index, int camera);

#endif

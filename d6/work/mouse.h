#ifndef WW_MOUSE_H
#define WW_MOUSE_H

#include <ddraw.h>
#include "rect.h"
#include "d6types.h"
#include "mathlib.h"

#define MOUSEBUTT_LEFT (0)
#define MOUSEBUTT_RIGHT (1)
#define MOUSEBUTT_MIDDLE (2)
#define NUM_MOUSEBUTTS (3)

#define PROCBUTT_LEFT (0x01)
#define PROCBUTT_RIGHT (0x02)
#define PROCBUTT_LEFTHELD (0x04)
#define PROCBUTT_RIGHTHELD (0x08)

#define IOMODE_GAME (0)
#define IOMODE_LOOK (1)
#define IOMODE_MENU (2)

#define MOVEARROW_LOOKLEFT (0)
#define MOVEARROW_FORWARD (1)
#define MOVEARROW_LOOKRIGHT (2)
#define MOVEARROW_MOVELEFT (3)
#define MOVEARROW_BACK (4)
#define MOVEARROW_MOVERIGHT (5)
#define NUM_MOVEARROWS (6)

#define MPTR_HOURGLASS (0)
#define MPTR_POINT (1)
#define MPTR_FIGHT (2)
#define MPTR_SORCERY (3)
#define MPTR_USE (4)
#define MPTR_DRAG (5)
#define MPTR_THIEF (6)
#define MPTR_TALK (7)
#define MPTR_GIVE (8)
#define MPTR_ITEM (9)
#define MPTR_TARGET (10)
#define MPTR_BLUETARGET (11)
#define MPTR_NOTARGET (12)
#define MPTR_NOBLUETARGET (13)
#define MPTR_LOOK (14)
#define MPTR_WALK (15)
#define MPTR_WING (16)
#define MPTR_BREATH (17)
#define MPTR_GAZE (18)
#define MPTR_VAMPIRE (19)
#define MPTR_HIDE (20)
#define MPTR_CURSE (21)
#define MPTR_FLY (22)
#define NUM_MOUSEPTRS (23)

#define MAX_MOUSEFIELDS (128)

#define MAX_PTRSIZE (128)
#define MAX_PTRFRAMES (16)
#define MIN_PTRDURATION (10)
#define MAX_PTRDURATION (1000)
#define DEF_PTRDURATION (100)
#define MOUSE_PERIOD (20)

typedef struct MousePointer {
	Point hotspot;
	int spriteCount;
	Size size;
	int pitch;
	int surfaceHeight;
	LPDIRECTDRAWSURFACE software;
	u16 *pixels;
	int frameCount;
	int frames[MAX_PTRFRAMES];
	int durations[MAX_PTRFRAMES];
	u16 *palette;
	LPDIRECTDRAWSURFACE4 hardware;
} MousePointer;

extern int gMouseLeftOnLook;
extern int gLatchItem;
extern int gLatchMon;
extern vec3_t g_CC_MouseAdj;

int SetMField(int x0, int y0, int x1, int y1);
void ClearMouseFilter(void);
int ProcessMouseIO(int mode);
void ClearMouseButtons(void);
void ProcessKeyboardIO(int mode);

#endif

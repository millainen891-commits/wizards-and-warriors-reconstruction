#ifndef WW_MOUSETIM_H
#define WW_MOUSETIM_H

#include "d6types.h"
#include "mouse.h"
#include "rect.h"

void MouseDrawToScreen(int draw);
void MouseDrawToScreenClean(void);
void D3D_EraseMouse(void);
Point *GetMouseDelta(Point *out);
void D3D_MouseProc(void);
void SetUpMouseTimer(void);
void KillMouseTimer(void);
MousePointer *CreateMousePointer(const char *descriptor);
void FreeMousePointer(MousePointer *mouse);
void UseMousePointer(MousePointer *mouse);

extern volatile int gCleanMouse;
extern volatile int gMouseAnimate;
extern volatile int gMouseSetFreeze;
extern volatile int gOkToDraw;
extern int gMouseStillFrame;
extern volatile int gMouseNoDraw;
extern volatile int gMouseFreezeMode;
extern volatile int gMouseDrawing;
extern volatile int gFirstTime;
extern volatile u8 DispType;
extern volatile Point gMousepos;
extern volatile Point gMouseDelta;
extern volatile MousePointer gPointer;
extern volatile Point gMousepos0;
extern volatile Size gMouseSize;
extern volatile Point gMouseFreezePos;

#endif

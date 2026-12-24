#include "screen.h"
#include "cardctrl.h"
#include "mousetim.h"
#include "lmouse.h"

MousePointer *mousePtr[NUM_MOUSEPTRS];

void LoadPointers(void)
{
	if (DispType == SCREENTYPE_DDRAW || g_CardFlag) {
		mousePtr[MPTR_HOURGLASS] = CreateMousePointer("hourglas.ptr");
		mousePtr[MPTR_POINT] = CreateMousePointer("vxpoint.ptr");
		mousePtr[MPTR_FIGHT] = CreateMousePointer("vxfight.ptr");
		mousePtr[MPTR_SORCERY] = CreateMousePointer("vxsorcer.ptr");
		mousePtr[MPTR_USE] = CreateMousePointer("vxuse.ptr");
		mousePtr[MPTR_DRAG] = CreateMousePointer("vxdrag.ptr");
		mousePtr[MPTR_THIEF] = CreateMousePointer("vxthief.ptr");
		mousePtr[MPTR_TALK] = CreateMousePointer("vxtalk.ptr");
		mousePtr[MPTR_GIVE] = CreateMousePointer("vxgive.ptr");
		mousePtr[MPTR_ITEM] = CreateMousePointer("mptritem.ptr");
		mousePtr[MPTR_TARGET] = CreateMousePointer("vtarget.ptr");
		mousePtr[MPTR_BLUETARGET] = CreateMousePointer("vblutarg.ptr");
		mousePtr[MPTR_NOTARGET] = CreateMousePointer("vnotarg.ptr");
		mousePtr[MPTR_NOBLUETARGET] = CreateMousePointer("vnobtarg.ptr");
		mousePtr[MPTR_LOOK] = CreateMousePointer("vxlook.ptr");
		mousePtr[MPTR_WALK] = CreateMousePointer("vxwalk.ptr");
		mousePtr[MPTR_WING] = CreateMousePointer("vxwing.ptr");
		mousePtr[MPTR_BREATH] = CreateMousePointer("vxbreath.ptr");
		mousePtr[MPTR_GAZE] = CreateMousePointer("vxgaze.ptr");
		mousePtr[MPTR_VAMPIRE] = CreateMousePointer("vxvamp.ptr");
		mousePtr[MPTR_HIDE] = CreateMousePointer("vxhide.ptr");
		mousePtr[MPTR_CURSE] = CreateMousePointer("vxcurse.ptr");
		mousePtr[MPTR_FLY] = CreateMousePointer("vxfly.ptr");
	}
}

void FreePointers(void)
{
	if (DispType == SCREENTYPE_DDRAW || g_CardFlag) {
		FreeMousePointer(mousePtr[MPTR_FLY]);
		FreeMousePointer(mousePtr[MPTR_CURSE]);
		FreeMousePointer(mousePtr[MPTR_HIDE]);
		FreeMousePointer(mousePtr[MPTR_VAMPIRE]);
		FreeMousePointer(mousePtr[MPTR_GAZE]);
		FreeMousePointer(mousePtr[MPTR_BREATH]);
		FreeMousePointer(mousePtr[MPTR_WING]);
		FreeMousePointer(mousePtr[MPTR_WALK]);
		FreeMousePointer(mousePtr[MPTR_LOOK]);
		FreeMousePointer(mousePtr[MPTR_NOBLUETARGET]);
		FreeMousePointer(mousePtr[MPTR_NOTARGET]);
		FreeMousePointer(mousePtr[MPTR_BLUETARGET]);
		FreeMousePointer(mousePtr[MPTR_TARGET]);
		FreeMousePointer(mousePtr[MPTR_ITEM]);
		FreeMousePointer(mousePtr[MPTR_GIVE]);
		FreeMousePointer(mousePtr[MPTR_TALK]);
		FreeMousePointer(mousePtr[MPTR_THIEF]);
		FreeMousePointer(mousePtr[MPTR_DRAG]);
		FreeMousePointer(mousePtr[MPTR_USE]);
		FreeMousePointer(mousePtr[MPTR_SORCERY]);
		FreeMousePointer(mousePtr[MPTR_FIGHT]);
		FreeMousePointer(mousePtr[MPTR_POINT]);
		FreeMousePointer(mousePtr[MPTR_HOURGLASS]);
	}
}

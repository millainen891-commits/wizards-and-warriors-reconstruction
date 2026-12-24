#ifndef WW_PCMODEL_H
#define WW_PCMODEL_H

#include "d6types.h"
#include "bitmap.h"
#include "card.h"
#include "d6pc.h"
#include "rect.h"

#define PCMODEL_Y (18)
#define PCMODEL_LIGHT (-28)

#define SNAPMODE_NONE (0)
#define SNAPMODE_640 (1)
#define SNAPMODE_800 (2)
#define SNAPMODE_1024 (3)

#define GHOST_BLEND (0)
#define GHOST_COLORDITHER (1)
#define GHOST_BLENDDITHER (2)

extern Model *gPCModel;
extern Snapshot gPCSnapPic[MAX_PC];
extern Snapshot gPCSnapshot[MAX_PC];
extern u16 PCMMaskVal;
extern int gPCMModelInUse;
extern int gPCModelATime;

void PCMSetCostume(void);
void PCMLoadModel(Model *model);
void PCMUnloadModel(void);
int PCInRobes(PC *pc);
void PCMChangeModel(int slot);
int PCMAnimCheck(int allow_idle);
void PCMDrawMaskSnap(Bmp16 *image, Point at);
void PCMDrawMaskSnapGhost(Bmp16 *image, Point at, int color, int mode);
void PCMShowModel(int update, int mode);
void PCMInit(PC *pc, int mode, int x, int y, int back, int light);
int PCMGetModel(int slot);
void EraseSnap(PC *pc);
void PCMMakeSnapPic(PC *pc, int slot);
void PCMMakeSnapshot(PC *pc, int slot);
void PCMSnapshot(PC *pc, int slot, int force);
void PCMSnapPic(PC *pc, int slot, int light, int force);
void FreePCSnapPic(int i);
void FreePCSnapshot(int i);
void InitPCSnapShot(void);
void PCMCopySnapshot(int from, int to);
void DonePCSnapPic(void);
void DonePCSnapShot(void);

#endif

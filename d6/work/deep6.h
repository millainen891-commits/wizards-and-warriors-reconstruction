#ifndef WW_DEEP6_H
#define WW_DEEP6_H

#include "d6types.h"
#include "bitmap.h"
#include "dice.h"
#include "item.h"
#include "mathlib.h"
#include "d6glob.h"

extern InventoryIcon icondata[246];
extern char *dragiconname[38];
extern int gGarethFlag;
extern int gInitGarethFlag;
extern unsigned long gGMUniqueBits;
extern int gMovieEscape;
extern int gFadeInFlag;
void DeltaVec(vec4_t out, const vec3_t from, const vec3_t to);
void D6_AdjustBase(Terrain *world, vec3_t position, float offset);
void DragLPC(int player, int slot);
void SetFileNum(const char *src, char *dst, int number);
int VecAngleDif(int a, int b);
int VecAngle(int x1, int y1, int x2, int y2);
int VecVAngle(const vec3_t from, const vec3_t to);
void VecBaseToDestDirMat(const vec3_t from, const vec3_t to, vec3_t rows[3]);
void WaitForReturn(void);
extern Bitmap *gSpellMask;
extern Bmp16 *gDeadPortrait[DEADPORTRAIT_NUMOF];
extern Bmp16 *gSpecOpBall[SPECOPBALL_NUMOF][NUM_BALLSTATES];
extern Bmp16 *gSpellMPage;
extern Bmp16 *gMainSpellOverlay;
extern Bitmap *gSpellGreyMask;
extern Bitmap *gManaStencil;
extern Bmp16 *gDirArrow;
extern Bmp16 *gSkillBox;
extern Bmp16 *gOpBall[OPBALL_NUMOF][NUM_BALLSTATES];
extern Bmp16 *gSpellGrey;
int DiceRoll(Dice dice);
void WaitForNetAcknoTimeout(int duration);
void WaitForNetAckno(void);
int PlayerIndex(int id);
void NewPLoc(int location);
void EventMovie(int event, int wait);
void DrawMain(void);
void DrawTextLip(void);
void DrawMainLip(void);
void ResetAdventures(int resetParty);
void ReadPCPortrait(int slot);
void ReadLPCPortrait(int slot);
void PlayDeep6(void);

#endif

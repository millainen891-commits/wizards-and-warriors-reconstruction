#ifndef WW_ANIM_H
#define WW_ANIM_H

#include "d6types.h"
#include "bitmap.h"
#include "pal16.h"

#define IDANIM ('ANT ')
#define IDANIM_COMPRESSED ('CNT ')

#define KEEPER_ARENA02 (0)
#define KEEPER_BAR01 (1)
#define KEEPER_BAR02 (2)
#define KEEPER_BAR03 (3)
#define KEEPER_DOJO02 (4)
#define KEEPER_DOJO03 (5)
#define KEEPER_INN01 (6)
#define KEEPER_INN02 (7)
#define KEEPER_INN03 (8)
#define KEEPER_MAGE01 (9)
#define KEEPER_MAGE02 (10)
#define KEEPER_MAGE03 (11)
#define KEEPER_SHIP03 (12)
#define KEEPER_TEMPLE01 (13)
#define KEEPER_TEMPLE02 (14)
#define KEEPER_TEMPLE03 (15)
#define KEEPER_THIEF02 (16)
#define KEEPER_THIEF03 (17)
#define KEEPER_TOWNHALL01 (18)
#define KEEPER_TOWNHALL02 (19)
#define KEEPER_TOWNHALL03 (20)
#define KEEPER_WEAPON01 (21)
#define KEEPER_WEAPON02 (22)
#define KEEPER_WEAPON03 (23)
#define KEEPER_GARETH (24)
#define KEEPER_NUMOF (25)

#define SKSEQ_READY (0)
#define SKSEQ_READYVARA (1)
#define SKSEQ_SPECIAL1 (2)
#define SKSEQ_SPECIAL2 (3)
#define SKSEQ_TALKA (4)
#define SKSEQ_TALKB (5)
#define SKSEQ_TALKC (6)
#define SKSEQ_NUMOF (7)

struct Anim {
	int nFrames;
	Bitmap *bmps;
	Pal16 *palette;
	Trans *spans;
	CardTexture *textures;
};

void FreeAnim(void);
void LoadAnim(int keeper);
int AnimRandSeq(int first, int count, int *out);
void DrawAnim(void);
void SetAnimSeq(int requested);
int AnimIsReady(void);
void SetNextSeq(int a, int b, int c, int d);
extern int gAnimSeq;
int AnimCheck(void);

#endif

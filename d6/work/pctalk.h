#ifndef WW_PCTALK_H
#define WW_PCTALK_H

#include "d6types.h"

#define PCTALK_READY (1)
#define PCTALK_HELPME (2)
#define PCTALK_ONMYWAY (3)
#define PCTALK_TAKEN (4)
#define PCTALK_CANTCARRY (5)
#define PCTALK_OKAY (6)
#define PCTALK_NEEDSOMETHING (7)
#define PCTALK_READY2 (8)
#define PCTALK_GIDDYUP (9)
#define PCTALK_DISMOUNTING (10)
#define PCTALK_ITEMREADY (11)
#define PCTALK_COMING (12)
#define PCTALK_UNDERATTACK (13)
#define PCTALK_ALLABOARD (14)
#define PCTALK_ENDOFTHELINE (15)
#define PCTALK_HIAYE (16)
#define PCTALK_ASHORE (17)
#define PCTALK_DIDIT (18)
#define PCTALK_OOPS (19)
#define PCTALK_NOTWORKING (20)
#define PCTALK_TRYING (21)
#define PCTALK_NOEFFECT (22)
#define PCTALK_ISTAKEN (23)
#define PCTALK_DYING (24)
#define PCTALK_NEEDHEALING (25)
#define PCTALK_NOTWELL (26)
#define PCTALK_HURT (27)
#define PCTALK_CANTGET (28)
#define PCTALK_MOVING (29)
#define PCTALK_RELEASING (30)
#define PCTALK_CANTRIDE (31)
#define PCTALK_NOGOLD (32)
#define PCTALK_NEARBY (33)
#define PCTALK_BEENHERE (34)
#define PCTALK_SLEEPING (35)
#define PCTALK_NOMANA (36)
#define PCTALK_OUTOFRANGE (37)
#define PCTALK_DROWNING (38)
#define PCTALK_TIRED (39)

void InitPCTalk(int n);
void FreePCTalk(int n);
void LoadPCTalkMessages(int n);
void PCTalk(int n, int key);
void PCTalkX(int n, int key, char *replacement);

#endif

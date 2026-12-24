#ifndef WW_TRAPS_H
#define WW_TRAPS_H

#include "d6types.h"
#include "bitmap.h"
#include "events.h"

extern int gTrapsN;
extern i16 gTrapDevices[TRAP_NUMOF];
extern Bmp16 *gTrapBack;
extern int gTrapButtI;
extern int gTrapButtN;
extern Bmp16 *gTrapStar;
extern Trap *gTrap[MAX_TRAPS];
extern Bmp16 *gTrapDev[4][9];
extern Bmp16 *gTrapButt[3][2];

void SetCrateTreasure(int player, int tag, int row);
int DisarmSkill(int player, int difficulty);
void InitSpokeTraps(void);
void DoneSpokeTraps(void);
int IsTrapActive(int unused, int tag);
void PryTheBox(int player, int tag, int strength, int careful);
int ExamineTrap(int player, int tag, int key, int *difficulty);
int DisarmTheTrap(int player, int tag, int trap);
int SetOffTheTrap(int player, int tag, int trap, int trip);

#endif

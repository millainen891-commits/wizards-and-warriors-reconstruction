#ifndef WW_PCSTATUS_H
#define WW_PCSTATUS_H

#include "bitmap.h"
#include "d6types.h"

#define BACKDROP_INN (0)
#define BACKDROP_STATUS (1)

#define PCPAGE_STATS (1)
#define PCPAGE_INVENTORY (2)
#define PCPAGE_SPELLBOOK (3)
#define PCPAGE_SKILLS (4)
#define PCPAGE_JOURNAL (5)
#define PCPAGE_AUTOMAP (6)

#define PCBOOK_INVENTORY (0)
#define PCBOOK_SPELLBOOK (1)
#define PCBOOK_STATS (2)
#define PCBOOK_SKILLS (3)
#define PCBOOK_JOURNAL (4)
#define PCBOOK_AUTOMAP (5)
#define PCBOOK_NUMOF (6)

#define OVLYDROP_INVENTORY (0)
#define OVLYDROP_SPELLBOOK (1)
#define OVLYDROP_SKILLS (2)
#define OVLYDROP_JOURNAL (3)
#define OVLYDROP_AUTOMAP (4)
#define OVLYDROP_BLANK (5)
#define OVLYDROP_STATS (6)
#define OVLYDROP_PARCHMENT (8)

#define OVLYDROP_X (100)
#define OVLYDROP_Y (136)

#define PCPAGE_SWITCH (0x10000)
#define PCPAGE_NEWPC (0x20000)

extern int gStatusJumpPC;
extern int gTHWVFlag;
extern Bmp16 *gTownThumb;
extern int spellPageLoaded;
extern int gExitButtI;
extern int gExitButtN;

void DrawTownThumb(Bmp16 *thumb);
int SetSTATButtons(PC *pc, int field);
void LoadSpellPage(void);
void UnloadSpellPage(void);
void InitI99Icons(void);
void DoneI99Icons(void);
int PCStatusSwitchBox(PC *member, int index, int context, int page);

#endif

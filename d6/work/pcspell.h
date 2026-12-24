#ifndef WW_PCSPELL_H
#define WW_PCSPELL_H

#include "d6types.h"
#include "rect.h"

extern int gJumpPCSelectDef;
extern Point spellTypeButtonPos[6];
extern int gPCSpellButtN;
extern int gPCSpellButtI;

void HiliteSpellName(int school);
int SpellMaskField(int x, int y);
void DrawGreySpellMaxA(PC *pc, const int *maximum);
void DrawManaBall(PC *pc, int school, int draw);
void DrawSpellMPage(PC *pc);
int PCSpellBook(PC *player, int index, int camera);

#endif

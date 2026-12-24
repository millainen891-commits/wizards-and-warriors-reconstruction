#ifndef WW_JENTRY_H
#define WW_JENTRY_H

#include "d6types.h"
#include "d6pc.h"

extern int gJournalNPCListIDX;
extern int gJourNPCTextIDX;
extern int gJournalPCSlot[MAX_PC];
extern u8 gJournalNPCList[NPCREG_NUMOF];
extern char JournalNPCName[NPCREG_NUMOF + 1][22];

void InitJournal(void);
void EraseJournal(PC *player);
void FlushPCJournal(int player);
void LoadPCJournals(void);
void FlushPCJournals(void);
void ClosePCJournals(void);
void LoadLPCJournals(void);
void CloseLPCJournals(void);
void GetPCJournal(int player, int slot);
void DonePCJournal(int player);
void ClearJournalNpcKey(int player, int npc);
void PCJournalEntry(int player, int speaker, int npc, int line, const char *keyword);
void Journal_CreateNPCList(int player);
void Journal_CreateGMList(int player);
void CleanJournalPage(void);
void JournalPage(int player, int npc);

#endif

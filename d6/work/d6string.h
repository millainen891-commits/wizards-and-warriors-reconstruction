#ifndef WW_D6STRING_H
#define WW_D6STRING_H

#include "d6types.h"
#include "d6pc.h"
#include "item.h"

extern char *guildstr[GUILD_NUMOF];
extern char *abilstr[ABILITY_NUMOF];
extern char *abilshortstr[ABILITY_NUMOF];
extern char *clanstr[CLAN_NUMOF];
extern char *rolestr[ROLE_NUMOF];
extern char *gendstr[2];
extern char *alignstr[3];
extern char *aligntypestr[12];
extern char *skillstr[SKILL_NUMOF];
extern char *splvlstr[10];
extern char *sptypestr[SCHOOL_NUMOF];
extern char *statusstr[7];
extern char *afflistr[AFFLICT_NUMOF];
extern char *fatstr[4];
extern char *epowerstr[TRAIT_NUMOF];
extern char *mfadjstr[2];
extern char *clanadjstr[CLAN_NUMOF][2];
extern char *pccrstr[131];
extern char *commandstr[3];
extern char *helprolestr[ROLE_NUMOF];
extern char *helpabilstr[ABILITY_NUMOF];
extern char *helpskilstr[SKILL_NUMOF];
extern char *enchantstr[ENCHANT_NUMOF];
extern char *satkstr[16];
extern char *resiststr[RESIST_NUMOF];
extern char *polyMStr[3];
extern char *weapatkstr[7];
extern char *parrystr[3];
extern char *shieldstr[3];
extern char *combatstr[241];
extern char *ynstr[3];
extern char *prefstr[2];
extern char *lprefstr[2];
extern char *configstr[48];
extern char *keyfigstr[37];
extern char *plocstr[4];
extern char *modeOpStr[9];
extern char *specOpStr[5];
extern char *engageStr[2];
extern char *followStr[2];
extern char *stoneOpStr[11];
extern char *spokestr[170];
extern char *dpconstr[113];
extern char *g_LobbyNames[3];
extern char *s_monthref[12];
extern char *tguildstr[10];
extern char *jindexDEFSTR[4];
extern char *journalstr[14];
extern char *bopstr[240];
extern char *tshopstr[181];
extern char *s_credithead[26];
extern char *townName[3];
extern char *townCall[3];
extern char *tspokestr[12];
extern char *shopstr[17];
extern char *invselopstr[14];
extern char *itemenchantstr[16];
extern char *itemtypestr[16];
extern char *weaptypestr[3];
extern char *ammotypestr[3];
extern char *amortypestr[ARMORTYPE_NUMOF];
extern char *gTrapName[14];
extern char *sysStringBuffer;

void LoadStrings(void);
void DoneStrings(void);

#endif

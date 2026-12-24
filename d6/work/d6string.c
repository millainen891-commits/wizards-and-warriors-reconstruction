#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <io.h>
#include "spells.h"
#include "events.h"
#include "bentname.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "winmain.h"
#include "gamestat.h"
#include "anim.h"

char *guildstr[GUILD_NUMOF];
char *abilstr[ABILITY_NUMOF];
char *abilshortstr[ABILITY_NUMOF];
char *clanstr[CLAN_NUMOF];
char *rolestr[ROLE_NUMOF];
char *gendstr[GENDER_NUMOF];
char *alignstr[3];
char *aligntypestr[12];
char *skillstr[SKILL_NUMOF];
char *splvlstr[10];
char *sptypestr[SCHOOL_NUMOF];
char *statusstr[STATUS_NUMOF];
char *afflistr[AFFLICT_NUMOF];
char *fatstr[4];
char *epowerstr[TRAIT_NUMOF];
char *mfadjstr[2];
char *clanadjstr[CLAN_NUMOF][2];
char *pccrstr[131];
char *commandstr[3];
char *helprolestr[ROLE_NUMOF];
char *helpabilstr[ABILITY_NUMOF];
char *helpskilstr[SKILL_NUMOF];
char *enchantstr[ENCHANT_NUMOF];
char *satkstr[16];
char *resiststr[RESIST_NUMOF];

char *polyMStr[3];
char *weapatkstr[7];
char *parrystr[3];
char *shieldstr[3];
char *combatstr[241];
char *ynstr[3];
char *prefstr[2];
char *lprefstr[2];
char *configstr[48];
char *keyfigstr[37];
char *plocstr[4];
char *modeOpStr[9];
char *specOpStr[5];
char *engageStr[2];
char *followStr[2];
char *stoneOpStr[11];
char *spokestr[170];
char *dpconstr[113];
char *g_LobbyNames[3];
char *s_monthref[12];
char *tguildstr[10];
char *jindexDEFSTR[4];
char *journalstr[14];
char *bopstr[240];
char *tshopstr[181];

char *s_credithead[26];
char *townName[TOWN_NUMOF];
char *townCall[TOWN_NUMOF];
char *tspokestr[12];
char *shopstr[17];
char *invselopstr[14];
char *itemenchantstr[16];
char *itemtypestr[ITEMTYPE_NUMOF];
char *weaptypestr[3];
char *ammotypestr[3];
char *amortypestr[ARMORTYPE_NUMOF];
char *gTrapName[TRAP_NUMOF];

typedef struct StringEntry {
	int id;
	int offset;
} StringEntry;

typedef struct StringHeader {
	int count;
	StringEntry entry[1];
} StringHeader;

char *sysStringBuffer = 0;

int StringAddress(int id)
{
	int count, at, step, low, probe;
	StringEntry *entry;

	count = ((StringHeader *)sysStringBuffer)->count;
	if (count <= 0)
		D6Err("DEEP6: *ERROR* System String File Empty!");
	step = at = count - 1;
	low = 0;
	for (;;) {
		entry = (StringEntry *)(sysStringBuffer + (at * sizeof(StringEntry) + sizeof(int)));
		probe = entry->id;
		if (probe == id)
			return entry->offset;
		if (!step) {
			sprintf(zStr, "DEEP6: *ERROR* System String #%d Not Found", id);
			D6Err(zStr);
		}
		if (probe < id)
			low = at + 1;
		do {
			step /= 2;
			at = low + step;
		} while (at >= count && step > 0);
	}
}

void LoadStrings(void)
{
	int file, i, j, offset;
	long size;
	long spellID;

	file = open("d6string.dat", O_RDONLY | O_BINARY);
	if (file == -1) {
		D6Err("DEEP6: *ERROR* Unable To Open D6String.Dat");
		return;
	}
	size = lseek(file, 0, SEEK_END);
	sysStringBuffer = D6malloc(size);
	if (!sysStringBuffer) {
		close(file);
		sprintf(zStr, "DEEP6: Unable To Malloc System Strings (%d Bytes)", (int)size);
		D6Err(zStr);
		return;
	}
	lseek(file, 0, SEEK_SET);
	read(file, sysStringBuffer, size);
	close(file);
#define LOAD_TABLE(table, first, count) \
	for (i = 0; i < count; i++) { \
		offset = StringAddress((first) + i); \
		table[i] = sysStringBuffer + offset; \
	}
	LOAD_TABLE(guildstr, 1000, GUILD_NUMOF)
	LOAD_TABLE(abilstr, 1100, ABILITY_NUMOF)
	LOAD_TABLE(abilshortstr, 1200, ABILITY_NUMOF)
	LOAD_TABLE(clanstr, 1300, CLAN_NUMOF)
	LOAD_TABLE(rolestr, 1400, ROLE_NUMOF)
	LOAD_TABLE(gendstr, 1500, GENDER_NUMOF)
	LOAD_TABLE(alignstr, 1600, 3)
	LOAD_TABLE(aligntypestr, 1700, 12)
	LOAD_TABLE(skillstr, 1800, SKILL_NUMOF)
	LOAD_TABLE(splvlstr, 1900, 10)
	LOAD_TABLE(sptypestr, 2000, SCHOOL_NUMOF)
	LOAD_TABLE(statusstr, 2100, STATUS_NUMOF)
	LOAD_TABLE(afflistr, 2200, AFFLICT_NUMOF)
	LOAD_TABLE(fatstr, 2300, 4)
	LOAD_TABLE(epowerstr, 2400, TRAIT_NUMOF)
	LOAD_TABLE(mfadjstr, 2500, 2)
	for (i = 0; i < CLAN_NUMOF; i++) {
		offset = StringAddress(2600 + 2 * i);
		clanadjstr[i][0] = sysStringBuffer + offset;
		offset = StringAddress(2601 + 2 * i);
		clanadjstr[i][1] = sysStringBuffer + offset;
	}
	LOAD_TABLE(pccrstr, 2700, 131)
	LOAD_TABLE(commandstr, 2900, 3)
	LOAD_TABLE(polyMStr, 3000, 3)
	LOAD_TABLE(weapatkstr, 3100, 7)
	LOAD_TABLE(parrystr, 3200, 3)
	LOAD_TABLE(shieldstr, 3300, 3)
	LOAD_TABLE(combatstr, 3400, 241)
	LOAD_TABLE(ynstr, 3800, 3)
	LOAD_TABLE(prefstr, 3900, 2)
	LOAD_TABLE(lprefstr, 3950, 2)
	LOAD_TABLE(configstr, 4000, 48)
	LOAD_TABLE(keyfigstr, 4300, 37)
	LOAD_TABLE(plocstr, 4500, 4)
	LOAD_TABLE(modeOpStr, 4600, 9)
	LOAD_TABLE(specOpStr, 4650, 5)
	LOAD_TABLE(engageStr, 4700, 2)
	LOAD_TABLE(followStr, 4750, 2)
	LOAD_TABLE(stoneOpStr, 4800, 11)
	LOAD_TABLE(spokestr, 5000, 170)
	LOAD_TABLE(helprolestr, 5500, ROLE_NUMOF)
	LOAD_TABLE(helpabilstr, 5600, ABILITY_NUMOF)
	LOAD_TABLE(helpskilstr, 5700, SKILL_NUMOF)
	LOAD_TABLE(dpconstr, 6000, 113)
	LOAD_TABLE(enchantstr, 6300, ENCHANT_NUMOF)
	for (i = 0; i < ENTITYNAME_NUMOF; i++) {
		offset = StringAddress(6500 + i);
		strcpy(bspEntityName[i].name, sysStringBuffer + offset);
	}
	LOAD_TABLE(g_LobbyNames, 6800, 3)
	LOAD_TABLE(s_monthref, 6900, 12)
	LOAD_TABLE(tguildstr, 7000, 10)
	LOAD_TABLE(jindexDEFSTR, 7500, 4)
	LOAD_TABLE(journalstr, 7600, 14)
	LOAD_TABLE(s_credithead, 7900, 26)
	LOAD_TABLE(bopstr, 8000, 240)
	LOAD_TABLE(tshopstr, 8500, 181)
	LOAD_TABLE(townName, 8700, TOWN_NUMOF)
	LOAD_TABLE(townCall, 8750, TOWN_NUMOF)
	LOAD_TABLE(tspokestr, 8800, 12)
	LOAD_TABLE(shopstr, 8850, 17)
	LOAD_TABLE(invselopstr, 8900, 14)
	for (j = 0; j < SPELL_NUMOF; j++)
		gSpellData[j].name[0] = 0;
	for (spellID = 1; spellID <= SPELL_NUMOF; spellID++) {
		offset = StringAddress(9000 + spellID - 1);
		for (j = 0; j < SPELL_NUMOF; j++) {
			if (gSpellData[j].id == spellID)
				strcpy(gSpellData[j].name, sysStringBuffer + offset);
		}
	}
	LOAD_TABLE(itemenchantstr, 9300, 16)
	LOAD_TABLE(itemtypestr, 9400, ITEMTYPE_NUMOF)
	LOAD_TABLE(weaptypestr, 9500, 3)
	LOAD_TABLE(ammotypestr, 9550, 3)
	LOAD_TABLE(amortypestr, 9600, ARMORTYPE_NUMOF)
	LOAD_TABLE(gTrapName, 9800, TRAP_NUMOF)
	LOAD_TABLE(satkstr, 9900, 16)
	LOAD_TABLE(resiststr, 9950, RESIST_NUMOF)
#undef LOAD_TABLE
}

void DoneStrings(void)
{
	if (sysStringBuffer)
		free(sysStringBuffer);
	sysStringBuffer = NULL;
}

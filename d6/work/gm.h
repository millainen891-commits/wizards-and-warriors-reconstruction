#ifndef WW_GM_H
#define WW_GM_H

#include "d6types.h"
#include "npc.h"

#define GM_SIRELGAR (1)
#define GM_ONABE (2)
#define GM_SMITTY (3)
#define GM_ROENDALF (4)
#define GM_GALLIWAG (5)
#define GM_MASTERWU (6)
#define GM_BRATSOL (7)
#define GM_BARRENHAWK (8)
#define GM_MUNSEY (9)
#define GM_DAMOSH (10)
#define GM_XANDER (11)
#define GM_ALONSO (12)
#define GM_ASAMI (13)
#define GM_MIRUTH (14)
#define GM_BRINSLY (15)
#define GM_MALAKAI (16)
#define GM_STRUMBOLD (17)
#define GM_SABASTIO (18)
#define GM_HOLTHORNE (19)
#define GM_BUCKLY (20)
#define GM_GARETH (21)
#define GM_NUMOF (32)

#define GMFLAG_NUMOF (32)

#define GMACT_EXIT (0)
#define GMACT_REPLY (3)
#define GMACT_TALK (4)
#define GMACT_MSGRETURN (5)
#define GMACT_BUTTON (6)
#define GMACT_NUMOF (7)

#define GMCMD_END (1)
#define GMCMD_IF (3)
#define GMCMD_IFNOT (4)
#define GMCMD_GOTO (7)
#define GMCMD_MSG (8)
#define GMCMD_QA (9)
#define GMCMD_ONREPLY (10)
#define GMCMD_SETFLAG (11)
#define GMCMD_GIVEITEM (12)
#define GMCMD_TAKEITEM (13)
#define GMCMD_GIVEGOLD (14)
#define GMCMD_TAKEGOLD (15)
#define GMCMD_ONACT (17)
#define GMCMD_SETNPCFLAG (18)
#define GMCMD_SETPFLAG (19)
#define GMCMD_SETWFLAG (20)
#define GMCMD_SETPCDATA (21)
#define GMCMD_SETPCFLAG (22)
#define GMCMD_ADDRATING (23)
#define GMCMD_ADDPCRATING (24)
#define GMCMD_TALKKEY (25)
#define GMCMD_DELAY (26)
#define GMCMD_PARTYSETPFLAG (27)
#define GMCMD_KILLLOCQ (28)
#define GMCMD_ONEXPRGOTO (30)
#define GMCMD_ADDFLAG (32)
#define GMCMD_SUBFLAG (33)
#define GMCMD_KILLMSGQ (34)
#define GMCMD_SETQFLAG (35)
#define GMCMD_ADDQFLAG (36)
#define GMCMD_SUBQFLAG (37)
#define GMCMD_GOODBYE (38)
#define GMCMD_SETGUILD (39)
#define GMCMD_SETROLEINIT (40)
#define GMCMD_SETROLE (41)
#define GMCMD_JOURNAL (42)
#define GMCMD_ENDJOURNAL (43)
#define GMCMD_REGTIME (44)
#define GMCMD_REGKILLS (45)
#define GMCMD_TAKEQTY (46)
#define GMCMD_JOURNALALL (47)
#define GMCMD_PARTYTAKEITEM (48)
#define GMCMD_PARTYTAKEQTY (49)
#define GMCMD_ADDSHOPITEM (50)
#define GMCMD_EXPBONUS (51)
#define GMCMD_SETMBITS (53)

#define RESPONSE_TEXT (6)

#define GMEXPR_FLAG (0)
#define GMEXPR_RANDOM (1)
#define GMEXPR_GENDER (2)
#define GMEXPR_CLAN (3)
#define GMEXPR_ROLE (4)
#define GMEXPR_ALIGNMENT (5)
#define GMEXPR_STATUS (6)
#define GMEXPR_NPCSTATUS (7)
#define GMEXPR_NPCFLAG (8)
#define GMEXPR_PFLAG (9)
#define GMEXPR_WFLAG (10)
#define GMEXPR_HAVEITEM (11)
#define GMEXPR_NOITEM (12)
#define GMEXPR_GOLD (13)
#define GMEXPR_ACTITEM (14)
#define GMEXPR_ACTGOLD (15)
#define GMEXPR_PCFLAG (16)
#define GMEXPR_RATING (17)
#define GMEXPR_PCRATING (18)
#define GMEXPR_PARTYHAVEITEM (21)
#define GMEXPR_ACTBUTTON (22)
#define GMEXPR_QFLAG (23)
#define GMEXPR_GUILD (24)
#define GMEXPR_ROLEINIT (25)
#define GMEXPR_GAMEDATA (26)
#define GMEXPR_HAVEQTY (27)
#define GMEXPR_PARTYQFLAG (28)
#define GMEXPR_PARTYHAVEQTY (29)
#define GMEXPR_MBITS (30)

#pragma pack(push, 1)
typedef struct ResponseRec {
	i16 key;
	u8 kind;
	int text;
} ResponseRec;
#pragma pack(pop)

typedef NPCAction GMAction;

typedef struct GM {
	char name[26];
	int id;
	i16 flag[GMFLAG_NUMOF];
	void *code;
	void *strBuff;
	void *rspBuff;
	i16 onact[GMACT_NUMOF];
	int unk_007C;
	GMAction unk_0080[MAX_ACTQUEUE];
	int gmActQN;
	GMAction gmActQ[MAX_ACTQUEUE];
	int gmLocQN;
	NPCEvent gmLocQ[MAX_LOCQUEUE];
} GM;

#define GMString(index) ((char *)strBuff + ((int *)strBuff)[1 + (index)])

#endif

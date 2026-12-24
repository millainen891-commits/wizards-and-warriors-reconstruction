#ifndef WW_NPC_H
#define WW_NPC_H

#include "d6types.h"
#include "d6pc.h"
#include <stdio.h>

#define NPC_STATUE (2)
#define NPC_ORACLE (19)
#define NPC_STATUEOFKERAH (21)
#define NPC_SKESERDA (23)
#define NPC_OLDKNIGHT1 (33)
#define NPC_OLDKNIGHT2 (34)
#define NPC_OLDKNIGHT3 (35)
#define NPC_HALEABUS1 (36)
#define NPC_HALEABUS2 (37)
#define NPC_GEZERREDRA1 (52)
#define NPC_CETUDE1 (53)
#define NPC_SARELLIA (55)
#define NPC_ALASHAKAHN (57)
#define NPC_VEMOURA (59)
#define NPC_ANEPHAS1 (62)
#define NPC_SHINWIKI (63)
#define NPC_TOADVILLAGER (65)
#define NPC_EKBU (66)
#define NPC_CETUDE2 (71)
#define NPC_KERAH2 (72)
#define NPC_ANEPHAS2 (73)
#define NPC_CETUDE3 (75)
#define NPC_GEZERREDRA2 (76)
#define NPC_HARESPIA (80)
#define NPC_SCABBAN (85)
#define NPC_OAKENMIR (93)
#define NPC_KOLTHEHERETIC2 (128)
#define NPC_URTHDALA (130)
#define NPC_NUMOF (160)

#define WFLAG_NUMOF (256)
#define MAX_BRANCH (32)
#define MAX_ACTQUEUE (16)
#define MAX_LOCQUEUE (16)
#define MAX_ACTIVENPC (128)
#define MAX_NPCITEM (8)
#define MAX_NPCMSG (128)
#define MAX_MSGID (256)
#define LEXIKEY_NUMOF (662)
#define MAX_NPCRATING (100)
#define MIN_PRICEPERCENT (125)
#define MAX_TALKROW (8)

#define NPCPAK_KEYS (0)
#define NPCPAK_CODE (1)
#define NPCPAK_STRINGS (2)
#define NPCPAK_RESPONSES (3)
#define NPCFLAG_CETPOSSESSED (1)
#define NPCFLAG_NUMOF (32)

#define ACT_ATTACK (0)
#define ACT_EXIT (1)
#define ACT_USE (2)
#define ACT_STEAL (3)
#define ACT_GIVEITEM (4)
#define ACT_SELLITEM (5)
#define ACT_BUYITEM (6)
#define ACT_GIVEGOLD (7)
#define ACT_REPLY (8)
#define ACT_TALK (9)
#define ACT_MSGRETURN (10)
#define ACT_ALONE (11)
#define ACT_INITTALK (12)
#define ACT_DONETALK (13)
#define ACT_DONETRADE (14)
#define ACT_FREE4 (15)
#define ACT_NUMOF (16)

#define LOCACT_DELAY (0)
#define LOCACT_GREET (1)

#define NPCCMD_END (1)
#define NPCCMD_IF (3)
#define NPCCMD_IFNOT (4)
#define NPCCMD_GOTO (7)
#define NPCCMD_MSG (8)
#define NPCCMD_QA (9)
#define NPCCMD_ONREPLY (10)
#define NPCCMD_SETFLAG (11)
#define NPCCMD_GIVEITEM (12)
#define NPCCMD_TAKEITEM (13)
#define NPCCMD_GIVEGOLD (14)
#define NPCCMD_TAKEGOLD (15)
#define NPCCMD_ATTACK (20)
#define NPCCMD_EXIT (21)
#define NPCCMD_ONACT (24)
#define NPCCMD_SETNPCFLAG (25)
#define NPCCMD_SETPFLAG (26)
#define NPCCMD_SETWFLAG (27)
#define NPCCMD_SETPCDATA (28)
#define NPCCMD_SETPCFLAG (29)
#define NPCCMD_ADDRATING (30)
#define NPCCMD_ADDPCRATING (31)
#define NPCCMD_TALKKEY (32)
#define NPCCMD_DELAY (33)
#define NPCCMD_VANISH (34)
#define NPCCMD_GROUPSETPFLAG (35)
#define NPCCMD_KILLLOCQ (36)
#define NPCCMD_DESTNAV (37)
#define NPCCMD_SETMODE (38)
#define NPCCMD_IGNORE (39)
#define NPCCMD_INTERRUPT (40)
#define NPCCMD_PASSIVE (41)
#define NPCCMD_CASTSPELL (42)
#define NPCCMD_FIGHTFOE (43)
#define NPCCMD_FINDTARGET (44)
#define NPCCMD_ONEXPRGOTO (45)
#define NPCCMD_ADDFLAG (47)
#define NPCCMD_SUBFLAG (48)
#define NPCCMD_GIVESTOCK (49)
#define NPCCMD_SAFETALK (50)
#define NPCCMD_KILLMSGQ (51)
#define NPCCMD_SUICIDE (52)
#define NPCCMD_SETNPCPFLAG (53)
#define NPCCMD_GROUPSETNPCPFLAG (54)
#define NPCCMD_SETQFLAG (55)
#define NPCCMD_ADDQFLAG (56)
#define NPCCMD_SUBQFLAG (57)
#define NPCCMD_TRADEFLAG (58)
#define NPCCMD_TRADEPC (59)
#define NPCCMD_WANTITEM (60)
#define NPCCMD_ENCRANGE (61)
#define NPCCMD_BYERANGE (62)
#define NPCCMD_GOODBYE (63)
#define NPCCMD_PARTYSETPFLAG (64)
#define NPCCMD_QFLAGSETPFLAG (65)
#define NPCCMD_GROUPTAKEITEM (66)
#define NPCCMD_EXPBONUS (67)
#define NPCCMD_VULNERABLE (69)
#define NPCCMD_GROUPTAKEGOLD (70)
#define NPCCMD_SETMBITS (71)

#define NPCEXPR_FLAG (0)
#define NPCEXPR_RANDOM (1)
#define NPCEXPR_GENDER (2)
#define NPCEXPR_CLAN (3)
#define NPCEXPR_ROLE (4)
#define NPCEXPR_ALIGNMENT (5)
#define NPCEXPR_STATUS (6)
#define NPCEXPR_NPCSTATUS (7)
#define NPCEXPR_NPCFLAG (8)
#define NPCEXPR_PFLAG (9)
#define NPCEXPR_WFLAG (10)
#define NPCEXPR_HAVEITEM (11)
#define NPCEXPR_NOITEM (12)
#define NPCEXPR_GOLD (13)
#define NPCEXPR_ACTITEM (14)
#define NPCEXPR_ACTGOLD (15)
#define NPCEXPR_PCFLAG (16)
#define NPCEXPR_RATING (17)
#define NPCEXPR_PCRATING (18)
#define NPCEXPR_ATDEST (19)
#define NPCEXPR_PCLINK (20)
#define NPCEXPR_MYMODE (21)
#define NPCEXPR_MYTARGET (22)
#define NPCEXPR_TARGETISPC (23)
#define NPCEXPR_TARGETRANGE (24)
#define NPCEXPR_LOSTHP (25)
#define NPCEXPR_HP (26)
#define NPCEXPR_MAXHP (27)
#define NPCEXPR_WEAPONRANGE (28)
#define NPCEXPR_INTERRUPT (29)
#define NPCEXPR_INVENTORY (30)
#define NPCEXPR_PARTYHAVEITEM (31)
#define NPCEXPR_NPCPFLAG (32)
#define NPCEXPR_QFLAG (33)
#define NPCEXPR_PARTYQFLAG (34)
#define NPCEXPR_HASTRAIT (35)
#define NPCEXPR_MBITS (36)

#define DATATYPE_CONST (0)
#define DATATYPE_EXPR (1)

#define IF_EQUAL (0)
#define IF_NOT (1)
#define IF_LESS (2)
#define IF_GREATER (3)

#define PCDATA_HP (1)
#define PCDATA_MAXHP (2)
#define PCDATA_ADDABILITY (3)
#define PCDATA_SUBABILITY (4)
#define PCDATA_ADDTRAIT (5)
#define PCDATA_SUBTRAIT (6)
#define PCDATA_ADDSPELL (7)
#define PCDATA_SUBSPELL (8)
#define PCDATA_ADDSKILL (9)
#define PCDATA_POISON (10)

#define NPCWHO_PC (-1)
#define NPCWHO_SELF (-2)
#define NPCWHO_TARGET (-3)

#define FINDTARGET_PC (0)
#define FINDTARGET_ANY (-1)
#define FINDTARGET_MAVIN (-2)

#define NPCMBIT_NOSAFEMODE (0x80000000)

#define NPCSTATE_EXIT (1)
#define NPCSTATE_VANISH (2)

#pragma pack(push, 1)
struct NPCAction {
	i16 pc;
	i16 type;
	i16 codex;
	i16 value;
	i16 key;
	char *str;
};

struct LexiKey {
	int text;
	u8 type;
};
#pragma pack(pop)

struct PakEntry {
	int offset;
	int length;
};

struct NpcPakHeader {
	PakEntry keys;
	PakEntry code[NPC_NUMOF];
	PakEntry strings[NPC_NUMOF];
	PakEntry responses[NPC_NUMOF];
};

struct GmPakHeader {
	PakEntry keys;
	PakEntry code[32];
	PakEntry strings[32];
	PakEntry responses[32];
};

#pragma pack(push, 1)
struct NPCEvent {
	i16 pc;
	i16 type;
	i16 codex;
	int delay;
	int unk_000A;
	int unk_000E;
};
#pragma pack(pop)

struct NPCRec {
	char name[24];
	int gold;
	i16 inventoryRule;
	i16 pricePercent;
	i16 sellPercent;
	i16 stealInventory;
};

struct NPC {
	char name[24];
	int actor;
	int npcId;
	int gold;
	i16 flag[NPCFLAG_NUMOF];
	i8 npcState;
	i8 enemy;
	u8 tradeFlag;
	i16 inventoryRule;
	i16 stealInventory;
	i16 inventory[MAX_NPCITEM];
	int itemValues[MAX_NPCITEM];
	i16 wanted[MAX_NPCITEM];
	i16 pricePercent;
	i16 sellPercent;
	void *code;
	void *strBuff;
	char *rspBuff;
	int linked;
	int aloneTime;
	u8 link[MAX_PC];
	u8 leaving[MAX_PC];
	int timer[MAX_PC];
	int encRange;
	int byeRange;
	int seconds;
	int goodbyeN;
	u8 goodbye[MAX_PC];
	i16 onact[ACT_NUMOF];
	int unk_0120;
	NPCAction unk_0124[MAX_ACTQUEUE];
	int npcActQN;
	NPCAction npcActQ[MAX_ACTQUEUE];
	int npcLocQN;
	NPCEvent npcLocQ[MAX_LOCQUEUE];
};

#define CODE_WORD(offset) (*(i16 *)((u8 *)code + (offset)))

#define READ_BYTE() (((u8 *)code)[codex++])

#define READ_WORD(value) { \
	value = CODE_WORD(codex); \
	codex += sizeof(i16); \
}

#define READ_DATA(data, type, expr, evaluate) { \
	type = READ_BYTE(); \
	if (type == DATATYPE_CONST) { \
		READ_WORD(data); \
	} else if (type == DATATYPE_EXPR) { \
		expr = READ_BYTE(); \
		data = evaluate(expr); \
	} else { \
		D6Debug("DEEP6: DATATYPE INVALID (CONST OR EXPR)", 1); \
		data = 0; \
	} \
}

#define CHECK_INDEX(index, limit, message) { \
	if (index >= limit) { \
		sprintf(errMsg, message, index); \
		D6Err(errMsg); \
	} \
}

#define TABLE_COUNT(table) (*(int *)(table))
#define TABLE_STRING(table, index) ((char *)(table) + ((int *)(table))[1 + (index)])
#define KEY_OFFSET(key) ((key) * sizeof(LexiKey) + sizeof(int))
#define KEY_AT(offset) (keyBuff + ((LexiKey *)(keyBuff + (offset)))->text)
#define KEY_TEXT(key) KEY_AT(KEY_OFFSET(key))

extern u32 gNpcMBits[NPC_NUMOF];
extern i16 addKey[32];
extern int gNpcStopTime;
extern i16 gNpcStatus[NPC_NUMOF];
extern int gTalkCursorFlag;
extern int gCursorTimer;
extern int gCursorFlag;
extern int gMsgMDRID;
extern int npcMsgIDX;
extern char gLexiInKey[92];
extern int gMsgID[MAX_MSGID];
extern int gMsgIDNPC[MAX_MSGID];
extern int npcMsgTimer;
extern int gLexiconListIDX;
void NpcMindRead(int player, int owner);
void UpdateNPCCursor(void);
void DisplayTalkInput(const char *input, char separator);
void ReleaseReplyLock(int owner, int member, int response);
void PopNPCMSG(int slot);
void PurgeNpcMsgQueue(int actor, int owner);
int NpcMsgTalker(int index);
void NpcTalkAnimEnd(int owner);
void NpcMsgTerminate(int index);
void NpcTalkAnim(int owner, int immediate);
int NpcMsgStartDialog(int index);
void CheckNpcMsgQueue(void);
void DisplayLocalMsg(const char *text, int npc, int member, int mdr, int question, int message, int id, int
	response);
void AddMSGID(int id, int npc);
int ValidMSGID(int id);
void PurgeMSGID(void);
int DecodeString(char *out, const char *text, int member);
int FindInputKey(int actor, const char *input);
void PCChatMsg(int owner, int target, int key, const char *text);
void PCLocalMsg(int owner, int target, int key, const char *text);
extern int npcMsgPCNUM[MAX_NPCMSG + 1];
extern int npcMsgNPCMDR[MAX_NPCMSG + 1];
extern char *npcMsg[MAX_NPCMSG + 1];
extern int npcMsgNPCIDX[MAX_NPCMSG + 1];
extern int npcMsgNPCQA[MAX_NPCMSG + 1];
extern int npcMsgMSGNUM[MAX_NPCMSG + 1];
extern NpcPakHeader NpcPakHead;
void SetNPCAct(NPC *npc, int id, int type, int value);
int NPCBuyItem(int actor, int owner, int slot);
int NPCSellItem(int actor, int owner, int slot);
int NPCGiveItem(int actor, int owner, int slot);
void DrawReplyWord(int npc, int base, int choice, int member);
void HiLiteReplyButt(int actor, int button, int owner, int x, int y);
int SetReplyButts(int actor, int field, int owner, int x, int y);
void DrawLexiWord(const char *initial, int key, const char *suffix, int owner);
void HiLiteLexiButt(int button, int unused, int row, int x, int baseY);
int SetLexiButts(int field, int owner, int x, int y);
void NPCOpReply(int actor, int member, int reply, int selection, int response);
void AbortReply(int member);
int GetNPCItemPrice(NPC *npc, int item);
int GetNPCSellItemPrice(NPC *npc, int owner, int slot);
void NPCGreet(int actor, int owner);
void NpcInitNPC(int owner, int slot);
void NpcLeaveAll(int owner);
void NpcDoneNPC(int owner);
extern int genResponseFlag;
extern int npcMsgMSGID[MAX_NPCMSG + 1];
extern void *code;
extern i16 Branch[MAX_BRANCH];
void NpcUpdate(void);
void ReadNpcPakFile(void *dest, int selector, int index, FILE *file);
void DoneNpc(void);
void NpcDoneInterp(void);
void NpcInitSpoke(void);
void NpcInitInterp(void);

#endif

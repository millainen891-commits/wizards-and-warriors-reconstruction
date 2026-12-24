#ifndef WW_NETWORK_H
#define WW_NETWORK_H

#include "d6types.h"
#include "mathlib.h"

#define MAX_PLAYERS (6)
#define MAX_PLAYERNAME (16)
#define MAX_SESSIONS (16)
#define MAX_SESSIONNAME (16)
#define MAX_DPDRIVERS (8)
#define MAX_MODEMS (8)
#define SAFEMODE_DEATHMATCH (0)
#define SAFEMODE_PCGUARD (1)
#define SAFEMODE_PROTECTED (2)
#define SAFEMODE_SAFE (3)
#define STARTTOWN_VALEIA (1)
#define STARTTOWN_ISHADNHA (2)
#define STARTTOWN_BRIMLOCH (3)
#define DIFFICULTY_EASY (0)
#define DIFFICULTY_NORMAL (1)
#define DIFFICULTY_HARD (2)
#define SPAWNFREQ_SELDOM (0)
#define SPAWNFREQ_AVERAGE (1)
#define SPAWNFREQ_OFTEN (2)

typedef struct {
	u32 playerKills;
	u32 startTown;
	u32 monsterDifficulty;
	u32 encounterFrequency;
	u32 playerReady[MAX_PLAYERS];
	u32 leavePregame;
	char pregameMessage[256];
} GameOptions;

extern i32 gSessionCount;
extern i32 gDPDriverCount;

void NetMsg_SEGLOAD(int status, int segment);
void NetMsg_SRQINIT(void);
void NetMsg_ADDSWITCHPACK(u32 dest, int object, i16 changed, i16 frame, const u8 *hidden);
void NetMsg_FLUSHSWITCHPACK(u32 dest);
void NetMsg_ADDGENTPACK(u32 dest, int bsp, int entity, float position, int nav, int navFlag);
void NetMsg_FLUSHGENTPACK(u32 dest);
void NetMsg_ADDPCDATA(int index);
void NetMsg_FLUSHPCDATA(void);
void NetMsg_ADDMONDATA(int index);
void NetMsg_FLUSHMONDATA(void);
void NetMsg_PUSHPACK(GraphObj *object);
void NetMsg_FLUSHPUSHPACK(void);
void NetMsg_PCAOP(int player);
void NetMsg_NEWMONS(int index, int target);
void NetMsg_MONVANISHREMOVE(int monster);
void NetMsg_MONCLEAR(int monster);
void NetMsg_MONXLATE(int index);
void NetMsg_MONFADE(int index);
void NetMsg_SFX(int sound);
void NetMsg_SFX_Ex(int sound, int kind, int index, vec3_t offset);
void NetMsg_EFX(int effect, vec3_t start, mat3_t matrix, vec3_t end, int owner, int target, int spell, int
	flags, int slot);
void NetMsg_MOVENT(int bsp, int entity, float position, int nav, int navFlag, GraphObj *object);
void NetMsg_AWARDEXP(int player, int gain);
void NetMsg_NEWMISSILE(int slot, int enabled);
void NetMsg_MSLMOVE(int slot);
void NetMsg_MSLORIGIN(int slot, int origin);
void NetMsg_MSLATTACH(int slot, int target, int attachment);
void NetMsg_OBJANIM(int slot, int frame, int sequence);
void NetMsg_OBJTWID(int prop, int twidType, int value);
void NetMsg_REVIEW(int player, int enabled);
void NetMsg_ZEROINVITEM(int player, int slot);
void NetMsg_NEWATTACH(int monster, int item, int attachment);
void NetMsg_POLYMORPH(int player);
void NetMsg_POLYCET(int monster);
void NetMsg_ORDEROPS(int player);
void NetMsg_HPMAX(int player, int delta);
void NetMsg_PCUPDATE(int player, u32 dest);
void NetMsg_PCINV(int player, int model);
void NetMsg_DETACHITEM(int monster, int attachment, int object);
void NetMsg_ADDOEXT(int object, int item, int type);
void NetMsg_DELOEXT(int object, int item);
void NetMsg_NEWITEM(int object);
void NetMsg_NEWPROP(int object);
void NetMsg_DROPITEM(int item, const vec3_t position, const ItemSlot *entry);
void NetMsg_INVCHARGES(int player, int slot);
void NetMsg_I2ITEM(int player, int slot, int item, int charges);
void NetMsg_SWAPWEAPONEQUIP(int player, int item);
void NetMsg_MONSWAPWEAPONEQUIP(int index, int item);
void NetMsg_REQSWAPWEAP(int player);
void NetMsg_REQUIVER(int player);
void NetMsg_EQUIPQUIVER(int player);
void NetMsg_TORCHLIGHT(int player);
void NetMsg_SPIRITEYE(int player);
void NetMsg_PCGAMEREG(int player);
void NetMsg_PCQFLAG(int player, int flag);
void NetMsg_GIVEITEMTOPC(int player, int item, int reason, const ItemSlot *entry);
void NetMsg_TAKEITEMFROMPC(int player, int item);
void NetMsg_DELTERROBJ(int object);
void NetMsg_REQITEM(int player, int target, int mode);
void NetMsg_PCITEM(u32 dest, int player, int slot, const ItemSlot *entry);
void NetMsg_PCGOLD(int player, int delta);
void NetMsg_CHATMSG(int player, int destination, const char *text);
void NetMsg_NPCBUYSELL(int player, int npc, int sell, int slot);
void NetMsg_NPCTRADE(int player, int npc);
void NetMsg_NPCINV(int npc, int slot, int item, int value);
void NetMsg_NPCREGS(int npcId, int player);
void NetMsg_NPCKILLMSGQ(int npc, int player);
void NetMsg_NPCMDR(int npc, int player, int mdr, int id);
void NetMsg_NPCMSG(int source, const char *text, int npc, int player, int mdr, int question, int message, int
	id, int response);
void NetMsg_RLOCK(int npc, int player, int mdr, int question, int response);
void NetMsg_REPLY(int npc, int player, int reply, int selection, int response);
void NetMsg_NPCTLK(int npc, int player, int topic, int key, const char *text);
void NetMsg_ADDKEY(int npc, int member, int count);
void NetMsg_NPCBYE(int npc, int player);
void NetMsg_NPCADIOS(int npc, int player);
void NetMsg_TEXTMSG(u32 dest, int text, int value);
void NetMsg_COMBMSG(u32 dest, const char *text, int duration, int color);
void NetMsg_PCTALK(int player, int key, const char *text);
void NetMsg_XPOLYS(int slot, int group, int hidden);
void NetMsg_DOMOUNT(int player, int partner, int slot);
void NetMsg_MOUNT(int player, int target);
void NetMsg_INSPECT(int player, int target);
void NetMsg_DISARMTRAP(int player, int target, int trap, int trip);
void NetMsg_HITSW(int player, int target);
void NetMsg_SMASH(int player, int target);
void NetMsg_FOUNTAIN(int player, int target);
void NetMsg_LATCHPROP(int player, int target);
void NetMsg_PCLATCH(int player);
void NetMsg_PCORDERS(int player);
void NetMsg_GIVEITEM(int giver, int recipient, int slot);
void NetMsg_USEACK(int player, int slot);
void NetMsg_USEITEM(int player, int target, int slot);
void NetMsg_SPELLACK(int player);
void NetMsg_SPELL(int player, int target, int spell);
void NetMsg_CHESTSPELL(int player, int chest, int spell);
void NetMsg_CHESTUSE(int player, int chest, int slot);
void NetMsg_FIGHTACK(int player);
void NetMsg_FIGHT(int player, int target);
void NetMsg_VBITE(int player, int target);
void NetMsg_HIDE(int player);
void NetMsg_SPECOP(int player, int target, int op);
void NetMsg_STEALACK(int player);
void NetMsg_STEAL(int player, int target);
void LoadNetManToMan(int index, NetMan *man);
void LoadManToNetMan(NetMan *man, int index);
void NetMsg_DSTACK(int index);
void NetMsg_TALENT(int player, int skill);
void NetMsg_AFFLI(int index);
void NetMsg_PMAN(int index);
void NetMsg_PCDATA(int index);
void NetMsg_PEXIT(void);
void NetMsg_PENTRY(void);
void NetMsg_REQPARTY(void);
void NetMsg_DELPC(int index);
void NetMsg_ADDPC(const PC *player);
void NetMsg_PLOC(i32 location);
void NetMsg_STARTTOWN(u32 startTown);
void NetMsg_PKILLS(u32 playerKills);
void NetMsg_PLAYERREADY(u32 ready);
void NetMsg_ALLPLAYERSREADY(const u32 *ready);
void NetMsg_MONSTERDIFF(u32 difficulty);
void NetMsg_ENCFREQ(u32 frequency);
void NetMsg_LEAVEPREGAME(void);
void NetMsg_REQALLGAMEOPTS(void);
void NetMsg_PREGAMEMSG(const char *text);
void NetMsg_POLYMONS(int monster, int form, int model);
void Network_Receive(void);

#endif

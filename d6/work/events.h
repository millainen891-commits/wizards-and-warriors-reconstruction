#ifndef WW_EVENTS_H
#define WW_EVENTS_H

#include "d6types.h"
#include <stdio.h>
#include "mathlib.h"
#include "npc.h"
#include "spoke.h"

#define MAX_EVENTDECL (1024)
#define MAX_WSTATE (256)
#define MAX_WOCCUPIED (16)
#define MAX_TRIGGERS (512)
#define MAX_BOUNDAREAS (256)
#define MAX_SPECIALS (128)
#define MAX_SWITCHES (256)
#define MAX_QEVENTS (128)

#define EDATA_SFX (28)
#define EDATA_SFXDUP (29)
#define EDATA_SFXON (30)
#define EDATA_REVERSED (31)

#define ENTITY_ID(bsp, entity) ((bsp) * 100000 + (entity))
#define ENTITY_BSP(id) ((id) / 100000)
#define ENTITY_NUM(id) ((id) % 100000)

#define MOVENT_CLOSE (0)
#define MOVENT_OPEN (1)
#define MOVENT_QUERY (2)
#define MOVENT_SET (3)

#define MOVENT_OPENED (0x80000000)
#define MOVENT_CLOSED (0x40000000)

#define PROPSEQ_OPEN (0)
#define PROPSEQ_CLOSE (1)
#define PROPSFX_RANGE (24576.0f)

#define EV_QUEUED (0x8000)

#define GIVEABIL_CURE (0)
#define GIVEABIL_MAXHP (1)
#define GIVEABIL_ABILITY (2)
#define GIVEABIL_TRAIT (3)
#define GIVEABIL_BYROLE (100)

#define EV_END (1)
#define EV_EXIT (2)
#define EV_GOTO (3)
#define EV_IFSTATE (4)
#define EV_OPENDOOR (5)
#define EV_CLOSEDOOR (6)
#define EV_DELAY (7)
#define EV_SETWSTATE (8)
#define EV_TOGGLEWSTATE (9)
#define EV_SETASWITCH (10)
#define EV_TOGGLESWITCH (11)
#define EV_ACTIVATEEVENT (12)
#define EV_DEACTIVATEEVENT (13)
#define EV_ENABLEBOUNDS (14)
#define EV_DISABLEBOUNDS (15)
#define EV_ENABLEASWITCH (16)
#define EV_DISABLEASWITCH (17)
#define EV_SETOBJECT (18)
#define EV_GIVEPCABIL (23)
#define EV_SETWEATHER (25)
#define EV_GENMONSTER (27)
#define EV_TEXTMSG (28)
#define EV_IFHAVEITEM (30)
#define EV_GOTOBSPONLY (33)
#define EV_GOTOBSPTERR (34)
#define EV_OPENDBLDOOR (35)
#define EV_CLOSEDBLDOOR (36)
#define EV_RELEASEMONGROUP (37)
#define EV_OBJECTEFX (38)
#define EV_MAGICPOOL (39)
#define EV_MAGICFIRE (40)
#define EV_TWIDDLEPROP (41)
#define EV_LOADSEGMENT (42)
#define EV_IFPARTYINBOUNDS (43)
#define EV_IFUSINGITEM (44)
#define EV_DAMAGE (45)
#define EV_MESSAGE (46)
#define EV_MOVEENTITY (47)
#define EV_TAKEITEM (48)
#define EV_USEUPITEM (49)
#define EV_IFNOTOCCUPIED (50)
#define EV_IFOCCUPIED (51)
#define EV_SETOCCUPIED (52)
#define EV_TAKEOCCUPIED (53)
#define EV_DESTTOOBJEFX (54)
#define EV_CALLEVENT (55)
#define EV_SETNOTSTATE (56)
#define EV_MOVETONAVPOINT (57)
#define EV_TESTSTATECOMBO (58)
#define EV_TELEPORT (59)
#define EV_IFOBJINBOUNDS (60)
#define EV_ROTATETONAVPOINT (61)
#define EV_SWITCHTOSTATE (62)
#define EV_STATETOSWITCH (63)
#define EV_PROPANIM (64)
#define EV_SWAP2PROPS (65)
#define EV_OBJECTSPELLMONSTER (66)
#define EV_IFSWITCH (67)
#define EV_PLAYSOUND (68)
#define EV_NOFACETONAVPOINT (69)
#define EV_XPOLY (70)
#define EV_TRANSFORMMASK (71)
#define EV_YSETOCCUPIED (72)
#define EV_TELEPORTMONSTER (73)
#define EV_CLIMBLADDER (74)
#define EV_DESTTOOBJSPELL (75)
#define EV_SPAWNMONSTER (76)
#define EV_SETNAV (77)
#define EV_SPECIALEFFECT (78)
#define EV_ENTERTOWN (79)
#define EV_CHANGEITEM (80)
#define EV_IFEQUIPPED (81)
#define EV_MOVEPROP (82)
#define EV_SETQUESTREG (83)
#define EV_GAMEOVER (84)
#define EV_IFMONEXIST (85)
#define EV_PROPWALK (86)

#define TRAP_LOCK (0)
#define TRAP_POISONFANG (1)
#define TRAP_SUMMONER (2)
#define TRAP_WHIRLWIND (3)
#define TRAP_INFERNO (4)
#define TRAP_MANALEAK (5)
#define TRAP_DEATHSHEAD (6)
#define TRAP_STONEGRAVE (7)
#define TRAP_GIANTSBREATH (8)
#define TRAP_MINIONSCURSE (9)
#define TRAP_FIREBALL (10)
#define TRAP_MAGICBLAST (11)
#define TRAP_SHOCKER (12)
#define TRAP_PAINWAVE (13)
#define TRAP_NUMOF (14)

#define TRAPSTATE_OFF (0)
#define TRAPSTATE_SET (1)
#define TRAPSTATE_FIXED (2)

#define TRAPSPAWN_CHEST (1)
#define TRAPSPAWN_COFFIN (2)

#define TRIPF_FAILED (0x01)
#define TRIPF_FORCE (0x02)
#define TRIPF_OPENED (0x04)

#define MAX_TRAPS (256)

struct Trap {
	int object;
	int kinds;
	int kind;
	i16 active;
	i16 treasure;
	i16 inspected;
	i16 attempts;
	u8 difficulty;
	u8 noForce;
	u8 result[MAX_PC];
	u8 noTrapChance;
	u8 monsterChance;
	i16 monster;
	int spawnType;
};

#define SWITCHF_ANIMATE (0x01)
#define SWITCHF_USEUPKEY (0x02)
#define SWITCHF_RETURNKEY (0x04)
#define SWITCHF_SHOWPOLYS (0x08)
#define SWITCHF_STAYOPEN (0x10)
#define SWITCHF_LOCKBACK (0x20)
#define SWITCHF_PICKLOCK (0x40)

struct Switch {
	int object;
	int link;
	i16 stateIndex;
	i16 sound;
	i16 key;
	u8 isBsp;
	u8 flags;
	u8 enabled;
	u8 state;
	u8 once;
	u8 unlocked;
};

#define ONCE_PERPLAYER (2)
#define ENABLED_ALLPLAYERS (0x3f)

#define TRIGGER_CHANGED (0)
#define TRIGGER_SET (1)
#define TRIGGER_CLEARED (2)

#define SPECIAL_CLOCK (1)
#define SPECIAL_KILLED (2)
#define SPECIAL_HAVEITEM (3)

#define BOUND_PLAYERS (0)
#define BOUND_PARTY (1)
#define BOUND_CREATURES (2)
#define BOUND_MONSTERS (3)
#define BOUND_OBJECT (4)
#define BOUND_FAUNA (5)

struct TriggerRec {
	char eventName[40];
	u32 address;
	i16 declaration;
	i16 stateIndex;
	char enabled;
	u8 lastState;
	char once;
	u8 data_count;
	char mode;
	int operands[32];
};

struct SpecialRec {
	i16 stateIndex;
	i16 bsp;
	i16 trigger;
	char kind;
	u8 enabled;
	u8 lastState;
	u8 once;
	int values[4];
};

struct BoundRec {
	i16 stateIndex;
	i16 bsp;
	i16 trigger;
	char enabled;
	u8 occupants;
	char once;
	char kind;
	vec3_t minimum;
	vec3_t maximum;
	int object;
};

struct QEvent {
	int pc;
	int *edata;
	int delay;
	u8 unk_000C[12];
	u8 active;
	u8 started;
	i16 player;
};

struct Fountain {
	int object;
	u32 effects;
	i16 unk_0008;
	i16 power;
	int delay;
	int wait[6];
};

#define PROPF_SWITCH (0x00001)
#define PROPF_RADIUS (0x00002)
#define PROPF_SELECT (0x00004)
#define PROPF_LEVEL (0x00008)
#define PROPF_CHEST (0x00010)
#define PROPF_ADJUSTBASE (0x00020)
#define PROPF_ANT (0x00040)
#define PROPF_ANIM (0x00080)
#define PROPF_DEEPHULL (0x00100)
#define PROPF_FULLBRIGHT (0x00200)
#define PROPF_YLOCKSPRITE (0x00400)
#define PROPF_PERSPECTIVE (0x00800)
#define PROPF_PERSPECTIVE0 (0x01000)
#define PROPF_FLOATPART (0x02000)
#define PROPF_SMASH (0x04000)
#define PROPF_FOUNTAIN (0x08000)
#define PROPF_FLOAT (0x10000)
#define PROPF_STACK (0x20000)

#define PROP_FORESTTREE (1)
#define PROP_CEDARTREE (2)
#define PROP_WILLOW (3)
#define PROP_SEQUOIATREE (4)
#define PROP_BARREL (13)
#define PROP_BARREL2 (14)
#define PROP_MYSTICFIRE (29)
#define PROP_TROLLYSIGNAL (47)
#define PROP_LADDER (65)
#define PROP_OBELISK (73)
#define PROP_BLACKFIRE (78)
#define PROP_TREASURECHEST (168)
#define PROP_PALMTREE1 (228)
#define PROP_PALMTREE2 (229)
#define PROP_PALMTREE3 (230)
#define PROP_BIRCH (231)

struct PropRec {
	char name[24];
	int model;
	i16 objectType;
	i16 icon;
	u32 flags;
	float radius;
	float weight;
	i16 replacement;
	i16 effect;
	i16 sound;
	u8 unk_0032[2];
	int soundRate;
};

#define MAX_PROPANIM (1024)

typedef struct {
	int object;
	i16 sequence;
	i16 nextSequence;
	u16 flags;
	u16 reserved;
	GraphObj *graph;
	vec3_t destination;
} PropAnimation;

extern Switch *tSwitch[MAX_SWITCHES];
extern BoundRec *BoundArea[MAX_BOUNDAREAS];
extern u8 WState[SPOKE_NUMOF][MAX_WSTATE];
extern int WOccupied[SPOKE_NUMOF][MAX_WOCCUPIED];
extern PropAnimation PropAnimData[MAX_PROPANIM];
extern int gSpecialsN;
extern int gTriggerN;
extern int gBoundAreaN;
extern i16 qPrev[MAX_QEVENTS];
extern SpecialRec *Special[MAX_SPECIALS];
extern TriggerRec *Trigger[MAX_TRIGGERS];
extern int gNumSwitches;
extern int gPropAnimN;
extern int qEventHead;
extern int qEventTail;

int LoadEventDCL(const char *name);
int FindEventAddress(const char *name);
void RemovePropAnimAnt(GraphObj *object);
void SetPropAnt(GraphObj *object);
void SetPropAnim(int object, int sequence, int next);
void RemovePropSFX(GraphObj *object);
void SetPropSFX(int object, int sound, int radius);
void DoRadialFog(int mode);
void EventSpell(int effect, int sound, int spell, const vec3_t from, int actor, vec3_t target, int effectOnly);
void SetLinkSwitch(int source, int i, int state);
void HitTheSwitch(int player, int tag, int slot, int opened);
int UsingTheRightKey(int player, int tag, int slot);
void LoadBSPEntitySFX(void);
void SendBSPEntityData(int recipient);
void SendSWITCHData(int recipient);
void SegWrite_BSPEntityData(FILE *file);
void TeleportMonsterToBase(int index, const vec3_t point);
void InitEvents(void);
void CheckEvents(void);
void DoneEvents(void);

#endif

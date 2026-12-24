#ifndef WW_NETMSG_H
#define WW_NETMSG_H

#include "d6types.h"
#include "d6pc.h"
#include "item.h"
#include "monster.h"
#include "objext.h"
#include "mathlib.h"
#include "npc.h"
#include "network.h"

#define NPCMESSAGESIZE (1024)
#define NETMSG_SEND_BUFFERSIZE (4096)

#define TARGET_INCOMBAT (10000)

#define NETINIT_FAILED (0)
#define NETINIT_NOLOBBY (1)
#define NETINIT_HOST (2)
#define NETINIT_JOIN (3)

#define PLOC_TOWN (0)
#define PLOC_SPOKE (1)
#define PLOC_ENTRY (2)
#define PLOC_XIT (3)

#define ACKNO_FAIL (0)
#define ACKNO_OK (1)
#define ACKNO_WAIT (2)

#define SEGHOLD_NONE (0)
#define SEGHOLD_HOLD (1)
#define SEGHOLD_LOAD (2)
#define SEGHOLD_DONE (3)

#define NETSEQ_MASK (0x3fff)
#define NETSEQ_BROADCAST (0x4000)
#define NETSEQ_GUARANTEED (0x8000)
#define MAX_NETSEQ (0x4000)

#define D6sys_msgzero (0)
#define D6sys_id (1)
#define D6sys_ploc (2)
#define D6sys_addpc (3)
#define D6sys_ackno (4)
#define D6sys_ppc (5)
#define D6sys_pall (6)
#define D6sys_delpc (7)
#define D6sys_dropitem (8)
#define D6sys_rqp (9)
#define D6sys_iswap (10)
#define D6sys_waitcon (11)
#define D6sys_pwait (12)
#define D6sys_nowait (13)
#define D6sys_newcon (14)
#define D6sys_reqcon (15)
#define D6sys_mdpack (16)
#define D6sys_pcpack (17)
#define D6sys_dstack (18)
#define D6sys_npcmsg (19)
#define D6sys_rlock (20)
#define D6sys_reply (21)
#define D6sys_npctlk (22)
#define D6sys_addkey (23)
#define D6sys_npcbye (24)
#define D6sys_npcadios (25)
#define D6sys_steal (26)
#define D6sys_stealack (27)
#define D6sys_defend (28)
#define D6sys_defendack (29)
#define D6sys_srqinit (30)
#define D6sys_srqdone (31)
#define D6sys_gterpack (32)
#define D6sys_gmonpack (33)
#define D6sys_combmsg (34)
#define D6sys_pentry (35)
#define D6sys_pexit (36)
#define D6sys_pman (37)
#define D6sys_tradinit (38)
#define D6sys_traditem (39)
#define D6sys_traddone (40)
#define D6sys_divinit (41)
#define D6sys_divdeli (42)
#define D6sys_giveitpc (43)
#define D6sys_divend (44)
#define D6sys_divpdone (45)
#define D6sys_divchoose (46)
#define D6sys_pcitem (47)
#define D6sys_pcinv (48)
#define D6sys_reqitemack (49)
#define D6sys_useitem (50)
#define D6sys_useack (51)
#define D6sys_spell (52)
#define D6sys_spellack (53)
#define D6sys_reqitem (54)
#define D6sys_delterro (55)
#define D6sys_fight (56)
#define D6sys_fightack (57)
#define D6sys_addparty (58)
#define D6sys_delparty (59)
#define D6sys_newitem (60)
#define D6sys_detachitem (61)
#define D6sys_monclear (62)
#define D6sys_newmons (63)
#define D6sys_awardexp (64)
#define D6sys_npcinv (65)
#define D6sys_mslattach (66)
#define D6sys_mslorigin (67)
#define D6sys_mslmove (68)
#define D6sys_newattach (69)
#define D6sys_objanim (70)
#define D6sys_monxlate (71)
#define D6sys_movent (72)
#define D6sys_hitsw (73)
#define D6sys_hitswack (74)
#define D6sys_xpolys (75)
#define D6sys_gentpack (76)
#define D6sys_textmsg (77)
#define D6sys_switchpack (78)
#define D6sys_sfx (79)
#define D6sys_efx (80)
#define D6sys_inspect (81)
#define D6sys_inspectack (82)
#define D6sys_mount (83)
#define D6sys_mountack (84)
#define D6sys_domount (85)
#define D6sys_pcaop (86)
#define D6sys_pushpack (87)
#define D6sys_srqparty (88)
#define D6sys_segload (89)
#define D6sys_talent (90)
#define D6sys_zeroinvitem (91)
#define D6sys_review (92)
#define D6sys_pcupdate (93)
#define D6sys_hpmax (94)
#define D6sys_addoext (95)
#define D6sys_deloext (96)
#define D6sys_goxtpack (97)
#define D6sys_pctalk (98)
#define D6sys_latchprop (99)
#define D6sys_latchpropack (100)
#define D6sys_pclatch (101)
#define D6sys_objtwid (102)
#define D6sys_monfade (103)
#define D6sys_pcorders (104)
#define D6sys_giveitem (105)
#define D6sys_giveack (106)
#define D6sys_pcgold (107)
#define D6sys_mountpack (108)
#define D6sys_takeitpc (109)
#define D6sys_invcharges (110)
#define D6sys_eqitem (111)
#define D6sys_orderops (112)
#define D6sys_polymorph (113)
#define D6sys_gameinfo (114)
#define D6sys_npcmdr (115)
#define D6sys_npckillmsgq (116)
#define D6sys_npcregs (117)
#define D6sys_chatmsg (118)
#define D6sys_polymons (119)
#define D6sys_i2item (120)
#define D6sys_swapweap (121)
#define D6sys_damitem (122)
#define D6sys_start_town (123)
#define D6sys_pkills (124)
#define D6sys_player_ready (125)
#define D6sys_all_players_ready (126)
#define D6sys_monster_diff (127)
#define D6sys_enc_freq (128)
#define D6sys_leave_pregame (129)
#define D6sys_pregame_msg (130)
#define D6sys_reqallgameopt (131)
#define D6sys_pcgamereg (132)
#define D6sys_pcqflag (133)
#define D6sys_torchlight (134)
#define D6sys_affli (135)
#define D6sys_vbite (136)
#define D6sys_hide (137)
#define D6sys_specop (138)
#define D6sys_disarmtrap (139)
#define D6sys_disarmtrapack (140)
#define D6sys_pcdata (141)
#define D6sys_monvanrem (142)
#define D6sys_reqswapweap (143)
#define D6sys_requiver (144)
#define D6sys_equipquiver (145)
#define D6sys_npctrade (146)
#define D6sys_npcbuysell (147)
#define D6sys_npcbuyack (148)
#define D6sys_smash (149)
#define D6sys_smashack (150)
#define D6sys_newprop (151)
#define D6sys_fountain (152)
#define D6sys_fountainack (153)
#define D6sys_polycet (154)
#define D6sys_chestspell (155)
#define D6sys_chestspellack (156)
#define D6sys_monswapweap (157)
#define D6sys_chestuse (158)
#define D6sys_chestuseack (159)
#define D6sys_spiriteye (160)
#define D6sys_newmissile (161)

#define NUM_SWITCHGROUPS (4)
#define MAX_SWITCHPACK (340)
#define MAX_GENTPACK (170)
#define MAX_GTERPACK (120)
#define MAX_GOXTPACK (24)
#define MAX_GMONPACK (8)
#define MAX_PCPACK (12)
#define MAX_MDPACK (104)
#define MAX_PUSHPACK (255)
#define MAX_MOVENT (254)

typedef struct {
	u16 sequence;
	u16 echo;
	u8 payload[NETMSG_SEND_BUFFERSIZE];
} SendBuffer;

typedef struct {
	char name[16];
	int level;
	int clan;
	int role;
	int gender;
	int player;
} JoinPC;

typedef struct {
	int playerCount;
	char names[MAX_PLAYERS][MAX_PLAYERNAME];
	int partyCount;
	JoinPC party[MAX_PC];
} JoinInfo;

#pragma pack(push, 1)
struct NetMan {
	i16 currentHP;
	i16 maxHP;
	i16 fatigue;
	i16 attack;
	i16 parry;
	i16 armor;
	i16 shield;
	i16 status;
	u32 phaseTime;
	u32 affliction[AFFLICT_NUMOF];
	i16 mana[SCHOOL_NUMOF];
	i16 count;
	i16 effect[MAX_MONEFFECT];
	i16 strength[MAX_MONEFFECT];
	int duration[MAX_MONEFFECT];
	i16 hitMod;
	i16 dodgeMod;
	i16 armorMod;
	i16 damageMod;
	i16 attractMod;
	i16 speedMod;
	i16 enchantFlags;
	i16 attackFlags;
	i16 mode;
	i16 nextMode;
	i16 action;
	i16 animation;
	int timer;
	int frame;
	i16 sequence;
	i16 queue[MAX_ANIMQUEUE];
	float floor;
	int sinkTimer;
	int removeTimer;
	i16 spellCycle;
	float movement;
	u8 form;
	i8 fadeLevel;
	i8 fadeDir;
	i8 fadeGoal;
	i16 fadeDelay;
	i16 fadeTimer;
	i16 baseAir;
	i16 baseMaxAir;
	u32 currentAir;
	u32 maxAir;
	u32 breathDelay;
};

typedef struct {
	i16 id;
	i16 condition;
	u16 flags;
	int quantity;
} NetItem;

typedef struct {
	u32 owner;
	int rosterSlot;
	char name[16];
	i16 gender;
	i16 clan;
	i16 role;
	i16 ability[ABILITY_NUMOF];
	u8 unk_002E[16];
	i16 adjustedResist[RESIST_NUMOF];
	i16 count;
	i16 effect[16];
	i16 strength[16];
	u32 duration[16];
	i16 luck;
	i16 alignment;
	i16 alignType;
	i16 currentHP;
	i16 maxHP;
	i16 capacity;
	i16 carryLoad;
	i16 weight;
	i16 height;
	i16 maxFatigue;
	i16 fatigue;
	int gold;
	int age;
	int experience;
	int nextLevelExp;
	i16 level;
	i16 unk_0108;
	i16 attack;
	i16 parry;
	i16 armor;
	i16 shield;
	int armorRating;
	int rampUp;
	i16 model;
	i16 portrait;
	u8 face;
	u8 shortHair;
	u32 unk_0120;
	i16 skills[40];
	i16 status;
	u32 affliction[AFFLICT_NUMOF];
	i16 mana[SCHOOL_NUMOF];
	i16 maxMana[SCHOOL_NUMOF];
	u32 known[SCHOOL_NUMOF][SPELLRANK_NUMOF];
	u32 trait[3];
	NetItem inventory[INVENTORY_NUMOF];
	i16 equipment[EQUIP_NUMOF];
	i16 quiver;
	i16 unk_0590[8];
	u8 questFlags[QFLAG_NUMOF];
	i8 npcRating[NPCREG_NUMOF];
	u32 npcFlags[NPCREG_NUMOF];
	i16 points;
	i16 unk_0A62;
	int worldHeight;
	int speed;
	OrderOps orderOps;
	i16 form;
	int kills[KILLS_NUMOF];
	GameReg gameReg;
	int gameData[4];
} NetPC;

typedef struct {
	u8 mode;
	u8 nextMode;
	u8 animation;
	u8 sequence;
	i16 frame;
	i16 action;
} NetAnim;

typedef struct {
	i16 index;
	i16 motion;
	u8 physFlags;
	vec3_t position;
	vec3_t rotation;
	float swimRotation;
	NetAnim anim;
	int timer;
} NetPCMove;

typedef struct {
	i16 index;
	i16 target;
	int distance;
	vec3_t position;
	float heading;
	NetAnim anim;
	int timer;
	i16 motion;
	u8 physFlags;
} NetMonMove;

typedef struct {
	u8 skip;
	u8 kind;
	u8 visible;
	u8 hidden;
	i16 frame;
	i16 object;
	i16 id;
	vec3_t position;
	vec3_t rotation;
} NetTerrObj;

typedef struct {
	i16 object;
	ObjExt extension;
} NetObjExt;

typedef struct {
	i16 index;
	i16 monsterId;
	u32 flags;
	i16 attachments[ATTACH_NUMOF];
	i16 equipment[EQUIP_NUMOF];
	i16 quiver;
	int gold;
	i16 inventory[MAX_NPCITEM];
	int itemValues[MAX_NPCITEM];
	i16 activeNpc;
	u8 npcState;
	i8 enemy;
	u8 tradeFlag;
	vec3_t goal;
	vec3_t position;
	vec3_t rotation;
	i16 mount;
	i16 mountSlot;
	float velocity;
	i16 motion;
	u8 physFlags;
	NetMan man;
	float unk_01E0;
	vec3_t offset;
	u8 visible;
	i8 shadow;
} NetMonster;
#pragma pack(pop)

typedef struct {
	int object;
	i16 changed;
	i16 frame;
	u8 hidden[NUM_SWITCHGROUPS];
} NetSwitch;

typedef struct {
	int unk_0000;
	int bsp;
	int entity;
	float position;
	int nav;
	int navFlag;
} NetEntity;

typedef struct {
	u32 tag;
	vec3_t position;
} NetPush;

typedef struct {
	vec3_t position;
	vec3_t rotation;
	u32 flags;
	i16 mount;
	i16 mountSlot;
	float velocity;
	i16 motion;
	u8 physFlags;
} NetPartyPC;

typedef struct {
	int type;
} D6MSG_GENERIC, D6MSG_WAITCON, D6MSG_NOWAIT;

typedef struct {
	int type;
	u32 id;
} D6MSG_RQP, D6MSG_PWAIT, D6MSG_SRQINIT, D6MSG_PENTRY, D6MSG_PEXIT, D6MSG_REQALLGAMEOPT;

typedef struct {
	int type;
	u32 id;
	int value;
} D6MSG_START_TOWN, D6MSG_PKILLS, D6MSG_PLAYER_READY, D6MSG_MONSTER_DIFF, D6MSG_ENC_FREQ, D6MSG_LEAVE_PREGAME;

typedef struct {
	int type;
	u32 ids[MAX_PLAYERS];
	char names[MAX_PLAYERS][MAX_PLAYERNAME];
	int locations[MAX_PLAYERS];
} D6MSG_ID;

typedef struct {
	int type;
	u32 id;
	int location;
} D6MSG_PLOC;

typedef struct {
	int type;
	int status;
	int data;
} D6MSG_ACKNO;

typedef struct {
	int type;
	int partyN;
	int partyI[MAX_PC];
	int partyS[MAX_PC];
} D6MSG_PALL;

typedef struct {
	int type;
	u32 id;
	int player;
} D6MSG_DELPC;

typedef struct {
	int type;
	int item;
	vec3_t position;
	int hasEntry;
	ItemSlot entry;
} D6MSG_DROPITEM;

typedef struct {
	int type;
	int index;
} D6MSG_NEWCON;

typedef struct {
	int type;
	u32 id;
	int request;
} D6MSG_REQCON;

typedef struct {
	int type;
	int index;
	vec3_t goal;
	i16 destNav;
	i16 lastNav;
	i16 destTnav;
	i16 lastTnav;
} D6MSG_DSTACK;

typedef struct {
	int type;
	int npc;
	int player;
	int mdr;
	int question;
	int message;
	int id;
	int response;
	u8 link[MAX_PC];
	char text[NPCMESSAGESIZE];
} D6MSG_NPCMSG;

typedef struct {
	int type;
	int npc;
	int player;
	int mdr;
	int question;
	int response;
} D6MSG_RLOCK;

typedef struct {
	int type;
	int npc;
	int player;
	int reply;
	int selection;
	int response;
} D6MSG_REPLY;

typedef struct {
	int type;
	int npc;
	int player;
	int topic;
	int key;
	char text[82];
} D6MSG_NPCTLK;

typedef struct {
	int type;
	int count;
	int player;
	i16 keys[32];
} D6MSG_ADDKEY;

typedef struct {
	int type;
	int npc;
	int player;
} D6MSG_NPCBYE, D6MSG_NPCADIOS;

typedef struct {
	int type;
	int player;
	int target;
	int option;
} D6MSG_STEAL, D6MSG_FIGHT, D6MSG_VBITE, D6MSG_HIDE;

typedef struct {
	int type;
	int player;
	int target;
	int value;
	int option;
} D6MSG_SPELL, D6MSG_SPECOP;

typedef struct {
	int type;
	int player;
	i16 mode;
	i16 nextMode;
	i16 action;
	i16 animation;
	int timer;
	int frame;
	i16 sequence;
	i16 queue[MAX_ANIMQUEUE];
	i16 fatigue;
	int unk_0024;
} D6MSG_STEALACK;

typedef struct {
	int type;
	int terrObjN;
	int creaturesN;
	int phaseClock;
	int worldClock;
	int numActiveNpc;
	u32 activeNpc[128];
} D6MSG_SRQDONE;

typedef struct {
	int type;
	int color;
	int duration;
	char text[1];
} D6MSG_COMBMSG;

typedef struct {
	int type;
	int index;
	NetMan man;
} D6MSG_PMAN;

typedef struct {
	int type;
	int player;
	int item;
	int reason;
	int hasEntry;
	ItemSlot entry;
} D6MSG_GIVEITPC;

typedef struct {
	int type;
	int player;
	i16 mode;
	i16 nextMode;
	i16 action;
	i16 animation;
	int timer;
	int frame;
	i16 sequence;
	i16 queue[MAX_ANIMQUEUE];
	int target;
	int bits;
	i16 trap;
} D6MSG_REQITEMACK;

typedef struct {
	int type;
	int player;
	i16 mana[SCHOOL_NUMOF];
	i16 mode;
	i16 nextMode;
	i16 action;
	i16 animation;
	int timer;
	int frame;
	i16 sequence;
	i16 queue[MAX_ANIMQUEUE];
	i16 fatigue;
	int phaseAdjustment;
} D6MSG_SPELLACK, D6MSG_CHESTSPELLACK;

typedef struct {
	int type;
	int player;
	int target;
	int mode;
} D6MSG_REQITEM;

typedef struct {
	int type;
	int object;
} D6MSG_DELTERRO;

typedef struct {
	int type;
	u32 owner;
	u8 active[MAX_PC];
	NetPartyPC members[MAX_PC];
} D6MSG_ADDPARTY;

typedef struct {
	int type;
	u32 owner;
	u8 active[MAX_PC];
} D6MSG_DELPARTY;

typedef struct {
	int type;
	int terrObjN;
	int object;
	int item;
	vec3_t position;
	vec3_t rotation;
	int hasExtension;
	ObjExt extension;
} D6MSG_NEWITEM;

typedef struct {
	int type;
	int terrObjN;
	int monster;
	int attachment;
	int object;
	int item;
	vec3_t position;
	vec3_t rotation;
	int hasExtension;
	ObjExt extension;
} D6MSG_DETACHITEM;

typedef struct {
	int type;
	int monster;
} D6MSG_MONCLEAR, D6MSG_MONVANREM, D6MSG_POLYCET;

typedef struct {
	int type;
	int player;
	int experience;
	int gain;
	int kills[KILLS_NUMOF];
} D6MSG_AWARDEXP;

typedef struct {
	int type;
	int npc;
	int slot;
	int item;
	int value;
	int gold;
} D6MSG_NPCINV;

typedef struct {
	int type;
	int object;
	int target;
	int attachment;
} D6MSG_MSLATTACH;

typedef struct {
	int type;
	int object;
	int origin;
} D6MSG_MSLORIGIN;

typedef struct {
	int type;
	int object;
	vec3_t position;
	vec3_t rotation;
} D6MSG_MSLMOVE;

typedef struct {
	int type;
	int monster;
	int item;
	int attachment;
} D6MSG_NEWATTACH;

typedef struct {
	int type;
	int object;
	int frame;
	int sequence;
} D6MSG_OBJANIM;

typedef struct {
	int type;
	int monster;
	vec3_t position;
	int destNav;
	int lastNav;
} D6MSG_MONXLATE;

typedef struct {
	int type;
	int bsp;
	int entity;
	float position;
	int nav;
	int navFlag;
	int count;
	NetPush objects[MAX_MOVENT];
} D6MSG_MOVENT;

typedef struct {
	int type;
	int object;
	int group;
	int hidden;
} D6MSG_XPOLYS;

typedef struct {
	int type;
	int text;
	int value;
} D6MSG_TEXTMSG;

typedef struct {
	int type;
	int sound;
	int kind;
	int index;
	vec3_t offset;
} D6MSG_SFX;

typedef struct {
	int type;
	int effect;
	vec3_t start;
	vec3_t end;
	mat3_t matrix;
	int owner;
	int target;
	int spell;
	int flags;
	int slot;
} D6MSG_EFX;

typedef struct {
	int type;
	int player;
	int target;
} D6MSG_INSPECT, D6MSG_MOUNT, D6MSG_SMASH, D6MSG_FOUNTAIN, D6MSG_LATCHPROP;

typedef struct {
	int type;
	int player;
} D6MSG_MOUNTACK, D6MSG_PCLATCH, D6MSG_REQSWAPWEAP, D6MSG_REQUIVER;

typedef struct {
	int type;
	u32 id;
	int status;
	int segment;
} D6MSG_SEGLOAD;

typedef struct {
	int type;
	int player;
	int skill;
	int value;
} D6MSG_TALENT;

typedef struct {
	int type;
	int player;
	int slot;
} D6MSG_ZEROINVITEM;

typedef struct {
	int type;
	int player;
	int enabled;
} D6MSG_REVIEW;

typedef struct {
	int type;
	int player;
	int delta;
} D6MSG_HPMAX, D6MSG_PCGOLD;

typedef struct {
	int type;
	int object;
	int item;
	int extType;
} D6MSG_ADDOEXT;

typedef struct {
	int type;
	int object;
	int item;
} D6MSG_DELOEXT;

typedef struct {
	int type;
	int player;
	int key;
	char text[1];
} D6MSG_PCTALK;

typedef struct {
	int type;
	int player;
	u32 latch;
	i16 mode;
	i16 nextMode;
	i16 action;
	i16 animation;
	int frame;
	i16 sequence;
	i16 queue[MAX_ANIMQUEUE];
} D6MSG_LATCHPROPACK;

#define TWIDTYPE_VISIBLE (1)

typedef struct {
	int type;
	int prop;
	int twidType;
	int value;
} D6MSG_OBJTWID;

typedef struct {
	int type;
	int monster;
	int fadeDir;
	int fadeLevel;
	int fadeGoal;
	int fadeDelay;
} D6MSG_MONFADE;

typedef struct {
	int type;
	int player;
	Order orders;
} D6MSG_PCORDERS;

typedef struct {
	int type;
	int player;
	int target;
	int slot;
	ItemSlot entry;
} D6MSG_GIVEITEM;

typedef struct {
	int type;
	int player;
	int slot;
	ItemSlot entry;
	i16 mode;
	i16 nextMode;
	i16 action;
	i16 animation;
	int timer;
	int frame;
	i16 sequence;
	i16 queue[MAX_ANIMQUEUE];
} D6MSG_GIVEACK;

typedef struct {
	int type;
	PCMount mounts[MAX_PCMOUNT];
} D6MSG_MOUNTPACK;

typedef struct {
	int type;
	int player;
	int item;
} D6MSG_TAKEITPC;

typedef struct {
	int type;
	int player;
	int slot;
	int item;
	int charges;
} D6MSG_INVCHARGES;

typedef struct {
	int type;
	int player;
	int item;
	int slot;
} D6MSG_EQITEM;

typedef struct {
	int type;
	int player;
	OrderOps orderOps;
} D6MSG_ORDEROPS;

typedef struct {
	int type;
	int player;
	int form;
	NetMan man;
} D6MSG_POLYMORPH;

typedef struct {
	int type;
	JoinInfo info;
} D6MSG_GAMEINFO;

typedef struct {
	int type;
	int npc;
	int player;
	int mdr;
	int id;
} D6MSG_NPCMDR;

typedef struct {
	int type;
	int npc;
	int player;
} D6MSG_NPCKILLMSGQ;

typedef struct {
	int type;
	int npcId;
	int player;
	int npcRating;
	int npcFlags;
} D6MSG_NPCREGS;

typedef struct {
	int type;
	int player;
	char text[NPCMESSAGESIZE];
} D6MSG_CHATMSG;

typedef struct {
	int type;
	int monster;
	int form;
	int model;
} D6MSG_POLYMONS;

typedef struct {
	int type;
	int player;
	int slot;
	int oldItem;
	int item;
	int charges;
} D6MSG_I2ITEM;

typedef struct {
	int type;
	int index;
	int item;
	int primary;
	int alternate;
} D6MSG_SWAPWEAP, D6MSG_MONSWAPWEAP;

typedef struct {
	int type;
	int player;
	int slot;
	int item;
	int condition;
} D6MSG_DAMITEM;

typedef struct {
	int type;
	int ready[MAX_PLAYERS];
} D6MSG_ALL_PLAYERS_READY;

typedef struct {
	int type;
	u32 id;
	char text[256];
} D6MSG_PREGAME_MSG;

typedef struct {
	int type;
	int player;
	GameReg gameReg;
	int gameData[4];
} D6MSG_PCGAMEREG;

typedef struct {
	int type;
	int player;
	int flag;
	int value;
} D6MSG_PCQFLAG;

typedef struct {
	int type;
	int player;
	int spellLight;
	int spellBrite;
	int torchLight;
	int torchBrite;
} D6MSG_TORCHLIGHT;

typedef struct {
	int type;
	int index;
	u32 affliction[AFFLICT_NUMOF];
} D6MSG_AFFLI;

typedef struct {
	int type;
	int player;
	int target;
	int trap;
	int trip;
} D6MSG_DISARMTRAP;

typedef struct {
	int type;
	int player;
	int success;
} D6MSG_DISARMTRAPACK;

typedef struct {
	int type;
	int player;
	i16 ability[ABILITY_NUMOF];
	i16 mana[SCHOOL_NUMOF];
	i16 maxMana[SCHOOL_NUMOF];
	u32 known[SCHOOL_NUMOF][SPELLRANK_NUMOF];
	u32 trait[3];
} D6MSG_PCDATA;

typedef struct {
	int type;
	int player;
	int equipment[EQUIP_NUMOF];
	int quiver;
	int item;
} D6MSG_EQUIPQUIVER;

typedef struct {
	int type;
	int player;
	int npc;
} D6MSG_NPCTRADE;

typedef struct {
	int type;
	int player;
	int npc;
	int sell;
	int slot;
	ItemSlot entry;
} D6MSG_NPCBUYSELL;

typedef struct {
	int type;
	int player;
	int unk_0008;
	i16 mode;
	i16 nextMode;
	i16 action;
	i16 animation;
	int timer;
	int frame;
	i16 sequence;
	i16 queue[MAX_ANIMQUEUE];
} D6MSG_NPCBUYACK;

typedef struct {
	int type;
	int player;
	i16 mode;
	i16 nextMode;
	i16 action;
	i16 animation;
	int frame;
	i16 sequence;
	i16 queue[MAX_ANIMQUEUE];
	int target;
	int bits;
	i16 trap;
} D6MSG_SMASHACK;

typedef struct {
	int type;
	int object;
	int prop;
	vec3_t position;
	vec3_t rotation;
} D6MSG_NEWPROP;

typedef struct {
	int type;
	int player;
	i16 mode;
	i16 nextMode;
	i16 action;
	i16 animation;
	int frame;
	i16 sequence;
	i16 queue[MAX_ANIMQUEUE];
} D6MSG_FOUNTAINACK;

typedef struct {
	int type;
	int player;
	int target;
	int spell;
} D6MSG_CHESTSPELL;

typedef struct {
	int type;
	int player;
	int value;
} D6MSG_SPIRITEYE;

typedef struct {
	int type;
	int object;
	int enabled;
} D6MSG_NEWMISSILE;

typedef struct {
	int type;
	int count;
	NetSwitch records[MAX_SWITCHPACK];
} D6MSG_SWITCHPACK;

typedef struct {
	int type;
	int count;
	NetEntity records[MAX_GENTPACK];
} D6MSG_GENTPACK;

typedef struct {
	int type;
	int count;
	NetPush records[MAX_PUSHPACK];
} D6MSG_PUSHPACK;

typedef struct {
	int type;
	int count;
	NetTerrObj records[MAX_GTERPACK];
} D6MSG_GTERPACK;

typedef struct {
	int type;
	int count;
	NetObjExt records[MAX_GOXTPACK];
} D6MSG_GOXTPACK;

typedef struct {
	int type;
	int count;
	int creaturesN;
	NetMonster records[MAX_GMONPACK];
} D6MSG_GMONPACK;

typedef struct {
	int type;
	int count;
	NetMonMove records[MAX_MDPACK];
} D6MSG_MDPACK;

#pragma pack(push, 1)
typedef struct {
	int type;
	i16 count;
	int worldClock;
	int npcStopTime;
	NetPCMove records[MAX_PCPACK];
} D6MSG_PCPACK;

typedef struct {
	int type;
	i16 rider;
	i16 mount;
	vec3_t position;
	vec3_t rotation;
	vec3_t velocity;
	vec3_t delta;
	float swimRotation;
	i16 motion;
	u8 physFlags;
	NetAnim riderAnim;
	NetAnim mountAnim;
} D6MSG_PCAOP;

typedef struct {
	int type;
	u32 id;
	NetPC pc;
} D6MSG_ADDPC;

typedef struct {
	int type;
	int player;
	NetPC pc;
} D6MSG_PPC, D6MSG_PCUPDATE;

typedef struct {
	int type;
	int player;
	int model;
	int gold;
	i16 equipment[EQUIP_NUMOF];
	i16 quiver;
	i16 armor;
	int armorRating;
	NetItem inventory[INVENTORY_NUMOF];
} D6MSG_PCINV;

typedef struct {
	int type;
	int creaturesN;
	NetMonster monster;
} D6MSG_NEWMONS;

typedef struct {
	int type;
	int unk_0004;
	u8 active[MAX_PC];
	NetPartyPC members[MAX_PC];
} D6MSG_SRQPARTY;

typedef struct {
	int type;
	int player;
	int slot;
	ItemSlot entry;
} D6MSG_PCITEM;

typedef struct {
	int type;
	int player;
	int target;
	int slot;
	int option;
	ItemSlot entry;
} D6MSG_USEITEM;

typedef struct {
	int type;
	int player;
	int slot;
	ItemSlot entry;
	i16 mode;
	i16 nextMode;
	i16 action;
	i16 animation;
	int timer;
	int frame;
	i16 sequence;
	i16 queue[MAX_ANIMQUEUE];
	i16 fatigue;
} D6MSG_USEACK, D6MSG_CHESTUSEACK;

typedef struct {
	int type;
	int player;
	int target;
	int slot;
	ItemSlot entry;
} D6MSG_CHESTUSE;

typedef struct {
	int type;
	int player;
	i16 mode;
	i16 nextMode;
	i16 action;
	i16 animation;
	int timer;
	int frame;
	i16 sequence;
	i16 queue[MAX_ANIMQUEUE];
	i16 attackFlags;
	i16 fatigue;
	int unk_0026;
} D6MSG_FIGHTACK;

typedef struct {
	int type;
	int player;
	int target;
	int readyMode;
	int readyData;
	ItemSlot entry;
} D6MSG_HITSW;

typedef struct {
	int type;
	int player;
	int slot;
	ItemSlot entry;
	i16 mode;
	i16 nextMode;
	i16 action;
	i16 animation;
	int frame;
	i16 sequence;
	i16 queue[MAX_ANIMQUEUE];
	int target;
	int bits;
	i16 trap;
} D6MSG_HITSWACK;

typedef struct {
	int type;
	int player;
	i16 mode;
	i16 nextMode;
	i16 action;
	i16 animation;
	int frame;
	i16 sequence;
	i16 queue[MAX_ANIMQUEUE];
	int target;
	int bits;
	i16 trap;
} D6MSG_INSPECTACK;

typedef struct {
	int type;
	int player;
	int partner;
	int mount;
	int mountSlot;
	int slot;
	PCMount pcMount;
	float playerHeight;
	float partnerHeight;
	u8 riding;
	u8 mounted;
	i16 mode;
	i16 nextMode;
	i16 action;
	i16 animation;
	int frame;
	i16 sequence;
	i16 queue[MAX_ANIMQUEUE];
	vec3_t position;
} D6MSG_DOMOUNT;
#pragma pack(pop)

#endif

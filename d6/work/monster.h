#ifndef WW_MONSTER_H
#define WW_MONSTER_H

#include "d6types.h"
#include "dice.h"
#include "mathlib.h"
#include "path.h"
#include "d6pc.h"

#define MAX_MONSTER (240)
#define MAX_MONRECS (64)
#define MAX_FAUNA (10)
#define MAX_CONJURE (10)
#define MAX_GENENC (20)
#define MAX_MONMODEL (128)
#define MAX_MONITEM (4)
#define MAX_MONGEAR (16)
#define MAX_MONEFFECT (16)
#define MAX_MONSPELL (16)
#define MAX_ANIMQUEUE (4)
#define MAX_OVERLAY (5)
#define MAX_MONSND (3)

#define GEAR_WEAPON (1)
#define GEAR_SECOND (2)
#define GEAR_AMMO (3)
#define GEAR_SHIELD (4)
#define GEAR_HELM (5)
#define GEAR_RANGED (6)
#define GEAR_NUMOF (7)

struct MonsterGear {
	char type;
	u8 chance;
	i16 item;
};

#define ACTION_SPELL (16)
#define ACTION_USE (17)
#define ACTION_FIGHT (21)
#define ACTION_NONE (22)
#define ACTION_HIDE (25)
#define ACTION_BITE (29)
#define ACTION_LATCH (30)
#define ACTION_GIVE (31)
#define ACTION_ATTACH (32)
#define ACTION_TALK (33)
#define ACTION_STEAL (34)
#define ACTION_TRADE (35)
#define ACTION_DISARM (36)
#define ACTION_DETACH (38)
#define ACTION_SPECOP (70)
#define ACTION_WIZARDEYE (71)
#define ACTION_SMASH (74)

#define SPECOP_DRAGONFIRE (0)
#define SPECOP_EVILEYE (1)
#define SPECOP_VAMPIREBREATH (2)
#define SPECOP_VAMPIREBITE (3)
#define SPECOP_SHADOWCLOAK (4)

#define ACTIONF_REPEAT (1)

struct PCAction {
	i16 action;
	i16 target;
	i16 value;
	i16 option;
};

#define ORDER_NONE (0)
#define ORDER_GET (1)
#define ORDER_TCHEST (2)
#define ORDER_HITSW (3)
#define ORDER_MOUNT (5)
#define ORDER_LATCHPROP (6)
#define ORDER_GIVE (7)
#define ORDER_LATCHBODY (8)
#define ORDER_MOVE (9)
#define ORDER_SMASH (10)
#define ORDER_FOUNTAIN (11)

struct Order {
	u16 action;
	u8 acknowledged;
	char slot;
	u32 target;
	vec3_t dest;
};

#pragma pack(push, 1)
struct HelmData {
	vec3_t translation;
	vec3_t rotation;
	vec3_t scale;
	i16 hair;
};
#pragma pack(pop)

struct MoveRequest {
	vec3_t old;
	GraphObj *object;
	float stepHeight;
	u8 flags;
	vec3_t velocity;
	int status;
	int contact;
};

#define CURE_BLIND (1)
#define CURE_INSANE (2)
#define CURE_POISONED (3)
#define CURE_ILL (4)
#define CURE_DISEASED (5)
#define CURE_SILENCED (6)
#define CURE_AFRAID (7)
#define CURE_POSSESSED (8)
#define CURE_CURSED (9)

#define MOVEF_SLIDE (0x01)
#define MOVEF_PHYSICS (0x02)
#define MOVEF_PUSH (0x04)
#define MOVEF_NOPUSH (0x08)
#define MOVEF_KEEPLIST (0x10)
#define MOVE_STEPHEIGHT (768)
#define BODY_RADIUS (512)
#define MAX_MONHP (32500)

#define MON_GRAVEYARDSKELETON (1)
#define MON_GHOST (3)
#define MON_WORGUR (6)
#define MON_BANSHEE (7)
#define MON_XYDUSA (23)
#define MON_MONKEYWITHOBJECT (26)
#define MON_BOOGREGRUNT (44)
#define MON_ZOMBIE (57)
#define MON_ERATHSMEDOR (71)
#define MON_PLAGUEHORDE (74)
#define MON_DEMONICMINION (75)
#define MON_ANEPHAS2 (116)
#define MON_CETUDE3 (118)
#define MON_GEZERREDRA (119)
#define MON_WEREWOLF (134)
#define MON_BLOODBEARD (139)
#define MON_LONGTOOTH (143)
#define MON_HYDRA (145)
#define MON_ALABABA (147)
#define MON_DOSHIGIN (149)
#define MON_MERMAIDENAVENGER (159)
#define MON_TREEOTHEGROVE (160)
#define MON_SPECTRALKNIGHT (163)
#define MON_GIANTSWAMPFLY (170)
#define MON_GIANTTREESPIDER (173)
#define MON_TEMPLEVIPER (188)
#define MON_BONEARCHER (200)
#define MON_HOWLINGBANSHEE (228)
#define MON_TAINTEDSPECTRE (230)
#define MON_DARKLEGIONAIRE (231)
#define MON_DESERTRAPTOR (242)
#define MON_RAT (250)
#define MON_WORGURMONGREL (258)
#define MON_WILDMONKEY (259)
#define MON_ROTTINGMUMMY (268)
#define MON_SPIRITOFTHESAMURAI (275)
#define MON_SWAMPMUCK (279)
#define MON_SWAMPZOMBIE (281)
#define MON_BANDITKING (282)
#define MON_DRAGONFLY (283)
#define MON_HATAMOTO (286)
#define MON_FORESTRANGER (289)
#define MON_STOUTGUARD (298)
#define MON_FIREHOUND (307)
#define MON_ZOMBIEGHOUL (329)
#define MON_EARTHELEMENTAL (340)
#define MON_ICEELEMENTAL (342)
#define MON_ICESPRITE (343)
#define MON_NEMUZITINAGA (347)
#define MON_HELLSPAWN (350)
#define MON_JUBATHOBERS (353)
#define MON_MONTHESCULZ (354)
#define MON_TEVIKTEPORN (355)
#define MON_SHREWCHISHI (356)
#define MON_GHOSTOFGLIEBOTT (357)
#define MON_CRYSTALCOLANTH (358)
#define MON_THEDARKENEDONE (359)
#define MON_GINELENG (360)
#define MON_MADAMABBIG (361)
#define MON_RAMAKAMIL (362)

#define MODE_GUARD (-1)
#define MODE_READY (0)
#define MODE_MOVE (1)
#define MODE_FIGHT (2)
#define MODE_SPELL (3)
#define MODE_USE (4)
#define MODE_BLOCK (5)
#define MODE_WOUND (6)
#define MODE_DEATH (7)
#define MODE_DIDDLEA (8)
#define MODE_DIDDLEB (9)
#define MODE_STEAL (10)
#define MODE_TALK (11)
#define MODE_WAIT (12)
#define MODE_HOLD (13)
#define MODE_ENTRY (14)
#define MODE_GIVE (15)
#define MODE_DISARM (16)

#define MOVE_WALK (0)
#define MOVE_RUN (4)
#define MOVE_FLY (5)

#define MONF_PEACEFUL (0x00000001)
#define MONF_VANISHED (0x00000002)
#define MONF_INVULNERABLE (0x00000004)
#define MONF_RIDING (0x00000008)
#define MONF_FELL (0x00000010)
#define MONF_CRUSHED (0x00000020)
#define MONF_FADEOUT (0x00000040)
#define MONF_HIDDEN (0x00000080)
#define MONF_INVISIBLE (0x00000100)
#define MONF_HIDING (0x00000400)
#define MONF_INANIMATE (0x00000800)
#define MONF_IGNORE (0x00002000)
#define MONF_DESTNAV (0x00004000)
#define MONF_GUARD (0x00008000)
#define MONF_APPROACH (0x00010000)
#define MONF_INTERRUPT (0x00040000)
#define MONF_SAFETALK (0x00080000)
#define MONF_NETMOVE (0x00100000)
#define MONF_FOLLOWER (0x00200000)
#define MONF_ENTRY (0x00400000)
#define MONF_TALKANIM (0x00800000)
#define MONF_VANISHING (0x01000000)
#define MONF_SUMMONED (0x02000000)
#define MONF_FLIER (0x04000000)
#define MONF_HIGHFLIER (0x08000000)
#define MONF_LATCHED (0x10000000)
#define MONF_FAUNA (0x20000000)
#define MONF_SKIPANIM (0x40000000)
#define MONF_FALLING (0x80000000)

#define MOTION_WASFLYING (0x0002)
#define MOTION_JUMP (0x0004)
#define MOTION_UNDERWATER (0x0008)
#define MOTION_WATER (0x0010)
#define MOTION_FLY (0x0020)
#define MOTION_NOGRAVITY (0x0040)
#define MOTION_DESCEND (0x0080)
#define MOTION_HOLDBREATH (0x0100)
#define MOTION_PROPEL (0x0200)
#define MOTION_CRASH (0x0400)
#define MOTION_CRASHED (0x0800)
#define MOTION_LADDER (0x1000)

#define MOVEMODE_WALK (0)
#define MOVEMODE_FLY (1)
#define MOVEMODE_SWIM (2)
#define MOVEMODE_DIVE (3)
#define MOVEMODE(actor) \
	((actor).motion & MOTION_FLY ? ((actor).motion & MOTION_UNDERWATER ? MOVEMODE_DIVE : MOVEMODE_FLY) \
	                             : ((actor).motion & MOTION_UNDERWATER ? MOVEMODE_SWIM : MOVEMODE_WALK))

#define ENCHANTF_MERLINSSHIELD (0x0002)
#define ENCHANTF_LAVAWALK (0x0004)
#define ENCHANTF_REFLECTDAMAGE (0x0008)
#define ENCHANTF_BERSERK (0x0020)
#define ENCHANTF_VINEOFLIFE (0x0080)

#define ATTACKF_GIANTSTRIKE (0x0001)
#define ATTACKF_2NDWEAPON (0x0002)

#define HAIR_NONE (0)
#define HAIR_COVERED (1)
#define HAIR_SHORT (2)
#define HAIR_LONG2 (3)
#define HAIR_LONG (4)

#define EYES_OPEN (5)
#define EYES_CLOSED (6)

#define OVERLAY_NOBOOTS (1)
#define OVERLAY_BRA (29)
#define OVERLAY_FACE (30)
#define OVERLAY_WIZARDROBE (40)
#define OVERLAY_ROBE (41)
#define OVERLAY_PRIESTROBE (42)
#define OVERLAY_KIMONO (43)

#define FADE_NONE (0)
#define FADE_TRANSLUCENT (4)
#define FADE_HIDDEN (6)
#define FADE_INVISIBLE (8)

#define SUMMON_TIMED (0)
#define SUMMON_PERMANENT (1)
#define SUMMON_NPC (2)

#define MONINIT_HOLD (0x01)
#define MONINIT_DEAD (0x02)
#define MONINIT_FADEIN (0x04)
#define MONINIT_NOADJUST (0x08)
#define MONINIT_RISE (0x10)
#define MONINIT_NOTRIGGER (0x20)
#define MONINIT_ANYSPOKE (0x40)

struct Monster {
	MonRec *definition;
	GraphObj *object;
	i16 active;
	i16 monsterId;
	int flags;
	vec3_t position;
	vec3_t rotation;
	mat3_t matrix;
	float waterLevel;
	vec3_t velocity;
	float height;
	float floor;
	int sinkTimer;
	union {
		int removeTimer;
		int fallStart;
	};
	i16 spellCycle;
	float speed;
	float movement;
	PathRequest path;
	vec3_t goal;
	vec3_t targetPosition;
	vec3_t nextGoal;
	i16 blockedBy;
	i16 blockCount;
	int distance;
	int faceTarget;
	int inCombat;
	int target;
	int selectedSpell;
	int selectedItem;
	int regrowItem;
	i16 radiusNext;
	float radiusDistance;
	i16 mode;
	i16 nextMode;
	i16 action;
	i16 animation;
	u32 timer;
	i16 npcId;
	NPC *npc;
	i16 sequence;
	i16 queue[MAX_ANIMQUEUE];
	i16 equipment[EQUIP_NUMOF];
	i16 quiver;
	i16 inventory[MAX_MONITEM];
	i16 count;
	i16 effect[MAX_MONEFFECT];
	i16 strength[MAX_MONEFFECT];
	u32 duration[MAX_MONEFFECT];
	i16 hitMod;
	i16 dodgeMod;
	i16 armorMod;
	i16 damageMod;
	i16 attractMod;
	i16 speedMod;
	i16 enchantFlags;
	i16 attackFlags;
	i16 ability[ABILITY_NUMOF];
	i16 resist[RESIST_NUMOF];
	i16 currentHP;
	i16 maxHP;
	i16 fatigue;
	i16 attack;
	i16 parry;
	i16 armor;
	i16 shield;
	i16 status;
	int phaseTime;
	int phaseAdjustment;
	u32 affliction[AFFLICT_NUMOF];
	i16 mana[SCHOOL_NUMOF];
	int experience;
	vec3_t impulse;
	float impulseSpeed;
	float unk_026C;
	u16 motion;
	u8 participants;
	i16 mount;
	i16 mountSlot;
	u8 form;
	i8 fadeLevel;
	i8 fadeDir;
	i8 fadeGoal;
	i16 fadeDelay;
	i16 fadeTimer;
	i16 baseAir;
	i16 baseMaxAir;
	int currentAir;
	int maxAir;
	int breathDelay;
	int breathElapsed;
	float unk_0294;
	vec3_t offset;
	i16 woundCount;
};

#define MAX_TREASURE (10)
#define TREASUREROW_CRATE (74)
#define TREASUREROW_BARREL (75)

#define TREASURE_GOLD (1)
#define TREASURE_ITEM (2)
#define TREASURE_LIST (3)
#define TREASURE_EXP (4)

struct TreasureRec {
	i16 type;
	i16 chance;
	union {
		Dice dice;
		int choices[3];
	} result;
	i16 chance1;
	i16 chance2;
};

#define MANA_UNLIMITED (9999)
#define HEAL_ALL (10000)

#define MONSND_MOVE (0)
#define MONSND_IDLE (1)
#define MONSND_WOUND (2)
#define MONSND_DEATH (3)
#define MONSND_FIGHT (4)
#define MONSND_SPELL (5)
#define MONSND_BREATH (8)
#define MONSND_GAZE (9)
#define MONSND_NUMOF (16)

struct SoundGroup {
	char count;
	i16 timer;
	i16 sound[MAX_MONSND];
};

struct MonsterSounds {
	int id;
	char name[20];
	SoundGroup groups[MONSND_NUMOF];
};

#define MONTYPE_BEAST (0)
#define MONTYPE_HUMANOID (1)
#define MONTYPE_UNDEAD (2)
#define MONTYPE_SHADOW (3)
#define MONTYPE_DEMON (6)
#define MONTYPE_INSECT (8)
#define MONTYPE_SLIME (9)
#define MONTYPE_PLANT (10)
#define MONTYPE_FISH (11)
#define MONTYPE_ROCK (12)
#define MONTYPE_ENCHANT (13)
#define MONTYPE_DIETY (14)
#define MONTYPE_STONE (15)

#define BLOOD_RED (0)
#define BLOOD_BONE (1)
#define BLOOD_SLIME (2)
#define BLOOD_GREEN (3)

#define PORTRAIT_OGRE (49)
#define PORTRAIT_CETUDE (55)

#define MONREC_HAIR (0x00000001)
#define MONREC_SHORTHAIR (0x00000002)
#define MONREC_RUN (0x00000008)
#define MONREC_FLY (0x00000100)
#define MONREC_MOUNT (0x00000200)
#define MONREC_TRANSLUCENT (0x00000400)
#define MONREC_SWIM (0x00000800)
#define MONREC_EYES (0x00001000)
#define MONREC_AMPHIBIAN (0x00002000)
#define MONREC_WARSHIP (0x00004000)
#define MONREC_SHIPWRECK (0x00008000)
#define MONREC_RAFT (0x00010000)
#define MONREC_FLIER (0x00020000)
#define MONREC_HIGHFLIER (0x00040000)
#define MONREC_ENTRY (0x00080000)
#define MONREC_FAUNA (0x00100000)
#define MONREC_KEEP (0x00400000)

struct MonRec {
	char name[22];
	i16 type;
	i16 npc;
	i16 gender;
	i16 clan;
	i16 role;
	i16 alignment;
	i16 unk_0022;
	i16 weight;
	i16 unk_0026;
	int speed;
	i16 ability[ABILITY_NUMOF];
	u8 unk_003C[16];
	i16 resist[RESIST_NUMOF];
	Dice hp;
	i16 unk_0078;
	i16 attack;
	i16 parry;
	i16 armor;
	i16 weaponSkill;
	i16 bloodType;
	i16 diddleAnim[2];
	i16 shadow;
	i16 flyHeight;
	i16 swimDepth;
	i16 enchantLevel;
	i16 spell[2];
	int optionRange;
	int radius;
	int experience;
	u8 unk_00A0[2];
	i16 treasureIndex;
	i16 stealTreasureIndex;
	TreasureRec *treasure;
	TreasureRec *stealTreasure;
	i16 model;
	i16 overlays[MAX_OVERLAY];
	MonsterGear gear[MAX_MONGEAR];
	i16 mana[SCHOOL_NUMOF];
	u8 spells[MAX_MONSPELL];
	u8 fight;
	u8 magic;
	u8 unk_011A;
	u8 spellChance[2];
	u8 steal;
	u8 unk_011E[3];
	u8 flightChance;
	u8 unk_0122[6];
	int phaseTime;
	int missileFrameOffset;
	u32 flags;
	u8 unk_0134[8];
	Dice group;
	i16 nextChance;
	i16 nextMonRec;
	i16 alternateMonRec;
	i16 soundIndex;
	MonsterSounds *sounds;
};

extern int gMonRecN;
extern float PCSwimRot[MAX_PC];
extern int gHoldTriggerNDX;
extern u8 ovlyorder[MAX_OVERLAY];
extern int gNewCartSFX;
extern int gCartMON;

void DelHoldTrigger(int monster);
int FightRampAdjust(int owner, int base);
int MonsterRampTime(int owner);
void ModifyPhaseClock(float previous);
void Monster_SetTarget(int owner, int target, int type);
void Monster_UpdateMatrix(Monster *actor);
void Monster_SetFade(int owner, int dir, int level, int goal, int delay);
void SetMonsterMount(int owner, int index);
float MoveInTheWorld(int owner, vec3_t rotation, vec3_t translation);
void SetMonsterShadow(int owner);
void LoadMonsterToPC(int owner);
void LoadPCToMonster(int owner);
void InitPCToMonster(int owner);
void ResetMonsterWeapon(int owner);
void SetMonEquipment(int owner, const i16 *items);
void InitMONSToMonster(int owner, const vec3_t position, const vec3_t rotation, int id);
void SetMonsterGraphObject(int owner);
void TwiddleHair(GraphObj *object, int style);
void TwiddleEyes(GraphObj *object, int style);
void SetPCCostume(int owner, int cache);
int MyPCModel(int owner);
int MyPCPortrait(const PC *player);
int MyMONModel(int owner);
void LoadMonsterGFX(int owner, int model);
void PolymorphMonsterModel(int owner, int model);
void PolymorphCet(int owner);
void WarshipRotate(int owner, float requested);
int MonsterRotate(int owner, int target);
void PartyFollow(void);
void AllySpellAIFindTarget(int owner, int radius, int spell, int goodBad);
int PCMarchOrder(int owner);
void GetPartyMarchOrder(void);
void IntrMonsterAnimSet(int owner, int first, int second, int third, int fourth);
void NextMonsterAnimSet(int owner, int first, int second, int third, int fourth);
void StartWalk(int actor);
void StartRun(int actor);
void EndFly(int actor);
void EndWalk(int actor);
int RegrowAttachItem(int owner, int item);
void MonsterVanishRemove(int owner);
void MonsterVanish(int owner);
void MonsterUpdate(void);
void InitModels(void);
void UnloadModels(void);
MonRec *MonRec_Load(int id);
int WorldMonsterExists(int id);
void PCEntry_QuestInit(void);
void PCMonsterEntry(int owner);
void PCMonsterRemove(int owner);
void MonsterClear(int owner);
void MonsterEntry(int owner, int id, const vec3_t position, vec3_t rotation, int flags);
void InitPartyMonsters(void);
void InitMonsters(void);
void KillMoveSFX(void);
void DoneMonsters(void);

#endif

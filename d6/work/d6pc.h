#ifndef WW_D6PC_H
#define WW_D6PC_H

#include "d6const.h"
#include "d6types.h"
#include "item.h"
#include "bitmap.h"
#include "card.h"

#define TRAIT_WARCRY (0)
#define TRAIT_GIANTSTRIKE (1)
#define TRAIT_IRONMIGHT (2)
#define TRAIT_FURY (3)
#define TRAIT_SPELLFIRE (4)
#define TRAIT_GUARDIANWARD (5)
#define TRAIT_SNEAK (6)
#define TRAIT_HAWKSBROW (7)
#define TRAIT_TRICKERY (8)
#define TRAIT_ANCESTRALGUIDE (9)
#define TRAIT_NOBLECAUSE (10)
#define TRAIT_BERSERK (11)
#define TRAIT_SPIRITSHIELD (12)
#define TRAIT_LETHALFIST (13)
#define TRAIT_MANASEED (14)
#define TRAIT_BACKSTAB (15)
#define TRAIT_ENLIGHTENMENT (16)
#define TRAIT_SOULBANE (17)
#define TRAIT_FIREBRAND (18)
#define TRAIT_MINDSPEAK (19)
#define TRAIT_SNAKESKIN (20)
#define TRAIT_INVINCIBLEWILL (21)
#define TRAIT_DIVINEAURA (22)
#define TRAIT_DOUBLESTRIKE (23)
#define TRAIT_MERCURYSHEEL (24)
#define TRAIT_STUNNINGBLOW (25)
#define TRAIT_DODGE (26)
#define TRAIT_FLETCHERY (27)
#define TRAIT_ANCIENTLORE (28)
#define TRAIT_BLACKSMITH (29)
#define TRAIT_OCCULTIST (30)
#define TRAIT_CABALIST (31)
#define TRAIT_HEALER (32)
#define TRAIT_SCROLLLORE (33)
#define TRAIT_MERCHANT (34)
#define TRAIT_QUICKLEARNER (35)
#define TRAIT_SOULDRAIN (36)
#define TRAIT_IRONLUNG (37)
#define TRAIT_GRAVEBIND (38)
#define TRAIT_NATURESKEEPER (39)
#define TRAIT_FAERYWINGS (40)
#define TRAIT_ARMOFARGUS (41)
#define TRAIT_BOOGREISM (42)
#define TRAIT_VAMPIRISM (43)
#define TRAIT_CRUSADE (44)
#define TRAIT_OATHOFSWORDS (45)
#define TRAIT_OATHOFSCROLLS (46)
#define TRAIT_ARCANEVOID (47)
#define TRAIT_BLOODSCENT (48)
#define TRAIT_BLOODREALM (49)
#define TRAIT_REGENERATION (50)
#define TRAIT_NIGHTVISION (51)
#define TRAIT_LUCKYCHARM (52)
#define TRAIT_GOLDDIGGER (53)
#define TRAIT_TIGERSTRIKE (54)
#define TRAIT_QUICKSPEAK (55)
#define TRAIT_DEADFALL (56)
#define TRAIT_HEROICLEGACY (57)
#define TRAIT_GUARDIANANGEL (58)
#define TRAIT_CHIMASTER (59)
#define TRAIT_DRAGONFIRE (60)
#define TRAIT_CLOAKOFNIGHT (61)
#define TRAIT_EVILEYE (62)
#define TRAIT_VAMPIREBREATH (63)
#define TRAIT_NATURALLEADER (64)
#define TRAIT_MUSICIAN (65)
#define TRAIT_NUMOF (66)

#define MAX_SPELLMEMORY (5)
#define MAX_ROSTER (15)
#define BANNER_NUMOF (6)
#define ROSTER_INN (0)
#define ROSTER_OUT (1)
#define ROSTER_PARTY (2)
#define MAX_PCMOUNT (16)
#define MAX_SEATS (6)
#define MAX_LEXICON (720)
#define MAX_RESISTANCE (100)
#define MAX_LUCK (100)
#define PORTRAIT_NUMOF (56)

#define PCBOX_WIDTH (100)
#define PCBOX_HEIGHT (202)
#define PARTYBOX_WIDTH (100)
#define PARTYBOX_HEIGHT (80)
#define PORTRAIT_WIDTH (51)
#define PORTRAIT_HEIGHT (56)
#define HPBAR_HEIGHT (56)
#define PCBOX_SELECTED (1)
#define PCBOX_BUSY (2)
#define PCBOX_JEWEL (4)

#define CLAN_HUMAN (0)
#define CLAN_ELF (1)
#define CLAN_DWARF (2)
#define CLAN_GNOME (3)
#define CLAN_PIXIE (4)
#define CLAN_OMPHAAZ (5)
#define CLAN_WHISKAH (6)
#define CLAN_GOURK (7)
#define CLAN_RATLING (8)
#define CLAN_LIZZORD (9)
#define CLAN_NUMOF (10)

#define ROLE_WARRIOR (0)
#define ROLE_WIZARD (1)
#define ROLE_PRIEST (2)
#define ROLE_ROGUE (3)
#define ROLE_RANGER (4)
#define ROLE_BARD (5)
#define ROLE_SAMURAI (6)
#define ROLE_PALADIN (7)
#define ROLE_BARBARIAN (8)
#define ROLE_MONK (9)
#define ROLE_NINJA (10)
#define ROLE_WARLOCK (11)
#define ROLE_ASSASSIN (12)
#define ROLE_ZENMASTER (13)
#define ROLE_VALKYRIE (14)
#define ROLE_NUMOF (15)

#define GENDER_MALE (0)
#define GENDER_FEMALE (1)
#define GENDER_NUMOF (2)

#define STATUS_OK (0)
#define STATUS_STONE (1)
#define STATUS_INANIMATE (2)
#define STATUS_DEAD (3)
#define STATUS_BONES (4)
#define STATUS_ASH (5)
#define STATUS_LOST (6)
#define STATUS_NUMOF (7)

#define AFFLICT_ASLEEP (0)
#define AFFLICT_AFRAID (1)
#define AFFLICT_SILENCED (2)
#define AFFLICT_PARALYZED (3)
#define AFFLICT_BLIND (4)
#define AFFLICT_INSANE (5)
#define AFFLICT_POISONED (6)
#define AFFLICT_POISONINTERVAL (7)
#define AFFLICT_POISONTIMER (8)
#define AFFLICT_ILL (9)
#define AFFLICT_DISEASED (10)
#define AFFLICT_CHARMED (11)
#define AFFLICT_CURSED (12)
#define AFFLICT_POSSESSED (13)
#define AFFLICT_NUMOF (14)

#define ENCHANT_BLESS (1)
#define ENCHANT_WEAKEN (2)
#define ENCHANT_SHADOW (3)
#define ENCHANT_INVISIBLE (4)
#define ENCHANT_TOUGHEN (5)
#define ENCHANT_HASTEN (6)
#define ENCHANT_SLOW (7)
#define ENCHANT_ARMOR (8)
#define ENCHANT_SOFTEN (9)
#define ENCHANT_BLOODLUST (10)
#define ENCHANT_HEROICMIGHT (11)
#define ENCHANT_NIMBLE (12)
#define ENCHANT_LURE (13)
#define ENCHANT_REPEL (14)
#define ENCHANT_VINEOFLIFE (15)
#define ENCHANT_LAVAWALK (16)
#define ENCHANT_REFLECTDAMAGE (17)
#define ENCHANT_BERSERK (18)
#define ENCHANT_MERLINSSHIELD (19)
#define ENCHANT_NUMOF (20)

#define ABILITY_STRENGTH (0)
#define ABILITY_INTELLECT (1)
#define ABILITY_SPIRITUALITY (2)
#define ABILITY_DEXTERITY (3)
#define ABILITY_AGILITY (4)
#define ABILITY_FORTITUDE (5)
#define ABILITY_WILL (6)
#define ABILITY_PRESENCE (7)
#define ABILITY_NUMOF (8)
#define MAX_ABILITY (24)
#define MAX_TRAINABILITY (20)
#define MAX_BONUSABILITY (18)

#define SKILL_SWORD (1)
#define SKILL_AXE (2)
#define SKILL_MACE (3)
#define SKILL_POLE (4)
#define SKILL_DAGGER (5)
#define SKILL_BOW (6)
#define SKILL_THROWING (7)
#define SKILL_2NDWEAPON (8)
#define SKILL_SHIELD (9)
#define SKILL_KUNGFU (10)
#define SKILL_SORCERY (11)
#define SKILL_SPIRITCRAFT (12)
#define SKILL_SUNCRAFT (13)
#define SKILL_MOONCRAFT (14)
#define SKILL_VINECRAFT (15)
#define SKILL_STONECRAFT (16)
#define SKILL_FIENDCRAFT (17)
#define SKILL_LEADERSHIP (18)
#define SKILL_ATHLETICS (19)
#define SKILL_SCOUT (20)
#define SKILL_TRAPS (21)
#define SKILL_PICKPOCKET (22)
#define SKILL_STEALTH (23)
#define SKILL_FORGE (24)
#define SKILL_ARTIFACTS (25)
#define SKILL_ENCHANTS (26)
#define SKILL_BLESSINGS (27)
#define SKILL_GALLANTRY (28)
#define SKILL_PROWESS (29)
#define SKILL_DEATHSTRIKE (30)
#define SKILL_INCANTATION (31)
#define SKILL_MUSIC (32)
#define SKILL_NUMOF (33)
#define MAX_SKILL (SKILL_NUMOF - 1)
#define PCSKILL_NUMOF (40)
#define MAX_PCSKILL (20)
#define MAX_PCEFFECT (16)
#define MIN_SCHOOLMANA (20)
#define MAX_SKILLLEVEL (12)

#define SCHOOL_SPIRIT (0)
#define SCHOOL_SUN (1)
#define SCHOOL_MOON (2)
#define SCHOOL_VINE (3)
#define SCHOOL_STONE (4)
#define SCHOOL_FIEND (5)
#define SCHOOL_NUMOF (6)
#define SPELLRANK_NUMOF (7)
#define QUEST_GIVEN (1)
#define QUEST_DONE (2)
#define QFLAG_RAPTOREGG (1)
#define QFLAG_TRICKERYSCROLL (2)
#define QFLAG_SPIRITOFTHESAMURAI (4)
#define QFLAG_MASTUSSWORD (28)
#define QFLAG_WEREWOLF (35)
#define QFLAG_DOSHIGIN (40)
#define QFLAG_BLOODBEARD (43)
#define QFLAG_CETUDE (55)
#define QFLAG_ANEPHAS (56)
#define QFLAG_JUBATHOBERS (60)
#define QFLAG_MONTHESCULZ (61)
#define QFLAG_TEVIKTEPORN (62)
#define QFLAG_SHREWCHISHI (63)
#define QFLAG_GHOSTOFGLIEBOTT (64)
#define QFLAG_XYDUSA (65)
#define QFLAG_BANDITKING (66)
#define QFLAG_CRYSTALCOLANTH (67)
#define QFLAG_THEDARKENEDONE (68)
#define QFLAG_HYDRA (69)
#define QFLAG_GINELENG (70)
#define QFLAG_MADAMABBIG (71)
#define QFLAG_RAMAKAMIL (72)
#define QFLAG_SAINTSRING (73)
#define QFLAG_NUMOF (256)
#define NPCREG_NUMOF (192)
#define PFLAG_NUMOF (32)
#define MAX_REPLY (16)

#define EQUIP_PRIMARY (0)
#define EQUIP_SECONDARY (1)
#define EQUIP_ALTERNATE (2)
#define EQUIP_ALTERNATE2 (3)
#define EQUIP_NUMOF (4)

#define GUILD_WARRIOR (0)
#define GUILD_WIZARD (1)
#define GUILD_PRIEST (2)
#define GUILD_THIEF (3)
#define GUILD_BUSHI (4)
#define GUILD_NUMOF (8)
#define TRAINING_DONATED (0x80)

#define GAMEREG_TIME (0x01)
#define GAMEREG_KILLS (0x02)

#define GAMEDATA_TIME (0)
#define GAMEDATA_KILLS (1)

#define KILLS_OWN (0)
#define KILLS_NPC (1)
#define KILLS_PC (2)
#define KILLS_ASSIST (3)
#define KILLS_NUMOF (4)

#define STONEOP_NORMAL (0)
#define STONEOP_ATTACK (1)
#define STONEOP_DEFEND (2)
#define STONEOP_RETREAT (3)

#define OPTION_FIGHT (0)
#define OPTION_SPELL (1)
#define OPTION_USE (3)
#define OPTION_SPECOP (4)
#define OPTION_SHOP (5)
#define OPTION_NUMOF (6)

#define OP_QUIT (0)
#define OP_LEAVE (20)
#define OP_SAVEGAME (50)
#define OP_LOADGAME (51)
#define OP_OPTIONS (52)
#define OP_NONE (-1)

#define FORM_NORMAL (0)
#define FORM_OGRE (1)
#define FORM_TOAD (2)
#define FORM_VEMORA (3)
#define FORM_POSSESSED (4)
#define FORM_RELEASED (5)

struct PCMount {
	i16 owner;
	char capacity;
	u8 queued;
	u8 steering;
	i16 seats[MAX_SEATS];
};

struct LexiconRec {
	int key;
	int scroll;
	int top;
};

struct ReplyRec {
	i16 active;
	i16 actor;
	i16 count;
	i16 reply;
	i16 response;
	i16 top;
};

struct GameReg {
	u16 flags;
	u16 unk_0002;
};

struct OrderOps {
	char banner;
	u8 stoneOp;
	u8 follow;
	u8 unk_0003;
	u8 option[OPTION_NUMOF];
};

struct PC {
	u32 owner;
	int rosterSlot;
	char name[16];
	i16 gender;
	i16 clan;
	i16 role;
	i16 ability[ABILITY_NUMOF];
	i16 resist[RESIST_NUMOF];
	i16 adjustedResist[RESIST_NUMOF];
	i16 count;
	i16 effect[MAX_PCEFFECT];
	i16 strength[MAX_PCEFFECT];
	u32 duration[MAX_PCEFFECT];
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
	i16 unk_011A;
	i16 attack;
	i16 unk_011E;
	i16 parry;
	i16 armor;
	i16 shield;
	i16 unk_0126;
	int armorRating;
	int rampUp;
	i16 model;
	i16 portrait;
	u8 face;
	u8 shortHair;
	u32 unk_0138;
	u8 unk_013C[4];
	i16 skills[PCSKILL_NUMOF];
	u32 trait[3];
	i16 status;
	u32 affliction[AFFLICT_NUMOF];
	i16 mana[SCHOOL_NUMOF];
	i16 maxMana[SCHOOL_NUMOF];
	u32 known[SCHOOL_NUMOF][SPELLRANK_NUMOF];
	ItemSlot inventory[INVENTORY_NUMOF];
	i16 equipment[EQUIP_NUMOF];
	i16 quiver;
	i16 unk_1CD6[8];
	u8 questFlags[QFLAG_NUMOF];
	i8 npcRating[NPCREG_NUMOF];
	u32 npcFlags[NPCREG_NUMOF];
	int lexiconN;
	i16 lexicon[MAX_LEXICON];
	i16 points;
	i16 unk_274E;
	int worldHeight;
	int speed;
	OrderOps orderOps;
	i16 form;
	int townNumber;
	int formDuration;
	u8 unk_276C[24];
	int kills[KILLS_NUMOF];
	u8 membership[GUILD_NUMOF];
	u8 roleLevel[ROLE_NUMOF];
	i8 roleProgress[ROLE_NUMOF];
	u32 training;
	int bankGold;
	GameReg gameReg;
	u32 guildItems[GUILD_NUMOF];
	int gameData[4];
};

extern int gNewOpsReady;

void InitOps(void);
void ClearOps(void);
void AddOp(int value, int slot, char *label);
void UpdateOps(void);
void PressOp(int index);
int GetDeadPortraitNum(const PC *player);
Bmp16 *LoadDeadPortrait(int index);
void AddSplatter(int owner, int damage);
void REVIEWPlotStatusIcons(const PC *player, int owner, int x, int y);
void DrawPCBoxOverlay(PC *player, int x, int y);
void PCBox(PC *player, int owner, int update, Snapshot *snapshot, int flags);
void InitPCDisplay(void);
void DonePCDisplay(void);
int PCUpdateCheck(int selected, int slot);
int LPCStatusUpdate(int selected, int slot);
int PCTownUpdate(int selected, int slot);

#endif

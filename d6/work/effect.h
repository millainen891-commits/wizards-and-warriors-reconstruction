#ifndef WW_EFFECT_H
#define WW_EFFECT_H

#include "d6types.h"
#include "mathlib.h"

#define MAX_EFX (32)

#define EFX_FLAMESTRIKE (0)
#define EFX_TRAIL_RAINBOW (1)
#define EFX_LIGHTNING (2)
#define EFX_TRAIL_BSPARK (3)
#define EFX_FIREBOMB (4)
#define EFX_TRAIL_YSPARK (5)
#define EFX_MMISSILE (6)
#define EFX_BURN (7)
#define EFX_ICERAVEN (8)
#define EFX_ZAP (9)
#define EFX_FIST (10)
#define EFX_SKULL (11)
#define EFX_CSPHERE (12)
#define EFX_SPARKBALL (13)
#define EFX_SPIKEBALL (14)
#define EFX_PCYLINDER_YSPARK (15)
#define EFX_EYEBALL (16)
#define EFX_LIGHT (17)
#define EFX_BLUELIGHT (18)
#define EFX_BUTFLOW (19)
#define EFX_VORTEX (20)
#define EFX_SLIMESPIT (21)
#define EFX_GAZE (22)
#define EFX_SCREAM (23)
#define EFX_ICEBREATH (24)
#define EFX_FIREBREATH (25)
#define EFX_FLARE (26)
#define EFX_DISPELL (27)
#define EFX_BLOODC1 (29)
#define EFX_BLOODC2 (30)
#define EFX_BLOODC3 (31)
#define EFX_NUKE (32)
#define EFX_PORTAL (33)
#define EFX_BONE (34)
#define EFX_SLIME (35)
#define EFX_ER_EXPLOSION (36)
#define EFX_FL_EXPLOSION (37)
#define EFX_FB_EXPLOSION (38)
#define EFX_TRAIL_RSPARK (39)
#define EFX_REALFIRE (40)
#define EFX_FIREWALL (41)
#define EFX_GBLOOD (42)
#define EFX_BUBBLES (43)
#define EFX_BLESSCROSS (44)
#define EFX_LIGHTBEAM (45)
#define EFX_CHAINLIGHTNING (46)
#define EFX_PLASMA (47)
#define EFX_PCOLLAPSE (48)
#define EFX_BCIRCLE (49)
#define EFX_UNBCIRCLE (50)
#define EFX_SLEEP (51)
#define EFX_PCYLINDER_RSPARK (52)
#define EFX_PCYLINDER_BSPARK (53)
#define EFX_PCYLINDER_GSPARK (54)
#define EFX_PCYLINDER_GBSPARK (55)
#define EFX_PCYLINDER_PPSPARK (56)
#define EFX_PCYLINDER_PRSPARK (57)
#define EFX_PCYLINDER_PSPARK (58)
#define EFX_PCYLINDER_YGSPARK (59)
#define EFX_STAR_EXPLOSION (60)
#define EFX_FIRESTORM (61)
#define EFX_ROCKSTORM (62)
#define EFX_ICESTORM (63)
#define EFX_ROCKSTORM_EXP (64)
#define EFX_ICESTORM_EXP (65)
#define EFX_MAGICSHIELD (66)
#define EFX_POISONBREATH (67)
#define EFX_POISONCLOUD (68)
#define EFX_FIRECLOUD (69)
#define EFX_DRAINLIFE (70)
#define EFX_EXPLOSIONRING (71)
#define EFX_TMASTER (72)
#define EFX_ICEBALL (73)
#define EFX_METEOR (74)
#define EFX_BLOODBATH (75)
#define EFX_BLOODBATH_EXP (76)
#define EFX_VIPER (77)
#define EFX_PIXIE (78)
#define EFX_BARREL_EXP (79)
#define EFX_CRATE_EXP (80)
#define EFX_VOMIT (81)
#define EFX_DAZZLEBATH (82)
#define EFX_DAZZLEBATH_EXP (83)
#define EFX_BLIND (84)
#define EFX_PARTICLECLOUD_GOLD (85)
#define EFX_PARTICLECLOUD_GREEN (86)
#define EFX_PARTICLECLOUD_BLUE (87)
#define EFX_PARTICLECLOUD_RED (88)
#define EFX_GASBALL_FIRE (89)
#define EFX_GASBALL_PAIN (90)
#define EFX_GASBALL_POIS (91)
#define EFX_GASBALL_ICE (92)
#define EFX_SWARM (93)
#define EFX_FREEZE (94)
#define EFX_FIREDROP (95)
#define EFX_SPORECLOUD (96)
#define EFX_NUMOF (97)

#define EFXSTATE_ACTIVE (0)
#define EFXSTATE_HIT (1)
#define EFXSTATE_DONE (2)

#define EFXF_NOCOLLIDE (0x01)
#define EFXF_NOTRACK (0x02)
#define EFXF_NOWORLD (0x04)
#define EFXF_DRAWLAST (0x08)
#define EFXF_SKIPPROP (0x10)
#define EFXF_PROPTARGET (0x20)

#define EFXKIND_WATER (0x01)

#define FIREBALL_NORMAL (0)
#define FIREBALL_BOMB (1)

struct Effect {
	vec3_t position;
	vec3_t direction;
	float distance;
	float velocity;
	int type;
	int phase;
	vec3_t originalDirection;
	float startHeight;
	float startDistance;
	int sourceAttach;
	int targetAttach;
	int timer;
	void (*animate)(struct Effect *);
	void (*draw)(struct Effect *, Camera *);
	float scale;
	float size;
	float time;
	int frame;
	int slot;
	int emitter;
	int endEmitter;
	int state;
	int owner;
	int target;
	int spell;
	GraphObj *object;
	PModel *pmodel;
	float maxDistance;
	float elapsedTime;
	vec3_t rotation;
	i16 flags;
};

struct Fireball {
	int type;
	GraphObj *object;
};

#endif

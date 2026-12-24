#ifndef WW_PARTICLE_H
#define WW_PARTICLE_H

#include "d6types.h"
#include "pal16.h"
#include "mathlib.h"

typedef struct Particle Particle;
typedef struct Emitter Emitter;
typedef struct EmitterDesc EmitterDesc;
typedef struct ParticleTrailSet ParticleTrailSet;
typedef struct ParticleTrail ParticleTrail;
typedef struct Explosion Explosion;
typedef struct ExplosionAnimation ExplosionAnimation;

#define MAX_PARTICLES (4096)
#define MAX_EMITTERS (1024)
#define MAX_EMITTER_DESC (32)
#define MAX_PARTICLE_ANIM (16)
#define MAX_PARTICLE_ALPHA (16)
#define MAX_PARTICLE_PAL (8)
#define MAX_PARTICLE_TRAILS (8)
#define MAX_TRAIL_SETS (32)
#define MAX_SET_PARTICLES (512)
#define MAX_PARTICLE_EXPLOSIONS (16)
#define MAX_EXPLOSION_PARTICLES (256)
#define MAX_PARTICLE_ANIMATED (8)
#define MAX_FIREWALLS (24)

#define EMITTER_EXPLOSIONA (0)
#define EMITTER_EXPLOSIONB (1)
#define EMITTER_STARSBOUNCE (2)
#define EMITTER_SKULLSPARKS (3)
#define EMITTER_CLOUD_SEED (4)
#define EMITTER_CLOUD (5)
#define EMITTER_LAVA_RAIN (6)
#define EMITTER_LIGHTNING_SPARKS (7)
#define EMITTER_SLEEP (8)
#define EMITTER_SLEEPEXPLOSION (9)
#define EMITTER_SLEEPDUMMY (10)
#define EMITTER_BIND2 (11)
#define EMITTER_HEAL1 (12)
#define EMITTER_HEAL2 (13)
#define EMITTER_STARSBOUNCE_PSPARK (14)
#define EMITTER_STARSBOUNCE_BSPARK (15)
#define EMITTER_STARSBOUNCE_GSPARK (16)
#define EMITTER_STARSBOUNCE_YGSPARK (17)
#define EMITTER_STARSBOUNCE_PPSPARK (18)
#define EMITTER_STARSBOUNCE_PRSPARK (19)
#define EMITTER_STARSBOUNCE_GBSPARK (20)
#define EMITTER_STARSBOUNCE_RSPARK (21)
#define EMITTER_MMSTARS_A (22)
#define EMITTER_MMSTARS_B (23)
#define EMITTER_MMSTARS_C (24)
#define EMITTER_MMSTARS_D (25)
#define EMITTER_EXPLOSIONB_RSPARK (26)
#define EMITTER_EXPLOSIONC (27)
#define EMITTER_EXPLOSIOND (28)
#define EMITTER_EREXPLOSION (29)
#define EMITTER_SPARKSEXPLOSION (30)

#define EMITF_RELATIVE (0x01)
#define EMITF_PASSPARTICLES (0x02)
#define EMITF_NOCOLLIDE (0x04)
#define EMITF_CHILDSPEED (0x10)
#define EMITF_CHILDONHIT (0x20)
#define EMITF_BOUNCE (0x40)

#define EDESCF_RELATIVEDIR (0x01)
#define EDESCF_PASSPARTICLES (0x02)
#define EDESCF_CHILDATEND (0x04)
#define EDESCF_BURST (0x08)

#define TRAILSTYLE_PALETTE (2)
#define TRAILSTYLE_SPRITE (3)

#define TRAILTYPE_FIREBALL (1)
#define TRAILTYPE_FIREBOMB (2)
#define TRAILTYPE_MMISSILE (3)
#define TRAILTYPE_RAINBOW (4)

struct Particle {
	Particle *prev;
	Particle *next;
	u8 flags;
	vec3_t position;
	vec3_t velocity;
	vec3_t unk_0024;
	float size;
	int life;
	int frame;
};

struct Emitter {
	int active;
	u8 flags;
	Particle *head;
	int capacity;
	int count;
	float fraction;
	int type;
	vec3_t position;
	vec3_t direction;
	vec3_t end;
	float speed;
	int stopping;
	u8 collision;
	int life;
	int owner;
	int target;
	int spell;
};

struct EmitterDesc {
	char name[24];
	u32 flags;
	float yaw;
	float yawRange;
	float pitch;
	float pitchRange;
	float speed;
	float speedRange;
	int life;
	int lifeRange;
	int size;
	int sizeRange;
	int alphaSize;
	float rate;
	float rateRange;
	vec3_t gravity;
	int unk_005C;
	int lastFrame;
	int child;
	int stopCount;
	int duration;
	int initialTime;
	int anim;
	Pal16 *palette;
	Alpha *alpha;
};

struct ParticleTrailSet {
	u8 age;
	vec3_t center;
	vec3_t particles[MAX_SET_PARTICLES];
};

struct ParticleTrail {
	int active;
	int head;
	int style;
	u8 collision;
	vec3_t direction;
	int count;
	int particles;
	float rate;
	float integral;
	float fraction;
	float endSize;
	float startSize;
	float sizeStep;
	int spread;
	float speed;
	Pal16 *palette;
	int firstColor;
	int lastColor;
	int colorStep;
	int rise;
	vec3_t step;
	mat3_t matrix;
	vec3_t position;
	vec3_t previous;
	ParticleTrailSet sets[MAX_TRAIL_SETS];
	vec3_t reference;
	vec3_t normal;
	float distance;
	int unk_302BC;
	int owner;
	int target;
	int spell;
	int subtype;
	int anim;
	int frame;
	float spriteScale;
	u16 flags;
	i16 type;
};

struct Explosion {
	int active;
	float gravity;
	float gravityStep;
	float velocityStep;
	float deceleration;
	Pal16 *palette;
	float startColor;
	float colorDelta;
	float color;
	float delay;
	float elapsed;
	int count;
	float radius;
	float duration;
	vec3_t origin;
	u8 unk_0044[MAX_EXPLOSION_PARTICLES];
	vec3_t positions[MAX_EXPLOSION_PARTICLES];
	vec3_t velocities[MAX_EXPLOSION_PARTICLES];
	int mode;
	int anim;
	int frame;
	float scale;
};

struct ExplosionAnimation {
	int active;
	float size;
	vec3_t position;
	int count;
	float duration;
	float frame;
	float rate;
};

int EFX_Init(Camera *camera, int kind, const vec3_t start, const vec3_t *matrix, const vec3_t end, int owner,
	int target, int spell, int flags, int attachment);
void DrawParticleEffects(Camera *camera);
void HandleParticleEffects(Camera *camera);
void ClearParticleSystem(void);
void InitParticleSystem(void);
void FreeParticleSystem(void);

#endif

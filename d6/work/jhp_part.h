#ifndef WW_JHP_PART_H
#define WW_JHP_PART_H

#include "d6types.h"
#include "mathlib.h"
#include "camera.h"

#define MAX_JPARTICLES (2048)
#define MAX_JEMITTERS (64)
#define MAX_JPASSETS (3)
#define MAX_PROPEFX (256)

#define JPE_FOUNTAIN (0)
#define JPE_BURST (1)
#define JPE_PIXIE (2)
#define JPE_LIGHTNING (3)
#define JPE_BOUNCE (4)
#define JPE_ORBIT (5)
#define JPE_SWARM (6)
#define JPE_VORTEX (7)
#define JPE_EXPLOSION (8)
#define JPE_BLOODBATH (9)
#define JPE_DAZZLEBATH (10)
#define JPE_BLOODBURST (11)
#define JPE_PARTICLECLOUD (12)
#define JPE_GASBALL (13)
#define JPE_SCREAM (14)
#define JPE_FREEZE (15)
#define JPE_FLARE (16)
#define JPE_MMISSILE (17)
#define JPE_SPARKS (18)
#define JPE_PUFF (19)
#define JPE_FLAME (20)
#define JPE_GLITTER (21)
#define JPE_SMOKE (22)
#define JPE_CLOUD (23)
#define JPE_FIREWALL (24)
#define JPE_STEAM (25)
#define JPE_DROPS (26)
#define JPE_SPLASH (27)
#define JPE_SKULLTRAIL (28)
#define JPE_SKULLHIT (29)
#define JPE_SPRAY (30)
#define JPE_NUMOF (31)

#define JPF_ACTIVE (0x0001)
#define JPF_FOLLOW (0x0002)
#define JPF_CONE (0x0004)
#define JPF_BOUNCE (0x0008)
#define JPF_DIEONHIT (0x0010)
#define JPF_FIXED (0x0020)
#define JPF_RING (0x0040)
#define JPF_SPHERE (0x0080)
#define JPF_HALFSPHERE (0x0100)
#define JPF_SPRITERING (0x0200)
#define JPF_NOANIM (0x0400)
#define JPF_PROP (0x0800)
#define JPF_ENDLESS (0x1000)
#define JPF_PAUSED (0x2000)
#define JPF_WATER (0x4000)

#define JPU_POSITION (0x01)
#define JPU_DIRECTION (0x02)
#define JPU_STOP (0x04)
#define JPU_PAUSE (0x10)
#define JPU_RESUME (0x20)

#define PROPEFXF_NOMODEL (0x00000001U)
#define PROPEFXF_USED (0x80000000U)

typedef struct jParticle jParticle;
typedef struct jEDesc jEDesc;
typedef struct jEmitter jEmitter;
typedef struct PropEffect PropEffect;

struct jParticle {
	jParticle *prev;
	jParticle *next;
	int stage;
	float remaining;
	float speed;
	float size;
	vec3_t position;
	vec3_t motion;
	float age;
	int opacity;
	int frame;
	int assetSlot;
	float ringSpeed;
};

struct jEDesc {
	int type;
	u32 flags;
	int limit;
	vec3_t direction;
	int spread;
	int radius;
	float lifetime;
	float gravity;
	float interval;
	float duration[3];
	int speed;
	int speedSpread;
	int size;
	int sizeSpread;
	int child;
	int numAssets;
	int assets[MAX_JPASSETS];
};

struct jEmitter {
	jEDesc desc;
	u32 id;
	int count;
	jParticle *head;
	float elapsed;
	vec3_t position;
};

struct PropEffect {
	u8 unk_0000[12];
	jEmitter *emitter;
	jParticle *storage;
	jParticle *pool;
	u32 flags;
};

extern jEDesc g_jEDescList[JPE_NUMOF];
extern jParticle *g_jParticlePool;
extern int s_jnumFrames;

void jp_ResetEmitterSys(void);
int jp_HandleEmitter(jEmitter *e, int elapsedFrames);
unsigned jp_CreateEmitter(int type, const vec3_t position, const vec3_t direction, int asset0, int asset1,
	int asset2, float scale, unsigned flags);
void jp_InitEmitterDescriptions(void);
void jp_DrawEmitter(Camera *camera, jEmitter *e);
void jp_DrawEmitters(Camera *ctx);
void jp_ProcessEmitters(void);
void jp_UpdateEmitterData(unsigned id, unsigned mask, const vec3_t position, const vec3_t direction);
void jp_InitEmitterSys(void);
void jp_FreeEmitterSys(void);

#endif

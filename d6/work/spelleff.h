#ifndef WW_SPELLEFF_H
#define WW_SPELLEFF_H

#include "d6types.h"
#include "mathlib.h"
#include "bitmap.h"
#include "card.h"
#include "effect.h"

#define MAX_PLASMAS (32)
#define MAX_PLASMA_PALETTES (8)
#define PLASMA_SIZE (32)

#define PLASMA_SMOKE (0)
#define PLASMA_BLOOD (1)

#define MAX_BUBBLESETS (32)
#define MAX_BUBBLES (32)

#define MAX_FIREWALL_EMITTERS (16)

#define MAX_STORMSPELLS (32)
#define MAX_STORMBITS (32)

#define STORMF_ACTIVE (0x01)
#define STORMF_HIT (0x04)
#define STORMF_FADE (0x08)
#define STORMF_WATER (0x10)

typedef struct {
	u8 active;
	Bitmap bitmap;
	CardTexture texture;
	float scale;
	int hotspots;
	int life;
	int type;
} Plasma;

typedef struct {
	int active;
	vec3_t positions[MAX_BUBBLES];
	int visible[MAX_BUBBLES];
	int distance[MAX_BUBBLES];
	int size[MAX_BUBBLES];
	float driftX[MAX_BUBBLES];
	float driftZ[MAX_BUBBLES];
} BubbleSet;

typedef struct {
	u32 count;
	int emitter[MAX_FIREWALL_EMITTERS];
	vec3_t position[MAX_FIREWALL_EMITTERS];
} FireWallEmitters;

typedef struct {
	int spell;
	int owner;
	int target;
	vec3_t previous;
	vec3_t position;
	float age;
	u32 flags;
	int frame;
	vec3_t direction;
	float lifetime;
} StormBit;

typedef struct {
	int owner;
	int target;
	int spell;
	int count;
	float accum;
	StormBit bits[MAX_STORMBITS];
	mat3_t basis;
	vec3_t center;
	vec3_t damageCenter;
	float rate;
	float startSize;
	float speed;
	float endSize;
	float duration;
	float elapsed;
	float cloudTime;
	int type;
	int active;
	i16 flags;
	float animTime;
	int attachment;
	vec3_t lateral;
	int sweepBack;
	float sweep;
	float time;
	int arrived;
} StormSpell;

extern Anim *s_pAnimA;
extern int g_TLSpriteStoreToPostDrawList;
extern const float g_VelocityInitArray[EFX_NUMOF];
extern const float g_MaxDistanceInitArray[EFX_NUMOF];
extern CardTexture *s_vTex;
extern Alpha *lightbeamGlow[4];
void drawSprite(const vec3_t center, Bitmap *bitmap, float width, float height, Camera *camera, int mode, int
	alpha);
void InitPlasma(void);
void DeInitPlasma(void);
int CreatePlasmaBitmap(int type, float scale, int hotspots, int life);
void Bubbles_Load(void);
void Bubbles_Free(void);
int BubbleSet_Create(const vec3_t origin);
void Fireball_Load(void);
void Fireball_Free(void);
Fireball *Fireball_Create(int selector);
void Fireball_Destroy(Fireball *fire);
void Fireball_Animate(Fireball *fire);
void Fireball_Draw(Fireball *fire, Camera *camera);
void Lightning_Load(void);
void DrainLife_Load(void);
void DrainLife_Free(void);
void MMissile_Load(void);
void MMissile_Free(void);
void Burn_Load(void);
void Burn_Free(void);
void Firebird_Load(void);
void Firebird_Free(void);
void LightBeam_Load(void);
void LightBeam_Free(void);
void Zap_Load(void);
void Zap_Free(void);
void Fist_Load(void);
void Fist_Free(void);
void Skull_Load(void);
void Skull_Free(void);
void CSphere_Load(void);
void CSphere_Free(void);
void Sparkball_Load(void);
void Sparkball_Free(void);
void Spikeball_Load(void);
void Spikeball_Free(void);
void Star_Explosion_Load(void);
void Star_Explosion_Free(void);
void PCylinder_Load(void);
void PCylinder_Free(void);
void BlessCross_Load(void);
void BlessCross_Free(void);
void BCircle_Load(void);
void BCircle_Free(void);
void PCollapse_Load(void);
void PCollapse_Free(void);
void Eyeball_Load(void);
void Eyeball_Free(void);
void Light_Load(void);
void Light_Free(void);
void Butflow_Load(void);
void Butflow_Free(void);
void Vortex_Load(void);
void Vortex_Free(void);
void Gaze_Load(void);
void Gaze_Free(void);
void Vomit_Load(void);
void Vomit_Free(void);
void Scream_Load(void);
void Scream_Free(void);
void Breath_Load(void);
void Breath_Free(void);
void Flare_Load(void);
void Flare_Free(void);
void FireWall_Load(void);
void FireWall_Free(void);
void FireWall_InitItemLists(void);
void Blood_Load(void);
void Blood_Free(void);
void Dispell_Load(void);
void Dispell_Free(void);
void Nuke_Load(void);
void Nuke_Free(void);
void Portal_Load(void);
void Portal_Free(void);
Effect *Effect_Create(int type, const vec3_t start, const vec3_t end, float velocity, float maxDistance, i16
	flags);
void Effect_Destroy(Effect *effect);
void StormSpell_Init(void);
void StormSpell_Clear(void);
void StormSpell_Free(void);
void StormSpell_Draw(Camera *camera);
void StormSpell_New(int type, const vec3_t start, const vec3_t end, float rate, float startSize, float speed,
	float endSize, float duration, int id, int owner, int target, i16 flags);
void FireBreath_New(int type, const vec3_t start, const vec3_t end, float rate, float startSize, float speed,
	float endSize, float duration, int id, int owner, int target, i16 flags, int attachment);
void FireCloud_New(int type, const vec3_t start, const vec3_t end, float rate, float startSize, float speed,
	float endSize, float duration, int id, int owner, int target, i16 flags, int clouds);
void FireBomb_New(int type, const vec3_t start, const vec3_t end, float rate, float startSize, float speed,
	float endSize, float duration, int id, int owner, int target, i16 flags, int attachment);
void IceBall_New(int type, const vec3_t start, const vec3_t end, float rate, float startSize, float speed,
	float endSize, float duration, int id, int owner, int target, i16 flags, int attachment);
void StormSpell_Handle(void);
extern Alpha *eyeGlow;
extern Alpha *nukeGlow;
void MagicShield_Load(void);
void MagicShield_Free(void);
void TMaster_Load(void);
void TMaster_Free(void);
void Exploding_Model_Load(void);
void Exploding_Model_Free(void);
void SpellEff_CreateExplosion(int type, const vec3_t position);

#endif

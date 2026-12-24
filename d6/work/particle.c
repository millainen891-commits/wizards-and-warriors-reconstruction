#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "anim.h"
#include "camera.h"
#include "effect.h"
#include "graphobj.h"
#include "spells.h"
#include "alpha.h"
#include <assert.h>
#include "cardctrl.h"
#include "collide.h"
#include "collisio.h"
#include "combat.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "dynlight.h"
#include "efx.h"
#include "efxcache.h"
#include "frate.h"
#include "globals.h"
#include "mpoly.h"
#include "olist.h"
#include "part_sys.h"
#include "pointlgt.h"
#include "smcoll.h"
#include "spelleff.h"
#include "terrain.h"
#include "vector.h"
#include "particle.h"







ParticleTrail *g_particleTrail[MAX_PARTICLE_TRAILS];
ExplosionAnimation *g_particleAnimated[MAX_PARTICLE_ANIMATED];
Explosion *g_particleExplosion[MAX_PARTICLE_EXPLOSIONS];







extern Alpha *mmglow, *sparkFlare, *discGlow, *skullAlpha, *fistAlpha;
extern Alpha *fbirdFlare, *fireAlpha;
extern void LoadEmitterDesc(const char *);

#define particleRandom() ((rand() % 1024 - 512.0) / 512.0)







extern int Random(int);
const int PARTICLE_NO_PROCESS_COLLIDE = 101;
static vec3_t g_gravVec;
static vec3_t g_gravVec = {0, -1.0f, 0};
Particle *g_particlePool = NULL;
int gFireWallIDX = 0;
extern void asm_TriChunkTL75M(void), asm_TriChunkTL75M_555(void);
extern void asm_TriChunkAlpha(void), asm_TriChunkAlpha_555(void), asm_TriChunkMasked(void);







int gFireWallDUR[MAX_FIREWALLS];
int gFireWallEFX[MAX_FIREWALLS];
Alpha *g_particleAlpha[MAX_PARTICLE_ALPHA];
EmitterDesc g_emitter_desc[MAX_EMITTER_DESC];
int g_particleAnim[MAX_PARTICLE_ANIM];
Emitter g_emitters[MAX_EMITTERS];
Pal16 *g_particlePal[MAX_PARTICLE_PAL];
Particle g_particlePoolArray[MAX_PARTICLES];
extern int InBSPArea(const vec3_t);


























void InitParticlePool(void);
int FindEmitterSlot(void);
void RotationToDirection(float pitch, float yaw, vec3_t result);
int AddParticle(Emitter *emitter);
int UpdateParticle(Particle *p, Emitter *emitter, int delta);


























void DeInitEmitters(void)
{
	Pal16_Free(g_particlePal[3]);
	Alpha_Free(g_particleAlpha[7]);
	Alpha_Free(g_particleAlpha[10]);
	Alpha_Free(g_particleAlpha[11]);
	Alpha_Free(g_particleAlpha[13]);
	Alpha_Free(g_particleAlpha[14]);
	Alpha_Free(g_particleAlpha[15]);
}


























void InitEmitters(void)
{
	int i;









	memset(g_emitters, 0, sizeof(g_emitters));
	memset(g_emitter_desc, 0, sizeof(g_emitter_desc));
	memset(g_particlePoolArray, 0, sizeof(g_particlePoolArray));
	g_particlePool = NULL;


	for (i = 0; i < MAX_PARTICLE_ANIM; i++)
		g_particleAnim[i] = -1;
	memset(g_particlePal, 0, sizeof(g_particlePal));
	memset(g_particleAlpha, 0, sizeof(g_particleAlpha));
	g_particleAnim[0] = FXC_PSPARK;
	g_particleAnim[1] = FXC_YSPARK;
	g_particleAnim[2] = FXC_RSPARK;
	g_particleAnim[3] = FXC_GSPARK;
	g_particleAnim[4] = FXC_BSPARK;
	g_particleAnim[5] = FXC_GBSPARK;
	g_particleAnim[6] = FXC_PPSPARK;
	g_particleAnim[7] = FXC_PRSPARK;
	g_particleAnim[8] = FXC_YGSPARK;
	g_particlePal[0] = g_particle_Pal16;
	g_particlePal[1] = g_rainbow_Pal16;
	g_particlePal[2] = g_expanim_Pal16;
	g_particlePal[3] = Pal16_Load("efxgfx/light.p16");
	g_particleAlpha[0] = mmglow;
	g_particleAlpha[1] = nukeGlow;
	g_particleAlpha[2] = eyeGlow;
	g_particleAlpha[3] = sparkFlare;
	g_particleAlpha[4] = discGlow;
	g_particleAlpha[5] = skullAlpha;
	g_particleAlpha[6] = fistAlpha;
	g_particleAlpha[7] = Alpha_Load("efxgfx/zapglow.alf");
	g_particleAlpha[8] = fbirdFlare;
	g_particleAlpha[9] = fireAlpha;
	g_particleAlpha[10] = Alpha_Load("efxgfx/lightnglow.alf");
	g_particleAlpha[11] = Alpha_Load("efxgfx/lightray.alf");
	g_particleAlpha[12] = lightbeamGlow[0];
	g_particleAlpha[13] = Alpha_Load("efxgfx/fireglow2.alf");
	g_particleAlpha[14] = Alpha_Load("efxgfx/blueglow.alf");
	g_particleAlpha[15] = Alpha_Load("efxgfx/greenglow.alf");
	InitParticlePool();
	LoadEmitterDesc("emitters.dat");
	FXC_PurgeAll();
}


























void DestroyParticles(Emitter *emitter)
{
	Particle *tail;









	if (emitter->head) {
		tail = emitter->head;


		while (tail->next)
			tail = tail->next;
		tail->next = g_particlePool;
		g_particlePool = emitter->head;
		emitter->head = NULL;
	}
}


























int CreateEmitter(int type, const vec3_t origin, const vec3_t end, float speed,
	u8 flags, int owner, int target, int spell, Particle *head)
{
	int n = 0;
	int index = FindEmitterSlot();
	EmitterDesc *desc;
	Particle *particle;
	float yaw, pitch;









	if (index >= 0) {
		desc = &g_emitter_desc[type];
		g_emitters[index].active = 1;
		g_emitters[index].stopping = 0;
		g_emitters[index].flags = flags;
		g_emitters[index].fraction = 0.8f;


		if (desc->duration > 0)
			g_emitters[index].life = desc->duration;
		else
			g_emitters[index].life = -1;
		g_emitters[index].head = head;


		if (head) {
			for (particle = head; particle; particle = particle->next) {
				yaw = particleRandom() * desc->yawRange + desc->yaw;
				pitch = particleRandom() * desc->pitchRange + desc->pitch;
				RotationToDirection(pitch, yaw, particle->velocity);
				VectorScale(particle->velocity, particleRandom() * desc->speedRange + desc->speed, particle->velocity);
				n++;
			}




			g_emitters[index].count = n;
		} else
			g_emitters[index].count = 0;
		g_emitters[index].type = type;
		g_emitters[index].capacity = MAX_PARTICLES;
		VectorCopy(origin, g_emitters[index].position);
		VectorSubtract(end, origin, g_emitters[index].direction);
		VectorNormalize(g_emitters[index].direction);
		VectorCopy(end, g_emitters[index].end);
		g_emitters[index].speed = speed;
		g_emitters[index].stopping = 0;
		g_emitters[index].collision = 0;
		g_emitters[index].owner = owner;
		g_emitters[index].target = target;
		g_emitters[index].spell = spell;
	}




	return index;
}


























void DestroyEmitter(Emitter *emitter)
{
	EmitterDesc *desc = &g_emitter_desc[emitter->type];
	vec3_t end;
	Particle *head;









	if (desc->child > 0 && (desc->flags & EDESCF_CHILDATEND)) {
		if (desc->flags & EDESCF_PASSPARTICLES)
			head = emitter->head;
		else
			head = NULL;
		VectorAdd(emitter->position, emitter->direction, end);


		if (desc->flags & EDESCF_CHILDATEND)
			CreateEmitter(desc->child - 1, emitter->position, end, 0, EMITF_RELATIVE, -1, -1, -1, head);


		if (!head)
			DestroyParticles(emitter);
	} else
		DestroyParticles(emitter);
	SpellCollide(emitter->spell, emitter->owner, emitter->target, emitter->position);
	emitter->active = 0;
}


























void ProcessEmitter(Emitter *emitter)
{
	EmitterDesc *desc = &g_emitter_desc[emitter->type];
	vec3_t offset, step, delta, end, old;
	Particle *p, *next;
	int count, i, target, sample, hit;
	float quantity, rate;









	VectorCopy(emitter->position, old);
	VectorScale(emitter->direction, emitter->speed, delta);
	VectorAdd(delta, emitter->position, emitter->position);
	VectorCopy(emitter->position, end);


	for (p = emitter->head; p; p = next) {
		next = p->next;
		UpdateParticle(p, emitter, g_frameMS);
	}




	VectorSubtract(emitter->position, old, delta);
	VectorCopy(delta, step);


	if (emitter->stopping != 1) {
		if (desc->flags & EDESCF_BURST) {
			count = (int)desc->rate;
		} else {
			sample = rand() % 1024;
			rate = (sample - 512.0) / 512.0 * desc->rateRange;
			quantity = rate + desc->rate;
			quantity *= g_frameMS * 0.001;
			quantity += emitter->fraction;
			count = (int)quantity;
			emitter->fraction = quantity - count;
			VectorScale(step, 1.0 / count, step);
			VectorCopy(step, offset);
		}




		for (i = 0; i < count; i++) {
			AddParticle(emitter);


			if (!(emitter->flags & EMITF_RELATIVE) && emitter->head) {
				VectorAdd(emitter->head->position, emitter->position, emitter->head->position);
				emitter->head->position[0] -= offset[0];
				emitter->head->position[1] -= offset[1];
				emitter->head->position[2] -= offset[2];
				VectorAdd(offset, step, offset);
			}




			if (emitter->head)
				UpdateParticle(emitter->head, emitter, desc->initialTime);


			if (desc->stopCount && emitter->count >= desc->stopCount) {
				emitter->stopping = 1;
				break;
			}
		}




		if (!(emitter->flags & EMITF_NOCOLLIDE)) {
			hit = CameraHit(gTerrain, old, end, 0, 0, 0) & COLLIDE_HIT;
			target = SM_Model_Collide(0, old, end, emitter->owner, emitter->target, 0);


			if (target >= 0) {
				emitter->target = target;
				hit = 1;
			}




			if (hit) {
				VectorCopy(end, emitter->position);
				SpellCollide(emitter->spell, emitter->owner, emitter->target, emitter->position);
				emitter->stopping = 1;


				if ((emitter->flags & EMITF_CHILDONHIT) && desc->child) {
					if (emitter->flags & EMITF_PASSPARTICLES) {
						CreateEmitter(desc->child - 1, emitter->position, emitter->position, 0,
						    emitter->flags, -1, -1, -1, emitter->head);
						emitter->head = NULL;
					} else {
						CreateEmitter(desc->child - 1, emitter->position, emitter->position, 0,
						    0, -1, -1, -1, NULL);
					}
				}
			}
		}
	}




	if (emitter->life > 0) {
		if (emitter->life > g_frameMS)
			emitter->life -= g_frameMS;
		else {
			emitter->life = 0;
			emitter->stopping = 1;
		}
	}




	if (emitter->stopping == 1 && !emitter->head)
		DestroyEmitter(emitter);
}


























void InitParticlePool(void)
{
	int i;









	g_particlePool = g_particlePoolArray;
	g_particlePoolArray[0].prev = NULL;
	g_particlePoolArray[0].next = &g_particlePoolArray[1];


	for (i = 1; i < MAX_PARTICLES - 1; i++) {
		g_particlePoolArray[i].next = &g_particlePoolArray[i + 1];
		g_particlePoolArray[i].prev = &g_particlePoolArray[i - 1];
	}




	g_particlePoolArray[MAX_PARTICLES - 1].next = NULL;
	g_particlePoolArray[MAX_PARTICLES - 1].prev = &g_particlePoolArray[MAX_PARTICLES - 2];
}


























int FindEmitterSlot(void)
{
	int i;









	for (i = 0; i < MAX_EMITTERS; i++) {
		if (!g_emitters[i].active)
			return i;
	}




	return -1;
}


























void EmitterDraw(Camera *camera, Emitter *emitter)
{
	EmitterDesc *desc = &g_emitter_desc[emitter->type];
	Particle *p;
	vec3_t world, view, projected;









	for (p = emitter->head; p; p = p->next) {
		if (emitter->flags & EMITF_RELATIVE) {
			VectorAdd(emitter->position, p->position, world);
		} else {
			VectorCopy(p->position, world);
		}




		Camera_TransformVert(camera, world, view);


		if (desc->palette) {
			Particle_Project(camera, view, projected);
			CircleParticleTrans50(camera, projected, p->size * 512.0f, p->frame, desc->palette);
		} else if (desc->anim != -1) {
			s_pAnimA = FXC_GetItemData(desc->anim);


			if (g_CardFlag)
				s_vTex = &s_pAnimA->textures[p->frame % s_pAnimA->nFrames];
			drawSprite(view, &s_pAnimA->bmps[p->frame % s_pAnimA->nFrames],
			    p->size, p->size, camera, DRAWMODE_ALPHA, 255);
		}




		if (desc->alpha)
			Alpha_DrawSprite(desc->alpha, camera, view, desc->alphaSize << 3, desc->alphaSize << 3);
	}
}


























void LoadEmitterDesc(const char *name)
{
	int count, i;
	FILE *file;









	memset(g_emitter_desc, 0, sizeof(g_emitter_desc));
	file = fopen(name, "rb");


	if (file == NULL) {
		printf("Particle: Couldn't open emitter file\n");
		return;
	}




	fread(&count, 1, 4, file);
	fread(g_emitter_desc, count, sizeof(EmitterDesc), file);


	for (i = 0; i < count; i++) {
		if (g_emitter_desc[i].anim) {
			g_emitter_desc[i].anim = g_particleAnim[(i16)g_emitter_desc[i].anim - 1];
		} else if (g_emitter_desc[i].palette) {
			g_emitter_desc[i].palette = g_particlePal[(i16)g_emitter_desc[i].palette - 1];
			g_emitter_desc[i].anim = -1;
		} else
			g_emitter_desc[i].anim = -1;


		if (g_emitter_desc[i].alpha) {
			g_emitter_desc[i].alpha = g_particleAlpha[(i16)g_emitter_desc[i].alpha - 1];
		}




		if (!g_emitter_desc[i].lastFrame) {
			if (g_emitter_desc[i].anim != -1) {
				s_pAnimA = FXC_GetItemData(g_emitter_desc[i].anim);
				g_emitter_desc[i].lastFrame = s_pAnimA->nFrames - 1;
			} else
				g_emitter_desc[i].lastFrame = 255;
		}
	}
}


























void DirectionToRotation(const vec3_t direction, float *pitch, float *yaw)
{
	*pitch = asin(direction[1]);


	if (direction[2] <= 0.000001 && direction[2] >= -0.000001) {
		if (direction[0] < 0.0f)
			*yaw = 0.0f;
		else
			*yaw = 3.14159265f;
	} else {
		*yaw = atan(-direction[0] / direction[2]);


		if (direction[2] < -0.000001)
			*yaw += 3.14159265;
		else if (direction[0] > 0.000001)
			*yaw += 6.2831853;
	}
}

























void RotationToDirection(float pitch, float yaw, vec3_t result)
{
	result[0] = -sin(yaw) * cos(pitch);
	result[1] = sin(pitch);
	result[2] = cos(yaw) * cos(pitch);
}

























int AddParticle(Emitter *emitter)
{
	Particle *p;
	EmitterDesc *desc;
	float yaw, pitch, baseYaw, basePitch;









	if (emitter && g_particlePool && emitter->count < emitter->capacity) {
		p = g_particlePool;
		g_particlePool = p->next;
		desc = &g_emitter_desc[emitter->type];
		p->next = emitter->head;
		p->prev = NULL;


		if (emitter->head)
			emitter->head->prev = p;
		emitter->head = p;
		p->flags = 0;
		p->position[0] = 0;
		p->position[1] = 0;
		p->position[2] = 0;
		DirectionToRotation(emitter->direction, &basePitch, &baseYaw);
		yaw = particleRandom() * desc->yawRange + desc->yaw;
		pitch = particleRandom() * desc->pitchRange + desc->pitch;


		if (desc->flags & EDESCF_RELATIVEDIR) {
			pitch += basePitch;
			yaw += baseYaw;
		}




		RotationToDirection(pitch, yaw, p->velocity);
		VectorScale(p->velocity, particleRandom() * desc->speedRange + desc->speed, p->velocity);
		p->size = particleRandom() * desc->sizeRange + desc->size;
		p->life = (int)(particleRandom() * desc->lifeRange + desc->life);


		if (desc->anim != -1) {
			s_pAnimA = FXC_GetItemData(desc->anim);
			p->frame = rand() % s_pAnimA->nFrames;
		} else
			p->frame = 0;
		emitter->count++;
		return 1;
	}




	return 0;
}

























int UpdateParticle(Particle *p, Emitter *emitter, int delta)
{
	EmitterDesc *desc = &g_emitter_desc[emitter->type];
	vec3_t step, previous, acceleration;
	float speed, elapsed;









	if (p && p->life > 0) {
		VectorCopy(p->position, previous);


		if (delta < p->life)
			elapsed = delta * 0.001;
		else
			elapsed = p->life * 0.001;
		VectorScale(p->velocity, elapsed, step);
		VectorAdd(p->position, step, p->position);


		if ((emitter->flags & EMITF_BOUNCE) && (CameraHit(gTerrain, previous, p->position, 0, 0, 0) & COLLIDE_HIT)) {
			p->velocity[1] = -p->velocity[1];
			p->position[1] += 128.0;
			VectorScale(p->velocity, 0.6f, p->velocity);
		}




		VectorScale(desc->gravity, delta * 0.001, acceleration);
		VectorAdd(p->velocity, acceleration, p->velocity);
		p->frame++;


		if (desc->anim != -1) {
			s_pAnimA = FXC_GetItemData(desc->anim);


			if (p->frame >= s_pAnimA->nFrames)
				p->frame = 0;
		} else if (p->frame > 255)
			p->frame = 0;
		p->life -= delta;
		return 1;
	}




	if (p && p->life <= 0) {
		if (p->prev)
			p->prev->next = p->next;
		else
			emitter->head = p->next;


		if (p->next)
			p->next->prev = p->prev;
		p->next = g_particlePool;
		g_particlePool = p;
		emitter->count--;


		if (desc->child > 0 && !(emitter->flags & EMITF_CHILDONHIT)) {
			VectorAdd(p->position, p->velocity, previous);


			if (emitter->flags & EMITF_CHILDSPEED)
				speed = VectorMagnitude(p->velocity);
			else
				speed = 0;
			CreateEmitter(desc->child - 1, p->position, previous, speed, emitter->flags, -1, -1, -1, NULL);
		}
	}




	return 0;
}

























static ParticleTrail *AllocParticleTrail(void)
{
	return D6calloc(1, sizeof(ParticleTrail));
}

























static void FreeParticleTrail(ParticleTrail *trail)
{
	Pal16_Free(trail->palette);
	free(trail);
}

























static void InitParticleTrail(ParticleTrail *trail, const vec3_t start, const vec3_t *matrix,
	const vec3_t reference, int spread, float speed, float startSize, float endSize,
	int count, int particles, int firstColor, int lastColor, int rise, Pal16 *palette,
	int style, float rate)
{
	trail->head = 0;
	Mat3_Copy(trail->matrix, matrix);
	VectorInverse(trail->matrix[0]);
	VectorInverse(trail->matrix[1]);
	VectorInverse(trail->matrix[2]);
	trail->integral = 0;
	trail->fraction = 0;
	trail->style = style;
	trail->speed = speed;
	trail->spread = spread;
	trail->startSize = startSize;
	trail->endSize = endSize;
	trail->particles = particles;
	trail->count = count;
	trail->palette = palette;
	trail->firstColor = firstColor;
	trail->lastColor = lastColor;
	trail->colorStep = lastColor - firstColor;
	trail->rise = rise;
	trail->rate = rate * 0.001;
	VectorCopy(matrix[2], trail->step);
	VectorCopy(trail->step, trail->direction);
	Vec3_Normalize(trail->direction);
	VectorScale(trail->step, speed, trail->step);
	VectorCopy(start, trail->position);
	trail->active = 1;
	trail->collision = 0;
	VectorCopy(trail->position, trail->previous);
	trail->sizeStep = (trail->endSize - trail->startSize) / trail->count;
	VectorCopy(reference, trail->reference);
	VectorInverseCopy(matrix[2], trail->normal);
	trail->distance = DotProduct(trail->reference, trail->normal);


	if (style == TRAILSTYLE_SPRITE) {
		trail->frame = 0;
		trail->spriteScale = 128.0f;
	}




	trail->subtype = 0;
}

























static void NewParticleTrailSet(ParticleTrail *trail)
{
	int halfSpread = trail->spread >> 1;
	int offset, hit, i;
	float dot;
	vec3_t old, end, projected;









	for (i = 0; i < trail->count; i++) {
		if (!trail->sets[i].age)
			break;
	}




	if (i == trail->count)
		return;
	trail->head = i;
	trail->sets[trail->head].age = 1;
	VectorCopy(trail->position, old);
	VectorAdd(trail->position, trail->step, trail->position);
	VectorCopy(trail->position, trail->sets[trail->head].center);


	for (i = 0; i < trail->particles; i++) {
		offset = Random(trail->spread) - halfSpread;
		trail->sets[trail->head].particles[i][0] = trail->position[0] + offset;
		offset = Random(trail->spread) - halfSpread;
		trail->sets[trail->head].particles[i][1] = trail->position[1] + offset;
		offset = Random(trail->spread) - halfSpread;
		trail->sets[trail->head].particles[i][2] = trail->position[2] + offset;
	}




	if (trail->flags & EFXF_PROPTARGET) {
		VectorAdd(trail->position, trail->step, projected);
		dot = DotProduct(projected, trail->normal);
		dot -= trail->distance;


		if (dot <= 0)
			trail->collision = 1;
	} else if (trail->collision != PARTICLE_NO_PROCESS_COLLIDE) {
		if (trail->style == TRAILSTYLE_SPRITE) {
			VectorCopy(trail->position, end);
			hit = SM_Model_Collide(0, old, end, trail->owner, trail->target, EFXF_SKIPPROP);


			if (hit != -1 && hit == trail->target)
				trail->collision = 1;
			else
				trail->collision = 0;
		} else {
			VectorCopy(trail->position, end);
			hit = SM_Model_Collide(0, old, end, trail->owner, trail->target, 0);


			if (hit != -1) {
				if (hit == -2)
					trail->target = -1;
				else
					trail->target = hit;
				trail->collision = 1;
			} else
				trail->collision = 0;
		}
	}
}

























static void AdvanceParticleTrail(ParticleTrail *trail)
{
	int i, j;









	for (i = 0; i < trail->count; i++) {
		if (trail->sets[i].age) {
			if (++trail->sets[i].age >= trail->count)
				trail->sets[i].age = 0;


			if (trail->sets[i].age)
				for (j = 0; j < trail->particles; j++)
					trail->sets[i].particles[j][1] += (float)trail->rise + Random(trail->rise);
		}
	}
}

























void Particle_Trail_Track(ParticleTrail *trail, float threshold)
{
	float speed, dot;
	vec3_t origin, direction, target;
	int kind;









	if (trail->flags & EFXF_PROPTARGET)
		return;


	if (threshold == -1.0f)
		threshold = 0.9f;
	speed = VectorMagnitude(trail->step);
	VectorCopy(trail->position, origin);


	if (trail->target == -1 || !gMonster[trail->target].active)
		return;


	if (trail->spell < SPELL_SPECIAL)
		kind = gSpellData[trail->spell].id;
	else
		kind = trail->spell;
	VectorCopy(gMonster[trail->target].position, target);


	if (kind != EFX_SKULL && kind != EFX_PCYLINDER_YSPARK)
		target[1] += gMonster[trail->target].height * 0.75;
	Vec3_SubVec3Copy(target, origin, direction);
	Vec3_Normalize(direction);
	dot = Vec3_DotProduct(trail->direction, direction);


	if (dot >= threshold || trail->style == TRAILSTYLE_SPRITE)
		Vec3_MulScalarCopy(direction, speed, trail->step);
}

























static void ThrottleParticleTrail(ParticleTrail *trail)
{
	float distance, amount;
	int i, steps;









	trail->integral += time_throttle * 45.0;
	distance = trail->integral * trail->rate;
	i = (int)trail->integral;
	amount = distance / trail->speed;
	trail->integral -= i;
	amount += trail->fraction;
	steps = (int)amount;
	amount -= steps;
	trail->fraction = amount;
	VectorCopy(trail->position, trail->previous);


	for (i = 0; i < steps; i++) {
		if (!trail->collision)
			NewParticleTrailSet(trail);
		AdvanceParticleTrail(trail);
	}




	if (trail->style == TRAILSTYLE_SPRITE) {
		s_pAnimA = FXC_GetItemData(trail->anim);


		if (++trail->frame > s_pAnimA->nFrames)
			trail->frame = 0;
	}
}

























void DrawParticleSprite(const vec3_t center, Bitmap *bitmap, float size, Camera *camera, int mode)
{
	PolyVert quad[4];









	if (center[2] < 256.0f || center[2] > gViewDist * 1024.0)
		return;
	quad[0].v[0] = center[0] - size;
	quad[0].v[1] = center[1] + size;
	quad[0].v[2] = center[2];
	quad[1].v[0] = center[0] + size;
	quad[1].v[1] = center[1] + size;
	quad[1].v[2] = center[2];
	quad[2].v[0] = center[0] + size;
	quad[2].v[1] = center[1] - size;
	quad[2].v[2] = center[2];
	quad[3].v[0] = center[0] - size;
	quad[3].v[1] = center[1] - size;
	quad[3].v[2] = center[2];
	quad[0].v[3] = 0;
	quad[0].v[4] = 0;
	quad[1].v[3] = bitmap->size.width - 1;
	quad[1].v[4] = 0;
	quad[2].v[3] = bitmap->size.width - 1;
	quad[2].v[4] = bitmap->size.height - 1;
	quad[3].v[3] = 0;
	quad[3].v[4] = bitmap->size.height - 1;
	gCurGraphObj = 0;


	switch (mode) {
	case 1:
		if (!gTLSwitch)
			chunkPtr = asm_TriChunkTL75M;
		else
			chunkPtr = asm_TriChunkTL75M_555;
		break;
	case 2:
		if (!gTLSwitch)
			chunkPtr = asm_TriChunkAlpha;
		else
			chunkPtr = asm_TriChunkAlpha_555;
		break;
	default: chunkPtr = asm_TriChunkMasked;
	}




	clipDrawPoly(quad, 4, bitmap, camera, 0, MAX_SHADE, CLIPF_NEAR | CLIPF_FAR, 0, 0);
}

























static void DrawParticleTrail(ParticleTrail *trail, Camera *camera)
{
	float size, fraction;
	vec3_t view;
	int i, j, count;
	int n = 0;
	int used[MAX_TRAIL_SETS];
	u8 age;









	for (i = 0; i < trail->count; i++)
		if (trail->sets[i].age)
			used[n++] = i;


	if (!n) {
		trail->active = 0;
		return;
	}




	for (i = 0; i < n; i++) {
		age = trail->sets[used[i]].age;
		fraction = (float)(trail->count - age) / trail->count;
		count = fraction * trail->particles;


		for (j = 0; j < count; j++) {
			Camera_TransformVert(camera, trail->sets[used[i]].particles[j], view);


			if (view[2] < 5.0f)
				continue;


			if (trail->style == TRAILSTYLE_SPRITE) {
				s_pAnimA = FXC_GetItemData(trail->anim);
				size = (Random(8) + 1) * 0.125;


				if (gWorldViewSize)
					size *= 0.5f;
				view[2] -= 1024.0f;


				if (g_CardFlag)
					s_vTex = &s_pAnimA->textures[(trail->frame + i) % s_pAnimA->nFrames];
				drawSprite(view, &s_pAnimA->bmps[(trail->frame + i) % s_pAnimA->nFrames],
				    trail->spriteScale * size, trail->spriteScale * size, camera, DRAWMODE_ALPHA, 255);
			}
		}
	}
}

























static Explosion *AllocExplosion(void)
{
	return D6calloc(1, sizeof(Explosion));
}

























static void FreeExplosion(Explosion *e)
{
	free(e);
}

























static void FreeExplosionAnimation(ExplosionAnimation *animation)
{
	free(animation);
}

























static void AdvanceExplosion(Explosion *e, int count, float t, float remaining)
{
	int i;
	vec3_t step;
	float time;









	for (i = 0; i < count; i++) {
		VectorScale(e->velocities[i], time_throttle * e->velocityStep, step);
		VectorAdd(e->positions[i], step, e->positions[i]);
		VectorScale(g_gravVec, time_throttle * e->gravityStep, step);
		VectorAdd(e->positions[i], step, e->positions[i]);
	}




	time = t * e->duration;
	e->gravityStep = e->elapsed * e->gravity;
	e->velocityStep = (e->duration - e->elapsed) * e->deceleration;
	e->color = e->startColor + e->colorDelta * time;


	if (e->mode == 3) {
		s_pAnimA = FXC_GetItemData(e->anim);


		if (++e->frame > s_pAnimA->nFrames)
			e->frame = 0;
	}
}

























static void DrawExplosion(Explosion *e, Camera *camera)
{
	int i, n;
	vec3_t view, screen;
	float t, remaining;
	float dt = time_throttle * 45.0;
	float size;









	if (e->delay > 0.0f) {
		e->delay -= dt;


		if (e->delay <= 0.0f)
			e->elapsed -= e->delay;
		return;
	}




	e->elapsed += dt;


	if (e->elapsed >= e->duration) {
		e->active = 0;
		return;
	}




	t = e->elapsed / e->duration;
	remaining = 1.0 - t;
	n = (int)(e->count * remaining);


	for (i = 0; i < n; i++) {
		Camera_TransformVert(camera, e->positions[i], view);


		if (view[2] < 5.0f)
			continue;


		if (view[2] > gViewDist * 1024.0)
			continue;
		Particle_Project(camera, view, screen);


		if (e->mode == 1) {
			s_pAnimA = FXC_GetItemData(e->anim);
			size = (Random(8) + 1) * 0.125;


			if (gWorldViewSize)
				size *= 0.5f;


			if (g_CardFlag)
				s_vTex = &s_pAnimA->textures[(e->frame + i) % s_pAnimA->nFrames];
			drawSprite(view, &s_pAnimA->bmps[(e->frame + i) % s_pAnimA->nFrames],
			    e->scale * size, e->scale * size, camera, DRAWMODE_MASKED, 255);
		} else {
			if (gWorldViewSize)
				CircleParticleTrans50(camera, screen, e->radius * 0.5f, (int)e->color, e->palette);
			else
				CircleParticleTrans50(camera, screen, e->radius, (int)e->color, e->palette);
		}
	}




	AdvanceExplosion(e, n, t, remaining);
}

























static ExplosionAnimation *AllocExplosionAnimation(void)
{
	return D6calloc(1, sizeof(ExplosionAnimation));
}

























void InitExplosionAnimation(ExplosionAnimation *a, const vec3_t position,
	float unused, float size, int count)
{
	VectorCopy(position, a->position);
	a->size = size;
	a->count = count;


	if (a->count > 16)
		a->count = 16;
	a->duration = 1250.0f;
	a->rate = a->count / a->duration;
	a->frame = 0.0f;
	a->active = 1;
}

























static void AdvanceExplosionAnimation(ExplosionAnimation *animation)
{
	float step = animation->rate * (time_throttle * 45.0);









	if (step > 2.0f)
		step = 2.0f;
	animation->frame += step;
}

























static void DrawExplosionAnimation(ExplosionAnimation *a, Camera *camera)
{
	vec3_t view;









	s_pAnimA = FXC_GetItemData(FXC_EXPLOSION);


	if (a->count <= a->frame) {
		a->active = 0;
		return;
	}




	Camera_TransformVert(camera, a->position, view);


	if (view[2] < 5.0f) {
		AdvanceExplosionAnimation(a);
		return;
	}




	if (view[2] > gViewDist * 1024.0) {
		AdvanceExplosionAnimation(a);
		return;
	}




	if (g_CardFlag)
		s_vTex = &s_pAnimA->textures[(int)a->frame % s_pAnimA->nFrames];
	view[1] += 512.0;
	drawSprite(view, &s_pAnimA->bmps[(int)a->frame % s_pAnimA->nFrames],
	    a->size * 0.5f, a->size * 0.5f, camera, DRAWMODE_ALPHA, 255);
	AdvanceExplosionAnimation(a);
}

























static int FindParticleTrailSlot(void)
{
	int i;









	for (i = 0; i < MAX_PARTICLE_TRAILS; i++) {
		if (!g_particleTrail[i]->active)
			return i;
	}




	return -1;
}

























int FindParticleAnimationSlot(void)
{
	int i;









	for (i = 0; i < MAX_PARTICLE_ANIMATED; i++) {
		if (!g_particleAnimated[i]->active)
			return i;
	}




	return -1;
}

























void init_chain_lightning(Camera *camera, int type, const vec3_t start, const vec3_t *matrix,
	const vec3_t end, int owner, int target, int spell, i16 flags)
{
	int ox, oz, x, z, actor;
	GraphObj *node;
	vec3_t from, delta, to;









	EFX_Init(camera, EFX_LIGHTNING, start, matrix, end, owner, target, spell, flags, -1);
	OListXZ(end, &ox, &oz);


	for (z = oz - 1; z <= oz + 1; z++) {
		if (z < 0 || z > OLIST_SIZE)
			continue;


		for (x = ox - 1; x <= ox + 1; x++) {
			if (x < 0 || x > OLIST_SIZE)
				continue;


			for (node = OListHeadXZ(x, z); node; node = FindOListNext(node)) {
				if (!(node->objID & OBJID_MONSTER))
					continue;
				VectorSubtract(node->position, end, delta);


				if (VectorMagnitude(delta) >= 2048.0f)
					continue;
				actor = node->objID & OBJID_INDEX;


				if (!gMonster[actor].active || actor == target || actor == owner)
					continue;
				VectorCopy(gMonster[target].position, from);
				VectorCopy(gMonster[actor].position, to);
				from[1] += gMonster[target].height * 0.75;
				to[1] += gMonster[actor].height * 0.75;
				EFX_Init(camera, EFX_LIGHTNING, from, matrix, to, target, actor, spell, EFXF_NOCOLLIDE, -1);
			}
		}
	}
}

























int EFX_Init(Camera *camera, int kind, const vec3_t start, const vec3_t *matrix,
	const vec3_t end, int owner, int target, int spell, int flags, int attachment)
{
	int slot = -1;
	vec3_t pos;
	Effect *effect;









	switch (kind) {
	default:
		break;
	case EFX_SLEEP:
		VectorCopy(end, pos);
		pos[1] += 1024.0;
		CreateEmitter(EMITTER_SLEEP, pos, pos, 0, 0, owner, target, -1, NULL);
		CreateEmitter(EMITTER_SLEEPDUMMY, pos, pos, 0, 0, owner, target, spell, NULL);
		break;
	case EFX_TRAIL_RSPARK:
		slot = FindParticleTrailSlot();


		if (slot == -1)
			return -1;
		InitParticleTrail(g_particleTrail[slot], start, matrix, end, 1536, 256, 16384, 32687, 16, 8,
		    96, 116, 4, g_rainbow_Pal16, TRAILSTYLE_SPRITE, g_VelocityInitArray[EFX_TRAIL_RSPARK]);
		g_particleTrail[slot]->anim = FXC_RSPARK;
		NewParticleTrailSet(g_particleTrail[slot]);
		DrawParticleTrail(g_particleTrail[slot], camera);
		g_particleTrail[slot]->owner = owner;
		g_particleTrail[slot]->target = target;
		g_particleTrail[slot]->spell = spell;
		g_particleTrail[slot]->collision = 0;
		g_particleTrail[slot]->flags = flags;
		g_particleTrail[slot]->type = kind;
		break;
	case EFX_TRAIL_YSPARK:
		slot = FindParticleTrailSlot();


		if (slot == -1)
			return -1;
		InitParticleTrail(g_particleTrail[slot], start, matrix, end, 1536, 256, 16384, 32687, 16, 8,
		    96, 116, 4, g_rainbow_Pal16, TRAILSTYLE_SPRITE, g_VelocityInitArray[EFX_TRAIL_YSPARK]);
		g_particleTrail[slot]->anim = FXC_YSPARK;
		NewParticleTrailSet(g_particleTrail[slot]);
		DrawParticleTrail(g_particleTrail[slot], camera);
		g_particleTrail[slot]->owner = owner;
		g_particleTrail[slot]->target = target;
		g_particleTrail[slot]->spell = spell;
		g_particleTrail[slot]->collision = 0;
		g_particleTrail[slot]->flags = flags;
		g_particleTrail[slot]->type = kind;
		break;
	case EFX_TRAIL_BSPARK:
		slot = FindParticleTrailSlot();


		if (slot == -1)
			return -1;
		InitParticleTrail(g_particleTrail[slot], start, matrix, end, 1536, 256, 16384, 32687, 16, 8,
		    96, 116, 4, g_rainbow_Pal16, TRAILSTYLE_SPRITE, g_VelocityInitArray[EFX_TRAIL_BSPARK]);
		g_particleTrail[slot]->anim = FXC_BSPARK;
		NewParticleTrailSet(g_particleTrail[slot]);
		DrawParticleTrail(g_particleTrail[slot], camera);
		g_particleTrail[slot]->owner = owner;
		g_particleTrail[slot]->target = target;
		g_particleTrail[slot]->spell = spell;
		g_particleTrail[slot]->collision = 0;
		g_particleTrail[slot]->flags = flags;
		g_particleTrail[slot]->type = kind;
		break;
	case EFX_TRAIL_RAINBOW:
		slot = FindParticleTrailSlot();


		if (slot == -1)
			return -1;
		InitParticleTrail(g_particleTrail[slot], start, matrix, end, 256, 256, 16384, 32687, 16, 16,
		    96, 116, 1, g_rainbow_Pal16, TRAILSTYLE_PALETTE, g_VelocityInitArray[EFX_TRAIL_RAINBOW]);
		g_particleTrail[slot]->subtype = TRAILTYPE_RAINBOW;
		NewParticleTrailSet(g_particleTrail[slot]);
		DrawParticleTrail(g_particleTrail[slot], camera);
		g_particleTrail[slot]->owner = owner;
		g_particleTrail[slot]->target = target;
		g_particleTrail[slot]->spell = spell;
		g_particleTrail[slot]->collision = 0;
		g_particleTrail[slot]->flags = flags;
		g_particleTrail[slot]->type = kind;
		break;
	case EFX_LIGHTNING: case EFX_GAZE: case EFX_DRAINLIFE:
		VectorSubtract(start, end, pos);
		VectorAdd(end, pos, pos);


		if (kind == EFX_DRAINLIFE)
			CreateEmitter(EMITTER_EXPLOSIONB, end, pos, 0, EMITF_BOUNCE, -1, -1, -1, NULL);
		slot = FindEffectSlot();


		if (slot == -1)
			return -1;
		effect = Effect_Create(kind, start, end, g_VelocityInitArray[EFX_LIGHTNING],
		    g_MaxDistanceInitArray[EFX_LIGHTNING], flags);
		gEffect[slot] = effect;
		effect->owner = owner;


		if (gEffect[slot]->target != -1)
			gEffect[slot]->target = target;
		gEffect[slot]->spell = spell;


		if (owner >= 0) {
			gEffect[slot]->startHeight = start[1] - gMonster[owner].position[1];
			gEffect[slot]->startDistance = sqrt(
			    (start[0] - gMonster[owner].position[0]) * (start[0] - gMonster[owner].position[0]) +
			    (start[2] - gMonster[owner].position[2]) * (start[2] - gMonster[owner].position[2]));


			if (gEffect[slot]->startDistance < 512.0f)
				gEffect[slot]->startDistance = 512.0f;
		} else {
			gEffect[slot]->startHeight = 768.0f;
			gEffect[slot]->startDistance = 512.0f;
		}




		g_particleTrail[slot]->collision = 0;
		break;
	case EFX_ZAP:
		slot = FindEffectSlot();


		if (slot == -1)
			return -1;
		gEffect[slot] = Effect_Create(EFX_ZAP, start, end, g_VelocityInitArray[EFX_ZAP],
		    g_MaxDistanceInitArray[EFX_ZAP], flags);
		gEffect[slot]->owner = owner;


		if (gEffect[slot]->target != -1)
			gEffect[slot]->target = target;
		gEffect[slot]->spell = spell;


		if (owner >= 0) {
			gEffect[slot]->startHeight = start[1] - gMonster[owner].position[1];
			gEffect[slot]->startDistance = sqrt(
			    (start[0] - gMonster[owner].position[0]) * (start[0] - gMonster[owner].position[0]) +
			    (start[2] - gMonster[owner].position[2]) * (start[2] - gMonster[owner].position[2]));


			if (gEffect[slot]->startDistance < 512.0f)
				gEffect[slot]->startDistance = 512.0f;
		} else {
			gEffect[slot]->startHeight = 768.0f;
			gEffect[slot]->startDistance = 512.0f;
		}




		gEffect[slot]->state = EFXSTATE_ACTIVE;
		break;
	case EFX_BUBBLES:
		slot = FindEffectSlot();


		if (slot == -1)
			return -1;
		gEffect[slot] = Effect_Create(kind, start, end, g_VelocityInitArray[kind], g_MaxDistanceInitArray[kind], flags);
		gEffect[slot]->owner = owner;
		gEffect[slot]->target = target;
		gEffect[slot]->spell = spell;
		gEffect[slot]->slot = BubbleSet_Create(end);
		break;
	case EFX_CHAINLIGHTNING:
		init_chain_lightning(camera, kind, start, matrix, end, owner, target, spell, flags);
		break;
	case EFX_PLASMA:
		slot = FindEffectSlot();


		if (slot == -1)
			return -1;
		gEffect[slot] = Effect_Create(kind, start, end, g_VelocityInitArray[kind], g_MaxDistanceInitArray[kind], flags);
		gEffect[slot]->owner = owner;
		gEffect[slot]->target = target;
		gEffect[slot]->spell = spell;
		gEffect[slot]->slot = CreatePlasmaBitmap(0, 2048.0f, 10, 4000);
		gEffect[slot]->flags |= EFXF_DRAWLAST;
		break;
	case EFX_MMISSILE: case EFX_BURN: case EFX_FIST: case EFX_SKULL: case EFX_CSPHERE:
	case EFX_SPARKBALL: case EFX_SPIKEBALL: case EFX_PCYLINDER_YSPARK:
	case EFX_EYEBALL: case EFX_LIGHT: case EFX_BLUELIGHT: case EFX_VORTEX: case EFX_SLIMESPIT:
	case EFX_SCREAM: case EFX_FLARE: case EFX_DISPELL:
	case EFX_BLOODC1: case EFX_BLOODC2: case EFX_BLOODC3: case EFX_NUKE: case EFX_PORTAL:
	case EFX_BONE: case EFX_SLIME: case EFX_ER_EXPLOSION:
	case EFX_FL_EXPLOSION: case EFX_FB_EXPLOSION: case EFX_REALFIRE: case EFX_FIREWALL:
	case EFX_GBLOOD: case EFX_BLESSCROSS: case EFX_LIGHTBEAM: case EFX_PCOLLAPSE:
	case EFX_BCIRCLE: case EFX_UNBCIRCLE: case EFX_PCYLINDER_RSPARK: case EFX_PCYLINDER_BSPARK:
	case EFX_PCYLINDER_GSPARK: case EFX_PCYLINDER_GBSPARK: case EFX_PCYLINDER_PPSPARK:
	case EFX_PCYLINDER_PRSPARK:
	case EFX_PCYLINDER_PSPARK: case EFX_PCYLINDER_YGSPARK: case EFX_STAR_EXPLOSION:
	case EFX_ROCKSTORM_EXP: case EFX_ICESTORM_EXP: case EFX_MAGICSHIELD: case EFX_TMASTER:
	case EFX_BLOODBATH_EXP:
	case EFX_PIXIE: case EFX_BARREL_EXP: case EFX_CRATE_EXP: case EFX_VOMIT:
	case EFX_DAZZLEBATH_EXP: case EFX_BLIND: case EFX_PARTICLECLOUD_GOLD:
	case EFX_PARTICLECLOUD_GREEN:
	case EFX_PARTICLECLOUD_BLUE: case EFX_PARTICLECLOUD_RED: case EFX_GASBALL_FIRE:
	case EFX_GASBALL_PAIN: case EFX_GASBALL_POIS: case EFX_GASBALL_ICE: case EFX_SWARM:
	case EFX_FREEZE:
	case EFX_FIREDROP:
		slot = FindEffectSlot();


		if (slot == -1)
			return -1;
		gEffect[slot] = Effect_Create(kind, start, end, g_VelocityInitArray[kind], g_MaxDistanceInitArray[kind], flags);
		gEffect[slot]->owner = owner;
		gEffect[slot]->target = target;
		gEffect[slot]->spell = spell;


		if (owner >= 0) {
			gEffect[slot]->startHeight = start[1] - gMonster[owner].position[1];
			gEffect[slot]->startDistance = sqrt(
			    (start[0] - gMonster[owner].position[0]) * (start[0] - gMonster[owner].position[0]) +
			    (start[2] - gMonster[owner].position[2]) * (start[2] - gMonster[owner].position[2]));


			if (gEffect[slot]->startDistance < 512.0f)
				gEffect[slot]->startDistance = 512.0f;
		} else {
			gEffect[slot]->startHeight = 768.0f;
			gEffect[slot]->startDistance = 512.0f;
		}




		break;
	case EFX_FIRESTORM:
		StormSpell_New(EFX_FIRESTORM, start, end, 0.25f, 4096, 8192, 4096, 7, spell, owner, target, kind);
		break;
	case EFX_ROCKSTORM:
		StormSpell_New(EFX_ROCKSTORM, start, end, 0.25f, 4096, 8192, 4096, 7, spell, owner, target, kind);
		break;
	case EFX_ICESTORM:
		StormSpell_New(EFX_ICESTORM, start, end, 0.25f, 4096, 8192, 4096, 7, spell, owner, target, kind);
		break;
	case EFX_BLOODBATH: case EFX_DAZZLEBATH:
		StormSpell_New(kind, start, end, 0.25f, 4096, 8192, 3096, 5, spell, owner, target, kind);
		break;
	case EFX_FIREBREATH:
		FireBreath_New(EFX_FIREBREATH, start, end, 0.125f, 96, 4096, 640, 3, spell, owner, target, kind, attachment);
		break;
	case EFX_ICEBREATH:
		FireBreath_New(EFX_ICEBREATH, start, end, 0.125f, 96, 4096, 640, 3, spell, owner, target, kind, attachment);
		break;
	case EFX_POISONBREATH:
		FireBreath_New(EFX_POISONBREATH, start, end, 0.125f, 96, 4096, 640, 3, spell, owner, target, kind, attachment);
		break;
	case EFX_FIRECLOUD:
		FireCloud_New(EFX_FIRECLOUD, start, end, 0.1f, 96, 2048, 640, 20, spell, owner, target, kind, 2);
		break;
	case EFX_POISONCLOUD:
		FireCloud_New(EFX_POISONCLOUD, start, end, 0.1f, 96, 2048, 640, 20, spell, owner, target, kind, 2);
		break;
	case EFX_SPORECLOUD:
		FireCloud_New(EFX_SPORECLOUD, start, end, 0.1f, 96, 2048, 640, 20, spell, owner, target, kind, 1);
		break;
	case EFX_FIREBOMB:
		FireBomb_New(EFX_FIREBOMB, start, end, 0.125f, 96, 6000, 640, 10, spell, owner, target, kind, attachment);
		break;
	case EFX_ICEBALL:
		IceBall_New(EFX_ICEBALL, start, end, 0.125f, 96, 4096, 640, 10, spell, owner, target, kind, attachment);
		break;
	case EFX_METEOR:
		IceBall_New(EFX_METEOR, start, end, 0.125f, 96, 4096, 640, 10, spell, owner, target, kind, attachment);
		break;
	case EFX_FLAMESTRIKE:
		IceBall_New(EFX_FLAMESTRIKE, start, end, 0.125f, 96, 4096, 640, 10, spell, owner, target, kind, attachment);
		break;
	case EFX_VIPER:
		IceBall_New(EFX_VIPER, start, end, 0.1f, 96, 4096, 640, 10, spell, owner, target, kind, attachment);
		break;
	case EFX_ICERAVEN:
		IceBall_New(EFX_ICERAVEN, start, end, 0.125f, 96, 4096, 640, 10, spell, owner, target, kind, attachment);
		break;
	}




	return slot;
}

























void Check_Max_Distance(ParticleTrail *pt)
{
	vec3_t delta;









	assert(pt);
	if (pt->owner >= 0 && gMonster[pt->owner].active) {
		Vec3_SubVec3Copy(pt->position, gMonster[pt->owner].position, delta);
		if (VectorMagnitude(delta) > g_MaxDistanceInitArray[pt->type]) {
			pt->collision = 1;
			pt->target = -1;
			pt->spell = -1;
		}
	}
}

void DrawParticleEffects(Camera *camera)
{
	int i;
	vec3_t point;

	for (i = 0; i < MAX_PARTICLE_TRAILS; i++) {
		if (!g_particleTrail[i]->active)
			continue;
		if (g_particleTrail[i]->collision == PARTICLE_NO_PROCESS_COLLIDE)
			g_particleTrail[i]->collision = 0;
		DrawParticleTrail(g_particleTrail[i], camera);
		if (g_particleTrail[i]->collision)
			continue;
		if (g_particleTrail[i]->subtype == TRAILTYPE_FIREBALL) {
			VectorCopy(g_particleTrail[i]->sets[g_particleTrail[i]->head].center, gFireball->object->position);
			Vec3_MulScalarCopy(g_particleTrail[i]->step, 1.0f, point);
			Vec3_AddVec3(gFireball->object->position, point);
			Mat3_Copy(gFireball->object->basis, g_particleTrail[i]->matrix);
			Mat3_Negate(gFireball->object->basis);
			Fireball_Draw(gFireball, camera);
		} else if (g_particleTrail[i]->subtype == TRAILTYPE_FIREBOMB) {
			VectorCopy(g_particleTrail[i]->sets[g_particleTrail[i]->head].center, gFirebomb->object->position);
			Vec3_MulScalarCopy(g_particleTrail[i]->step, 1.0f, point);
			Vec3_AddVec3(gFirebomb->object->position, point);
			Mat3_Copy(gFirebomb->object->basis, g_particleTrail[i]->matrix);
			Mat3_Negate(gFirebomb->object->basis);
			Fireball_Draw(gFirebomb, camera);
		} else if (g_particleTrail[i]->subtype == TRAILTYPE_MMISSILE) {
			Camera_TransformVert(camera, g_particleTrail[i]->sets[g_particleTrail[i]->head].center, point);
			Alpha_DrawSprite(mmglow, camera, point, 768.0f, 768.0f);
		}
	}
	for (i = 0; i < MAX_PARTICLE_EXPLOSIONS; i++)
		if (g_particleExplosion[i]->active)
			DrawExplosion(g_particleExplosion[i], camera);
	for (i = 0; i < MAX_PARTICLE_ANIMATED; i++)
		if (g_particleAnimated[i]->active)
			DrawExplosionAnimation(g_particleAnimated[i], camera);
	for (i = 0; i < MAX_EMITTERS; i++)
		if (g_emitters[i].active)
			EmitterDraw(camera, &g_emitters[i]);
}

void CheckFireWalls(void)
{
	int i = 0, j;

	while (i < gFireWallIDX) {
		if (gFireWallDUR[i] > g_frameMS) {
			gFireWallDUR[i] -= g_frameMS;
			i++;
		} else {
			gFireWallDUR[i] = 0;
			if (gEffect[gFireWallEFX[i]])
				gEffect[gFireWallEFX[i]]->phase = 1;
			gFireWallIDX--;
			for (j = i; j < gFireWallIDX; j++) {
				gFireWallEFX[j] = gFireWallEFX[j + 1];
				gFireWallDUR[j] = gFireWallDUR[j + 1];
			}
		}
	}
}

void HandleParticleEffects(Camera *camera)
{
	int area, i, hit;
	vec3_t base, color, rotation[3];

	CheckFireWalls();
	if (gFireball)
		Fireball_Animate(gFireball);
	if (gFirebomb)
		Fireball_Animate(gFirebomb);
	for (i = 0; i < MAX_PARTICLE_TRAILS; i++) {
		if (!g_particleTrail[i]->active || g_particleTrail[i]->collision == PARTICLE_NO_PROCESS_COLLIDE)
			continue;
		Particle_Trail_Track(g_particleTrail[i], -1.0f);
		hit = g_particleTrail[i]->collision;
		ThrottleParticleTrail(g_particleTrail[i]);
		if (!g_particleTrail[i]->collision) {
			area = InBSPArea(g_particleTrail[i]->position);
			if (area == -1)
				area = InBSPBounds(gTerrain, g_particleTrail[i]->position);
			if (area != -1) {
				if (!(g_particleTrail[i]->flags & EFXF_NOWORLD))
					g_particleTrail[i]->collision = CameraHit(gTerrain, g_particleTrail[i]->previous,
					    g_particleTrail[i]->position, 0, 0, 0) & COLLIDE_HIT;
			} else {
				VectorCopy(g_particleTrail[i]->position, base);
				Terrain_AdjustBase(gTerrain, base, 0);
				if (base[1] > g_particleTrail[i]->position[1])
					g_particleTrail[i]->collision = 1;
				if (SM_TreeWall_Collide(g_particleTrail[i]->position))
					g_particleTrail[i]->collision = 1;
				else if (!(g_particleTrail[i]->flags & EFXF_NOWORLD))
					g_particleTrail[i]->collision = CameraHit(gTerrain, g_particleTrail[i]->previous,
					    g_particleTrail[i]->position, 0, 0, 0) & COLLIDE_HIT;
			}
		}
		area = InBSPArea(g_particleTrail[i]->position);
		if (area == -1)
			area = InBSPBounds(gTerrain, g_particleTrail[i]->position);
		if (area != -1) {
			if (g_CardFlag || bspListBSP[area]->light_flag) {
				color[0] = color[1] = color[2] = 255.0f;
				Add_DynamicLight(bspListBSP[area], g_particleTrail[i]->position, 128.0f, 5.0f, color);
			} else {
				ptl_add(bspListBSP[area], g_particleTrail[i]->position, 128.0f, 5.0f);
			}
			ptl_add_objlight(0, g_particleTrail[i]->position, 4096.0f, 5.0f);
			if (bspListBSP[area]->exterior)
				terlight_add(gTerrain, g_particleTrail[i]->position, 2048.0f, 5.0f);
		} else {
			terlight_add(gTerrain, g_particleTrail[i]->position, 2048.0f, 5.0f);
		}
		Check_Max_Distance(g_particleTrail[i]);
		if (!hit && g_particleTrail[i]->collision) {
			if (g_particleTrail[i]->spell != -1) {
				if (!gMultiPlayer || gController)
					SpellCollide(g_particleTrail[i]->spell, g_particleTrail[i]->owner, g_particleTrail[i]->target,
					    g_particleTrail[i]->position);
				g_particleTrail[i]->spell = -1;
			}
			switch (g_particleTrail[i]->subtype) {
			case TRAILTYPE_FIREBALL:
			case TRAILTYPE_FIREBOMB:
				EFX_Init(gCamera, EFX_FB_EXPLOSION, g_particleTrail[i]->previous, rotation,
				    g_particleTrail[i]->previous, -1, -1, -1, 0, -1);
				CreateEmitter(EMITTER_EXPLOSIONB, g_particleTrail[i]->previous, g_particleTrail[i]->previous, 0,
				    EMITF_BOUNCE, -1, -1, -1, NULL);
				break;
			case TRAILTYPE_MMISSILE:
			case TRAILTYPE_RAINBOW:
				CreateEmitter(EMITTER_EXPLOSIONA, g_particleTrail[i]->previous, g_particleTrail[i]->previous, 0,
				    EMITF_BOUNCE, -1, -1, -1, NULL);
			}
		}
		if (++g_curframe >= g_numCircleFrames)
			g_curframe = 0;
	}
	for (i = 0; i < MAX_PARTICLE_EXPLOSIONS; i++)
		if (g_particleExplosion[i]->active) {
			area = InBSPArea(g_particleExplosion[i]->origin);
			if (area == -1)
				area = InBSPBounds(gTerrain, g_particleExplosion[i]->origin);
			if (area != -1) {
				if (g_CardFlag || bspListBSP[area]->light_flag) {
					color[0] = color[1] = color[2] = 255.0f;
					Add_DynamicLight(bspListBSP[area], g_particleExplosion[i]->origin, 128.0f, 5.0f, color);
				} else {
					ptl_add(bspListBSP[area], g_particleExplosion[i]->origin, 128.0f, 5.0f);
				}
				ptl_add_objlight(0, g_particleExplosion[i]->origin, 4096.0f, 5.0f);
				if (bspListBSP[area]->exterior)
					terlight_add(gTerrain, g_particleExplosion[i]->origin, 2048.0f, 5.0f);
			} else {
				terlight_add(gTerrain, g_particleExplosion[i]->origin, 2048.0f, 5.0f);
			}
		}
	for (i = 0; i < MAX_PARTICLE_ANIMATED; i++)
		if (g_particleAnimated[i]->active) {
			area = InBSPArea(g_particleAnimated[i]->position);
			if (area == -1)
				area = InBSPBounds(gTerrain, g_particleAnimated[i]->position);
			if (area != -1) {
				if (g_CardFlag || bspListBSP[area]->light_flag) {
					color[0] = color[1] = color[2] = 255.0f;
					Add_DynamicLight(bspListBSP[area], g_particleAnimated[i]->position, 128.0f, 5.0f, color);
				} else {
					ptl_add(bspListBSP[area], g_particleAnimated[i]->position, 128.0f, 5.0f);
				}
				ptl_add_objlight(0, g_particleAnimated[i]->position, 4096.0f, 5.0f);
				if (bspListBSP[area]->exterior)
					terlight_add(gTerrain, g_particleAnimated[i]->position, 2048.0f, 5.0f);
			} else {
				terlight_add(gTerrain, g_particleAnimated[i]->position, 2048.0f, 5.0f);
			}
		}
	for (i = 0; i < MAX_EMITTERS; i++)
		if (g_emitters[i].active)
			ProcessEmitter(&g_emitters[i]);
}

void ClearParticleSystem(void)
{
	int i;

	gFireWallIDX = 0;
	for (i = 0; i < MAX_PARTICLE_EXPLOSIONS; i++)
		g_particleExplosion[i]->active = 0;
	for (i = 0; i < MAX_PARTICLE_TRAILS; i++)
		g_particleTrail[i]->active = 0;
	for (i = 0; i < MAX_PARTICLE_ANIMATED; i++)
		g_particleAnimated[i]->active = 0;
	for (i = 0; i < MAX_EMITTERS; i++)
		g_emitters[i].active = 0;
}

void InitParticleSystem(void)
{
	int i;

	gFireWallIDX = 0;
	g_particle_Pal16 = Pal16_Load("gfx\\particle\\particle.p16");
	g_rainbow_Pal16 = Pal16_Load("gfx\\particle\\rainbow.p16");
	g_expanim_Pal16 = Pal16_Load("gfx\\particle\\explos.p16");
	for (i = 0; i < MAX_PARTICLE_EXPLOSIONS; i++)
		g_particleExplosion[i] = AllocExplosion();
	for (i = 0; i < MAX_PARTICLE_TRAILS; i++)
		g_particleTrail[i] = AllocParticleTrail();
	for (i = 0; i < MAX_PARTICLE_ANIMATED; i++)
		g_particleAnimated[i] = AllocExplosionAnimation();
	Load256SmokeMap("gfx\\particle\\smokmsk2.bmp", 0);
	Load256SmokeMap("gfx\\particle\\smokmsk3.bmp", 1);
	g_numCircleFrames = 2;
	InitEmitters();
	ClearParticleSystem();
}

void FreeParticleSystem(void)
{
	int i;

	DeInitEmitters();
	Pal16_Free(g_particle_Pal16);
	Pal16_Free(g_rainbow_Pal16);
	Pal16_Free(g_expanim_Pal16);
	for (i = 0; i < MAX_PARTICLE_ANIMATED; i++)
		FreeExplosionAnimation(g_particleAnimated[i]);
	for (i = 0; i < MAX_PARTICLE_EXPLOSIONS; i++)
		FreeExplosion(g_particleExplosion[i]);
	for (i = 0; i < MAX_PARTICLE_TRAILS; i++)
		FreeParticleTrail(g_particleTrail[i]);
}

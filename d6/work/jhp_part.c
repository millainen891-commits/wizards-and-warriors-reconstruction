#include <string.h>
#include <math.h>
#include <stddef.h>
#include "anim.h"
#include "bsp_phys.h"
#include "cardctrl.h"
#include "collide.h"
#include "d6glob.h"
#include "efxcache.h"
#include "frate.h"
#include "propefx.h"
#include "spelleff.h"
#include "trig.h"
#include "vector.h"
#include "poly.h"
#include "jhp_part.h"

jEmitter g_jEmitterList[MAX_JEMITTERS];
jParticle g_jParticleList[MAX_JPARTICLES];
jEDesc g_jEDescList[JPE_NUMOF];
extern int Random(int);

static vec3_t s_nullvec = {0, 0, 0};
jParticle *g_jParticlePool = 0;
int jp_NumNewParticles = 0;
int jp_CurNewParticle = 0;
static int s_jEmitID = 1;
static float s_jAnimAccum = 0.0f;
int s_jnumFrames = 0;

static void jp_MatrixFromVector(const vec3_t front, vec3_t rows[3])
{
	vec3_t right, up;

	right[0] = front[2];
	right[1] = 0;
	right[2] = -front[0];
	CrossProduct(front, right, up);
	VectorNormalize(up);
	VectorCopy(right, rows[0]);
	VectorCopy(up, rows[1]);
	VectorCopy(front, rows[2]);
}

void jp_ResetEmitterSys(void)
{
	int i;
	jParticle *p, *head;

	head = NULL;
	for (i = 0, p = g_jParticleList; i < MAX_JPARTICLES; i++, p++) {
		p->prev = NULL;
		p->next = head;
		if (head)
			head->prev = p;
		head = p;
	}
	g_jParticlePool = head;
	memset(g_jEmitterList, 0, sizeof(g_jEmitterList));
	s_jEmitID = 1;
}

static jParticle *jp_RemoveParticle(jParticle *p, jParticle **head)
{
	jParticle *next = p->next;

	if (p->prev)
		p->prev->next = p->next;
	if (p->next)
		p->next->prev = p->prev;
	if (*head == p)
		*head = p->next;
	p->prev = NULL;
	p->next = g_jParticlePool;
	if (g_jParticlePool)
		g_jParticlePool->prev = p;
	g_jParticlePool = p;
	return next;
}

char jp_NewParticleName[50][32];
int jp_NewParticles[50];

static jParticle *jp_NewParticle(void)
{
	jParticle *p;

	if (!g_jParticlePool)
		return NULL;
	p = g_jParticlePool;
	if (p->prev)
		p->prev->next = p->next;
	if (p->next)
		p->next->prev = p->prev;
	g_jParticlePool = p->next;
	memset(p, 0, sizeof(*p));
	return p;
}

static void jp_RemoveEmitter(jEmitter *e)
{
	jParticle *p = e->head;

	while (p)
		p = jp_RemoveParticle(p, &e->head);
	e->count = 0;
	e->desc.flags = 0;
}

static jEmitter *jp_NewEmitter(void)
{
	jEmitter *e;
	int i;

	for (e = NULL, i = 0; i < MAX_JEMITTERS; i++) {
		if (!(g_jEmitterList[i].desc.flags & JPF_ACTIVE)) {
			e = &g_jEmitterList[i];
			memset(e, 0, sizeof(*e));
			e->desc.flags = JPF_ACTIVE;
			break;
		}
	}
	return e;
}

static void jp_AdjustBase(jEmitter *e, vec3_t position)
{
	int radius;
	vec3_t delta;

	if (e->desc.radius > 0) {
		radius = Random(e->desc.radius);
		if (radius) {
			delta[0] = 512 - Random(1024);
			delta[1] = 512 - Random(1024);
			delta[2] = 512 - Random(1024);
			VectorNormalize(delta);
			VectorScale(delta, radius, delta);
			VectorAdd(delta, position, position);
		}
	}
}

static void jp_CreateDirVec(jEmitter *e, vec3_t v)
{
	vec3_t delta;
	float length, projection;

	if (e->desc.flags & JPF_CONE) {
		v[0] = 512 - Random(1024);
		v[1] = 512 - Random(1024);
		v[2] = 512 - Random(1024);
		projection = DotProduct(v, e->desc.direction);
		VectorScale(e->desc.direction, -projection, delta);
		VectorAdd(v, delta, v);
		VectorNormalize(v);
		VectorSubtract(v, e->desc.direction, delta);
		length = VectorMagnitude(delta);
		VectorNormalize(delta);
		length = Random(e->desc.spread) * 0.01f * length;
		VectorScale(delta, length, delta);
		VectorAdd(e->desc.direction, delta, v);
		VectorNormalize(v);
	} else {
		v[0] = 512 - Random(1024);
		v[1] = 512 - Random(1024);
		v[2] = 512 - Random(1024);
		VectorNormalize(v);
	}
}

static void jp_SetRotParticlePos(jEmitter *e, jParticle *p)
{
	float height;
	float latitude;
	float scale;

	p->position[0] = sin(p->motion[2] * 6.28 / 1024.0);
	p->position[1] = 0;
	p->position[2] = cos(p->motion[2] * 6.28 / 1024.0);
	if (e->desc.flags & JPF_RING) {
		VectorScale(p->position, p->motion[1], p->position);
		VectorAdd(p->position, e->position, p->position);
		p->position[1] += p->motion[0];
	} else if (e->desc.flags & JPF_SPHERE) {
		latitude = fabs(p->motion[0]);
		latitude *= 1.57;
		scale = cos(latitude);
		height = sin(latitude);
		VectorScale(p->position, scale * 999999.0f, p->position);
		VectorNormalize(p->position);
		if (p->motion[0] < 0.0f)
			p->position[1] -= height;
		else
			p->position[1] += height;
		VectorNormalize(p->position);
		VectorScale(p->position, p->motion[1], p->position);
		VectorAdd(p->position, e->position, p->position);
	}
}

static void jp_SetPBitTrans(jEmitter *e, jParticle *p)
{
	float factor;

	switch (p->stage) {
	case 0: factor = 1.0f - p->remaining / e->desc.duration[0]; break;
	case 1: factor = 1.0f; break;
	case 2: factor = p->remaining / e->desc.duration[2]; break;
	default: factor = 0; break;
	}
	p->opacity = (int)(factor * 255.0f);
}

int jp_HandleEmitter(jEmitter *e, int elapsedFrames)
{
	int due, i, angle;
	int frames = elapsedFrames;
	int r, spin;
	vec3_t before, delta;
	float cosine, age, distance, contact, fraction, radius;
	unsigned child;
	jParticle *p;

	if (!e)
		return 0;
	if (!e->desc.flags & JPF_ACTIVE)
		goto cleanup;
	e->elapsed += g_sysframetime;
	if (e->desc.lifetime <= 0 && !e->count) {
		if (!(e->desc.flags & JPF_PROP))
			e->desc.flags &= ~JPF_ACTIVE;
		goto cleanup;
	}
	p = e->head;
	while (p) {
		p->remaining -= g_sysframetime;
		if (p->remaining <= 0) {
			p->stage++;
			while (p->stage <= 2) {
				p->remaining += e->desc.duration[p->stage];
				if (p->remaining > 0)
					break;
				p->stage++;
			}
			if (p->stage > 2) {
				if (!(e->desc.flags & JPF_PROP) &&
				    e->desc.child != -1 && !(e->desc.flags & JPF_DIEONHIT))
					jp_CreateEmitter(e->desc.child, p->position, s_nullvec, -1, -1, -1, 1.0f, 0);
				p = jp_RemoveParticle(p, &e->head);
				e->count--;
				continue;
			}
		}
		jp_SetPBitTrans(e, p);
		p->age += g_sysframetime;
		VectorCopy(p->position, before);
		if (!(e->desc.flags & JPF_RING) && !(e->desc.flags & JPF_SPHERE)) {
			VectorScale(p->motion, p->speed * g_sysframetime, delta);
			VectorAdd(p->position, delta, p->position);
			p->position[1] -= (double)(e->desc.gravity * 100.0f * p->age) * p->age * g_sysframetime;
			if (e->desc.flags & JPF_BOUNCE) {
				VectorCopy(p->position, delta);
				g_collRecord = 1;
				if (((e->desc.flags & JPF_WATER)
				    ? CameraHitWater(gTerrain, before, p->position, 0, 0, 0, 0)
				    : CameraHit(gTerrain, before, p->position, 0, 0, 0)) & COLLIDE_HIT) {
					VectorCopy(delta, before);
					contact = DotProduct(p->position, g_collNorm);
					distance = DotProduct(before, g_collNorm);
					distance = -(distance - contact);
					VectorScale(g_collNorm, distance * 2.0f, delta);
					VectorCopy(p->position, before);
					VectorAdd(p->position, delta, p->position);
					VectorSubtract(p->position, before, p->motion);
					VectorNormalize(p->motion);
					p->speed *= 0.8;
					p->age = 0.0f;
					if (e->desc.flags & JPF_WATER)
						CameraHitWater(gTerrain, before, p->position, 0, 0, 0, 0);
					else
						CameraHit(gTerrain, before, p->position, 0, 0, 0);
				}
				g_collRecord = 0;
			} else if (e->desc.flags & JPF_DIEONHIT) {
				g_collRecord = 1;
				if (((e->desc.flags & JPF_WATER)
				    ? CameraHitWater(gTerrain, before, p->position, 0, 0, 0, 0)
				    : CameraHit(gTerrain, before, p->position, 0, 0, 0)) & COLLIDE_HIT) {
					p->remaining = 0;
					p->stage = 2;
					if (!(e->desc.flags & JPF_PROP) &&
					    e->desc.child != -1) {
						child = jp_CreateEmitter(e->desc.child, p->position, s_nullvec, -1, -1, -1, 1.0f, 0);
						jp_UpdateEmitterData(child, JPU_DIRECTION,
						    g_collNorm, g_collNorm);
					}
				}
				g_collRecord = 0;
			}
		} else {
			fraction = p->motion[2] + p->speed * g_sysframetime;
			p->motion[1] += e->desc.gravity * 100.0f * p->age * p->age * g_sysframetime;
			angle = (int)floor(fraction);
			fraction -= angle;
			angle &= ANGLE_MASK;
			p->motion[2] = angle + fraction;
			jp_SetRotParticlePos(e, p);
		}
		if (!(e->desc.flags & JPF_NOANIM)) {
			p->frame += frames;
			s_pAnimA = FXC_GetItemData(e->desc.assets[p->assetSlot]);
			p->frame %= s_pAnimA->nFrames;
		}
		p = p->next;
	}

	if (e->desc.lifetime > 0 && e->elapsed >= e->desc.interval) {
		due = (int)floor(e->elapsed / e->desc.interval);
		if (!due)
			goto cleanup;
		if (e->desc.flags & JPF_PAUSED) {
			for (i = 0; i < due; i++)
				e->elapsed -= e->desc.interval;
		} else {
			for (i = 0; i < due; i++) {
				if (e->count >= e->desc.limit)
					continue;
				p = jp_NewParticle();
				if (!p)
					continue;
				e->elapsed -= e->desc.interval;
				p->prev = NULL;
				p->next = e->head;
				if (e->head)
					e->head->prev = p;
				age = i * e->desc.interval;
				e->head = p;
				e->count++;
				p->stage = 0;
				p->age = age;
				p->remaining = -1.0f * age;
				while (p->stage <= 2) {
					p->remaining += e->desc.duration[p->stage];
					if (p->remaining > 0)
						break;
					p->stage++;
				}
				if (p->stage > 2) {
					jp_RemoveParticle(p, &e->head);
					e->count--;
					continue;
				}
				jp_SetPBitTrans(e, p);
				if (!(e->desc.flags & JPF_SPRITERING)) {
					r = Random(2 * e->desc.speedSpread);
					p->speed = e->desc.speed + (e->desc.speedSpread - r);
				} else {
					p->speed = e->desc.speed;
					p->ringSpeed = e->desc.speedSpread;
					e->desc.speedSpread = -e->desc.speedSpread;
				}
				r = Random(2 * e->desc.sizeSpread);
				p->size = e->desc.size + (e->desc.sizeSpread - r);
				if (!(e->desc.flags & JPF_RING) && !(e->desc.flags & JPF_SPHERE)) {
					jp_CreateDirVec(e, p->motion);
					VectorScale(p->motion, p->speed * age, delta);
					VectorAdd(e->position, delta, p->position);
					p->position[1] -= e->desc.gravity * 100.0f * p->age * p->age * g_sysframetime;
					if (!(e->desc.flags & JPF_SPRITERING) && e->desc.radius)
						jp_AdjustBase(e, p->position);
				} else {
					spin = Random(1023);

					delta[0] = gSin[spin];
					delta[1] = 0;
					delta[2] = gCos[spin];
					p->motion[2] = spin;
					r = Random(2 * e->desc.spread);
					radius = e->desc.direction[0] +
					    (e->desc.spread - r);
					r = Random(32768);
					if (e->desc.flags & JPF_RING) {
						cosine = r / 32768.0f * 1.57f;
						cosine = cos(cosine);
						if (Random(2))
							p->motion[0] = (1.0 - cosine) * radius;
						else
							p->motion[0] = -((1.0 - cosine) * radius);
						radius *= cosine;
						if (radius < 1.0)
							radius = 1.0f;
						p->motion[1] = radius + e->desc.gravity * 100.0f * p->age * p->age * g_sysframetime;
					} else if (e->desc.flags & JPF_SPHERE) {
						p->motion[0] = r / 32768.0f;
						if (!(e->desc.flags & JPF_HALFSPHERE) && Random(2))
							p->motion[0] = -p->motion[0];
						p->motion[1] = radius + e->desc.gravity * 100.0f * p->age * p->age * g_sysframetime;
					}
					jp_SetRotParticlePos(e, p);
				}
				p->assetSlot = Random(e->desc.numAssets);
				s_pAnimA = FXC_GetItemData(e->desc.assets[p->assetSlot]);
				p->frame = Random(s_pAnimA->nFrames);
			}
		}
	}
	if (!(e->desc.flags & JPF_PROP) && !(e->desc.flags & JPF_ENDLESS))
		e->desc.lifetime -= g_sysframetime;
cleanup:
	if (!(e->desc.flags & JPF_ACTIVE)) {
		jp_RemoveEmitter(e);
		return 0;
	}
	return 1;
}

unsigned jp_CreateEmitter(int type, const vec3_t position, const vec3_t direction,
	int asset0, int asset1, int asset2, float scale, unsigned flags)
{
	jEDesc *src;
	int assets[MAX_JPASSETS], bound, i;
	jEmitter *e;

	if (type >= JPE_NUMOF)
		return 0;
	src = &g_jEDescList[type];
	e = jp_NewEmitter();
	if (!e)
		return 0;
	assets[0] = asset0;
	assets[1] = asset1;
	assets[2] = asset2;
	e->desc.type = src->type;
	e->desc.flags = src->flags;
	e->desc.limit = src->limit;
	if (e->desc.flags & JPF_SPRITERING) {
		VectorCopy(direction, e->desc.direction);
	} else {
		VectorCopy(src->direction, e->desc.direction);
	}
	VectorNormalize(e->desc.direction);
	e->desc.spread = src->spread;
	e->desc.radius = src->radius * scale;
	e->desc.lifetime = src->lifetime;
	e->desc.gravity = src->gravity * scale;
	e->desc.interval = src->interval;
	VectorCopy(src->duration, e->desc.duration);
	e->desc.speed = src->speed * scale;
	e->desc.speedSpread = src->speedSpread * scale;
	e->desc.size = src->size * scale;
	e->desc.sizeSpread = src->sizeSpread * scale;
	e->desc.child = src->child;
	e->desc.numAssets = 0;
	for (i = 0; i < MAX_JPASSETS; i++) {
		if (assets[i] != -1)
			e->desc.assets[i] = assets[i];
		else
			e->desc.assets[i] = src->assets[i];
		if (e->desc.assets[i] == -1)
			break;
		e->desc.numAssets++;
	}
	e->count = 0;
	e->head = NULL;
	bound = (int)(e->desc.interval * 1000.0f);
	e->elapsed = Random(bound) * 0.001f;
	VectorCopy(position, e->position);
	e->desc.flags |= JPF_ACTIVE;
	e->desc.flags |= flags;
	e->id = s_jEmitID++;
	if (s_jEmitID >= 0x0fffffff)
		s_jEmitID = 1;
	return e->id;
}

void jp_InitEmitterDescriptions(void)
{
	jEDesc *desc;

	desc = &g_jEDescList[JPE_FOUNTAIN];
	desc->type = JPE_FOUNTAIN;
	desc->flags = JPF_CONE | JPF_DIEONHIT;
	desc->limit = 64;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 35;
	desc->radius = 0;
	desc->lifetime = 60;
	desc->gravity = 300;
	desc->interval = 0.03125;
	desc->duration[0] = 0;
	desc->duration[1] = 0.75;
	desc->duration[2] = 0.5;
	desc->speed = 5000;
	desc->speedSpread = 1024;
	desc->size = 100;
	desc->sizeSpread = 25;
	desc->child = JPE_BURST;
	desc->numAssets = 1;
	desc->assets[0] = FXC_BSPARK;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_BURST];
	desc->type = JPE_BURST;
	desc->flags = JPF_CONE;
	desc->limit = 5;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 50;
	desc->radius = 0;
	desc->lifetime = 0.5;
	desc->gravity = 100;
	desc->interval = 0.05;
	desc->duration[0] = 0;
	desc->duration[1] = 0.4;
	desc->duration[2] = 0.6;
	desc->speed = 500;
	desc->speedSpread = 100;
	desc->size = 30;
	desc->sizeSpread = 8;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_GPULSE;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_BLOODBURST];
	desc->type = JPE_BLOODBURST;
	desc->flags = JPF_CONE;
	desc->limit = 5;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 50;
	desc->radius = 0;
	desc->lifetime = 0.5;
	desc->gravity = 100;
	desc->interval = 0.05;
	desc->duration[0] = 0;
	desc->duration[1] = 0.4;
	desc->duration[2] = 0.6;
	desc->speed = 500;
	desc->speedSpread = 100;
	desc->size = 30;
	desc->sizeSpread = 8;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_RBLOBA;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_PIXIE];
	desc->type = JPE_PIXIE;
	desc->flags = JPF_CONE;
	desc->limit = 150;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 50;
	desc->radius = 0;
	desc->lifetime = 4;
	desc->gravity = 15;
	desc->interval = 0.015;
	desc->duration[0] = 0.25;
	desc->duration[1] = 1.1;
	desc->duration[2] = 0.5;
	desc->speed = 500;
	desc->speedSpread = 100;
	desc->size = 30;
	desc->sizeSpread = 5;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_YSPARK;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_SPRAY];
	desc->type = JPE_SPRAY;
	desc->flags = JPF_CONE | JPF_BOUNCE | JPF_FIXED;
	desc->limit = 64;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 35;
	desc->radius = 0;
	desc->lifetime = 5;
	desc->gravity = 300;
	desc->interval = 0.03125;
	desc->duration[0] = 0;
	desc->duration[1] = 0.75;
	desc->duration[2] = 0.5;
	desc->speed = 5000;
	desc->speedSpread = 1024;
	desc->size = 100;
	desc->sizeSpread = 25;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_BSPARK;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_LIGHTNING];
	desc->type = JPE_LIGHTNING;
	desc->flags = 0;
	desc->limit = 64;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 50;
	desc->radius = 0;
	desc->lifetime = 60;
	desc->gravity = -20;
	desc->interval = 0.02;
	desc->duration[0] = 0.2;
	desc->duration[1] = 0.5;
	desc->duration[2] = 0.85;
	desc->speed = 1000;
	desc->speedSpread = 500;
	desc->size = 75;
	desc->sizeSpread = 25;
	desc->child = -1;
	desc->numAssets = 3;
	desc->assets[0] = FXC_PART_BBOLTA;
	desc->assets[1] = FXC_PART_BBOLTB;
	desc->assets[2] = FXC_PART_BBOLTC;

	desc = &g_jEDescList[JPE_BOUNCE];
	desc->type = JPE_BOUNCE;
	desc->flags = JPF_CONE | JPF_BOUNCE;
	desc->limit = 128;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 75;
	desc->radius = 0;
	desc->lifetime = 60;
	desc->gravity = 200;
	desc->interval = 0.02;
	desc->duration[0] = 0.25;
	desc->duration[1] = 1;
	desc->duration[2] = 0.75;
	desc->speed = 2000;
	desc->speedSpread = 400;
	desc->size = 40;
	desc->sizeSpread = 10;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_BPULSE;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_ORBIT];
	desc->type = JPE_ORBIT;
	desc->flags = JPF_FOLLOW | JPF_RING;
	desc->limit = 128;
	desc->direction[0] = 250;
	desc->direction[1] = 200;
	desc->direction[2] = 0;
	desc->spread = 50;
	desc->radius = 0;
	desc->lifetime = 60;
	desc->gravity = 5;
	desc->interval = 0.015;
	desc->duration[0] = 0.3;
	desc->duration[1] = 1;
	desc->duration[2] = 0.25;
	desc->speed = 500;
	desc->speedSpread = 150;
	desc->size = 30;
	desc->sizeSpread = 7;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_GSTAR;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_SWARM];
	desc->type = JPE_SWARM;
	desc->flags = JPF_FOLLOW | JPF_SPHERE;
	desc->limit = 128;
	desc->direction[0] = 350;
	desc->direction[1] = 200;
	desc->direction[2] = 0;
	desc->spread = 100;
	desc->radius = 0;
	desc->lifetime = 30;
	desc->gravity = 5;
	desc->interval = 0.015;
	desc->duration[0] = 0.3;
	desc->duration[1] = 1;
	desc->duration[2] = 0.25;
	desc->speed = 500;
	desc->speedSpread = 150;
	desc->size = 50;
	desc->sizeSpread = 15;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_GSTAR;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_VORTEX];
	desc->type = JPE_VORTEX;
	desc->flags = JPF_FOLLOW | JPF_SPHERE | JPF_HALFSPHERE;
	desc->limit = 128;
	desc->direction[0] = 250;
	desc->direction[1] = 0;
	desc->direction[2] = 0;
	desc->spread = 50;
	desc->radius = 0;
	desc->lifetime = 60;
	desc->gravity = 11;
	desc->interval = 0.015;
	desc->duration[0] = 0.3;
	desc->duration[1] = 0.75;
	desc->duration[2] = 0.75;
	desc->speed = 1024;
	desc->speedSpread = 150;
	desc->size = 60;
	desc->sizeSpread = 7;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_GSTAR;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_EXPLOSION];
	desc->type = JPE_EXPLOSION;
	desc->flags = JPF_DIEONHIT;
	desc->limit = 128;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 25;
	desc->radius = 0;
	desc->lifetime = 1;
	desc->gravity = 50;
	desc->interval = 0.01;
	desc->duration[0] = 0;
	desc->duration[1] = 0.8;
	desc->duration[2] = 1.2;
	desc->speed = 3000;
	desc->speedSpread = 1000;
	desc->size = 40;
	desc->sizeSpread = 20;
	desc->child = JPE_BURST;
	desc->numAssets = 2;
	desc->assets[0] = FXC_PART_GPULSE;
	desc->assets[1] = FXC_PART_GSTAR;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_BLOODBATH];
	desc->type = JPE_BLOODBATH;
	desc->flags = JPF_DIEONHIT;
	desc->limit = 128;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 50;
	desc->radius = 0;
	desc->lifetime = 1;
	desc->gravity = 100;
	desc->interval = 0.01;
	desc->duration[0] = 0;
	desc->duration[1] = 0.4;
	desc->duration[2] = 0.6;
	desc->speed = 3000;
	desc->speedSpread = 1000;
	desc->size = 40;
	desc->sizeSpread = 20;
	desc->child = JPE_BLOODBURST;
	desc->numAssets = 2;
	desc->assets[0] = FXC_PART_RBLOBA;
	desc->assets[1] = FXC_PART_RBLOBB;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_DAZZLEBATH];
	desc->type = JPE_DAZZLEBATH;
	desc->flags = JPF_DIEONHIT;
	desc->limit = 32;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 25;
	desc->radius = 0;
	desc->lifetime = 1;
	desc->gravity = 20;
	desc->interval = 0.1;
	desc->duration[0] = 0;
	desc->duration[1] = 0.5;
	desc->duration[2] = 0.75;
	desc->speed = 1000;
	desc->speedSpread = 200;
	desc->size = 40;
	desc->sizeSpread = 20;
	desc->child = JPE_BURST;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_GPULSE;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_PARTICLECLOUD];
	desc->type = JPE_PARTICLECLOUD;
	desc->flags = JPF_CONE;
	desc->limit = 150;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 50;
	desc->radius = 800;
	desc->lifetime = 30;
	desc->gravity = 5;
	desc->interval = 0.01;
	desc->duration[0] = 0.5;
	desc->duration[1] = 0.25;
	desc->duration[2] = 0.75;
	desc->speed = 400;
	desc->speedSpread = 70;
	desc->size = 50;
	desc->sizeSpread = 10;
	desc->child = -1;
	desc->numAssets = 2;
	desc->assets[0] = FXC_PART_GPULSE;
	desc->assets[1] = FXC_PART_GSTAR;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_GASBALL];
	desc->type = JPE_GASBALL;
	desc->flags = JPF_CONE;
	desc->limit = 128;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 2;
	desc->radius = 150;
	desc->lifetime = 30;
	desc->gravity = -5;
	desc->interval = 0.01;
	desc->duration[0] = 0;
	desc->duration[1] = 0;
	desc->duration[2] = 0.6;
	desc->speed = 100;
	desc->speedSpread = 20;
	desc->size = 150;
	desc->sizeSpread = 30;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_FIRE;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_SCREAM];
	desc->type = JPE_SCREAM;
	desc->flags = JPF_CONE | JPF_SPRITERING;
	desc->limit = 128;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 16;
	desc->radius = 256;
	desc->lifetime = 15;
	desc->gravity = 0;
	desc->interval = 0.2;
	desc->duration[0] = 0.25;
	desc->duration[1] = 0;
	desc->duration[2] = 1.25;
	desc->speed = 512;
	desc->speedSpread = 1;
	desc->size = 40;
	desc->sizeSpread = 0;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_BSTAR;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_FREEZE];
	desc->type = JPE_FREEZE;
	desc->flags = JPF_CONE;
	desc->limit = 128;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 2;
	desc->radius = 0;
	desc->lifetime = 4;
	desc->gravity = -20;
	desc->interval = 0.1;
	desc->duration[0] = 0.25;
	desc->duration[1] = 0.35;
	desc->duration[2] = 0.75;
	desc->speed = 100;
	desc->speedSpread = 20;
	desc->size = 600;
	desc->sizeSpread = 50;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_FIRE;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_FLARE];
	desc->type = JPE_FLARE;
	desc->flags = JPF_CONE | JPF_NOANIM;
	desc->limit = 2;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 0;
	desc->radius = 0;
	desc->lifetime = 0.5;
	desc->gravity = -1;
	desc->interval = 0.01;
	desc->duration[0] = 0;
	desc->duration[1] = 0;
	desc->duration[2] = 1.25;
	desc->speed = 350;
	desc->speedSpread = 50;
	desc->size = 600;
	desc->sizeSpread = 100;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_SMOKE;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_MMISSILE];
	desc->type = JPE_MMISSILE;
	desc->flags = JPF_CONE;
	desc->limit = 150;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 50;
	desc->radius = 0;
	desc->lifetime = 30;
	desc->gravity = 5;
	desc->interval = 0.01;
	desc->duration[0] = 0.5;
	desc->duration[1] = 0.25;
	desc->duration[2] = 0.75;
	desc->speed = 400;
	desc->speedSpread = 70;
	desc->size = 75;
	desc->sizeSpread = 25;
	desc->child = -1;
	desc->numAssets = 2;
	desc->assets[0] = FXC_PART_GPULSE;
	desc->assets[1] = FXC_PART_GSTAR;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_SPARKS];
	desc->type = JPE_SPARKS;
	desc->flags = JPF_DIEONHIT;
	desc->limit = 150;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 25;
	desc->radius = 0;
	desc->lifetime = 0.5;
	desc->gravity = 50;
	desc->interval = 0.01;
	desc->duration[0] = 0;
	desc->duration[1] = 0.8;
	desc->duration[2] = 1.2;
	desc->speed = 2000;
	desc->speedSpread = 500;
	desc->size = 75;
	desc->sizeSpread = 25;
	desc->child = JPE_BURST;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_GPULSE;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_PUFF];
	desc->type = JPE_PUFF;
	desc->flags = JPF_CONE | JPF_NOANIM;
	desc->limit = 1;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 0;
	desc->radius = 0;
	desc->lifetime = 0.1;
	desc->gravity = -1;
	desc->interval = 0.05;
	desc->duration[0] = 0;
	desc->duration[1] = 0;
	desc->duration[2] = 0.35;
	desc->speed = 350;
	desc->speedSpread = 50;
	desc->size = 400;
	desc->sizeSpread = 25;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_SMOKE;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_FLAME];
	desc->type = JPE_FLAME;
	desc->flags = JPF_CONE;
	desc->limit = 32;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 2;
	desc->radius = 0;
	desc->lifetime = 4;
	desc->gravity = -20;
	desc->interval = 0.25;
	desc->duration[0] = 0.25;
	desc->duration[1] = 0.35;
	desc->duration[2] = 0.75;
	desc->speed = 350;
	desc->speedSpread = 75;
	desc->size = 600;
	desc->sizeSpread = 50;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_FIRE;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_GLITTER];
	desc->type = JPE_GLITTER;
	desc->flags = JPF_CONE;
	desc->limit = 128;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 10;
	desc->radius = 512;
	desc->lifetime = 4;
	desc->gravity = -20;
	desc->interval = 0.04;
	desc->duration[0] = 0.4;
	desc->duration[1] = 0.35;
	desc->duration[2] = 0.2;
	desc->speed = 150;
	desc->speedSpread = 20;
	desc->size = 20;
	desc->sizeSpread = 5;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_GPULSE;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_SMOKE];
	desc->type = JPE_SMOKE;
	desc->flags = JPF_CONE | JPF_NOANIM;
	desc->limit = 32;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 0;
	desc->radius = 400;
	desc->lifetime = 1;
	desc->gravity = -5;
	desc->interval = 0.1;
	desc->duration[0] = 0.75;
	desc->duration[1] = 0;
	desc->duration[2] = 0.75;
	desc->speed = 200;
	desc->speedSpread = 50;
	desc->size = 500;
	desc->sizeSpread = 50;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_POIS;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_CLOUD];
	desc->type = JPE_CLOUD;
	desc->flags = JPF_CONE | JPF_NOANIM;
	desc->limit = 32;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 0;
	desc->radius = 400;
	desc->lifetime = 1;
	desc->gravity = -5;
	desc->interval = 0.1;
	desc->duration[0] = 0.5;
	desc->duration[1] = 0;
	desc->duration[2] = 1;
	desc->speed = 200;
	desc->speedSpread = 50;
	desc->size = 500;
	desc->sizeSpread = 50;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_POIS;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_FIREWALL];
	desc->type = JPE_FIREWALL;
	desc->flags = JPF_CONE;
	desc->limit = 16;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 2;
	desc->radius = 0;
	desc->lifetime = 4;
	desc->gravity = -20;
	desc->interval = 0.4;
	desc->duration[0] = 0.25;
	desc->duration[1] = 0.35;
	desc->duration[2] = 0.75;
	desc->speed = 350;
	desc->speedSpread = 75;
	desc->size = 600;
	desc->sizeSpread = 50;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_FIRE;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_STEAM];
	desc->type = JPE_STEAM;
	desc->flags = JPF_CONE | JPF_NOANIM;
	desc->limit = 32;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 0;
	desc->radius = 400;
	desc->lifetime = 1;
	desc->gravity = -5;
	desc->interval = 0.1;
	desc->duration[0] = 0.25;
	desc->duration[1] = 0.25;
	desc->duration[2] = 1;
	desc->speed = 200;
	desc->speedSpread = 50;
	desc->size = 500;
	desc->sizeSpread = 50;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_POIS;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_DROPS];
	desc->type = JPE_DROPS;
	desc->flags = JPF_CONE | JPF_DIEONHIT | JPF_WATER;
	desc->limit = 3;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 50;
	desc->radius = 0;
	desc->lifetime = 0.5;
	desc->gravity = 100;
	desc->interval = 0.05;
	desc->duration[0] = 0;
	desc->duration[1] = 0.4;
	desc->duration[2] = 0.4;
	desc->speed = 500;
	desc->speedSpread = 100;
	desc->size = 45;
	desc->sizeSpread = 5;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_WATERDRP;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_SPLASH];
	desc->type = JPE_SPLASH;
	desc->flags = JPF_CONE | JPF_DIEONHIT | JPF_WATER;
	desc->limit = 128;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 35;
	desc->radius = 256;
	desc->lifetime = 0.5;
	desc->gravity = 100;
	desc->interval = 0.01;
	desc->duration[0] = 0;
	desc->duration[1] = 2;
	desc->duration[2] = 0;
	desc->speed = 1500;
	desc->speedSpread = 300;
	desc->size = 100;
	desc->sizeSpread = 10;
	desc->child = JPE_DROPS;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_WATERDRP;
	desc->assets[1] = -1;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_SKULLTRAIL];
	desc->type = JPE_SKULLTRAIL;
	desc->flags = JPF_CONE;
	desc->limit = 150;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 150;
	desc->radius = 128;
	desc->lifetime = 30;
	desc->gravity = 35;
	desc->interval = 0.05;
	desc->duration[0] = 0.5;
	desc->duration[1] = 0.25;
	desc->duration[2] = 0.75;
	desc->speed = 1024;
	desc->speedSpread = 256;
	desc->size = 75;
	desc->sizeSpread = 25;
	desc->child = -1;
	desc->numAssets = 2;
	desc->assets[0] = FXC_PART_BPULSE;
	desc->assets[1] = FXC_PART_BSTAR;
	desc->assets[2] = -1;

	desc = &g_jEDescList[JPE_SKULLHIT];
	desc->type = JPE_SKULLHIT;
	desc->flags = JPF_DIEONHIT;
	desc->limit = 150;
	desc->direction[0] = 0;
	desc->direction[1] = 1;
	desc->direction[2] = 0;
	desc->spread = 25;
	desc->radius = 0;
	desc->lifetime = 0.5;
	desc->gravity = 50;
	desc->interval = 0.025;
	desc->duration[0] = 0;
	desc->duration[1] = 0.8;
	desc->duration[2] = 1.2;
	desc->speed = 2000;
	desc->speedSpread = 500;
	desc->size = 75;
	desc->sizeSpread = 25;
	desc->child = -1;
	desc->numAssets = 1;
	desc->assets[0] = FXC_PART_BPULSE;
	desc->assets[1] = -1;
	desc->assets[2] = -1;
}

void jp_DrawEmitter(Camera *camera, jEmitter *e)
{
	vec3_t pos, rot[3], axis[3];
	jParticle *p;
	Anim *anim;
	int i, frame;
	float step, angle, radius;

	if (!(e->desc.flags & JPF_ACTIVE))
		return;
	for (p = e->head; p; p = p->next) {
		if (e->desc.flags & JPF_SPRITERING) {
			jp_MatrixFromVector(p->motion, axis);
			step = 1024.0f / e->desc.spread;
			angle = p->ringSpeed * p->age * 200.0;
			radius = e->desc.radius * p->age;
			if (radius < 1.0)
				radius = 1.0f;
			for (i = 0; i < e->desc.spread; i++) {
				Identity(rot);
				Mat3_RotateZ(rot, (int)angle);
				VectorCopy(rot[1], pos);
				VectorScale(pos, radius, pos);
				Vec3_MulMat3(pos, axis);
				VectorAdd(pos, p->position, pos);
				Camera_TransformVert(camera, pos, pos);
				frame = (p->frame + i) % 3;
				anim = FXC_GetItemData(e->desc.assets[i % e->desc.numAssets]);
				if (g_CardFlag)
					s_vTex = &anim->textures[frame];
				drawSprite(pos, &anim->bmps[frame], p->size, p->size, camera, DRAWMODE_ALPHA, p->opacity);
				angle += step;
			}
		} else {
			VectorCopy(p->position, pos);
			Camera_TransformVert(camera, pos, pos);
			anim = FXC_GetItemData(e->desc.assets[p->assetSlot]);
			if (g_CardFlag)
				s_vTex = &anim->textures[p->frame];
			drawSprite(pos, &anim->bmps[p->frame], p->size, p->size, camera, DRAWMODE_ALPHA, p->opacity);
		}
	}
}

void jp_DrawEmitters(Camera *ctx)
{
	int i;
	jEmitter *e;

	for (i = 0, e = g_jEmitterList; i < MAX_JEMITTERS; i++, e++)
		jp_DrawEmitter(ctx, e);
}

void jp_ProcessEmitters(void)
{
	int i;
	jEmitter *e;

	s_jAnimAccum += g_sysframetime;
	s_jnumFrames = (int)floor(s_jAnimAccum * 16.0f);
	if (s_jnumFrames)
		s_jAnimAccum -= s_jnumFrames / 16.0f;
	for (i = 0, e = g_jEmitterList; i < MAX_JEMITTERS; i++, e++) {
		if (e->desc.flags & JPF_ACTIVE)
			jp_HandleEmitter(e, s_jnumFrames);
	}
	PropEFX_AnimateEmitters();
}

static void jp_MoveBits(jEmitter *e, const vec3_t delta)
{
	jParticle *p;

	for (p = e->head; p; p = p->next)
		VectorAdd(p->position, delta, p->position);
}

static jEmitter *jp_EmitterFrom_uID(unsigned id)
{
	int i;
	jEmitter *e = NULL;

	if (!id)
		return e;
	for (i = 0; i < MAX_JEMITTERS; i++) {
		if ((g_jEmitterList[i].desc.flags & JPF_ACTIVE) &&
		    g_jEmitterList[i].id == id) {
			e = &g_jEmitterList[i];
			break;
		}
	}
	return e;
}

void jp_UpdateEmitterData(unsigned id, unsigned mask, const vec3_t position,
	const vec3_t direction)
{
	vec3_t delta;
	jEmitter *e = jp_EmitterFrom_uID(id);

	if (!e)
		return;
	if (mask & JPU_STOP) {
		e->desc.lifetime = 0;
		return;
	}
	if ((mask & JPU_POSITION) && !(e->desc.flags & JPF_FIXED)) {
		if (e->desc.flags & JPF_FOLLOW) {
			VectorSubtract(position, e->position, delta);
			jp_MoveBits(e, delta);
		}
		VectorCopy(position, e->position);
	}
	if (mask & JPU_DIRECTION) {
		VectorCopy(direction, e->desc.direction);
		VectorNormalize(e->desc.direction);
	}
	if (mask & JPU_PAUSE)
		e->desc.flags |= JPF_PAUSED;
	if (mask & JPU_RESUME)
		e->desc.flags &= ~JPF_PAUSED;
}

void jp_InitEmitterSys(void)
{
}

void jp_FreeEmitterSys(void)
{
}

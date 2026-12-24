#include <stdlib.h>
#include <string.h>
#include "jhp_part.h"
#include "d6alloc.h"
#include "propefx.h"

PropEffect s_EffectList[MAX_PROPEFX];

#define VecCopy(dst,src) ((dst)[0]=(src)[0], (dst)[1]=(src)[1], (dst)[2]=(src)[2])

static short PropEFX_NewEffect(PropEffect **out)
{
	short i;

	for (i = 0; i < MAX_PROPEFX; i++) {
		if (!(s_EffectList[i].flags & PROPEFXF_USED)) {
			s_EffectList[i].flags = PROPEFXF_USED;
			*out = &s_EffectList[i];
			return i;
		}
	}
	return -1;
}

static void PropEFX_DeleteEffect(short i)
{
	PropEffect *p;

	if (i >= MAX_PROPEFX || i < 0)
		return;
	p = &s_EffectList[i];
	if (p->storage) {
		free(p->storage);
		p->storage = NULL;
	}
	if (p->emitter) {
		free(p->emitter);
		p->emitter = NULL;
	}
	p->pool = NULL;
	p->flags = 0;
}

void PropEFX_Init(void)
{
	memset(s_EffectList, 0, sizeof(s_EffectList));
}

void PropEFX_Destroy(void)
{
	int i;
	PropEffect *p;

	for (i = 0, p = s_EffectList; i < MAX_PROPEFX; i++, p++) {
		if (p->emitter) {
			free(p->emitter);
			p->emitter = NULL;
		}
		if (p->storage) {
			free(p->storage);
			p->storage = NULL;
		}
	}
}

short PropEFX_CreateEmitter(int type, const vec3_t position,
	const vec3_t direction, int asset0, int asset1, int asset2, int enabled)
{
	PropEffect *p;
	jEDesc *src;
	short slot = -1;
	int i, assets[MAX_JPASSETS];
	jParticle *node, *head;

	if (type >= JPE_NUMOF || type < 0)
		goto fail;
	slot = PropEFX_NewEffect(&p);
	if (slot == -1)
		goto fail;
	src = &g_jEDescList[type];
	assets[0] = asset0;
	assets[1] = asset1;
	assets[2] = asset2;
	p->emitter = D6calloc(1, sizeof(jEmitter));
	if (!p->emitter)
		goto fail;
	p->emitter->desc.type = src->type;
	p->emitter->desc.flags = src->flags;
	p->emitter->desc.limit = src->limit;
	if (p->emitter->desc.flags & JPF_SPRITERING) {
		VectorCopy(direction, p->emitter->desc.direction);
	} else {
		VectorCopy(src->direction, p->emitter->desc.direction);
	}
	VectorNormalize(p->emitter->desc.direction);
	p->emitter->desc.spread = src->spread;
	p->emitter->desc.radius = src->radius;
	p->emitter->desc.gravity = src->gravity;
	p->emitter->desc.interval = src->interval;
	VectorCopy(src->duration, p->emitter->desc.duration);
	p->emitter->desc.speed = src->speed;
	p->emitter->desc.speedSpread = src->speedSpread;
	p->emitter->desc.size = src->size;
	p->emitter->desc.sizeSpread = src->sizeSpread;
	p->emitter->desc.child = src->child;
	p->emitter->desc.numAssets = 0;
	for (i = 0; i < MAX_JPASSETS; i++) {
		if (assets[i] != -1)
			p->emitter->desc.assets[i] = assets[i];
		else
			p->emitter->desc.assets[i] = src->assets[i];
		if (p->emitter->desc.assets[i] == -1)
			break;
		p->emitter->desc.numAssets++;
	}
	p->emitter->count = 0;
	p->emitter->head = NULL;
	p->emitter->elapsed = 0;
	VectorCopy(position, p->emitter->position);
	p->emitter->desc.flags |= JPF_ACTIVE;
	if (enabled)
		p->emitter->desc.lifetime = 1.0f;
	else
		p->emitter->desc.lifetime = 0.0f;
	p->emitter->desc.flags |= JPF_PROP;
	p->storage = D6calloc(p->emitter->desc.limit, sizeof(jParticle));
	if (!p->storage)
		goto fail;
	head = NULL;
	for (i = 0, node = p->storage; i < p->emitter->desc.limit; i++, node++) {
		node->prev = NULL;
		node->next = head;
		if (head)
			head->prev = node;
		head = node;
	}
	p->pool = head;
	return slot;
fail:
	PropEFX_DeleteEffect(slot);
	return -1;
}

void PropEFX_ActivateEmitter(short i, int enabled)
{
	PropEffect *p;

	if (i >= MAX_PROPEFX || i < 0)
		return;
	p = &s_EffectList[i];
	if (p->emitter) {
		if (enabled)
			p->emitter->desc.lifetime = 1.0f;
		else
			p->emitter->desc.lifetime = 0.0f;
	}
}

void PropEFX_DrawEmitter(short i, Camera *ctx)
{
	PropEffect *p;

	if (i >= MAX_PROPEFX || i < 0)
		return;
	p = &s_EffectList[i];
	if (p->emitter)
		jp_DrawEmitter(ctx, p->emitter);
}

void PropEFX_DestroyEmitter(short *slot)
{
	PropEFX_DeleteEffect(*slot);
	*slot = -1;
}

void PropEFX_DestroyAllEmitters(void)
{
	int i;

	for (i = 0; i < MAX_PROPEFX; i++)
		PropEFX_DeleteEffect(i);
}

void PropEFX_ModelDrawON(short i, int enabled)
{
	if (i >= MAX_PROPEFX || i < 0)
		return;
	if (s_EffectList[i].flags & PROPEFXF_USED) {
		if (enabled)
			s_EffectList[i].flags &= ~PROPEFXF_NOMODEL;
		else
			s_EffectList[i].flags |= PROPEFXF_NOMODEL;
	}
}

int PropEFX_ModelDrawSTATUS(short i)
{
	if (i >= MAX_PROPEFX || i < 0)
		return 0;
	if (!(s_EffectList[i].flags & PROPEFXF_USED))
		return 0;
	if (s_EffectList[i].flags & PROPEFXF_NOMODEL)
		return 0;
	return 1;
}

void PropEFX_AnimateEmitters(void)
{
	int i;
	PropEffect *p;
	jParticle *pool;

	for (i = 0; i < MAX_PROPEFX; i++) {
		p = &s_EffectList[i];
		if ((p->flags & PROPEFXF_USED) && p->emitter && p->storage) {
			pool = g_jParticlePool;
			g_jParticlePool = p->pool;
			jp_HandleEmitter(p->emitter, s_jnumFrames);
			p->pool = g_jParticlePool;
			g_jParticlePool = pool;
		}
	}
}

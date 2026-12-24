#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "anim.h"
#include "effect.h"
#include "graphobj.h"
#include "pmodel.h"
#include "soundfx.h"
#include "spells.h"
#include "trans.h"
#include "ppdrawl.h"
#include "alpha.h"
#include <assert.h>
#include "audioc.h"
#include "bsp_phys.h"
#include "cardctrl.h"
#include "cardutil.h"
#include "collide.h"
#include "collisio.h"
#include "combat.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "deep6.h"
#include "dynlight.h"
#include "efx.h"
#include "efxcache.h"
#include "frate.h"
#include "globals.h"
#include "jhp_part.h"
#include "mpoly.h"
#include "olist.h"
#include "particle.h"
#include "pointlgt.h"
#include "screen.h"
#include "smcoll.h"
#include "soundefx.h"
#include "terrain.h"
#include "trig.h"
#include "vector.h"
#include "wcoll.h"
#include "spelleff.h"














static Model *cylinderModel, *blesscrossModel, *bcircleModel, *collapseModel;
static Model *eyeModel, *vortexModel, *screamModel, *barrelExpModel, *crateExpModel;

#define PI (3.14159)














Alpha *lightbeamGlow[4];














CardTexture *s_vTex;
Anim *s_pAnimA = 0, *s_pAnimB = 0, *s_pAnimC = 0, *s_pAnimD = 0;














float g_fTime_Decrement = 0.0625f;
static float g_fTime_TwistedMaster = 300.0f, g_fTime_MagicShield = 60.0f;
static float g_fTime_CircleOfFire = 30.0f, g_fTime_FlameDrop = 15.0f;
static float g_fTime_GasClouds = 20.0f, g_fTime_SporeCloud = 5.0f;














static vec3_t s_nullvec = {0, 0, 0};
int g_TLSpriteStoreToPostDrawList = 1;
static vec3_t s_origin = {0, 0, 0};














Alpha *eyeGlow, *nukeGlow;
Plasma g_plasma_bitmaps[MAX_PLASMAS];
Pal16 *g_plasma_palettes[MAX_PLASMA_PALETTES];














CardTexture *g_vTex_WaterBubbles = 0;













static Model *fireModel, *burnHoop, *burnColl, *fbirdModel;
static Model *fistModel, *discModel, *sphereModel;
Alpha *fireAlpha, *mmglow, *fbirdFlare, *fistAlpha, *skullAlpha, *discGlow, *sparkFlare;
static Model *skullModel;
static Model *fireBombModel;
extern int a_fadeValue;
extern u8 transVal;
extern int Random(int);
extern void asm_TriChunkMasked(void), asm_TriChunkTL75M(void), asm_TriChunkTL75M_555(void);
extern void asm_TriChunkTL50M(void), asm_TriChunkTL50M_555(void);
extern void asm_TriChunkTL25M(void), asm_TriChunkTL25M_555(void);
extern void asm_TriChunkAlpha(void), asm_TriChunkAlpha_555(void);
extern void asm_TriChunkAlphaFade(void), asm_TriChunkAlphaFade_555(void);
extern void asm_TriChunkTranslucent(void), asm_TriChunkTranslucent_555(void);













extern int InBSPArea(const vec3_t);
int bubbleTl = 0;
BubbleSet g_BubbleSets[MAX_BUBBLESETS];













static int sphereAlphaSize[10] = {256, 512, 768, 1024, 1500, 1025, 768, 512, 256, 64};
float sparkSizes[3] = {512.0f, 768.0f, 1024.0f};













static Model *s_FireStorm_Model = 0;
static Alpha *s_FireStorm_Alpha = 0;
static Model *s_RockStorm_Model = 0, *s_IceStorm_Model = 0, *s_BloodBath_Model = 0, *s_Viper_Model = 0;
Fireball *g_FireStorm = 0, *g_RockStorm = 0, *g_IceStorm = 0, *g_BloodBath = 0;
Fireball *g_DazzleBath = 0, *g_Viper = 0, *g_IceRaven = 0;













int g_NumStormSpells = 0;













Bitmap *g_TMaster = 0;
CardTexture *g_vTex_TMaster = 0;
Bitmap *g_WaterBubbles;













FireWallEmitters s_FireWallEmitters[MAX_EFX];
StormSpell g_StormSpells[MAX_STORMSPELLS];













const float g_VelocityInitArray[EFX_NUMOF] = {
	2048, 4096, 3072, 1024, 2048, 1024, 4096, 4096,
	4096, 4096, 4096, 2048, 4096, 4096, 4096, 1024,
	4096, 4096, 4096, 4096, 2048, 4096, 4096, 4096,
	4096, 4096, 4096, 4096, 0, 4096, 4096, 4096,
	4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
	4096, 4096, 4096, 4096, 1024, 4096, 4096, 4096,
	4096, 4096, 4096, 4096, 1024, 1024, 1024, 1024,
	1024, 1024, 1024, 1024, 1024, 2048, 2048, 2048,
	2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
	2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
	2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
	2048, 2048, 2048, 2048, 2048, 2048, 2048, 2048,
	2048,
};













const float g_MaxDistanceInitArray[EFX_NUMOF] = {
	14336, 14336, 14336, 14336, 14336, 14336, 14336, 14336,
	14336, 14336, 14336, 14336, 14336, 14336, 14336, 14336,
	14336, 14336, 14336, 14336, 14336, 14336, 14336, 14336,
	14336, 14336, 14336, 14336, 14336, 14336, 14336, 14336,
	14336, 14336, 14336, 14336, 14336, 14336, 14336, 14336,
	14336, 14336, 14336, 14336, 14336, 14336, 14336, 14336,
	14336, 14336, 14336, 14336, 14336, 14336, 14336, 14336,
	14336, 14336, 14336, 14336, 14336, 14336, 14336, 14336,
	14336, 14336, 14336, 14336, 14336, 14336, 14336, 14336,
	14336, 14336, 14336, 14336, 14336, 14336, 14336, 14336,
	14336, 14336, 14336, 14336, 14336, 14336, 14336, 14336,
	14336, 14336, 14336, 14336, 14336, 14336, 14336, 14336,
	14336,
};













const u32 g_EFXFlags[EFX_NUMOF] = {
	1, 1, 1, 0, 1, 0, 1, 1,
	1, 1, 1, 1, 0, 1, 1, 0,
	0, 0, 0, 0, 1, 0, 1, 0,
	1, 1, 1, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 1, 0, 0, 0, 0, 1, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 1, 1, 1,
	0, 0, 0, 0, 0, 1, 0, 0,
	0, 1, 1, 0, 0, 1, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0,
	0, 1, 1, 1, 1, 1, 0, 1,
	0,
};













extern int CreateEmitter(int, const vec3_t, const vec3_t, float, u8, int, int, int, Particle *);
static void jp_ApplyRadialDamage(StormSpell *spell);
static void Explosion_SetBase(vec3_t position, int target);
void ExplosionRing_New(int type, const vec3_t center, float speed, float duration);
static void RockStorm_ExpAnim(Effect *effect);
static void RockStorm_ExpDraw(Effect *effect, Camera *camera);
static void IceStorm_ExpAnim(Effect *effect);
static void IceStorm_ExpDraw(Effect *effect, Camera *camera);
static void BloodBath_ExpAnim(Effect *effect);
static void BloodBath_ExpDraw(Effect *effect, Camera *camera);
void MagicShield_Animate(Effect *effect);
void MagicShield_Draw(Effect *effect, Camera *camera);
void TMaster_Animate(Effect *effect);
void TMaster_Draw(Effect *effect, Camera *camera);
void Pixie_Animate(Effect *effect);
void Pixie_Draw(Effect *effect, Camera *camera);
static void ExplodingModel_Draw(Effect *effect, Camera *camera);
static void ExplodingModel_Animate(Effect *effect);
void Blind_Animate(Effect *effect);
void Blind_Draw(Effect *effect, Camera *camera);
void ParticleCloud_Animate(Effect *effect);
void ParticleCloud_Draw(Effect *effect, Camera *camera);
void GasBall_Animate(Effect *effect);
void GasBall_Draw(Effect *effect, Camera *camera);
void Freeze_Animate(Effect *effect);
void Freeze_Draw(Effect *effect, Camera *camera);
void FireDrop_Animate(Effect *effect);
void FireDrop_Draw(Effect *effect, Camera *camera);
void SpellEff_AddDynamicLight(const vec3_t position);





















































void EFX_Throttle(Effect *effect)
{
	effect->distance += (float)g_frameMS * 0.001 * effect->velocity;
}





















































void EFX_Model_Draw(Model *model, Camera *camera, GraphObj *object)
{
	vec3_t view;



















	Camera_TransformVert(camera, object->position, view);




	if (view[2] <= gViewDist * 1024.0)
		Model_Draw(model, camera, object);
}





















































void *EFXModel_Read(const char *file)
{
	char path[128];



















	sprintf(path, "efx/%s", file);
	return Model_Read(path, MODELREAD_NORMAL, 0, gDataSetFlag, gAttachSetFlag, 0.5f);
}





















































void Spell_Track_Base(Effect *effect, float threshold)
{
	vec3_t dir, start, end;



















	assert(effect);
	if (effect->flags & EFXF_NOTRACK)
		return;
	if (threshold == -1.0f)
		threshold = 0.9f;
	if (!effect->object)
		return;
	VectorCopy(effect->object->position, start);
	if (effect->target >= 0 && gMonster[effect->target].active) {
		VectorCopy(gMonster[effect->target].position, end);
		Vec3_SubVec3Copy(end, start, dir);
		Vec3_Normalize(dir);
		if (Vec3_DotProduct(effect->originalDirection, dir) < threshold)
			effect->flags |= EFXF_NOTRACK;
		else
			VectorCopy(dir, effect->direction);
	}
}

void Spell_Track(Effect *effect, float threshold)
{
	vec3_t end, start, dir;

	if (effect->flags & EFXF_NOTRACK)
		return;
	if (threshold == -1.0f)
		threshold = 0.9f;
	VectorCopy(effect->position, start);
	if (effect->target >= 0 && gMonster[effect->target].active) {
		VectorCopy(gMonster[effect->target].position, end);
		end[1] += gMonster[effect->target].height * 0.75;
		Vec3_SubVec3Copy(end, start, dir);
		Vec3_Normalize(dir);
		if (Vec3_DotProduct(effect->originalDirection, dir) < threshold)
			effect->flags |= EFXF_NOTRACK;
		else
			VectorCopy(dir, effect->direction);
	}
}

void CalcFirstPersonView(Effect *effect, Camera *camera)
{
	vec3_t start, end, view;

	VectorCopy(effect->direction, end);
	Vec3_MulScalar(end, effect->distance);
	Vec3_AddVec3(end, effect->position);
	VectorCopy(camera->position, effect->position);
	view[0] = 0;
	view[1] = -350.0f;
	view[2] = 400.0f;
	Camera_UnTransformVert(camera, view, view);
	VectorCopy(view, effect->position);
	VectorCopy(effect->position, start);
	Vec3_SubVec3Copy(end, start, effect->direction);
	effect->distance = VectorMagnitude(effect->direction);
	Vec3_Normalize(effect->direction);
}

void DrawTransAnim(const vec3_t center, Trans *frame, Camera *camera, float scale, float anchorX, float anchorY)
{
	vec3_t screen;
	int h, w;
	float factor;

	if (center[2] > gViewDist * 1024.0 || center[2] < 6.0f)
		return;
	Camera_ProjectVert3(camera, center, screen);
	w = frame->width;
	h = frame->height;
	if (gWorldViewSize) {
		w /= 2;
		h /= 2;
	}
	factor = scale * screen[2];
	if (factor > 3.0) {
		w *= 3;
		h *= 3;
	} else {
		w = (int)(w * factor);
		h = (int)(h * factor);
	}
	if (w && h) {
		screen[0] -= w * anchorX;
		screen[1] -= h * anchorY;
		screen[2] *= 2097152.0;
		Trans_DrawScaledZ(frame, gCanvas, camera->depth,
		    (int)screen[0], (int)screen[1], w, h, 31, (u16)screen[2]);
	}
}

static void UNProjectVert3(Camera *camera, const vec3_t screen, vec3_t world)
{
	world[2] = 1.0f / screen[2];
	world[1] = (screen[1] - camera->center[1]) * -1.0f;
	world[1] /= camera->scale;
	world[1] *= world[2];
	world[0] = screen[0] - camera->center[0];
	world[0] /= camera->scale;
	world[0] *= world[2];
}

void drawSpriteAnim(const vec3_t center, Bitmap *bitmap, Camera *camera, float scale, float anchorX, float anchorY)
{
	vec3_t p, screen;
	int w, h;
	PolyVert quad[4];
	float factor;

	if (!s_vTex || !g_CardFlag)
		return;
	if (center[2] > gViewDist * 1024.0 || center[2] < 6.0f)
		return;
	Camera_ProjectVert3(camera, center, screen);
	w = bitmap->size.width;
	h = bitmap->size.height;
	if (gWorldViewSize) {
		w /= 2;
		h /= 2;
	}
	factor = scale * screen[2];
	if (factor > 3.0) {
		w *= 3;
		h *= 3;
	} else {
		w = (int)(w * factor);
		h = (int)(h * factor);
	}
	if (w && h) {
		p[0] = screen[0] - anchorX * w;
		p[1] = screen[1] - anchorY * h;
		p[2] = screen[2];
		UNProjectVert3(camera, p, quad[0].v);
		p[0] = screen[0] - anchorX * w + w;
		p[1] = screen[1] - anchorY * h;
		p[2] = screen[2];
		UNProjectVert3(camera, p, quad[1].v);
		p[0] = screen[0] - anchorX * w + w;
		p[1] = screen[1] - anchorY * h + h;
		p[2] = screen[2];
		UNProjectVert3(camera, p, quad[2].v);
		p[0] = screen[0] - anchorX * w;
		p[1] = screen[1] - anchorY * h + h;
		p[2] = screen[2];
		UNProjectVert3(camera, p, quad[3].v);
		quad[0].v[3] = 0;
		quad[0].v[4] = 0;
		quad[1].v[3] = bitmap->size.width - 1;
		quad[1].v[4] = 0;
		quad[2].v[3] = bitmap->size.width - 1;
		quad[2].v[4] = bitmap->size.height - 1;
		quad[3].v[3] = 0;
		quad[3].v[4] = bitmap->size.height - 1;
		gCurGraphObj = 0;
		s_TransFlag = 0;
		clipDrawPoly(quad, 4, bitmap, camera, POLYF_MASKED | POLYF_DOUBLESIDED, 31, CLIPF_NEAR | CLIPF_FAR, s_vTex, 0);
		s_TransFlag = 0;
	}
}

int EFX_Line_Collide(Effect *effect)
{
	int hit;
	vec3_t start, end, original;

	if (effect->flags & EFXF_NOCOLLIDE)
		return 0;
	VectorCopy(effect->position, start);
	Vec3_MulScalarCopy(effect->direction, effect->distance, end);
	Vec3_AddVec3(end, start);
	VectorCopy(end, original);
	hit = CameraHit(gTerrain, start, end, 0, 0, 0) != 0;
	if ((g_EFXFlags[effect->type] & EFXKIND_WATER) && IsLiquid(end)) {
		hit |= CameraHitWater(gTerrain, start, end, 0, 0, 0, 0) & COLLIDE_HIT;
		hit = hit != 0;
		if (hit)
			hit |= 0x10000000;
	}
	if (hit) {
		Vec3_SubVec3(end, original);
		effect->distance -= VectorMagnitude(end);
		if (effect->distance < 0)
			effect->distance = 0;
	}
	return hit;
}

int EFX_Move_Collide(Effect *effect)
{
	int target, hit;
	vec3_t start, end, original, temp;

	if (effect->flags & EFXF_NOCOLLIDE)
		return 0;
	VectorCopy(effect->position, start);
	if (InBSPArea(start) == -1)
		InBSPBounds(gTerrain, start);
	if (effect->owner >= 0 && gMonster[effect->owner].active) {
		VectorCopy(gMonster[effect->owner].position, end);
		end[1] += effect->startHeight;
		Vec3_SubVec3(end, start);
		if (VectorMagnitude(end) > effect->maxDistance)
			return 1;
	}
	VectorCopy(effect->position, end);
	Vec3_MulScalarCopy(effect->direction, (float)g_frameMS * 0.001 * effect->velocity, start);
	Vec3_SubVec3Copy(end, start, start);
	VectorCopy(end, original);
	if (!effect->type)
		hit = CameraHitWater(gTerrain, start, end, 0, 0, 0, 0);
	else
		hit = CameraHit(gTerrain, start, end, 0, 0, 0);
	hit &= 4;
	if ((g_EFXFlags[effect->type] & EFXKIND_WATER) && IsLiquid(end)) {
		hit |= CameraHitWater(gTerrain, start, end, 0, 0, 0, 0) & COLLIDE_HIT;
		if (hit) {
			jp_CreateEmitter(JPE_STEAM, end, s_nullvec, FXC_PART_SMOKE, -1, -1, 1.0f, 0);
			VectorCopy(end, temp);
			temp[1] += 32.0f;
			jp_CreateEmitter(JPE_SPLASH, temp, s_nullvec, FXC_PART_WATERDRP, -1, -1, 1.0f, 0);
			Audio__WavePlay_Ex(sfxHandle[SFX_SPLASH], 0, SFXKIND_POINT, -1, temp);
		}
	}
	if (hit) {
		VectorCopy(end, effect->position);
		if (effect->object) {
			Vec3_SubVec3Copy(end, original, temp);
			Vec3_AddVec3(effect->object->position, end);
		}
	}
	target = SM_Model_Collide(effect->object, start, end, effect->owner, effect->target, effect->flags);
	if (target >= 0) {
		effect->target = target;
		hit = 1;
	} else if (target == -2) {
		effect->target = -1;
		hit = 1;
	}
	return hit;
}

static int EFX_Bounce_Collide(Effect *effect, const vec3_t previous)
{
	vec3_t correction, normalStep, before, original, start, end;
	int target, hit;
	float contactDot, approachDot;

	if (effect->flags & EFXF_NOCOLLIDE)
		return 0;
	VectorCopy(effect->position, start);
	if (InBSPArea(start) == -1)
		InBSPBounds(gTerrain, start);
	if (effect->owner >= 0 && gMonster[effect->owner].active) {
		VectorCopy(gMonster[effect->owner].position, end);
		end[1] += effect->startHeight;
		Vec3_SubVec3(end, start);
		if (VectorMagnitude(end) > effect->maxDistance)
			return 1;
	}
	VectorCopy(effect->position, end);
	VectorCopy(previous, start);
	VectorCopy(end, original);
	VectorCopy(end, normalStep);
	g_collRecord = 1;
	hit = CameraHit(gTerrain, start, end, 0, 0, 0) & COLLIDE_HIT;
	g_collRecord = 0;
	if (hit) {
		VectorCopy(end, effect->position);
		if (effect->object) {
			Vec3_SubVec3Copy(end, original, correction);
			Vec3_AddVec3(effect->object->position, end);
		}
		if (fabs(g_collNorm[1]) < 0.03) {
			VectorCopy(normalStep, before);
			contactDot = DotProduct(effect->position, g_collNorm);
			approachDot = DotProduct(before, g_collNorm);
			approachDot = -(approachDot - contactDot);
			VectorScale(g_collNorm, approachDot * 2.0f, normalStep);
			VectorCopy(effect->position, before);
			VectorAdd(effect->position, normalStep, effect->position);
			VectorSubtract(effect->position, before, effect->direction);
			VectorNormalize(effect->direction);
			effect->target = -1;
			effect->rotation[0] = effect->rotation[1] = effect->rotation[2] = 0;
			effect->size = 0;
		}
	}
	target = SM_Model_Collide(effect->object, start, end, effect->owner, effect->target, effect->flags);
	if (target >= 0) {
		effect->target = target;
		hit = 1;
	} else if (target == -2) {
		effect->target = -1;
		hit = 1;
	}
	return hit;
}

void FireBreath_ReCalcEndPoints(StormSpell *spell)
{
	int owner = spell->owner, target = spell->target, attachment = spell->attachment;
	vec3_t offset;
	Model *model;

	if (owner >= 0) {
		if (!gMonster[owner].active)
			owner = -1;
	}
	if (target >= 0) {
		if (!gMonster[target].active)
			target = -1;
	}
	if (owner == -1 && target == -1)
		return;
	if (owner >= 0) {
		if (attachment != -1) {
			model = gMonster[owner].object->model;
			if (attachment < model->nAttachments) {
				if (model->attachments[attachment].nFrames > 0)
					GraphObj_CalcAttachBase(gMonster[owner].object, attachment, spell->center);
				else
					attachment = -1;
			} else
				attachment = -1;
		}
		if (attachment == -1) {
			VectorCopy(gMonster[owner].position, spell->center);
			offset[0] = 0;
			offset[1] = gMonster[owner].height * 0.75;
			offset[2] = 128.0f;
			Vec3_MulMat3(offset, gMonster[owner].matrix);
			Vec3_AddVec3(spell->center, offset);
		}
	}
	if (target >= 0) {
		VectorCopy(gMonster[target].position, spell->damageCenter);
		spell->damageCenter[1] += gMonster[target].height * 0.4;
	} else {
		VectorCopy(gMonster[owner].position, spell->damageCenter);
		offset[0] = 0;
		offset[1] = 0;
		offset[2] = 8192.0f;
		Vec3_MulMat3(offset, gMonster[owner].matrix);
		Vec3_AddVec3(spell->damageCenter, offset);
	}
	VectorSubtract(spell->damageCenter, spell->center, offset);
	VectorNormalize(offset);
	if (fabs(offset[1]) < 0.96875) {
		spell->lateral[0] = offset[2];
		spell->lateral[2] = -offset[0];
	} else {
		spell->lateral[0] = 1.0f;
		spell->lateral[2] = 0;
	}
	spell->lateral[1] = 0;
}

static void FireCloud_ReCalcEndPoints(StormSpell *spell)
{
	int owner = spell->owner, target = spell->target, attachment = spell->attachment;
	GraphObj *object;
	Model *model;
	vec3_t offset;

	if (owner >= 0) {
		if (!gMonster[owner].active)
			owner = -1;
	}
	if (target >= 0) {
		if (!gMonster[target].active)
			target = -1;
	}
	if (owner >= 0) {
		if (attachment != -1) {
			object = gMonster[owner].object;
			model = object->model;
			if (attachment < model->nAttachments) {
				if (model->attachments[attachment].nFrames > 0)
					GraphObj_CalcAttachBase(object, attachment, spell->center);
				else
					attachment = -1;
			} else
				attachment = -1;
		}
		if (attachment == -1) {
			VectorCopy(gMonster[owner].position, spell->center);
			offset[0] = 0;
			offset[1] = gMonster[owner].height * 0.75;
			offset[2] = 128.0f;
			Vec3_MulMat3(offset, gMonster[owner].matrix);
			Vec3_AddVec3(spell->center, offset);
		}
	}
	if (target >= 0) {
		VectorCopy(gMonster[target].position, spell->damageCenter);
		spell->damageCenter[1] += gMonster[target].height * 0.4;
	} else {
		VectorCopy(gMonster[owner].position, spell->damageCenter);
		offset[0] = 0;
		offset[1] = 0;
		offset[2] = 8192.0f;
		Vec3_MulMat3(offset, gMonster[owner].matrix);
		Vec3_AddVec3(spell->damageCenter, offset);
	}
}

void MobileReCalcEndPoints(Effect *effect)
{
	vec3_t step;

	Vec3_MulScalarCopy(effect->direction, effect->distance, step);
	Vec3_AddVec3(effect->position, step);
	if (effect->object)
		Vec3_AddVec3(effect->object->position, step);
	effect->distance = 0;
}

void ReCalcEndPoints(Effect *effect)
{
	vec3_t start, end, step;
	int owner = effect->owner;
	int target = effect->target;
	float dx, dz, length;

	if (effect->flags & EFXF_NOCOLLIDE)
		return;
	if (owner >= 0 && !gMonster[owner].active)
		owner = -1;
	if (target >= 0 && !gMonster[target].active)
		target = -1;
	if (owner >= 0) {
		if (target >= 0) {
			if (gMonster[owner].status == STATUS_DEAD) {
				effect->target = -1;
				effect->timer = 1000;
			}
			if (effect->sourceAttach == -1) {
				VectorCopy(gMonster[owner].position, start);
				VectorCopy(gMonster[target].position, end);
				dx = end[0] - start[0];
				dz = end[2] - start[2];
				length = sqrt(dx * dx + dz * dz);
				dx /= length;
				dz /= length;
				start[1] += effect->startHeight;
				end[1] += gMonster[target].height * 0.75;
				dx *= effect->startDistance;
				dz *= effect->startDistance;
				start[0] += dx;
				start[2] += dz;
				VectorCopy(start, effect->position);
				Vec3_SubVec3Copy(end, start, effect->direction);
				effect->distance = VectorMagnitude(effect->direction);
				Vec3_Normalize(effect->direction);
			}
		} else {
			VectorCopy(gMonster[owner].position, start);
			start[1] += effect->startHeight;
			Vec3_MulScalarCopy(effect->direction, effect->startDistance, step);
			Vec3_AddVec3Copy(start, step, effect->position);
		}
	} else if (target >= 0 && effect->targetAttach == -1) {
		VectorCopy(effect->position, start);
		VectorCopy(gMonster[target].position, end);
		end[1] += gMonster[target].height * 0.75;
		Vec3_SubVec3Copy(end, start, effect->direction);
		Vec3_Normalize(effect->direction);
	}
}

void matrixFromVectors(const vec3_t start, const vec3_t end, mat3_t matrix)
{
	vec3_t forward, cross, horizontal;

	VectorSubtract(end, start, forward);
	VectorNormalize(forward);
	horizontal[0] = forward[2];
	horizontal[1] = 0;
	horizontal[2] = -forward[0];
	CrossProduct(forward, horizontal, cross);
	VectorNormalize(cross);
	VectorCopy(horizontal, matrix[0]);
	VectorCopy(cross, matrix[1]);
	VectorCopy(forward, matrix[2]);
}

void drawSprite(const vec3_t center, Bitmap *bitmap, float width, float height,
	Camera *camera, int mode, int alpha)
{
	PolyVert quad[4];
	PPSpriteData *sprite;

	if (g_TLSpriteStoreToPostDrawList && mode) {
		sprite = D6malloc(sizeof(*sprite));
		sprite->bitmap = bitmap;
		sprite->camera = camera;
		sprite->mode = mode;
		sprite->alpha = alpha;
		sprite->width = width;
		sprite->height = height;
		if (g_CardFlag)
			sprite->texture = s_vTex;
		else
			sprite->texture = 0;
		AddToPPDrawList(sprite, PPDRAW_SPRITE, center, 0);
		return;
	}

	if (center[2] >= 256.0f && center[2] <= gViewDist * 1024.0) {
		quad[0].v[0] = center[0] - width;
		quad[0].v[1] = center[1] + height;
		quad[0].v[2] = center[2];
		quad[1].v[0] = center[0] + width;
		quad[1].v[1] = center[1] + height;
		quad[1].v[2] = center[2];
		quad[2].v[0] = center[0] + width;
		quad[2].v[1] = center[1] - height;
		quad[2].v[2] = center[2];
		quad[3].v[0] = center[0] - width;
		quad[3].v[1] = center[1] - height;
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
		if (!g_CardFlag) {
			switch (mode) {
			case DRAWMODE_MASKED: chunkPtr = asm_TriChunkMasked; break;
			case DRAWMODE_TL75:
				if (!gTLSwitch)
					chunkPtr = asm_TriChunkTL75M;
				else
					chunkPtr = asm_TriChunkTL75M_555;
				break;
			case DRAWMODE_TL50:
				if (!gTLSwitch)
					chunkPtr = asm_TriChunkTL50M;
				else
					chunkPtr = asm_TriChunkTL50M_555;
				break;
			case DRAWMODE_TL25:
				if (!gTLSwitch)
					chunkPtr = asm_TriChunkTL25M;
				else
					chunkPtr = asm_TriChunkTL25M_555;
				break;
			case DRAWMODE_ALPHA:
				if (alpha == 255) {
					if (!gTLSwitch)
						chunkPtr = asm_TriChunkAlpha;
					else
						chunkPtr = asm_TriChunkAlpha_555;
				} else {
					a_fadeValue = 255 - alpha;
					if (!gTLSwitch)
						chunkPtr = asm_TriChunkAlphaFade;
					else
						chunkPtr = asm_TriChunkAlphaFade_555;
				}
				break;
			case DRAWMODE_TRANSLUCENT:
				if (!gTLSwitch)
					chunkPtr = asm_TriChunkTranslucent;
				else
					chunkPtr = asm_TriChunkTranslucent_555;
				break;
			}
			clipDrawPoly(quad, 4, bitmap, camera, 0, 31, CLIPF_NEAR | CLIPF_FAR, 0, 0);
		} else if (s_vTex) {
			switch (mode) {
			case DRAWMODE_MASKED: s_TransFlag = 0; break;
			case DRAWMODE_TL75: s_TransFlag = TL_75; break;
			case DRAWMODE_TL50: s_TransFlag = TL_50; break;
			case DRAWMODE_TL25: s_TransFlag = TL_25; break;
			case DRAWMODE_ALPHA: s_TransFlag = TL_ALPHA; a_fadeValue = alpha; break;
			case DRAWMODE_TRANSLUCENT: s_TransFlag = 0; break;
			}
			clipDrawPoly(quad, 4, bitmap, camera, POLYF_MASKED | POLYF_DOUBLESIDED, 31,
			    CLIPF_NEAR | CLIPF_FAR, s_vTex, 0);
			a_fadeValue = 255;
			s_TransFlag = 0;
		}
	}
}

void drawSpriteRotated(const vec3_t center, Bitmap *bitmap, float size, Camera *camera, int angle)
{
	PolyVert quad[4];
	float rot[4];
	int i, rotationIndex;

	if (center[2] < 256.0f || center[2] > gViewDist * 1024.0)
		return;
	quad[0].v[0] = -size;
	quad[0].v[1] = size;
	quad[0].v[2] = center[2];
	quad[1].v[0] = size;
	quad[1].v[1] = size;
	quad[1].v[2] = center[2];
	quad[2].v[0] = size;
	quad[2].v[1] = -size;
	quad[2].v[2] = center[2];
	quad[3].v[0] = -size;
	quad[3].v[1] = -size;
	quad[3].v[2] = center[2];
	rotationIndex = angle & ANGLE_MASK;
	rot[0] = gCos[rotationIndex];
	rot[2] = gSin[rotationIndex];
	rot[1] = -rot[2];
	rot[3] = rot[0];
	for (i = 0; i < 4; i++) {
		Vec2_MulMat2(quad[i].v, rot);
		quad[i].v[0] += center[0];
		quad[i].v[1] += center[1];
	}
	quad[0].v[3] = 0;
	quad[0].v[4] = 0;
	quad[1].v[3] = bitmap->size.width - 1;
	quad[1].v[4] = 0;
	quad[2].v[3] = bitmap->size.width - 1;
	quad[2].v[4] = bitmap->size.height - 1;
	quad[3].v[3] = 0;
	quad[3].v[4] = bitmap->size.height - 1;
	gCurGraphObj = 0;
	if (!g_CardFlag) {
		chunkPtr = asm_TriChunkMasked;
		clipDrawPoly(quad, 4, bitmap, camera, 0, 31, CLIPF_NEAR | CLIPF_FAR, 0, 0);
	} else if (s_vTex) {
		s_TransFlag = 0;
		clipDrawPoly(quad, 4, bitmap, camera, POLYF_MASKED | POLYF_DOUBLESIDED, 31, CLIPF_NEAR | CLIPF_FAR, s_vTex, 0);
		s_TransFlag = 0;
	}
}

void InitPlasma(void)
{
	int i;

	for (i = 0; i < MAX_PLASMAS; i++) {
		g_plasma_bitmaps[i].active = 0;
		g_plasma_bitmaps[i].bitmap.size.width = PLASMA_SIZE;
		g_plasma_bitmaps[i].bitmap.size.height = PLASMA_SIZE;
		g_plasma_bitmaps[i].bitmap.surface = D6malloc(PLASMA_SIZE * PLASMA_SIZE);
		memset(g_plasma_bitmaps[i].bitmap.surface, 0, PLASMA_SIZE * PLASMA_SIZE);
		g_plasma_bitmaps[i].bitmap.palette = 0;
		g_plasma_bitmaps[i].scale = 0;
		g_plasma_bitmaps[i].hotspots = 10;
		g_plasma_bitmaps[i].type = PLASMA_SMOKE;
		if (g_CardFlag)
			CC_CreateBlankTexture(PLASMA_SIZE, PLASMA_SIZE, &g_plasma_bitmaps[i].texture);
	}
	for (i = 0; i < MAX_PLASMA_PALETTES; i++)
		g_plasma_palettes[i] = 0;
	g_plasma_palettes[PLASMA_SMOKE] = Pal16_Load("efxgfx/smoke.p16");
	g_plasma_palettes[PLASMA_BLOOD] = Pal16_Load("efxgfx/blood.p16");
}

void DeInitPlasma(void)
{
	int i;

	for (i = 0; i < MAX_PLASMAS; i++) {
		if (g_plasma_bitmaps[i].bitmap.surface)
			free(g_plasma_bitmaps[i].bitmap.surface);
		g_plasma_bitmaps[i].active = 0;
		if (g_CardFlag) {
			RELEASE(g_plasma_bitmaps[i].texture.surface);
			RELEASE(g_plasma_bitmaps[i].texture.texture);
			RELEASE(g_plasma_bitmaps[i].texture.material);
		}
	}
	Pal16_Free(g_plasma_palettes[PLASMA_SMOKE]);
	Pal16_Free(g_plasma_palettes[PLASMA_BLOOD]);
}

void AddSmokeHotSpots(Plasma *plasma)
{
	int i, x, y, width = plasma->bitmap.size.width, height = plasma->bitmap.size.height;
	int count = plasma->hotspots;

	if (plasma->bitmap.surface) {
		for (i = 0; i < count; i++) {
			x = rand() % (width / 2);
			y = rand() % (height / 4);
			plasma->bitmap.surface[(y + (height - height / 4)) * width + x + width / 4] = 255;
		}
	}
}

void AddBloodHotSpots(Plasma *plasma)
{
	int i, x, y, width = plasma->bitmap.size.width, height = plasma->bitmap.size.height;
	int count = plasma->hotspots;

	if (plasma->bitmap.surface) {
		for (i = 0; i < count; i++) {
			x = rand() % (width / 2);
			y = rand() % (height / 2);
			plasma->bitmap.surface[(y + (height - height / 2)) * width + x + width / 4] = 255;
		}
	}
}

int CreatePlasmaBitmap(int type, float scale, int hotspots, int life)
{
	int i = 0;

	while (g_plasma_bitmaps[i].active && i < MAX_PLASMAS)
		i++;
	if (i < MAX_PLASMAS) {
		g_plasma_bitmaps[i].active = 1;
		memset(g_plasma_bitmaps[i].bitmap.surface, 0, PLASMA_SIZE * PLASMA_SIZE);
		g_plasma_bitmaps[i].type = type;
		g_plasma_bitmaps[i].scale = scale;
		g_plasma_bitmaps[i].bitmap.palette = g_plasma_palettes[type];
		g_plasma_bitmaps[i].hotspots = hotspots;
		g_plasma_bitmaps[i].life = life;
		switch (g_plasma_bitmaps[i].type) {
		case PLASMA_SMOKE:
			AddSmokeHotSpots(&g_plasma_bitmaps[i]);
			break;
		case PLASMA_BLOOD:
			AddBloodHotSpots(&g_plasma_bitmaps[i]);
			break;
		}
	} else
		i = -1;
	return i;
}

int BiLinearFilter(u8 *pixels, int width, int height)
{
	int x, y, active;

	active = 0;
	for (y = 1; y < height - 1; y++) {
		pixels[(y - 1) * width] = (pixels[y * width + 1] +
		    pixels[(y - 1) * width] + pixels[(y - 1) * width + 1] +
		    pixels[(y + 1) * width] + pixels[(y + 1) * width + 1]) >> 3;
		for (x = 1; x < width - 1; x++) {
			pixels[(y - 1) * width + x] = (pixels[y * width + x - 1] +
			    pixels[y * width + x + 1] + pixels[y * width + x] +
			    pixels[(y - 1) * width + x - 1] + pixels[(y - 1) * width + x + 1] +
			    pixels[(y + 1) * width + x - 1] + pixels[(y + 1) * width + x] +
			    pixels[(y + 1) * width + x + 1]) >> 3;
		}
		pixels[y * width - 1] = (pixels[y * width + width - 1] +
		    pixels[(y - 1) * width + width - 1] + pixels[(y - 1) * width + width] +
		    pixels[(y + 1) * width + width - 1] + pixels[(y + 1) * width + width]) >> 3;
	}
	pixels[(height - 2) * width] = (pixels[(height - 1) * width + 1] +
	    pixels[(height - 2) * width] + pixels[(height - 2) * width + 1]) >> 3;
	for (x = 0; x < width - 1; x++) {
		pixels[(height - 2) * width + x] = (pixels[(height - 2) * width + x] +
		    pixels[(height - 2) * width + x - 1] + pixels[(height - 2) * width + x + 1] +
		    pixels[(height - 1) * width + x - 1] + pixels[(height - 1) * width + x + 1]) >> 3;
	}
	pixels[(height - 1) * width - 1] = (pixels[(height - 1) * width - 1] +
	    pixels[height * width - 2] + pixels[(height - 1) * width - 2]) >> 3;
	for (x = 0; x < width; x++) {
		if (pixels[x]) {
			active = 1;
			break;
		}
	}
	if (active) {
		for (y = height - 8; y >= 0; y--) {
			for (x = 0; x < width; x++)
				pixels[(y + 7) * width + x] = pixels[y * width + x];
		}
		for (y = 0; y <= 7; y++) {
			for (x = 0; x < width; x++)
				pixels[y * width + x] = 0;
		}
		return 1;
	}
	return 0;
}

int Plasma_Filter(u8 *pixels, int width, int height)
{
	int result = BiLinearFilter(pixels, width, height);

	memset(pixels + width * (height - 1), 0, width);
	return result;
}

void Plasma_Animate(Effect *effect)
{
	int i, slot;
	Plasma *plasma;

	slot = effect->slot;
	if (slot < 0) {
		effect->state = EFXSTATE_DONE;
		return;
	}
	plasma = &g_plasma_bitmaps[slot];
	for (i = 0; i < g_EFX_Frame_Count; i++) {
		if (plasma->type == PLASMA_BLOOD)
			AddBloodHotSpots(plasma);
		if (Plasma_Filter(plasma->bitmap.surface, plasma->bitmap.size.width, plasma->bitmap.size.height))
			effect->position[1] += plasma->scale / plasma->bitmap.size.width * 0.35 * 7.0;
	}
	plasma->life -= g_frameMS;
	if (plasma->life < 0) {
		effect->state = EFXSTATE_DONE;
		plasma->active = 0;
	}
	if (g_CardFlag)
		CC_CopyBMP2VTEX(&plasma->bitmap, &plasma->texture, 48);
}

void Plasma_Draw(Effect *effect, Camera *camera)
{
	vec3_t view;
	Plasma *plasma;
	int slot;

	slot = effect->slot;
	if (slot < 0) {
		effect->state = EFXSTATE_DONE;
		return;
	}
	plasma = &g_plasma_bitmaps[slot];
	Camera_TransformVert(camera, effect->position, view);
	if (view[2] >= 768.0f) {
		transVal = 48;
		view[2] -= 256.0f;
		if (g_CardFlag)
			s_vTex = &plasma->texture;
		drawSprite(view, &plasma->bitmap, plasma->bitmap.size.width * plasma->scale / 128.0f,
		    plasma->bitmap.size.height * plasma->scale / 128.0f, camera, DRAWMODE_TRANSLUCENT, 255);
	}
}

void Bubbles_Load(void)
{
	int i;

	for (i = 0; i < MAX_BUBBLESETS; i++)
		g_BubbleSets[i].active = 0;
	g_WaterBubbles = Bitmap_LoadFromBMP("efxgfx/bubble.bmp");
	g_WaterBubbles->palette = Pal16_Load("efxgfx/bubble.p16");
	if (g_CardFlag)
		g_vTex_WaterBubbles = CC_CreateTextureFromBMP(g_WaterBubbles, 0);
}

void Bubbles_Free(void)
{
	int i;

	for (i = 0; i < MAX_BUBBLESETS; i++)
		g_BubbleSets[i].active = 0;
	Bitmap_Free(g_WaterBubbles);
	if (g_CardFlag) {
		RELEASE(g_vTex_WaterBubbles->surface);
		RELEASE(g_vTex_WaterBubbles->texture);
		RELEASE(g_vTex_WaterBubbles->material);
		free(g_vTex_WaterBubbles);
		g_vTex_WaterBubbles = 0;
	}
}

int BubbleSet_Create(const vec3_t origin)
{
	vec3_t pos, end;
	float depth;
	int i = 0;
	int height, region, n;
	double x, y;

	region = InBSPArea(origin);
	if (region == -1)
		region = InBSPBounds(gTerrain, origin);
	while (g_BubbleSets[i].active && i < MAX_BUBBLESETS)
		i++;
	if (i < MAX_BUBBLESETS) {
		g_BubbleSets[i].active = 1;
		for (n = 0; n < MAX_BUBBLES; n++) {
			if (rand() % 10 > 4) {
				VectorCopy(origin, pos);
				pos[0] += rand() % 256 - 128;
				pos[1] += rand() % 512;
				pos[2] += rand() % 256 - 128;
			} else {
				VectorCopy(origin, pos);
				height = rand() % 512;
				pos[0] += (rand() % (512 - height)) / 2 - (512 - height) / 4;
				pos[1] -= height;
				pos[2] += (rand() % (512 - height)) / 2 - (512 - height) / 4;
			}
			if (region != -1) {
				x = pos[0];
				y = pos[1] + 4096.0f;
				end[1] = y;
				end[0] = x;
				end[2] = pos[2];
				CameraHitAir(gTerrain, pos, end, 0, 0, 0, 0.0f);
				if (VectorCompare(pos, end))
					depth = 0;
				else
					depth = end[1] - pos[1];
			} else {
				if (!Terrain_IsWaterTile(gTerrain, pos, &depth))
					depth = 0;
				else
					depth -= pos[1];
			}
			if (depth > 1.0f) {
				VectorCopy(pos, g_BubbleSets[i].positions[n]);
				g_BubbleSets[i].visible[n] = 1;
				g_BubbleSets[i].distance[n] = (int)depth;
				g_BubbleSets[i].size[n] = 24 + ((rand() % 100) * 16 - 800) / 100;
				g_BubbleSets[i].driftX[n] = 8.0f;
				g_BubbleSets[i].driftZ[n] = 8.0f;
			} else {
				g_BubbleSets[i].visible[n] = 0;
			}
		}
		return i;
	}
	return -1;
}

void BubbleSet_Free(int index)
{
	g_BubbleSets[index].active = 0;
}

void Bubbles_Animate(Effect *effect)
{
	int i, empty = 1;
	BubbleSet *set = &g_BubbleSets[effect->slot];

	for (i = 0; i < MAX_BUBBLES; i++) {
		if (set->visible[i]) {
			empty = 0;
			set->positions[i][1] += (int)(g_frameMS * effect->velocity) >> 10;
			set->distance[i] -= (int)(g_frameMS * effect->velocity) >> 10;
			set->positions[i][0] += (int)(set->driftX[i] * g_frameMS) / 1024;
			set->positions[i][2] += (int)(set->driftZ[i] * g_frameMS) / 1024;
			if (rand() % 10 > 7)
				set->driftX[i] = -set->driftX[i];
			if (rand() % 10 > 7)
				set->driftZ[i] = -set->driftZ[i];
			if (set->distance[i] < 0)
				set->visible[i] = 0;
		}
	}
	if (empty) {
		set->active = 0;
		effect->state = EFXSTATE_DONE;
	} else {
		effect->state = EFXSTATE_ACTIVE;
	}
}

void Bubbles_Draw(Effect *effect, Camera *camera)
{
	int i;
	vec3_t point;
	BubbleSet *set = &g_BubbleSets[effect->slot];

	for (i = 0; i < MAX_BUBBLES; i++) {
		if (set->visible[i]) {
			Camera_TransformVert(camera, set->positions[i], point);
			if (g_CardFlag)
				s_vTex = g_vTex_WaterBubbles;
			drawSprite(point, g_WaterBubbles, set->size[i], set->size[i], camera, bubbleTl, 255);
		}
	}
}

void Fireball_Load(void)
{
	fireModel = EFXModel_Read("fireball.mdl");
	Model_AddAnimTex(fireModel, 0, 0, "efxgfx/fireball.ant");
	fireBombModel = EFXModel_Read("firebomb.mdl");
	Model_AddAnimTex(fireBombModel, 0, 0, "efxgfx/firebomb.ant");
	fireBombModel->parts->flags = PARTF_MASKED;
	fireAlpha = Alpha_Load("efxgfx/fireglow.alf");
}

void Fireball_Free(void)
{
	Model_Free(fireModel);
	Model_Free(fireBombModel);
	Alpha_Free(fireAlpha);
}

Fireball *Fireball_Create(int selector)
{
	Fireball *fire = calloc(1, sizeof(*fire));

	if (selector == FIREBALL_NORMAL)
		fire->object = GraphObj_Create(fireModel);
	else if (selector == FIREBALL_BOMB)
		fire->object = GraphObj_Create(fireBombModel);
	fire->type = selector;
	fire->object->ambient = -MAX_SHADE;
	return fire;
}

void Fireball_Destroy(Fireball *fire)
{
	GraphObj_Free(fire->object);
	free(fire);
}

void Fireball_Animate(Fireball *fire)
{
	int i;

	if (fire->type == FIREBALL_NORMAL) {
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			GraphObj_UpdateAnimTextures(fire->object);
			fire->object->frame++;
			if (fire->object->frame > fireModel->sequences[1].last)
				fire->object->frame = fireModel->sequences[1].first;
		}
	} else if (fire->type == FIREBALL_BOMB) {
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			GraphObj_UpdateAnimTextures(fire->object);
			fire->object->frame++;
			if (fire->object->frame >= fireBombModel->parts->nFrames)
				fire->object->frame = 0;
		}
	}
}

void Fireball_Draw(Fireball *fire, Camera *camera)
{
	vec3_t position, glow, back;

	EFX_Model_Draw(fire->object->model, camera, fire->object);
	VectorCopy(fire->object->position, position);
	position[1] += 512.0;
	VectorCopy(fire->object->basis[2], back);
	VectorScale(back, 768.0f, back);
	VectorSubtract(position, back, position);
	position[1] -= 200.0f;
	jp_CreateEmitter(JPE_PUFF, position, s_nullvec, FXC_PART_SMOKE, -1, -1, 1.0f, 0);
	glow[0] = glow[1] = 0;
	if (fire->type == FIREBALL_NORMAL) {
		glow[2] = 0;
		Vec3_MulMat3(glow, fire->object->basis);
		Vec3_AddVec3(glow, fire->object->position);
		Camera_TransformVert(camera, glow, glow);
		Alpha_DrawSprite(fireAlpha, camera, glow, 512.0f, 512.0f);
	} else if (fire->type == FIREBALL_BOMB) {
		glow[2] = 96.0f;
		Vec3_MulMat3(glow, fire->object->basis);
		Vec3_AddVec3(glow, fire->object->position);
		Camera_TransformVert(camera, glow, glow);
		Alpha_DrawSprite(fireAlpha, camera, glow, 768.0f, 768.0f);
	}
}

void Lightning_Load(void)
{
}

void Lightning_Free(void)
{
}

void DrainLife_Load(void)
{
}

void DrainLife_Free(void)
{
}

static void Lightning_Animate(Effect *effect)
{
	vec3_t start, end, direction;
	int target;

	s_pAnimB = FXC_GetItemData(FXC_LIGHTNING);
	ReCalcEndPoints(effect);
	if (EFX_Line_Collide(effect) & 0x10000000) {
		Vec3_MulScalarCopy(effect->direction, effect->distance, end);
		Vec3_AddVec3(end, effect->position);
		if (!effect->endEmitter)
			effect->endEmitter = jp_CreateEmitter(JPE_STEAM, end, s_nullvec, FXC_PART_SMOKE, -1, -1, 1.0f, JPF_ENDLESS);
		else
			jp_UpdateEmitterData(effect->endEmitter, JPU_POSITION, end, s_nullvec);
	} else if (effect->endEmitter) {
		jp_UpdateEmitterData(effect->endEmitter, JPU_STOP, s_nullvec, s_nullvec);
		effect->endEmitter = 0;
	}
	VectorCopy(effect->position, start);
	Vec3_MulScalarCopy(effect->direction, effect->distance, end);
	Vec3_AddVec3(end, start);
	target = SM_Model_Collide(effect->object, start, end, effect->owner, effect->target, effect->flags);
	if (target != -1) {
		Vec3_SubVec3Copy(end, start, effect->direction);
		effect->distance = VectorMagnitude(effect->direction);
		if (effect->distance < 0)
			effect->distance = 0;
		VectorNormalize(effect->direction);
	}
	if (effect->timer > g_frameMS) {
		effect->timer -= g_frameMS;
	} else {
		jp_UpdateEmitterData(effect->emitter, JPU_STOP, end, end);
		jp_UpdateEmitterData(effect->endEmitter, JPU_STOP, end, end);
		effect->emitter = 0;
		effect->endEmitter = 0;
		effect->state = EFXSTATE_DONE;
		effect->spell = -1;
		effect->timer = 0;
		return;
	}
	switch (effect->phase) {
	case 0:
		switch (effect->type) {
		case EFX_LIGHTNING:
			effect->emitter = jp_CreateEmitter(JPE_LIGHTNING, end, s_nullvec, -1, -1, -1, 1.0f, 0);
			VectorCopy(effect->direction, end);
			VectorInverse(end);
			jp_UpdateEmitterData(effect->emitter, JPU_DIRECTION, end, end);
			break;
		}
		effect->phase = 1;
		effect->frame = 0;
	case 1:
		effect->state = EFXSTATE_ACTIVE;
		VectorCopy(effect->direction, direction);
		VectorInverse(direction);
		jp_UpdateEmitterData(effect->emitter, JPU_POSITION | JPU_DIRECTION, end, direction);
		if (target >= 0) {
			VectorCopy(gMonster[target].position, direction);
			direction[1] += gMonster[target].height * 0.75;
		}
		if (target >= 0 && (!gMultiPlayer || gController))
			SpellCollideAccum(effect->spell, effect->owner, target, direction, 0, 2.0f);
		if (++effect->frame >= s_pAnimB->nFrames)
			effect->frame = 0;
	}
}

static void Lightning_DrawSegment(Bitmap *bitmap, const vec3_t start, const vec3_t end, const vec3_t width,
	Camera *camera, int mode, int flipX, int flipY)
{
	PolyVert quad[4];
	int i;

	for (i = 0; i < 3; i++) {
		quad[0].v[i] = start[i];
		quad[1].v[i] = end[i];
		quad[2].v[i] = end[i];
		quad[3].v[i] = start[i];
	}
	if (!flipX) {
		if (!flipY) {
			quad[0].v[3] = 0;
			quad[0].v[4] = 0;
			quad[1].v[3] = 0;
			quad[1].v[4] = bitmap->size.height - 1;
			quad[2].v[3] = bitmap->size.width - 1;
			quad[2].v[4] = bitmap->size.height - 1;
			quad[3].v[3] = bitmap->size.width - 1;
			quad[3].v[4] = 0;
		} else {
			quad[0].v[3] = 0;
			quad[0].v[4] = bitmap->size.height - 1;
			quad[1].v[3] = 0;
			quad[1].v[4] = 0;
			quad[2].v[3] = bitmap->size.width - 1;
			quad[2].v[4] = 0;
			quad[3].v[3] = bitmap->size.width - 1;
			quad[3].v[4] = bitmap->size.height - 1;
		}
	} else if (!flipY) {
		quad[0].v[3] = bitmap->size.width - 1;
		quad[2].v[4] = bitmap->size.height - 1;
		quad[0].v[4] = 0;
		quad[1].v[3] = bitmap->size.width - 1;
		quad[1].v[4] = bitmap->size.height - 1;
		quad[2].v[3] = 0;
		quad[2].v[4] = bitmap->size.height - 1;
		quad[3].v[3] = 0;
		quad[3].v[4] = 0;
	} else {
		quad[0].v[3] = bitmap->size.width - 1;
		quad[0].v[4] = bitmap->size.height - 1;
		quad[1].v[3] = bitmap->size.width - 1;
		quad[1].v[4] = 0;
	}
	Vec3_AddVec3(quad[0].v, width);
	Vec3_AddVec3(quad[1].v, width);
	Vec3_SubVec3(quad[2].v, width);
	Vec3_SubVec3(quad[3].v, width);
	for (i = 0; i < 4; i++)
		Camera_TransformVert(camera, quad[i].v, quad[i].v);
	gCurGraphObj = 0;
	if (!g_CardFlag) {
		switch (mode) {
		case DRAWMODE_TL75:
			if (!gTLSwitch)
				chunkPtr = asm_TriChunkTL75M;
			else
				chunkPtr = asm_TriChunkTL75M_555;
			break;
		case DRAWMODE_TL50:
			if (!gTLSwitch)
				chunkPtr = asm_TriChunkTL50M;
			else
				chunkPtr = asm_TriChunkTL50M_555;
			break;
		case DRAWMODE_TL25:
			if (!gTLSwitch)
				chunkPtr = asm_TriChunkTL25M;
			else
				chunkPtr = asm_TriChunkTL25M_555;
			break;
		case DRAWMODE_ALPHA:
			if (!gTLSwitch)
				chunkPtr = asm_TriChunkAlpha;
			else
				chunkPtr = asm_TriChunkAlpha_555;
			break;
		case DRAWMODE_MASKED:
		default: chunkPtr = asm_TriChunkMasked;
		}
		clipDrawPoly(quad, 4, bitmap, camera, POLYF_DOUBLESIDED, 31, CLIPF_FAR, 0, 0);
	} else {
		switch (mode) {
		case DRAWMODE_TL75: s_TransFlag = TL_75; break;
		case DRAWMODE_TL50: s_TransFlag = TL_50; break;
		case DRAWMODE_TL25: s_TransFlag = TL_25; break;
		case DRAWMODE_ALPHA: s_TransFlag = TL_ALPHA; break;
		case DRAWMODE_MASKED:
		default: s_TransFlag = 0;
		}
		clipDrawPoly(quad, 4, bitmap, camera, POLYF_MASKED | POLYF_DOUBLESIDED, 31, CLIPF_FAR, s_vTex, 0);
		s_TransFlag = 0;
	}
}

static void Lightning_Draw(Effect *effect, Camera *camera)
{
	Effect *work;
	Bitmap *bitmap;
	float dot;
	vec3_t last, temp, step, next, view, width, observer;
	int frame, i, count;
	Anim *beam = 0;
	Anim *flash = 0;

	s_pAnimB = FXC_GetItemData(FXC_LIGHTNING);
	s_pAnimC = FXC_GetItemData(FXC_LIGHTNGLOW);
	if (!gPCCamFlag && effect->owner == gCamMan) {
		work = malloc(sizeof(*work));
		memcpy(work, effect, sizeof(*work));
		CalcFirstPersonView(work, camera);
	} else if (!gPCCamFlag && effect->target == gCamMan) {
		work = malloc(sizeof(*work));
		memcpy(work, effect, sizeof(*work));
	} else
		work = effect;
	Vec3_SubVec3Copy(camera->position, work->position, width);
	dot = Vec3_DotProduct(width, work->direction);
	Vec3_MulScalarCopy(work->direction, dot, temp);
	Vec3_SubVec3(width, temp);
	if (VectorCompare(width, s_origin))
		return;
	Vec3_Normalize(width);
	Vec3_CrossProduct(work->direction, width, temp);
	Vec3_MulScalarCopy(temp, 376.0f, width);
	VectorCopy(work->position, last);
	work->distance -= 256.0f;
	if (effect->distance < 0)
		effect->distance = 0;
	if (!gPCCamFlag && effect->target == gCamMan) {
		VectorCopy(gMonster[effect->target].position, temp);
		temp[1] += gMonster[effect->target].height - 113.0f;
		Vec3_SubVec3(temp, observer);
		if (VectorMagnitude(temp) < 512.0f) {
			work->distance -= 512.0 + gMonster[effect->target].height * 0.25;
			if (effect->distance < 0)
				effect->distance = 0;
		}
	}
	count = (int)(work->distance / 768.0f);
	if (effect->type == EFX_LIGHTNING) {
		beam = s_pAnimB;
		flash = s_pAnimC;
	} else if (effect->type == EFX_DRAINLIFE) {
		beam = FXC_GetItemData(FXC_DRAIN);
		flash = FXC_GetItemData(FXC_DRAINGLOW);
	} else if (effect->type == EFX_GAZE) {
		beam = FXC_GetItemData(FXC_GAZE);
		flash = FXC_GetItemData(FXC_GAZEGLOW);
	}
	if (count > 0) {
		Vec3_MulScalarCopy(work->direction, (work->distance - 128.0f) / count, step);
		Vec3_AddVec3Copy(last, step, next);
		frame = Random(beam->nFrames);
		for (i = 0; i < count; i++) {
			bitmap = &beam->bmps[frame];
			if (g_CardFlag)
				s_vTex = &beam->textures[frame];
			Lightning_DrawSegment(bitmap, last, next, width, camera, DRAWMODE_MASKED, 0, 0);
			if (++frame >= beam->nFrames)
				frame = 0;
			Vec3_AddVec3(last, step);
			Vec3_AddVec3(next, step);
		}
	} else {
		frame = Random(beam->nFrames);
		bitmap = &beam->bmps[frame];
		if (g_CardFlag)
			s_vTex = &beam->textures[frame];
		Vec3_MulScalarCopy(work->direction, work->distance - 128.0f, step);
		Vec3_AddVec3Copy(last, step, next);
		Lightning_DrawSegment(bitmap, last, next, width, camera, DRAWMODE_MASKED, 0, 0);
		Vec3_AddVec3(last, step);
	}
	if (g_CardFlag)
		s_vTex = &flash->textures[effect->frame % flash->nFrames];
	VectorCopy(work->position, temp);
	temp[0] += Random(64) - 32;
	temp[1] += Random(64) - 32;
	temp[2] += Random(64) - 32;
	Camera_TransformVert(camera, temp, view);
	frame = Random(256);
	drawSprite(view, &flash->bmps[effect->frame % flash->nFrames], 384.0f, 384.0f, camera, DRAWMODE_ALPHA, 240);
	VectorCopy(last, temp);
	temp[0] += Random(64) - 32;
	temp[1] += Random(64) - 32;
	temp[2] += Random(64) - 32;
	Camera_TransformVert(camera, temp, view);
	view[2] -= 128.0f;
	frame = Random(256);
	drawSprite(view, &flash->bmps[effect->frame % flash->nFrames], 384.0f, 384.0f, camera, DRAWMODE_ALPHA, 240);
	if (!gPCCamFlag && (effect->owner == gCamMan || effect->target == gCamMan))
		free(work);
}

void MMissile_Load(void)
{
	mmglow = Alpha_Load("efxgfx/mmgo.alf");
}

void MMissile_Free(void)
{
	Alpha_Free(mmglow);
}

void MMissile_Animate(Effect *effect)
{
	int i;

	s_pAnimA = FXC_GetItemData(FXC_MMEX);
	switch (effect->phase) {
	case 0:
		if (!effect->emitter)
			effect->emitter = jp_CreateEmitter(JPE_MMISSILE, effect->position, s_nullvec, FXC_PART_MMA, FXC_PART_MMB,
			    FXC_PART_MMC, 1.0f, 0);
		EFX_Throttle(effect);
		MobileReCalcEndPoints(effect);
		Spell_Track(effect, -1.0f);
		jp_UpdateEmitterData(effect->emitter, JPU_POSITION, effect->position, s_nullvec);
		if (EFX_Move_Collide(effect)) {
			effect->state = EFXSTATE_HIT;
			effect->phase = 1;
			jp_CreateEmitter(JPE_SPARKS, effect->position, s_nullvec, FXC_PART_MMA, FXC_PART_MMB,
			    FXC_PART_MMC, 1.0f, 0);
			jp_UpdateEmitterData(effect->emitter, JPU_STOP, s_nullvec, s_nullvec);
			effect->emitter = 0;
		}
		break;
	case 1:
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			if (++effect->frame >= s_pAnimA->nFrames) {
				effect->frame = 0;
				effect->state = EFXSTATE_DONE;
				break;
			}
		}
	}
}

void MMissile_Draw(Effect *effect, Camera *camera)
{
	vec3_t view;

	s_pAnimA = FXC_GetItemData(FXC_MMEX);
	Camera_TransformVert(camera, effect->position, view);
	if (effect->phase != 1) {
		Alpha_DrawSprite(mmglow, camera, view, 768.0f, 768.0f);
	} else if (s_pAnimA->bmps) {
		if (g_CardFlag)
			s_vTex = &s_pAnimA->textures[effect->frame % s_pAnimA->nFrames];
		view[2] -= 256.0f;
		drawSprite(view, &s_pAnimA->bmps[effect->frame % s_pAnimA->nFrames],
		    1024.0f, 1024.0f, camera, DRAWMODE_ALPHA, 255);
	}
}

void Burn_Load(void)
{
	burnColl = EFXModel_Read("burncoll.mdl");
	burnHoop = EFXModel_Read("burnhoop.mdl");
	Model_AddAnimTex(burnColl, 0, 0, "efxgfx/burn.ant");
	Model_AddAnimTex(burnHoop, 0, 0, "efxgfx/burn.ant");
}

void Burn_Free(void)
{
	Model_Free(burnColl);
	Model_Free(burnHoop);
}

void Burn_Animate(Effect *effect)
{
	int i;
	Model *model;

	switch (effect->phase) {
	case 0:
		EFX_Throttle(effect);
		MobileReCalcEndPoints(effect);
		Spell_Track(effect, -1.0f);
		for (i = 0; i < g_EFX_Frame_Count; i++)
			GraphObj_UpdateAnimTextures(effect->object);
		if (EFX_Move_Collide(effect)) {
			effect->state = EFXSTATE_HIT;
			effect->phase = 1;
			effect->object->model = burnColl;
			model = burnColl;
			model->parts->animations->frame = 0;
			effect->frame = model->parts->animations->anim->nFrames - 1;
			effect->object->position[1] -= 1024.0f;
		}
		break;
	case 1:
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			GraphObj_UpdateAnimTextures(effect->object);
			if (effect->frame <= 0) {
				effect->frame = 0;
				effect->state = EFXSTATE_DONE;
				break;
			}
			effect->frame--;
		}
	}
}

void Burn_Draw(Effect *effect, Camera *camera)
{
	if (effect->phase == 0)
		EFX_Model_Draw(burnHoop, camera, effect->object);
	else if (effect->phase == 1)
		EFX_Model_Draw(burnColl, camera, effect->object);
}

void Firebird_Load(void)
{
	fbirdFlare = Alpha_Load("efxgfx/dragflare.alf");
}

void Firebird_Animate(Effect *effect)
{
}

void Firebird_Draw(Effect *effect, Camera *camera)
{
}

void Firebird_Free(void)
{
	Alpha_Free(fbirdFlare);
}

void LightBeam_Load(void)
{
	lightbeamGlow[0] = Alpha_Load("efxgfx/lightglow1.alf");
	lightbeamGlow[1] = Alpha_Load("efxgfx/lightglow2.alf");
	lightbeamGlow[2] = Alpha_Load("efxgfx/lightglow3.alf");
	lightbeamGlow[3] = Alpha_Load("efxgfx/lightglow4.alf");
}

void LightBeam_Free(void)
{
	Alpha_Free(lightbeamGlow[0]);
	Alpha_Free(lightbeamGlow[1]);
	Alpha_Free(lightbeamGlow[2]);
	Alpha_Free(lightbeamGlow[3]);
}

void LightBeam_Animate(Effect *effect)
{
	vec3_t start, end, original;

	s_pAnimC = FXC_GetItemData(FXC_LIGHTBEAM);
	effect->distance = 28672.0f;
	EFX_Line_Collide(effect);
	VectorCopy(effect->position, start);
	Vec3_MulScalarCopy(effect->direction, effect->distance, end);
	Vec3_AddVec3(end, start);
	VectorCopy(end, original);
	SM_Model_Collide(effect->object, start, end, effect->owner, effect->target, effect->flags);
	if (smcoll_bHit) {
		Vec3_SubVec3(original, end);
		effect->distance -= VectorMagnitude(original) - 512.0f;
		if (effect->distance < 0)
			effect->distance = 0;
	}
	switch (effect->phase) {
	case 0:
		effect->phase = 1;
		effect->frame = 0;
	case 1:
		effect->state = EFXSTATE_ACTIVE;
		if (++effect->frame >= s_pAnimC->nFrames)
			effect->frame = 0;
	}
}

void LightBeam_Draw(Effect *effect, Camera *camera)
{
	vec3_t last, view, basis[2], step, next;
	float dot;
	int n, i, frame;
	Bitmap *bitmap;

	s_pAnimC = FXC_GetItemData(FXC_LIGHTBEAM);
	Vec3_SubVec3Copy(camera->position, effect->position, basis[0]);
	dot = Vec3_DotProduct(basis[0], effect->direction);
	Vec3_MulScalarCopy(effect->direction, dot, basis[1]);
	Vec3_SubVec3(basis[0], basis[1]);
	if (VectorCompare(basis[0], s_origin))
		return;
	Vec3_Normalize(basis[0]);
	Vec3_CrossProduct(effect->direction, basis[0], basis[1]);
	Vec3_MulScalarCopy(basis[1], 16.0f, basis[0]);
	VectorCopy(effect->position, last);
	n = (int)effect->distance;
	n -= 1536.0;
	n /= 128;
	if (n > 0) {
		Vec3_MulScalarCopy(effect->direction, (effect->distance - 128.0f) / n, step);
		Vec3_AddVec3Copy(last, step, next);
		frame = Random(s_pAnimC->nFrames);
		for (i = 0; i < n; i++) {
			bitmap = s_pAnimC->bmps + frame;
			if (g_CardFlag)
				s_vTex = &s_pAnimC->textures[frame];
			Lightning_DrawSegment(bitmap, last, next, basis[0], camera, DRAWMODE_TL25, 0, 0);
			if (++frame >= s_pAnimC->nFrames)
				frame = 0;
			Vec3_AddVec3(last, step);
			Vec3_AddVec3(next, step);
		}
	} else {
		frame = Random(s_pAnimC->nFrames);
		bitmap = s_pAnimC->bmps + frame;
		if (g_CardFlag)
			s_vTex = &s_pAnimC->textures[frame];
		Vec3_MulScalarCopy(effect->direction, effect->distance - 128.0f, step);
		Vec3_AddVec3Copy(last, step, next);
		Lightning_DrawSegment(bitmap, last, next, basis[0], camera, DRAWMODE_TL25, 0, 0);
		Vec3_AddVec3(last, step);
	}
	VectorCopy(effect->position, basis[1]);
	Camera_TransformVert(camera, basis[1], view);
	view[2] -= 32.0f;
	Alpha_DrawSprite(lightbeamGlow[rand() % 4], camera, view, 256.0f, 256.0f);
	VectorCopy(last, basis[1]);
	Camera_TransformVert(camera, basis[1], view);
	view[2] -= 32.0f;
	Alpha_DrawSprite(lightbeamGlow[rand() % 4], camera, view, 256.0f, 256.0f);
}

void Zap_Load(void)
{
}

void Zap_Free(void)
{
}

static void Zap_Animate(Effect *effect)
{
	vec3_t position, original, end, start;
	int target;

	ReCalcEndPoints(effect);
	if (EFX_Line_Collide(effect) & 0x10000000) {
		Vec3_MulScalarCopy(effect->direction, effect->distance, end);
		Vec3_AddVec3(end, effect->position);
		if (!effect->endEmitter)
			effect->endEmitter = jp_CreateEmitter(JPE_STEAM, end, s_nullvec, FXC_PART_SMOKE, -1, -1, 1.0f, JPF_ENDLESS);
		else
			jp_UpdateEmitterData(effect->endEmitter, JPU_POSITION, end, s_nullvec);
	} else if (effect->endEmitter) {
		jp_UpdateEmitterData(effect->endEmitter, JPU_STOP, s_nullvec, s_nullvec);
		effect->endEmitter = 0;
	}
	VectorCopy(effect->position, start);
	Vec3_MulScalarCopy(effect->direction, effect->distance, end);
	Vec3_AddVec3(end, start);
	VectorCopy(end, original);
	target = SM_Model_Collide(effect->object, start, end, effect->owner, effect->target, effect->flags);
	if (target != -1) {
		Vec3_SubVec3(original, end);
		effect->distance -= VectorMagnitude(original) - 512.0f;
		if (effect->distance < 0)
			effect->distance = 0;
	}
	if (effect->timer <= g_frameMS) {
		jp_UpdateEmitterData(effect->endEmitter, JPU_STOP, s_nullvec, s_nullvec);
		effect->endEmitter = 0;
		effect->state = EFXSTATE_DONE;
		effect->spell = -1;
		effect->timer = 0;
		return;
	}
	effect->timer -= g_frameMS;
	switch (effect->phase) {
	case 0:
		effect->phase = 1;
		effect->frame = 0;
	case 1:
		effect->state = EFXSTATE_ACTIVE;
		if (target >= 0) {
			VectorCopy(gMonster[target].position, position);
			position[1] += gMonster[target].height * 0.75;
		}
		if (target >= 0 && (!gMultiPlayer || gController))
			SpellCollideAccum(effect->spell, effect->owner, target, position, 0, 2.0f);
		s_pAnimA = FXC_GetItemData(FXC_ZAP);
		if (++effect->frame >= s_pAnimA->nFrames)
			effect->frame = 0;
	}
}

static void Zap_Draw(Effect *effect, Camera *camera)
{
	Effect *work;
	float dot;
	int i, count, frame;
	vec3_t temp, observer, width, step, next, view, last;
	Bitmap *bitmap, *bmp;

	s_pAnimA = FXC_GetItemData(FXC_ZAP);
	s_pAnimB = FXC_GetItemData(FXC_ZAPGLOW);
	if (!gPCCamFlag && effect->owner == gCamMan) {
		work = malloc(sizeof(*work));
		memcpy(work, effect, sizeof(*work));
		CalcFirstPersonView(work, camera);
	} else if (!gPCCamFlag && effect->target == gCamMan) {
		work = malloc(sizeof(*work));
		memcpy(work, effect, sizeof(*work));
	} else
		work = effect;
	Vec3_SubVec3Copy(camera->position, work->position, width);
	dot = Vec3_DotProduct(width, work->direction);
	Vec3_MulScalarCopy(work->direction, dot, temp);
	Vec3_SubVec3(width, temp);
	if (VectorCompare(width, s_origin))
		return;
	Vec3_Normalize(width);
	Vec3_CrossProduct(work->direction, width, temp);
	Vec3_MulScalarCopy(temp, 128.0f, width);
	VectorCopy(work->position, last);
	work->distance -= 256.0f;
	if (effect->distance < 0)
		effect->distance = 0;
	if (!gPCCamFlag && effect->target == gCamMan) {
		VectorCopy(gMonster[effect->target].position, temp);
		temp[1] += gMonster[effect->target].height - 113.0f;
		Vec3_SubVec3(temp, observer);
		if (VectorMagnitude(temp) < 512.0f) {
			work->distance -= 512.0 + gMonster[effect->target].height * 0.25;
			if (effect->distance < 0)
				effect->distance = 0;
		}
	} else
		work->distance -= 512.0f;
	count = (int)(work->distance / 256.0f);
	if (count > 0) {
		Vec3_MulScalarCopy(work->direction, (work->distance - 128.0f) / count, step);
		Vec3_AddVec3Copy(last, step, next);
		frame = Random(s_pAnimA->nFrames);
		for (i = 0; i < count; i++) {
			bmp = &s_pAnimA->bmps[frame];
			if (g_CardFlag)
				s_vTex = &s_pAnimA->textures[frame];
			Lightning_DrawSegment(bmp, last, next, width, camera, DRAWMODE_ALPHA, 0, 0);
			if (++frame >= s_pAnimA->nFrames)
				frame = 0;
			Vec3_AddVec3(last, step);
			Vec3_AddVec3(next, step);
		}
	} else {
		frame = Random(s_pAnimA->nFrames);
		bitmap = &s_pAnimA->bmps[frame];
		if (g_CardFlag)
			s_vTex = &s_pAnimA->textures[frame];
		Vec3_MulScalarCopy(work->direction, work->distance - 128.0f, step);
		Vec3_AddVec3Copy(last, step, next);
		Lightning_DrawSegment(bitmap, last, next, width, camera, DRAWMODE_ALPHA, 0, 0);
		Vec3_AddVec3(last, step);
	}
	if (g_CardFlag)
		s_vTex = &s_pAnimB->textures[effect->frame % s_pAnimB->nFrames];
	VectorCopy(work->position, temp);
	temp[0] += Random(64) - 32;
	temp[1] += Random(64) - 32;
	temp[2] += Random(64) - 32;
	Camera_TransformVert(camera, temp, view);
	Random(256);
	drawSprite(view, &s_pAnimB->bmps[effect->frame % s_pAnimB->nFrames], 256.0f, 256.0f, camera, DRAWMODE_ALPHA, 240);
	VectorCopy(last, temp);
	temp[0] += Random(64) - 32;
	temp[1] += Random(64) - 32;
	temp[2] += Random(64) - 32;
	Camera_TransformVert(camera, temp, view);
	view[2] -= 128.0f;
	Random(256);
	drawSprite(view, &s_pAnimB->bmps[effect->frame % s_pAnimB->nFrames], 256.0f, 256.0f, camera, DRAWMODE_ALPHA, 240);
	if (!gPCCamFlag && (work->owner == gCamMan || work->target == gCamMan))
		free(work);
}

void Fist_Load(void)
{
	fistAlpha = Alpha_Load("efxgfx/fistFlare.alf");
	fistModel = EFXModel_Read("flyingfist.mdl");
}

void Fist_Free(void)
{
	Model_Free(fistModel);
	Alpha_Free(fistAlpha);
}

static void Fist_Animate(Effect *effect)
{
	int i;

	switch (effect->phase) {
	case 0:
		EFX_Throttle(effect);
		MobileReCalcEndPoints(effect);
		Spell_Track(effect, -1.0f);
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			effect->object->frame++;
			if (effect->object->frame > fistModel->sequences[0].last)
				effect->object->frame = fistModel->sequences[0].first;
			effect->size -= 64.0f;
			if (effect->size < 512.0f)
				effect->size = 512.0f;
		}
		if (EFX_Move_Collide(effect)) {
			effect->phase = 1;
			effect->state = EFXSTATE_HIT;
		}
		break;
	case 1:
		s_pAnimD = FXC_GetItemData(FXC_YELLOWEXP);
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			if (++effect->frame >= s_pAnimD->nFrames) {
				effect->state = EFXSTATE_DONE;
				effect->frame = 0;
				break;
			}
		}
	}
}

static void Fist_Draw(Effect *effect, Camera *camera)
{
	vec3_t position, joint;
	float size;
	const mat3_t *matrix;
	PartFrame *frame;

	Camera_TransformVert(camera, effect->position, position);
	if (effect->phase != 1) {
		if (!effect->phase)
			EFX_Model_Draw(fistModel, camera, effect->object);
		matrix = effect->object->basis;
		frame = &fistModel->parts->frames[effect->object->frame];
		Vec3_MulMat3Copy(frame->translation, matrix, joint);
		Vec3_AddVec3(joint, effect->object->position);
		Camera_TransformVert(camera, joint, joint);
		if (effect->phase == 1)
			joint[2] -= 256.0f;
		size = effect->size * effect->scale;
		Alpha_DrawSprite(fistAlpha, camera, joint, size, size);
	} else {
		s_pAnimD = FXC_GetItemData(FXC_YELLOWEXP);
		if (g_CardFlag)
			s_vTex = &s_pAnimD->textures[effect->frame % s_pAnimD->nFrames];
		position[2] -= 256.0;
		drawSprite(position, &s_pAnimD->bmps[effect->frame % s_pAnimD->nFrames],
		    1024.0f, 1024.0f, camera, DRAWMODE_ALPHA, 255);
	}
}

void Skull_Load(void)
{
	skullModel = EFXModel_Read("skullfx.mdl");
	skullAlpha = Alpha_Load("efxgfx/skullglow.alf");
}

void Skull_Free(void)
{
	Model_Free(skullModel);
	Alpha_Free(skullAlpha);
}

static void Skull_Animate(Effect *effect)
{
	switch (effect->phase) {
	case 0:
		EFX_Throttle(effect);
		if (!effect->emitter)
			effect->emitter = jp_CreateEmitter(JPE_SKULLTRAIL, effect->position, s_nullvec, FXC_PART_BPULSE,
			    FXC_PART_BSTAR, -1, 1.0f, 0);
		MobileReCalcEndPoints(effect);
		Spell_Track(effect, -1.0f);
		jp_UpdateEmitterData(effect->emitter, JPU_POSITION, effect->position, s_nullvec);
		effect->object->frame++;
		if (effect->object->frame > skullModel->sequences[0].last)
			effect->object->frame = skullModel->sequences[0].first;
		if (EFX_Move_Collide(effect)) {
			jp_UpdateEmitterData(effect->emitter, JPU_STOP, s_nullvec, s_nullvec);
			jp_CreateEmitter(JPE_SKULLHIT, effect->position, s_nullvec, FXC_PART_BSTAR, -1, -1, 1.0f, 0);
			effect->emitter = 0;
			effect->state = EFXSTATE_HIT;
			effect->phase = 1;
			effect->slot = 0;
		}
		effect->scale = 1;
		break;
	case 1:
		if (!effect->slot) {
			effect->scale += 0.3;
			if (effect->scale > 3.0f)
				effect->slot = 1;
		} else {
			effect->scale -= 0.3;
			if (effect->scale < 0.1) {
				effect->scale = 0.1f;
				effect->state = EFXSTATE_DONE;
			}
		}
	}
}

static void Skull_Draw(Effect *effect, Camera *camera)
{
	vec3_t joint;
	float size;
	const mat3_t *matrix;
	PartFrame *frame;

	if (effect->phase == 0)
		EFX_Model_Draw(skullModel, camera, effect->object);
	matrix = effect->object->basis;
	frame = &skullModel->parts->frames[effect->object->frame];
	Vec3_MulMat3Copy(frame->translation, matrix, joint);
	Vec3_AddVec3(joint, effect->object->position);
	Camera_TransformVert(camera, joint, joint);
	if (effect->phase == 1)
		joint[2] -= 256.0f;
	size = effect->scale * 768.0f;
	Alpha_DrawSprite(skullAlpha, camera, joint, size, size);
}

void CSphere_Load(void)
{
	discGlow = Alpha_Load("efxgfx/discflare.alf");
	discModel = EFXModel_Read("c-disc.mdl");
	sphereModel = EFXModel_Read("c-sphere.mdl");
	Model_AddAnimTex(sphereModel, 0, 0, "efxgfx/comet.ant");
}

void CSphere_Free(void)
{
	Model_Free(discModel);
	Model_Free(sphereModel);
	Alpha_Free(discGlow);
}

static void CSphere_Animate(Effect *effect)
{
	int i;

	switch (effect->phase) {
	case 0:
		EFX_Throttle(effect);
		MobileReCalcEndPoints(effect);
		Spell_Track(effect, -1.0f);
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			effect->object->frame++;
			if (effect->object->frame > discModel->sequences[0].last)
				effect->object->frame = discModel->sequences[0].first;
			GraphObj_UpdateAnimTextures(effect->object);
			effect->scale += 0.05;
			if (effect->scale > 1.0f)
				effect->scale = 1.0f;
			effect->size = effect->scale * 768.0f;
		}
		if (EFX_Move_Collide(effect)) {
			effect->object->model = sphereModel;
			effect->object->frame = sphereModel->sequences[0].first;
			effect->phase = 1;
			effect->state = EFXSTATE_HIT;
		}
		break;
	case 1:
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			GraphObj_UpdateAnimTextures(effect->object);
			effect->object->frame++;
			effect->scale += 0.05;
			if (effect->scale > 1.0f)
				effect->scale = 1.0f;
			if (effect->object->frame > sphereModel->sequences[0].last) {
				effect->phase = 2;
				break;
			}
		}
		break;
	case 2:
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			GraphObj_UpdateAnimTextures(effect->object);
			effect->object->frame += 2;
			effect->scale -= 0.05;
			if (effect->scale <= 0.1) {
				effect->state = EFXSTATE_DONE;
				break;
			}
			if (effect->object->frame > sphereModel->sequences[1].last)
				effect->object->frame = sphereModel->sequences[1].first;
		}
	}
}

static void CSphere_Draw(Effect *effect, Camera *camera)
{
	mat3_t saved;
	vec3_t position;

	Camera_TransformVert(camera, effect->object->position, position);
	if (effect->phase == 0) {
		Mat3_Copy(saved, effect->object->basis);
		Mat3_Scale(effect->object->basis, effect->scale);
		EFX_Model_Draw(discModel, camera, effect->object);
		Mat3_Copy(effect->object->basis, saved);
		Alpha_DrawSprite(discGlow, camera, position, effect->size, effect->size);
	} else {
		Mat3_Copy(saved, effect->object->basis);
		Mat3_Scale(effect->object->basis, effect->scale);
		EFX_Model_Draw(sphereModel, camera, effect->object);
		Mat3_Copy(effect->object->basis, saved);
		if (effect->object->frame >= 10)
			return;
		effect->size = sphereAlphaSize[effect->object->frame];
		Alpha_DrawSprite(discGlow, camera, position, effect->size, effect->size);
	}
}

void Sparkball_Load(void)
{
	sparkFlare = Alpha_Load("efxgfx/sparkflare.alf");
}

void Sparkball_Free(void)
{
	Alpha_Free(sparkFlare);
}

void Sparkball_Animate(Effect *effect)
{
	int i;

	switch (effect->phase) {
	case 0:
		effect->size = sparkSizes[Random(3)];
		effect->frame = Random(4);
		EFX_Throttle(effect);
		MobileReCalcEndPoints(effect);
		Spell_Track(effect, -1.0f);
		if (EFX_Move_Collide(effect)) {
			effect->phase = 1;
			effect->frame = 0;
			effect->state = EFXSTATE_HIT;
			effect->slot = 0;
			CreateEmitter(EMITTER_SPARKSEXPLOSION, effect->position, effect->position, 0, EMITF_BOUNCE, -1, -1, -1, 0);
		}
		effect->scale = 1;
		break;
	case 1:
		s_pAnimC = FXC_GetItemData(FXC_SPARKEX);
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			if (++effect->frame >= s_pAnimC->nFrames) {
				effect->state = EFXSTATE_DONE;
				effect->frame = 0;
				break;
			}
		}
	}
}

void Sparkball_Draw(Effect *effect, Camera *camera)
{
	vec3_t point;

	s_pAnimC = FXC_GetItemData(FXC_SPARKBALL);
	Vec3_MulScalarCopy(effect->direction, effect->distance, point);
	Vec3_AddVec3(point, effect->position);
	Camera_TransformVert(camera, point, point);
	if (effect->phase != 1) {
		if (g_CardFlag)
			s_vTex = &s_pAnimC->textures[effect->frame % s_pAnimC->nFrames];
		drawSpriteRotated(point, &s_pAnimC->bmps[effect->frame % s_pAnimC->nFrames],
		    effect->scale * 256.0f, camera, Random(1024));
		point[2] -= 8.0f;
		Alpha_DrawSprite(sparkFlare, camera, point,
		    effect->size * effect->scale, effect->size * effect->scale);
	} else {
		s_pAnimC = FXC_GetItemData(FXC_SPARKEX);
		if (g_CardFlag)
			s_vTex = &s_pAnimC->textures[effect->frame % s_pAnimC->nFrames];
		point[2] -= 256.0f;
		drawSprite(point, &s_pAnimC->bmps[effect->frame % s_pAnimC->nFrames], 512.0f, 512.0f,
		    camera, DRAWMODE_ALPHA, 255);
	}
}

void Spikeball_Load(void)
{
}

void Spikeball_Free(void)
{
}

void Spikeball_Animate(Effect *effect)
{
	int i;

	s_pAnimD = FXC_GetItemData(FXC_GREENEXP);
	switch (effect->phase) {
	case 0:
		EFX_Throttle(effect);
		MobileReCalcEndPoints(effect);
		Spell_Track(effect, -1.0f);
		s_pAnimB = FXC_GetItemData(FXC_SPIKEBALL);
		for (i = 0; i < g_EFX_Frame_Count; i++)
			if (++effect->frame >= s_pAnimB->nFrames)
				effect->frame = 5;
		if (EFX_Move_Collide(effect)) {
			effect->phase = 1;
			effect->state = EFXSTATE_HIT;
			effect->frame = 0;
		}
		break;
	case 1:
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			effect->frame++;
			effect->size = 128.0f;
			if (effect->frame >= s_pAnimD->nFrames) {
				effect->frame = 0;
				effect->state = EFXSTATE_DONE;
				break;
			}
		}
	}
}

void Spikeball_Draw(Effect *effect, Camera *camera)
{
	vec3_t point;

	s_pAnimD = FXC_GetItemData(FXC_GREENEXP);
	Vec3_MulScalarCopy(effect->direction, effect->distance, point);
	Vec3_AddVec3(point, effect->position);
	Camera_TransformVert(camera, point, point);
	if (effect->phase == 0) {
		s_pAnimB = FXC_GetItemData(FXC_SPIKEBALL);
		if (s_pAnimB->bmps) {
			if (g_CardFlag)
				s_vTex = &s_pAnimB->textures[effect->frame % s_pAnimB->nFrames];
			if (g_CardFlag && s_vTex->format == CARDTEX_COMPRESSED)
				drawSpriteAnim(point, &s_pAnimB->bmps[effect->frame % s_pAnimB->nFrames], camera, 1024.0f, 0.5f, 0.5f);
			else {
				drawSprite(point, &s_pAnimB->bmps[effect->frame % s_pAnimB->nFrames], 256.0f, 256.0f, camera,
				    DRAWMODE_MASKED, 255);
			}
		} else
			DrawTransAnim(point, &s_pAnimB->spans[effect->frame % s_pAnimB->nFrames], camera, 1024.0f, 0.5f, 0.5f);
		point[2] += 8.0f;
		Alpha_DrawSprite(fbirdFlare, camera, point, effect->size, effect->size);
	} else if (effect->phase == 1) {
		if (s_pAnimD->bmps) {
			if (g_CardFlag)
				s_vTex = &s_pAnimD->textures[effect->frame % s_pAnimD->nFrames];
			if (g_CardFlag && s_vTex->format == CARDTEX_COMPRESSED)
				drawSpriteAnim(point, &s_pAnimD->bmps[effect->frame % s_pAnimD->nFrames], camera, 4096.0f, 0.5f, 0.5f);
			else {
				point[2] -= 256.0;
				drawSprite(point, &s_pAnimD->bmps[effect->frame % s_pAnimD->nFrames], 1024.0f, 1024.0f,
				    camera, DRAWMODE_ALPHA, 255);
			}
		} else
			DrawTransAnim(point, &s_pAnimD->spans[effect->frame % s_pAnimD->nFrames], camera, 4096.0f, 0.5f, 0.5f);
	}
}

static void FL_Explosion_Animate(Effect *effect)
{
	int i;

	s_pAnimD = FXC_GetItemData(FXC_GREENEXP);
	for (i = 0; i < g_EFX_Frame_Count; i++) {
		if (++effect->frame >= s_pAnimD->nFrames) {
			effect->frame = 0;
			effect->state = EFXSTATE_DONE;
			break;
		}
	}
}

static void FL_Explosion_Draw(Effect *effect, Camera *camera)
{
	vec3_t point;

	s_pAnimD = FXC_GetItemData(FXC_GREENEXP);
	s_pAnimA = FXC_GetItemData(FXC_POOF);
	VectorCopy(effect->position, point);
	Camera_TransformVert(camera, point, point);
	if (s_pAnimD->bmps) {
		if (g_CardFlag)
			s_vTex = &s_pAnimA->textures[effect->frame % s_pAnimA->nFrames];
		if (g_CardFlag && s_vTex->format == CARDTEX_COMPRESSED)
			drawSpriteAnim(point, &s_pAnimA->bmps[effect->frame % s_pAnimA->nFrames],
			    camera, 4096.0f, 0.5f, 0.5f);
		else
			drawSprite(point, &s_pAnimA->bmps[effect->frame % s_pAnimA->nFrames],
			    1024.0f, 1024.0f, camera, DRAWMODE_MASKED, 255);
	} else {
		DrawTransAnim(point, &s_pAnimA->spans[effect->frame % s_pAnimA->nFrames],
		    camera, 4096.0f, 0.5f, 0.5f);
	}
}

static void FB_Explosion_Animate(Effect *effect)
{
	int i;

	s_pAnimA = FXC_GetItemData(FXC_EXPLOSION);
	for (i = 0; i < g_EFX_Frame_Count; i++) {
		if (++effect->frame >= s_pAnimA->nFrames) {
			effect->frame = 0;
			effect->state = EFXSTATE_DONE;
		}
	}
}

static void FB_Explosion_Draw(Effect *effect, Camera *camera)
{
	vec3_t point;

	s_pAnimA = FXC_GetItemData(FXC_EXPLOSION);
	VectorCopy(effect->position, point);
	point[1] += 256.0;
	Camera_TransformVert(camera, point, point);
	if (s_pAnimA->bmps) {
		if (g_CardFlag)
			s_vTex = &s_pAnimA->textures[effect->frame % s_pAnimA->nFrames];
		if (g_CardFlag && s_vTex->format == CARDTEX_COMPRESSED)
			drawSpriteAnim(point, &s_pAnimA->bmps[effect->frame % s_pAnimA->nFrames],
			    camera, 4096.0f, 0.5f, 0.5f);
		else
			drawSprite(point, &s_pAnimA->bmps[effect->frame % s_pAnimA->nFrames],
			    1024.0f, 1024.0f, camera, DRAWMODE_ALPHA, 255);
	} else {
		DrawTransAnim(point, &s_pAnimA->spans[effect->frame % s_pAnimA->nFrames],
		    camera, 4096.0f, 0.5f, 0.5f);
	}
}

void Star_Explosion_Load(void)
{
}

void Star_Explosion_Free(void)
{
}

static void Star_Explosion_Animate(Effect *effect)
{
	int i;

	s_pAnimA = FXC_GetItemData(FXC_EXPLOSION);
	for (i = 0; i < g_EFX_Frame_Count; i++) {
		if (++effect->frame >= s_pAnimA->nFrames) {
			effect->frame = 0;
			effect->state = EFXSTATE_DONE;
		}
	}
}

static void Star_Explosion_Draw(Effect *effect, Camera *camera)
{
	vec3_t point;

	s_pAnimA = FXC_GetItemData(FXC_EXPLOSION);
	VectorCopy(effect->position, point);
	point[1] += 256.0;
	Camera_TransformVert(camera, point, point);
	if (s_pAnimA->bmps) {
		if (g_CardFlag)
			s_vTex = &s_pAnimA->textures[effect->frame % s_pAnimA->nFrames];
		if (g_CardFlag && s_vTex->format == CARDTEX_COMPRESSED)
			drawSpriteAnim(point, &s_pAnimA->bmps[effect->frame % s_pAnimA->nFrames],
			    camera, 4096.0f, 0.5f, 0.5f);
		else
			drawSprite(point, &s_pAnimA->bmps[effect->frame % s_pAnimA->nFrames],
			    1024.0f, 1024.0f, camera, DRAWMODE_ALPHA, 255);
	} else {
		DrawTransAnim(point, &s_pAnimA->spans[effect->frame % s_pAnimA->nFrames],
		    camera, 4096.0f, 0.5f, 0.5f);
	}
}

static void ER_Explosion_Animate(Effect *effect)
{
	int i;

	s_pAnimD = FXC_GetItemData(FXC_GREENEXP);
	for (i = 0; i < g_EFX_Frame_Count; i++) {
		if (++effect->frame >= s_pAnimD->nFrames) {
			effect->frame = 0;
			effect->state = EFXSTATE_DONE;
		}
	}
}

static void ER_Explosion_Draw(Effect *effect, Camera *camera)
{
	vec3_t point;

	s_pAnimD = FXC_GetItemData(FXC_GREENEXP);
	VectorCopy(effect->position, point);
	Camera_TransformVert(camera, point, point);
	if (s_pAnimD->bmps) {
		if (g_CardFlag)
			s_vTex = &s_pAnimD->textures[effect->frame % s_pAnimD->nFrames];
		if (g_CardFlag && s_vTex->format == CARDTEX_COMPRESSED)
			drawSpriteAnim(point, &s_pAnimD->bmps[effect->frame % s_pAnimD->nFrames],
			    camera, 4096.0f, 0.5f, 0.5f);
		else
			drawSprite(point, &s_pAnimD->bmps[effect->frame % s_pAnimD->nFrames],
			    1024.0f, 1024.0f, camera, DRAWMODE_MASKED, 255);
	} else {
		DrawTransAnim(point, &s_pAnimD->spans[effect->frame % s_pAnimD->nFrames],
		    camera, 4096.0f, 0.5f, 0.5f);
	}
}

void PCylinder_Load(void)
{
	cylinderModel = EFXModel_Read("pcylinder.mdl");
}

void PCylinder_Free(void)
{
	Model_Free(cylinderModel);
}

static void PCylinder_Animate(Effect *effect)
{
	int i;

	switch (effect->phase) {
	case 0:
		for (i = 0; i < g_EFX_Frame_Count; i++)
			if (effect->scale < 0.6)
				effect->scale += 0.1;
		EFX_Throttle(effect);
		MobileReCalcEndPoints(effect);
		Spell_Track(effect, -1.0f);
		VectorCopy(effect->position, effect->pmodel->position);
		if (EFX_Move_Collide(effect)) {
			VectorCopy(effect->position, effect->pmodel->position);
			effect->state = EFXSTATE_HIT;
			effect->phase = 2;
		}
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			effect->pmodel->frame++;
			if (effect->pmodel->frame >= cylinderModel->sequences[0].last)
				effect->pmodel->frame = cylinderModel->sequences[0].first;
		}
		break;
	case 2:
		VectorCopy(effect->position, effect->pmodel->position);
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			effect->scale -= 0.1;
			if (effect->scale < 0.6) {
				switch (effect->type) {
				case EFX_PCYLINDER_PSPARK:
					CreateEmitter(EMITTER_STARSBOUNCE_PSPARK, effect->position, effect->position, 0,
					    EMITF_BOUNCE, -1, -1, -1, 0);
					break;
				case EFX_PCYLINDER_BSPARK:
					CreateEmitter(EMITTER_STARSBOUNCE_BSPARK, effect->position, effect->position, 0,
					    EMITF_BOUNCE, -1, -1, -1, 0);
					break;
				case EFX_PCYLINDER_YSPARK:
					CreateEmitter(EMITTER_STARSBOUNCE, effect->position, effect->position, 0,
					    EMITF_BOUNCE, -1, -1, -1, 0);
					break;
				case EFX_PCYLINDER_GSPARK:
					CreateEmitter(EMITTER_STARSBOUNCE_GSPARK, effect->position, effect->position, 0,
					    EMITF_BOUNCE, -1, -1, -1, 0);
					break;
				case EFX_PCYLINDER_YGSPARK:
					CreateEmitter(EMITTER_STARSBOUNCE_YGSPARK, effect->position, effect->position, 0,
					    EMITF_BOUNCE, -1, -1, -1, 0);
					break;
				case EFX_PCYLINDER_PPSPARK:
					CreateEmitter(EMITTER_STARSBOUNCE_PPSPARK, effect->position, effect->position, 0,
					    EMITF_BOUNCE, -1, -1, -1, 0);
					break;
				case EFX_PCYLINDER_PRSPARK:
					CreateEmitter(EMITTER_STARSBOUNCE_PRSPARK, effect->position, effect->position, 0,
					    EMITF_BOUNCE, -1, -1, -1, 0);
					break;
				case EFX_PCYLINDER_GBSPARK:
					CreateEmitter(EMITTER_STARSBOUNCE_GBSPARK, effect->position, effect->position, 0,
					    EMITF_BOUNCE, -1, -1, -1, 0);
					break;
				case EFX_PCYLINDER_RSPARK:
					CreateEmitter(EMITTER_STARSBOUNCE_RSPARK, effect->position, effect->position, 0,
					    EMITF_BOUNCE, -1, -1, -1, 0);
					break;
				}
				effect->state = EFXSTATE_DONE;
				break;
			}
		}
	}
}

static void PCylinder_Draw(Effect *effect, Camera *camera)
{
	mat3_t matrix;
	int i;

	Mat3_Copy(matrix, effect->pmodel->basis);
	Mat3_Scale(effect->pmodel->basis, effect->scale);
	PModel_Draw(effect->pmodel, camera);
	for (i = 0; i < g_EFX_Frame_Count; i++) {
		effect->pmodel->animFrame++;
		if (effect->pmodel->animFrame >= effect->pmodel->anim->nFrames)
			effect->pmodel->animFrame = 0;
	}
	Mat3_Copy(effect->pmodel->basis, matrix);
}

void BlessCross_Load(void)
{
	blesscrossModel = EFXModel_Read("bless.mdl");
}

void BlessCross_Free(void)
{
	Model_Free(blesscrossModel);
}

void BlessCross_Animate(Effect *effect)
{
	int i;

	switch (effect->phase) {
	case 0:
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			if (effect->slot) {
				if (effect->scale > 0.1)
					effect->scale -= 0.1;
				else
					effect->state = EFXSTATE_DONE;
			} else {
				if (effect->scale < 1.1)
					effect->scale += 0.1;
				else
					effect->slot = 1;
			}
		}
		if (effect->target >= 0 && gMonster[effect->target].active) {
			VectorCopy(gMonster[effect->target].position, effect->position);
			effect->position[1] += gMonster[effect->target].height * 0.75;
			VectorCopy(effect->position, effect->pmodel->position);
		}
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			effect->pmodel->frame++;
			if (effect->pmodel->frame >= blesscrossModel->sequences[0].last)
				effect->pmodel->frame = blesscrossModel->sequences[0].first;
		}
	}
}

void BlessCross_Draw(Effect *effect, Camera *camera)
{
	vec3_t view;
	mat3_t matrix;
	int i;

	Camera_TransformVert(camera, effect->position, view);
	view[1] -= 128.0;
	view[2] -= 512.0;
	s_pAnimA = FXC_GetItemData(FXC_BLESS);
	if (g_CardFlag)
		s_vTex = &s_pAnimA->textures[effect->pmodel->frame % 3];
	drawSprite(view, &s_pAnimA->bmps[effect->pmodel->frame % 3],
	    (int)(effect->scale * 768.0f), (int)(effect->scale * 768.0f), camera, DRAWMODE_ALPHA, 255);
	Mat3_Copy(matrix, effect->pmodel->basis);
	Mat3_Scale(effect->pmodel->basis, effect->scale);
	PModel_Draw(effect->pmodel, camera);
	for (i = 0; i < g_EFX_Frame_Count; i++) {
		effect->pmodel->animFrame++;
		if (effect->pmodel->animFrame >= effect->pmodel->anim->nFrames)
			effect->pmodel->animFrame = 0;
	}
	Mat3_Copy(effect->pmodel->basis, matrix);
}

void BCircle_Load(void)
{
	bcircleModel = EFXModel_Read("bind.mdl");
}

void BCircle_Free(void)
{
	Model_Free(bcircleModel);
}

static void BCircle_Animate(Effect *effect)
{
	int i;

	switch (effect->phase) {
	case 0:
		if (effect->target >= 0 && gMonster[effect->target].active) {
			VectorCopy(gMonster[effect->target].position, effect->position);
			VectorCopy(effect->position, effect->pmodel->position);
		}
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			effect->pmodel->frame++;
			if (effect->pmodel->frame >= bcircleModel->sequences[0].last - 3) {
				effect->pmodel->frame--;
				effect->phase = 1;
				effect->timer = 1000;
				return;
			}
		}
		break;
	case 1:
		if (effect->target >= 0 && gMonster[effect->target].active) {
			VectorCopy(gMonster[effect->target].position, effect->position);
			VectorCopy(effect->position, effect->pmodel->position);
		}
		effect->timer -= g_frameMS;
		if (effect->timer < 0)
			effect->state = EFXSTATE_DONE;
	}
}

static void UnBCircle_Animate(Effect *effect)
{
	int i;

	switch (effect->phase) {
	case 0:
		if (effect->target >= 0 && gMonster[effect->target].active) {
			VectorCopy(gMonster[effect->target].position, effect->position);
			VectorCopy(effect->position, effect->pmodel->position);
		}
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			effect->pmodel->frame--;
			if (effect->pmodel->frame <= 0) {
				effect->pmodel->frame++;
				effect->phase = 1;
				break;
			}
		}
		break;
	case 1:
		effect->state = EFXSTATE_DONE;
	}
}

static void BCircle_Draw(Effect *effect, Camera *camera)
{
	mat3_t rotation, matrix;
	vec3_t position;
	int layers, i;

	if (effect->target >= 0 && gMonster[effect->target].active)
		layers = (int)(gMonster[effect->target].height / 384.0);
	else
		layers = 3;
	if (layers < 2)
		layers = 2;
	Mat3_Copy(matrix, effect->pmodel->basis);
	VectorCopy(effect->pmodel->position, position);
	Mat3_Scale(effect->pmodel->basis, effect->scale);
	Identity(rotation);
	Mat3_RotateY(rotation, 64);
	while (layers) {
		effect->pmodel->position[1] += 384.0;
		MatrixMultiply(rotation, effect->pmodel->basis, effect->pmodel->basis);
		PModel_Draw(effect->pmodel, camera);
		--layers;
	}
	for (i = 0; i < g_EFX_Frame_Count; ++i) {
		++effect->pmodel->animFrame;
		if (effect->pmodel->animFrame >= effect->pmodel->anim->nFrames)
			effect->pmodel->animFrame = 0;
	}
	Mat3_Copy(effect->pmodel->basis, matrix);
	VectorCopy(position, effect->pmodel->position);
}

void PCollapse_Load(void)
{
	collapseModel = EFXModel_Read("heal.mdl");
}

void PCollapse_Free(void)
{
	Model_Free(collapseModel);
}

static void PCollapse_Animate(Effect *effect)
{
	int i;

	switch (effect->phase) {
	case 0:
		if (effect->target >= 0 && gMonster[effect->target].active) {
			VectorCopy(gMonster[effect->target].position, effect->position);
			effect->position[1] += gMonster[effect->target].height * 0.75;
			VectorCopy(effect->position, effect->pmodel->position);
		}
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			if (effect->slot) {
				effect->size -= 0.05;
				if (effect->size < 0.1)
					effect->size = 0.1f;
			} else {
				effect->size += 0.05;
				if (effect->size >= 1.0f) {
					effect->slot = 1;
					effect->size = 1.0f;
				}
			}
			effect->pmodel->frame++;
			if (effect->pmodel->frame >= collapseModel->sequences[0].last) {
				effect->pmodel->frame--;
				effect->phase = 1;
			}
		}
		break;
	case 1:
		VectorCopy(effect->position, effect->pmodel->position);
		effect->state = EFXSTATE_DONE;
	}
}

static void PCollapse_Draw(Effect *effect, Camera *camera)
{
	mat3_t matrix, rotation;
	int i, frame;

	Mat3_Copy(matrix, effect->pmodel->basis);
	frame = effect->pmodel->frame;
	Mat3_Scale(effect->pmodel->basis, effect->scale);
	Identity(rotation);
	Mat3_RotateY(rotation, 384);
	PModel_Draw(effect->pmodel, camera);
	MatrixMultiply(rotation, effect->pmodel->basis, effect->pmodel->basis);
	effect->pmodel->frame += 3;
	if (effect->pmodel->frame >= collapseModel->sequences[0].last)
		effect->pmodel->frame -= collapseModel->sequences[0].last;
	for (i = 0; i < g_EFX_Frame_Count; i++) {
		effect->pmodel->animFrame++;
		if (effect->pmodel->animFrame >= effect->pmodel->anim->nFrames)
			effect->pmodel->animFrame = 0;
	}
	Mat3_Copy(effect->pmodel->basis, matrix);
	effect->pmodel->frame = frame;
}

void Eyeball_Load(void)
{
	eyeModel = EFXModel_Read("eyeball.mdl");
	Model_AddAnimTex(eyeModel, 0, 0, "efxgfx/eyeblink.ant");
	eyeGlow = Alpha_Load("efxgfx/eyeglow.alf");
}

void Eyeball_Free(void)
{
	Model_Free(eyeModel);
	Alpha_Free(eyeGlow);
}

static void Eyeball_Animate(Effect *effect)
{
	int i;
	i16 *frame;
	TextureAnim *texture;

	switch (effect->phase) {
	case 0:
		EFX_Throttle(effect);
		MobileReCalcEndPoints(effect);
		Spell_Track(effect, -1.0f);
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			texture = eyeModel->parts->animations;
			frame = effect->object->animFrames;
			if (!effect->frame) {
				if (!Random(8))
					effect->frame = 1;
			} else if (effect->frame == 1) {
				(*frame)++;
				if (*frame >= texture->anim->nFrames) {
					(*frame)--;
					effect->frame = 2;
				}
			} else if (--*frame <= 0) {
				*frame = 0;
				effect->frame = 0;
			}
		}
		if (EFX_Move_Collide(effect))
			effect->phase = 1;
		break;
	case 1:
		effect->state = EFXSTATE_DONE;
	}
}

static void Eyeball_Draw(Effect *effect, Camera *camera)
{
	vec3_t point;

	EFX_Model_Draw(eyeModel, camera, effect->object);
	Camera_TransformVert(camera, effect->object->position, point);
	Alpha_DrawSprite(eyeGlow, camera, point, 768.0f, 768.0f);
}

void Light_Load(void)
{
}

void Light_Free(void)
{
}

void Light_Animate(Effect *effect)
{
	int i;

	switch (effect->phase) {
	case 0:
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			effect->size += 128.0f;
			if (effect->size >= 512.0f) {
				effect->size = 512.0f;
				effect->phase = 1;
				break;
			}
		}
		break;
	case 1:
		EFX_Throttle(effect);
		MobileReCalcEndPoints(effect);
		Spell_Track(effect, -1.0f);
		s_pAnimD = FXC_GetItemData(FXC_LIGHT);
		for (i = 0; i < g_EFX_Frame_Count; i++)
			if (++effect->frame >= s_pAnimD->nFrames)
				effect->frame = 0;
		if (EFX_Move_Collide(effect)) {
			effect->phase = 2;
			effect->state = EFXSTATE_HIT;
			effect->frame = 0;
		}
		break;
	case 2:
		s_pAnimA = FXC_GetItemData(FXC_BURNEX);
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			if (++effect->frame >= s_pAnimA->nFrames) {
				effect->state = EFXSTATE_DONE;
				effect->frame = 0;
				break;
			}
		}
	}
}

void Light_Draw(Effect *effect, Camera *camera)
{
	vec3_t point;

	Vec3_MulScalarCopy(effect->direction, effect->distance, point);
	Vec3_AddVec3(point, effect->position);
	Camera_TransformVert(camera, point, point);
	if (effect->phase != 2) {
		if (effect->type == EFX_LIGHT) {
			jp_CreateEmitter(JPE_PUFF, effect->position, s_nullvec, FXC_PART_SMOKE, -1, -1, 1.0f, 0);
			s_pAnimD = FXC_GetItemData(FXC_LIGHT);
			if (s_pAnimD->bmps) {
				if (g_CardFlag)
					s_vTex = &s_pAnimD->textures[effect->frame % s_pAnimD->nFrames];
				if (g_CardFlag && s_vTex->format == CARDTEX_COMPRESSED)
					drawSpriteAnim(point, &s_pAnimD->bmps[effect->frame % s_pAnimD->nFrames], camera,
					    effect->size * 4.0f, 0.5f, 0.5f);
				else {
					drawSprite(point, &s_pAnimD->bmps[effect->frame % s_pAnimD->nFrames], effect->size, effect->size,
					    camera, DRAWMODE_ALPHA, 255);
				}
			} else
				DrawTransAnim(point, &s_pAnimD->spans[effect->frame % s_pAnimD->nFrames], camera,
				    effect->size * 4.0f, 0.5f, 0.5f);
		} else {
			s_pAnimB = FXC_GetItemData(FXC_BLUELIGHT);
			if (s_pAnimB->bmps) {
				if (g_CardFlag)
					s_vTex = &s_pAnimB->textures[effect->frame % s_pAnimB->nFrames];
				if (g_CardFlag && s_vTex->format == CARDTEX_COMPRESSED)
					drawSpriteAnim(point, &s_pAnimB->bmps[effect->frame % s_pAnimB->nFrames], camera,
					    effect->size * 4.0f, 0.5f, 0.5f);
				else {
					drawSprite(point, &s_pAnimB->bmps[effect->frame % s_pAnimB->nFrames], effect->size, effect->size,
					    camera, DRAWMODE_ALPHA, 255);
				}
			} else
				DrawTransAnim(point, &s_pAnimB->spans[effect->frame % s_pAnimB->nFrames], camera,
				    effect->size * 4.0f, 0.5f, 0.5f);
		}
	} else if (effect->type == EFX_LIGHT) {
		s_pAnimA = FXC_GetItemData(FXC_BURNEX);
		if (!s_pAnimA->bmps)
			return;
		if (g_CardFlag)
			s_vTex = &s_pAnimA->textures[effect->frame % s_pAnimA->nFrames];
		drawSprite(point, &s_pAnimA->bmps[effect->frame % s_pAnimA->nFrames], 1024.0f, 1024.0f,
		    camera, DRAWMODE_ALPHA, 255);
	} else {
		s_pAnimC = FXC_GetItemData(FXC_PAINEX);
		if (!s_pAnimC->bmps)
			return;
		if (g_CardFlag)
			s_vTex = &s_pAnimC->textures[effect->frame % s_pAnimC->nFrames];
		point[2] -= 256.0;
		drawSprite(point, &s_pAnimC->bmps[effect->frame % s_pAnimC->nFrames], 1024.0f, 1024.0f,
		    camera, DRAWMODE_ALPHA, 255);
	}
}

void Butflow_Load(void)
{
}

void Butflow_Free(void)
{
}

static void Butflow_Animate(Effect *effect)
{
	effect->state = EFXSTATE_DONE;
	effect->frame = 0;
}

static void Butflow_Draw(Effect *effect, Camera *camera)
{
}

void Vortex_Load(void)
{
	Model *model = EFXModel_Read("vortex.mdl");

	model->parts->next->flags |= PARTF_TL50;
	vortexModel = model;
	vortexModel->parts->flags |= PARTF_MASKED;
}

void Vortex_Free(void)
{
	Model_Free(vortexModel);
}

static int YAngleFromVector(const vec3_t direction)
{
	int angle;
	double radians;

	if (direction[0] == 0 && direction[2] == 0)
		return 0;
	radians = atan2(direction[2], direction[0]);
	angle = (int)(radians * 10430.37835047045);
	return (1024 - angle / 64 + 256) & ANGLE_MASK;
}

static int EFX_NewTarget(Effect *effect)
{
	GraphObj *node;
	float best, distance;
	int oz, selected, target, ox, actor, z, x;
	vec3_t delta;

	target = effect->target;
	selected = -1;
	best = 9999999.0f;
	OListXZ(effect->position, &ox, &oz);
	for (z = oz - 1; z <= oz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = ox - 1; x <= ox + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			for (node = OListHeadXZ(x, z); node; node = FindOListNext(node)) {
				if (!(node->objID & OBJID_MONSTER) || node->rot)
					continue;
				actor = node->objID & OBJID_INDEX;
				if (actor == target || actor < MAX_PC || !gMonster[actor].active ||
				    gMonster[actor].status >= STATUS_DEAD || (gMonster[actor].flags & MONF_FAUNA))
					continue;
				VectorSubtract(gMonster[actor].position, effect->position, delta);
				if (abs(VecAngleDif(YAngleFromVector(effect->direction), YAngleFromVector(delta))) > 200)
					continue;
				distance = VectorMagnitude(delta);
				if (distance > best || fabs(delta[1]) > 2048.0)
					continue;
				selected = actor;
				best = distance;
			}
		}
	}
	if (selected != -1) {
		VectorSubtract(gMonster[selected].position, effect->position, delta);
		VectorNormalize(delta);
		VectorCopy(delta, effect->direction);
	}
	return selected;
}

static void EFX_ModifyVelocity(Effect *effect)
{
	int oz, ox, x, z, actor;
	int selected = -1;
	float best = 9999999.0f, distance;
	vec3_t delta;
	GraphObj *node;

	OListXZ(effect->position, &ox, &oz);
	for (z = oz - 1; z <= oz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = ox - 1; x <= ox + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			for (node = OListHeadXZ(x, z); node; node = FindOListNext(node)) {
				if (!(node->objID & OBJID_MONSTER) || node->rot || node == effect->object)
					continue;
				actor = node->objID & OBJID_INDEX;
				if (actor < MAX_PC || !gMonster[actor].active || (gMonster[actor].flags & MONF_FAUNA))
					continue;
				VectorSubtract(gMonster[actor].position, effect->position, delta);
				distance = VectorMagnitude(delta);
				if (distance > best || distance > 3000.0f || fabs(delta[1]) > 2048.0)
					continue;
				selected = actor;
				best = distance;
			}
		}
	}
	if (selected == -1)
		effect->velocity = effect->time;
	else {
		effect->velocity = effect->time * 0.2f;
		effect->velocity += best / 3000.0f * 0.8f * effect->time;
	}
}

static void Vortex_Animate(Effect *effect)
{
	StormSpell storm;
	vec3_t graphOffset, previous, normal, offset;
	float amount;
	int target, damage = 0, advance;

	VectorCopy(effect->position, previous);
	VectorSubtract(effect->object->position, effect->position, graphOffset);
	target = effect->target;
	VectorSubtract(effect->position, effect->rotation, effect->position);
	effect->direction[1] = 0;
	VectorNormalize(effect->direction);
	if (effect->elapsedTime > 10.0f) {
		if (effect->emitter) {
			jp_UpdateEmitterData(effect->emitter, JPU_STOP, s_nullvec, s_nullvec);
			jp_UpdateEmitterData(effect->slot, JPU_STOP, s_nullvec, s_nullvec);
			effect->emitter = 0;
			effect->slot = 0;
		}
		effect->spell = -1;
		effect->state = EFXSTATE_DONE;
		return;
	}
	effect->elapsedTime += g_sysframetime;
	if (effect->elapsedTime > 0.75f)
		damage = 1;
	if (effect->elapsedTime < 2.0f) {
		amount = effect->elapsedTime * 0.5f;
		amount = 1.0f - amount;
		GraphObj_SetTL(effect->object, (int)(amount * 8.0f));
	} else if (10.0f - effect->elapsedTime < 2.0f) {
		jp_UpdateEmitterData(effect->emitter, JPU_PAUSE, s_nullvec, s_nullvec);
		amount = 10.0f - effect->elapsedTime;
		amount = (1.0f - amount * 0.5f) * 8.0f;
		GraphObj_SetTL(effect->object, (int)amount);
	} else
		GraphObj_SetTL(effect->object, 0);
	effect->size += g_sysframetime * 512.0;
	normal[0] = effect->direction[2];
	normal[1] = 0;
	normal[2] = -effect->direction[0];
	advance = (int)floor(effect->size) & ANGLE_MASK;
	VectorScale(normal, 400.0 * gSin[advance], effect->rotation);
	VectorAdd(effect->position, effect->rotation, effect->position);
	EFX_ModifyVelocity(effect);
	EFX_Throttle(effect);
	Vec3_MulScalarCopy(effect->direction, effect->distance, offset);
	VectorAdd(effect->position, offset, effect->position);
	effect->object->position[0] += offset[0];
	effect->object->position[1] += offset[1];
	effect->object->position[2] += offset[2];
	effect->distance = 0;
	Spell_Track_Base(effect, 0);
	effect->direction[1] = 0;
	VectorNormalize(effect->direction);
	if (!effect->emitter) {
		VectorCopy(effect->position, offset);
		effect->emitter = jp_CreateEmitter(JPE_VORTEX, effect->position, s_nullvec, FXC_PART_BSTAR, FXC_PART_BPULSE,
		    FXC_PART_BBLOBA, 1.0f, JPF_ENDLESS);
		offset[1] += 320.0f;
		effect->slot = jp_CreateEmitter(JPE_STEAM, effect->position, s_nullvec, FXC_DRAGICE, -1, -1, 1.0f, JPF_ENDLESS);
	} else {
		VectorCopy(effect->position, offset);
		jp_UpdateEmitterData(effect->emitter, JPU_POSITION, offset, offset);
		amount = 320.0f;
		offset[1] += amount;
		jp_UpdateEmitterData(effect->slot, JPU_POSITION, offset, offset);
	}
	effect->scale += g_sysframetime * 60.0f;
	advance = (int)floor(effect->scale);
	if (advance) {
		effect->object->frame += advance;
		if (effect->object->frame > vortexModel->sequences[1].last)
			effect->object->frame = vortexModel->sequences[1].first;
		effect->scale -= advance;
	}
	if (damage == 1 && effect->spell != -1) {
		storm.spell = effect->spell;
		storm.owner = effect->owner;
		VectorCopy(effect->position, storm.damageCenter);
		storm.duration = 1.0f;
		jp_ApplyRadialDamage(&storm);
	}
	if (EFX_Bounce_Collide(effect, previous) && effect->target == target)
		effect->target = EFX_NewTarget(effect);
	VectorCopy(effect->position, offset);
	effect->position[1] = -327670.0f;
	collide_seg2world(gTerrain, offset, effect->position, 0, 1, 768.0f);
	VectorAdd(graphOffset, effect->position, effect->object->position);
}

static void Vortex_Draw(Effect *effect, Camera *camera)
{
	EFX_Model_Draw(vortexModel, camera, effect->object);
}

static void Swarm_Animate(Effect *effect)
{
	int damage, radius;
	StormSpell storm;
	vec3_t position;

	switch (effect->phase) {
	case 0:
		damage = 0;
		effect->timer -= g_frameMS;
		if (effect->timer < 1000)
			damage = 1;
		EFX_Throttle(effect);
		MobileReCalcEndPoints(effect);
		Spell_Track_Base(effect, 0);
		if (!effect->emitter)
			effect->emitter = jp_CreateEmitter(JPE_SWARM, effect->position, s_nullvec, FXC_PART_FLYA, FXC_PART_FLYB,
			    FXC_PART_FLYC, 1.0f, 0);
		jp_UpdateEmitterData(effect->emitter, JPU_POSITION, effect->position, s_nullvec);
		if (EFX_Move_Collide(effect)) {
			if (effect->target >= 0 && gMonster[effect->target].active) {
				radius = (int)gMonster[effect->target].object->model->radius;
				VectorCopy(gMonster[effect->target].position, position);
				position[1] += gMonster[effect->target].height * 0.75;
				Vec3_SubVec3(position, effect->position);
				if (VectorMagnitude(position) > 513 + radius)
					effect->target = -1;
			} else
				effect->target = -1;
			effect->phase = 1;
			effect->timer = 4000;
		}
		if (effect->time < effect->distance + ((float)g_frameMS * 0.001) * effect->velocity) {
			effect->phase = 1;
			effect->timer = 4000;
		}
		if (damage && effect->spell != -1) {
			storm.spell = effect->spell;
			storm.owner = effect->owner;
			VectorCopy(effect->position, storm.damageCenter);
			storm.duration = 1.0f;
			jp_ApplyRadialDamage(&storm);
		}
		break;
	case 1:
		if (effect->target >= 0 && gMonster[effect->target].active) {
			VectorCopy(gMonster[effect->target].position, effect->position);
			effect->position[1] += gMonster[effect->target].height * 0.75;
		}
		if (effect->timer > g_frameMS) {
			jp_UpdateEmitterData(effect->emitter, JPU_POSITION, effect->position, s_nullvec);
			effect->timer -= g_frameMS;
			if (effect->spell != -1) {
				storm.spell = effect->spell;
				storm.owner = effect->owner;
				VectorCopy(effect->position, storm.damageCenter);
				storm.duration = 1.0f;
				jp_ApplyRadialDamage(&storm);
			}
		} else {
			jp_UpdateEmitterData(effect->emitter, JPU_STOP, s_nullvec, s_nullvec);
			effect->emitter = 0;
			effect->spell = -1;
			effect->state = EFXSTATE_DONE;
		}
	}
}

static void Swarm_Draw(Effect *effect, Camera *camera)
{
}

void Gaze_Load(void)
{
}

void Gaze_Free(void)
{
}

void Vomit_Load(void)
{
}

void Vomit_Free(void)
{
}

void Vomit_Animate(Effect *effect)
{
	mat3_t rotation;
	Anim *animation;
	int i;

	Identity(rotation);
	animation = FXC_GetItemData(effect->type == EFX_SLIMESPIT ? FXC_SLIMESPIT : FXC_VOMIT);
	switch (effect->phase) {
	case 0:
		EFX_Throttle(effect);
		MobileReCalcEndPoints(effect);
		Spell_Track(effect, -1.0f);
		for (i = 0; i < g_EFX_Frame_Count; i++)
			if (++effect->frame >= animation->nFrames)
				effect->frame = 0;
		if (EFX_Move_Collide(effect)) {
			effect->phase = 1;
			if (effect->type == EFX_SLIMESPIT)
				EFX_Init(gCamera, EFX_SLIME, effect->position, &rotation, effect->position, -1, -1, -1, 0, -1);
		}
		break;
	case 1:
		effect->state = EFXSTATE_DONE;
	}
}

void Vomit_Draw(Effect *effect, Camera *camera)
{
	vec3_t point;
	Anim *animation;
	int mode;

	if (effect->type == EFX_SLIMESPIT) {
		animation = FXC_GetItemData(FXC_SLIMESPIT);
		mode = DRAWMODE_ALPHA;
	} else {
		animation = FXC_GetItemData(FXC_VOMIT);
		mode = DRAWMODE_MASKED;
	}
	VectorCopy(effect->position, point);
	point[1] += 256.0;
	Camera_TransformVert(camera, point, point);
	if (animation->bmps) {
		if (g_CardFlag)
			s_vTex = &animation->textures[effect->frame % animation->nFrames];
		if (g_CardFlag && s_vTex->format == CARDTEX_COMPRESSED)
			drawSpriteAnim(point, &animation->bmps[effect->frame % animation->nFrames], camera, 1024.0f, 0.5f, 0.5f);
		else {
			drawSprite(point, &animation->bmps[effect->frame % animation->nFrames], 256.0f, 256.0f, camera, mode, 255);
		}
	} else
		DrawTransAnim(point, &animation->spans[effect->frame % animation->nFrames], camera, 1024.0f, 0.5f, 0.5f);
}

void Scream_Load(void)
{
	screamModel = EFXModel_Read("scream.mdl");
	if (g_CardFlag)
		Model_AddAnimTex_CA(screamModel, 0, 0, "efxgfx/scream.ant");
	else
		Model_AddAnimTex(screamModel, 0, 0, "efxgfx/scream.ant");
}

void Scream_Free(void)
{
	Model_Free(screamModel);
}

void Scream_Animate(Effect *effect)
{
	if (effect->phase == 0) {
		effect->emitter = jp_CreateEmitter(JPE_SCREAM, effect->position, effect->direction, FXC_PART_BPULSE,
		    FXC_BSPARK, -1, 1.0f, 0);
		effect->phase = 1;
	}
	effect->time += g_sysframetime;
	ReCalcEndPoints(effect);
	jp_UpdateEmitterData(effect->emitter, JPU_POSITION, effect->position, s_nullvec);
	jp_UpdateEmitterData(effect->emitter, JPU_DIRECTION, s_nullvec, effect->direction);
	if (effect->time >= 8.0f) {
		jp_UpdateEmitterData(effect->emitter, JPU_STOP, effect->direction, effect->direction);
		effect->emitter = 0;
		effect->state = EFXSTATE_DONE;
	}
}

void Scream_Draw(Effect *effect, Camera *camera)
{
}

void Breath_Load(void)
{
}

void Breath_Free(void)
{
}

void Flare_Load(void)
{
}

void Flare_Free(void)
{
}

void Flare_Animate(Effect *effect)
{
	vec3_t end;
	int i;

	switch (effect->phase) {
	case 0:
		effect->state = EFXSTATE_HIT;
		effect->phase = 1;
		effect->frame = 0;
		effect->size = 32.0f;
		Vec3_MulScalarCopy(effect->direction, effect->distance, end);
		Vec3_AddVec3(end, effect->position);
		effect->emitter = jp_CreateEmitter(JPE_FLARE, end, s_nullvec, FXC_PART_SMOKE, -1, -1, 1.0f, 0);
		if (effect->spell != -1) {
			if (!gMultiPlayer || gController)
				SpellCollide(effect->spell, effect->owner, effect->target, end);
			effect->spell = -1;
		}
		break;
	case 1:
		s_pAnimA = FXC_GetItemData(FXC_POOF);
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			effect->frame += 2;
			effect->size += 48.0f;
			if (effect->frame >= s_pAnimA->nFrames) {
				effect->frame = 0;
				effect->state = EFXSTATE_DONE;
				break;
			}
		}
	}
}

void Flare_Draw(Effect *effect, Camera *camera)
{
	vec3_t point;
	int unflagged;

	Vec3_MulScalarCopy(effect->direction, effect->distance, point);
	Vec3_AddVec3(point, effect->position);
	Camera_TransformVert(camera, point, point);
	unflagged = effect->flags == 0;
	if (unflagged)
		point[2] -= 384.0f;
	s_pAnimD = FXC_GetItemData(FXC_LIGHT);
	if (s_pAnimD->bmps) {
		if (g_CardFlag)
			s_vTex = &s_pAnimD->textures[effect->frame % s_pAnimD->nFrames];
		if (g_CardFlag && s_vTex->format == CARDTEX_COMPRESSED)
			drawSpriteAnim(point, &s_pAnimD->bmps[effect->frame % s_pAnimD->nFrames], camera,
			    effect->size * 4.0f, 0.5f, 0.5f);
		else {
			drawSprite(point, &s_pAnimD->bmps[effect->frame % s_pAnimD->nFrames], effect->size, effect->size,
			    camera, DRAWMODE_ALPHA, 255);
		}
	} else
		DrawTransAnim(point, &s_pAnimD->spans[effect->frame % s_pAnimD->nFrames], camera,
		    effect->size * 4.0f, 0.5f, 0.5f);
	point[2] += 16.0f;
	Alpha_DrawSprite(fireAlpha, camera, point, effect->size * 4.0f, effect->size * 4.0f);
}

void RealFire_Load(void)
{
}

void RealFire_Free(void)
{
}

void RealFire_Animate(Effect *effect)
{
}

void RealFire_Draw(Effect *effect, Camera *camera)
{
}

void FireWall_Load(void)
{
}

void FireWall_Free(void)
{
}

float fCalcHeading(const vec3_t direction)
{
	float result, angle;

	if (direction[0] == 0) {
		if (direction[2] > 0)
			result = 0.0f;
		else
			result = PI;
	} else {
		angle = atan(direction[2] / direction[0]);
		if (direction[0] < 0)
			angle += PI;
		else if (direction[2] < 0)
			angle += 6.2832;
		result = angle;
	}
	return result;
}

void FireWall_InitItemLists(void)
{
	memset(s_FireWallEmitters, 0, sizeof(s_FireWallEmitters));
}

void FireWall_Animate(Effect *effect)
{
	FireWallEmitters *wall = 0;
	int i, j, offset;
	float heading, scale, step;
	StormSpell storm;
	vec3_t position;

	effect->time -= g_sysframetime;
	if (effect->time < 0) {
		if (effect->emitter != -1) {
			wall = &s_FireWallEmitters[effect->emitter];
			for (i = 0; i < wall->count; i++)
				jp_UpdateEmitterData(wall->emitter[i], JPU_STOP, s_nullvec, s_nullvec);
			wall->count = 0;
		}
		effect->state = EFXSTATE_DONE;
	}
	if (effect->frame) {
		if (effect->emitter != -1) {
			wall = &s_FireWallEmitters[effect->emitter];
			for (i = 0; i < wall->count; i++)
				if (effect->spell != -1) {
					storm.spell = effect->spell;
					storm.owner = effect->owner;
					VectorCopy(wall->position[i], storm.damageCenter);
					storm.duration = 30.0f;
					jp_ApplyRadialDamage(&storm);
				}
		}
		return;
	}
	for (i = 0; i < MAX_EFX; i++) {
		if (s_FireWallEmitters[i].count)
			continue;
		effect->emitter = i;
		wall = &s_FireWallEmitters[effect->emitter];
		break;
	}
	if (!wall)
		return;
	heading = fCalcHeading(effect->direction) - PI / 2;
	step = PI / MAX_FIREWALL_EMITTERS;
	offset = 32;
	for (j = 1; j < MAX_FIREWALL_EMITTERS; j++) {
		position[0] = cos(heading) * (2048 + offset);
		position[1] = 0;
		position[2] = sin(heading) * (2048 + offset);
		Vec3_AddVec3(position, effect->position);
		D6_AdjustBase(gTerrain, position, 196.0f);
		scale = (j * step - PI / 2) / (PI / 2);
		scale = 1.1 - scale * scale;
		if (scale > 1.0f)
			scale = 1.0f;
		if (scale < 0.2f)
			scale = 0.2f;
		wall->emitter[wall->count] = jp_CreateEmitter(JPE_FIREWALL, position, s_nullvec, FXC_DRAGFIRE, -1,
		    -1, scale, JPF_ENDLESS);
		VectorCopy(position, wall->position[wall->count]);
		wall->count++;
		heading += step;
		offset = -offset;
	}
	effect->frame = 1;
}

void FireWall_Draw(Effect *effect, Camera *camera)
{
}

void Blood_Load(void)
{
}

void Blood_Free(void)
{
}

void Blood_Animate(Effect *effect)
{
	int i;
	Anim *animation;

	if (effect->type == EFX_BLOODC1)
		animation = FXC_GetItemData(FXC_BLOODC1);
	else if (effect->type == EFX_BLOODC2)
		animation = FXC_GetItemData(FXC_BLOODC2);
	else if (effect->type == EFX_BLOODC3)
		animation = FXC_GetItemData(FXC_BLOODC2);
	else if (effect->type == EFX_BONE)
		animation = FXC_GetItemData(FXC_BONEC1);
	else if (effect->type == EFX_SLIME)
		animation = FXC_GetItemData(FXC_SLIMEC1);
	else if (effect->type == EFX_GBLOOD)
		animation = FXC_GetItemData(FXC_GBLOOD);
	else
		return;
	for (i = 0; i < g_EFX_Frame_Count; i++) {
		if (++effect->frame >= animation->nFrames) {
			effect->state = EFXSTATE_DONE;
			effect->frame = 0;
			break;
		}
	}
}

void Blood_Draw(Effect *effect, Camera *camera)
{
	vec3_t point;
	Anim *animation;

	if (effect->type == EFX_BLOODC1)
		animation = FXC_GetItemData(FXC_BLOODC1);
	else if (effect->type == EFX_BLOODC2)
		animation = FXC_GetItemData(FXC_BLOODC2);
	else if (effect->type == EFX_BLOODC3)
		animation = FXC_GetItemData(FXC_BLOODC2);
	else if (effect->type == EFX_BONE)
		animation = FXC_GetItemData(FXC_BONEC1);
	else if (effect->type == EFX_SLIME)
		animation = FXC_GetItemData(FXC_SLIMEC1);
	else if (effect->type == EFX_GBLOOD)
		animation = FXC_GetItemData(FXC_GBLOOD);
	else
		return;
	Camera_TransformVert(camera, effect->position, point);
	if (animation->bmps) {
		if (g_CardFlag)
			s_vTex = &animation->textures[effect->frame % animation->nFrames];
		if (g_CardFlag && s_vTex->format == CARDTEX_COMPRESSED) {
			switch (effect->type) {
			case EFX_BLOODC1:
			case EFX_BLOODC2:
			case EFX_BLOODC3:
			case EFX_GBLOOD:
				drawSpriteAnim(point, &animation->bmps[effect->frame % animation->nFrames],
				    camera, 1000.0f, 0.5f, 0.5f);
				break;
			case EFX_BONE:
			case EFX_SLIME:
				drawSpriteAnim(point, &animation->bmps[effect->frame % animation->nFrames], camera,
				    1000.0f, 0.75f, 0.5f);
				break;
			}
		} else {
			point[2] += -256.0f;
			drawSprite(point, &animation->bmps[effect->frame % animation->nFrames], animation->bmps->size.width * 8,
			    animation->bmps->size.height * 8, camera, DRAWMODE_MASKED, 255);
		}
	} else {
		switch (effect->type) {
		case EFX_BLOODC1:
		case EFX_BLOODC2:
		case EFX_BLOODC3:
		case EFX_GBLOOD:
			DrawTransAnim(point, &animation->spans[effect->frame % animation->nFrames], camera, 1000.0f, 0.5f, 0.5f);
			return;
		case EFX_BONE:
		case EFX_SLIME:
			DrawTransAnim(point, &animation->spans[effect->frame % animation->nFrames], camera, 1000.0f, 0.75f, 0.5f);
			return;
		}
	}
}

void Dispell_Load(void)
{
}

void Dispell_Free(void)
{
}

void Dispell_Animate(Effect *effect)
{
	int i;

	switch (effect->phase) {
	case 0:
		s_pAnimA = FXC_GetItemData(FXC_DISPELL);
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			if (++effect->frame >= s_pAnimA->nFrames) {
				effect->frame = 0;
				effect->slot++;
			}
		}
		if (effect->slot > 3) {
			effect->phase = 1;
			effect->state = EFXSTATE_HIT;
		}
		break;
	case 1:
		s_pAnimD = FXC_GetItemData(FXC_YELLOWEXP);
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			if (++effect->frame >= s_pAnimD->nFrames) {
				effect->state = EFXSTATE_DONE;
				effect->frame = 0;
				break;
			}
		}
		break;
	}
}

void Dispell_Draw(Effect *effect, Camera *camera)
{
	vec3_t point;

	point[0] = effect->position[0];
	point[1] = effect->position[1] + 768.0f;
	point[2] = effect->position[2];
	Camera_TransformVert(camera, point, point);
	point[2] -= 512.0;
	if (effect->phase != 1) {
		s_pAnimA = FXC_GetItemData(FXC_DISPELL);
		if (s_pAnimA->bmps) {
			if (g_CardFlag)
				s_vTex = &s_pAnimA->textures[effect->frame % s_pAnimA->nFrames];
			if (g_CardFlag && s_vTex->format == CARDTEX_COMPRESSED)
				drawSpriteAnim(point, &s_pAnimA->bmps[effect->frame % s_pAnimA->nFrames], camera,
				    effect->scale * 4.0f, 0.5f, 0.5f);
			else
				drawSprite(point, &s_pAnimA->bmps[effect->frame % s_pAnimA->nFrames],
				    s_pAnimA->bmps->size.width * 2, s_pAnimA->bmps->size.height * 2,
				    camera, DRAWMODE_ALPHA, 255);
		} else
			DrawTransAnim(point, &s_pAnimA->spans[effect->frame % s_pAnimA->nFrames], camera,
			    effect->scale * 4.0f, 0.5f, 0.5f);
	} else {
		s_pAnimD = FXC_GetItemData(FXC_YELLOWEXP);
		if (g_CardFlag)
			s_vTex = &s_pAnimD->textures[effect->frame % s_pAnimD->nFrames];
		drawSprite(point, &s_pAnimD->bmps[effect->frame % s_pAnimD->nFrames], 512.0f, 512.0f,
		    camera, DRAWMODE_ALPHA, 255);
	}
}

void Nuke_Load(void)
{
	nukeGlow = Alpha_Load("efxgfx/nukeglow.alf");
}

void Nuke_Free(void)
{
	Alpha_Free(nukeGlow);
}

void Nuke_Animate(Effect *effect)
{
	int i;

	switch (effect->phase) {
	case 0:
		EFX_Throttle(effect);
		MobileReCalcEndPoints(effect);
		Spell_Track(effect, -1.0f);
		s_pAnimA = FXC_GetItemData(FXC_NUKEATOM);
		for (i = 0; i < g_EFX_Frame_Count; i++)
			if (++effect->frame >= s_pAnimA->nFrames)
				effect->frame = 0;
		if (EFX_Move_Collide(effect)) {
			effect->phase = 1;
			effect->scale = 1;
			effect->state = EFXSTATE_HIT;
			effect->frame = 0;
		}
		break;
	case 1:
		s_pAnimB = FXC_GetItemData(FXC_SHROOM);
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			if (++effect->frame >= s_pAnimB->nFrames)
				effect->frame = -1;
			effect->scale += 1;
			if (effect->scale > 8.0f || effect->frame == -1) {
				effect->state = EFXSTATE_DONE;
				break;
			}
		}
	}
}

void Nuke_Draw(Effect *effect, Camera *camera)
{
	vec3_t point;

	Camera_TransformVert(camera, effect->object->position, point);
	switch (effect->phase) {
	case 0:
		s_pAnimA = FXC_GetItemData(FXC_NUKEATOM);
		if (s_pAnimA->bmps) {
			if (g_CardFlag)
				s_vTex = &s_pAnimA->textures[effect->frame % s_pAnimA->nFrames];
			if (g_CardFlag && s_vTex->format == CARDTEX_COMPRESSED)
				drawSpriteAnim(point, &s_pAnimA->bmps[effect->frame % s_pAnimA->nFrames], camera, 3072.0f, 0.5f, 0.5f);
			else {
				drawSprite(point, &s_pAnimA->bmps[effect->frame % s_pAnimA->nFrames], 768.0f, 768.0f, camera,
				    DRAWMODE_MASKED, 255);
			}
		} else
			DrawTransAnim(point, &s_pAnimA->spans[effect->frame % s_pAnimA->nFrames], camera, 3072.0f, 0.5f, 0.5f);
		point[2] -= 8.0f;
		Alpha_DrawSprite(nukeGlow, camera, point, 768.0f, 768.0f);
		break;
	case 1:
		if (effect->frame == -1)
			break;
		s_pAnimB = FXC_GetItemData(FXC_SHROOM);
		if (s_pAnimB->bmps) {
			if (g_CardFlag)
				s_vTex = &s_pAnimB->textures[effect->frame % s_pAnimB->nFrames];
			if (g_CardFlag && s_vTex->format == CARDTEX_COMPRESSED)
				drawSpriteAnim(point, &s_pAnimB->bmps[effect->frame % s_pAnimB->nFrames], camera,
				    s_pAnimB->spans->width * 16, 0.5f, 0.5f);
			else {
				drawSprite(point, &s_pAnimB->bmps[effect->frame % s_pAnimB->nFrames],
				    s_pAnimB->bmps->size.width * 8, s_pAnimB->bmps->size.height * 8, camera,
				    DRAWMODE_MASKED, 255);
			}
		} else
			DrawTransAnim(point, &s_pAnimB->spans[effect->frame % s_pAnimB->nFrames], camera,
			    s_pAnimB->spans->width * 16, 0.5f, 0.5f);
	}
}

void Portal_Load(void)
{
}

void Portal_Free(void)
{
}

void Portal_Animate(Effect *effect)
{
	int i;
	float fraction;

	s_pAnimA = FXC_GetItemData(FXC_PORTAL);
	for (i = 0; i < g_EFX_Frame_Count; i++) {
		if (++effect->frame >= s_pAnimA->nFrames)
			effect->frame = 0;
	}
	fraction = effect->time * 0.5f;
	if (fraction > 1.0f)
		effect->size = 255.0f;
	else
		effect->size = fraction * 255.0f;
	effect->time += g_sysframetime;
	if (effect->time > 3.0f && effect->spell != -1) {
		if (!gMultiPlayer || gController)
			SpellCollide(effect->spell, effect->owner, effect->target, effect->position);
		effect->spell = -1;
	}
	if (effect->time > 6.0f)
		effect->state = EFXSTATE_DONE;
}

void Portal_Draw(Effect *effect, Camera *camera)
{
	vec3_t point;

	VectorCopy(effect->position, point);
	Camera_TransformVert(camera, point, point);
	s_pAnimA = FXC_GetItemData(FXC_PORTAL);
	if (g_CardFlag)
		s_vTex = &s_pAnimA->textures[effect->frame % s_pAnimA->nFrames];
	drawSprite(point, &s_pAnimA->bmps[effect->frame % s_pAnimA->nFrames],
	    1024.0f, 1024.0f, camera, DRAWMODE_ALPHA, (int)effect->size);
}

Effect *Effect_Create(int type, const vec3_t start, const vec3_t end, float velocity, float maxDistance, i16 flags)
{
	Effect *effect = D6calloc(1, sizeof(*effect));
	int setColor;
	float length;
	Model *model;

	memcpy(effect->position, start, sizeof(vec3_t));
	Vec3_SubVec3Copy(end, start, effect->direction);
	length = sqrt(DotProduct(effect->direction, effect->direction));
	effect->direction[0] /= length;
	effect->direction[1] /= length;
	effect->direction[2] /= length;
	effect->state = EFXSTATE_ACTIVE;
	effect->distance = 0;
	effect->elapsedTime = 0;
	effect->phase = 0;
	effect->frame = 0;
	effect->size = 0;
	effect->scale = 1;
	effect->target = -2;
	effect->emitter = 0;
	effect->endEmitter = 0;
	effect->velocity = velocity;
	effect->type = type;
	effect->time = length;
	effect->maxDistance = maxDistance;
	effect->flags = flags;
	effect->distance = 0;

	setColor = 1;
	switch (type) {
	case EFX_PORTAL:
		effect->animate = Portal_Animate;
		effect->draw = Portal_Draw;
		effect->time = 0;
		VectorCopy(end, effect->position);
		effect->phase = 0;
		break;
	case EFX_NUKE:
		effect->animate = Nuke_Animate;
		effect->draw = Nuke_Draw;
		effect->object = GraphObj_Create(burnHoop);
		effect->object->frame = burnHoop->sequences[0].first;
		VectorCopy(start, effect->object->position);
		matrixFromVectors(start, end, effect->object->basis);
		break;
	case EFX_BLOODC1: case EFX_BLOODC2: case EFX_BLOODC3: case EFX_BONE: case EFX_SLIME: case EFX_GBLOOD:
		effect->animate = Blood_Animate;
		effect->draw = Blood_Draw;
		effect->distance = length;
		VectorCopy(end, effect->position);
		setColor = 0;
		break;
	case EFX_DISPELL:
		effect->animate = Dispell_Animate;
		effect->draw = Dispell_Draw;
		effect->slot = 0;
		VectorCopy(end, effect->position);
		break;
	case EFX_FLARE:
		effect->animate = Flare_Animate;
		effect->draw = Flare_Draw;
		effect->distance = length;
		break;
	case EFX_GAZE:
		effect->animate = Lightning_Animate;
		effect->draw = Lightning_Draw;
		effect->elapsedTime = 0;
		effect->distance = length;
		if (length > maxDistance) {
			effect->target = -1;
			effect->distance = maxDistance;
		} else
			effect->distance = length;
		break;
	case EFX_LIGHT: case EFX_BLUELIGHT:
		effect->animate = Light_Animate;
		effect->draw = Light_Draw;
		effect->phase = 0;
		break;
	case EFX_MMISSILE:
		effect->animate = MMissile_Animate;
		effect->draw = MMissile_Draw;
		effect->phase = 0;
		break;
	case EFX_SLIMESPIT:
		effect->animate = Vomit_Animate;
		effect->draw = Vomit_Draw;
		VectorCopy(start, effect->position);
		effect->phase = 0;
		break;
	case EFX_VOMIT:
		effect->animate = Vomit_Animate;
		effect->draw = Vomit_Draw;
		VectorCopy(start, effect->position);
		effect->phase = 0;
		break;
	case EFX_SCREAM:
		effect->animate = Scream_Animate;
		effect->draw = Scream_Draw;
		effect->phase = 0;
		effect->time = 0;
		break;
	case EFX_VORTEX:
		effect->animate = Vortex_Animate;
		effect->draw = Vortex_Draw;
		effect->object = GraphObj_Create(vortexModel);
		effect->object->frame = vortexModel->sequences[0].first;
		VectorCopy(start, effect->object->position);
		matrixFromVectors(start, end, effect->object->basis);
		GraphObj_SetTL(effect->object, TL_INVISIBLE);
		vortexModel->parts->flags |= PARTF_MASKED;
		effect->slot = 0;
		effect->scale = 0;
		effect->size = 0;
		effect->time = effect->velocity;
		break;
	case EFX_SWARM:
		effect->animate = Swarm_Animate;
		effect->draw = Swarm_Draw;
		break;
	case EFX_BUTFLOW:
		effect->animate = Butflow_Animate;
		effect->draw = Butflow_Draw;
		effect->object = GraphObj_Create(eyeModel);
		effect->object->frame = eyeModel->sequences[0].first;
		VectorCopy(start, effect->object->position);
		matrixFromVectors(start, end, effect->object->basis);
		break;
	case EFX_EYEBALL:
		effect->animate = Eyeball_Animate;
		effect->draw = Eyeball_Draw;
		effect->object = GraphObj_Create(eyeModel);
		effect->object->frame = eyeModel->sequences[0].first;
		VectorCopy(start, effect->object->position);
		matrixFromVectors(start, end, effect->object->basis);
		break;
	case EFX_BLESSCROSS:
		s_pAnimA = FXC_GetItemData(FXC_BSPARK);
		effect->animate = BlessCross_Animate;
		effect->draw = BlessCross_Draw;
		effect->pmodel = PModel_Create(blesscrossModel, s_pAnimA, 256.0f);
		effect->pmodel->frame = blesscrossModel->sequences[0].first;
		VectorCopy(end, effect->pmodel->position);
		effect->pmodel->drawMode = DRAWMODE_ALPHA;
		effect->slot = 0;
		effect->scale = 0.1f;
		matrixFromVectors(start, end, effect->pmodel->basis);
		break;
	case EFX_PCYLINDER_YSPARK:
		s_pAnimA = FXC_GetItemData(FXC_YSPARK);
		effect->animate = PCylinder_Animate;
		effect->draw = PCylinder_Draw;
		effect->pmodel = PModel_Create(cylinderModel, s_pAnimA, 128.0f);
		effect->pmodel->frame = cylinderModel->sequences[0].first;
		VectorCopy(start, effect->pmodel->position);
		effect->pmodel->drawMode = DRAWMODE_ALPHA;
		effect->scale = 0.3f;
		matrixFromVectors(start, end, effect->pmodel->basis);
		break;
	case EFX_PCYLINDER_BSPARK:
		s_pAnimA = FXC_GetItemData(FXC_BSPARK);
		effect->animate = PCylinder_Animate;
		effect->draw = PCylinder_Draw;
		effect->pmodel = PModel_Create(cylinderModel, s_pAnimA, 128.0f);
		effect->pmodel->frame = cylinderModel->sequences[0].first;
		VectorCopy(start, effect->pmodel->position);
		effect->pmodel->drawMode = DRAWMODE_ALPHA;
		effect->scale = 0.3f;
		matrixFromVectors(start, end, effect->pmodel->basis);
		break;
	case EFX_PCYLINDER_GSPARK:
		s_pAnimA = FXC_GetItemData(FXC_GSPARK);
		effect->animate = PCylinder_Animate;
		effect->draw = PCylinder_Draw;
		effect->pmodel = PModel_Create(cylinderModel, s_pAnimA, 128.0f);
		effect->pmodel->frame = cylinderModel->sequences[0].first;
		VectorCopy(start, effect->pmodel->position);
		effect->pmodel->drawMode = DRAWMODE_ALPHA;
		effect->scale = 0.3f;
		matrixFromVectors(start, end, effect->pmodel->basis);
		break;
	case EFX_PCYLINDER_GBSPARK:
		s_pAnimA = FXC_GetItemData(FXC_GBSPARK);
		effect->animate = PCylinder_Animate;
		effect->draw = PCylinder_Draw;
		effect->pmodel = PModel_Create(cylinderModel, s_pAnimA, 128.0f);
		effect->pmodel->frame = cylinderModel->sequences[0].first;
		VectorCopy(start, effect->pmodel->position);
		effect->pmodel->drawMode = DRAWMODE_ALPHA;
		effect->scale = 0.3f;
		matrixFromVectors(start, end, effect->pmodel->basis);
		break;
	case EFX_PCYLINDER_PPSPARK:
		s_pAnimA = FXC_GetItemData(FXC_PPSPARK);
		effect->animate = PCylinder_Animate;
		effect->draw = PCylinder_Draw;
		effect->pmodel = PModel_Create(cylinderModel, s_pAnimA, 128.0f);
		effect->pmodel->frame = cylinderModel->sequences[0].first;
		VectorCopy(start, effect->pmodel->position);
		effect->pmodel->drawMode = DRAWMODE_ALPHA;
		effect->scale = 0.3f;
		matrixFromVectors(start, end, effect->pmodel->basis);
		break;
	case EFX_PCYLINDER_PRSPARK:
		s_pAnimA = FXC_GetItemData(FXC_PRSPARK);
		effect->animate = PCylinder_Animate;
		effect->draw = PCylinder_Draw;
		effect->pmodel = PModel_Create(cylinderModel, s_pAnimA, 128.0f);
		effect->pmodel->frame = cylinderModel->sequences[0].first;
		VectorCopy(start, effect->pmodel->position);
		effect->pmodel->drawMode = DRAWMODE_ALPHA;
		effect->scale = 0.3f;
		matrixFromVectors(start, end, effect->pmodel->basis);
		break;
	case EFX_PCYLINDER_PSPARK:
		effect->animate = PCylinder_Animate;
		effect->draw = PCylinder_Draw;
		s_pAnimA = FXC_GetItemData(FXC_PSPARK);
		effect->pmodel = PModel_Create(cylinderModel, s_pAnimA, 128.0f);
		effect->pmodel->frame = cylinderModel->sequences[0].first;
		VectorCopy(start, effect->pmodel->position);
		effect->pmodel->drawMode = DRAWMODE_ALPHA;
		effect->scale = 0.3f;
		matrixFromVectors(start, end, effect->pmodel->basis);
		break;
	case EFX_PCYLINDER_YGSPARK:
		s_pAnimA = FXC_GetItemData(FXC_YGSPARK);
		effect->animate = PCylinder_Animate;
		effect->draw = PCylinder_Draw;
		effect->pmodel = PModel_Create(cylinderModel, s_pAnimA, 128.0f);
		effect->pmodel->frame = cylinderModel->sequences[0].first;
		VectorCopy(start, effect->pmodel->position);
		effect->pmodel->drawMode = DRAWMODE_ALPHA;
		effect->scale = 0.3f;
		matrixFromVectors(start, end, effect->pmodel->basis);
		break;
	case EFX_PCYLINDER_RSPARK:
		s_pAnimA = FXC_GetItemData(FXC_RSPARK);
		effect->animate = PCylinder_Animate;
		effect->draw = PCylinder_Draw;
		effect->pmodel = PModel_Create(cylinderModel, s_pAnimA, 128.0f);
		effect->pmodel->frame = cylinderModel->sequences[0].first;
		VectorCopy(start, effect->pmodel->position);
		effect->pmodel->drawMode = DRAWMODE_ALPHA;
		effect->scale = 0.3f;
		matrixFromVectors(start, end, effect->pmodel->basis);
		break;
	case EFX_UNBCIRCLE:
		s_pAnimA = FXC_GetItemData(FXC_YGSPARK);
		effect->animate = UnBCircle_Animate;
		effect->draw = BCircle_Draw;
		effect->pmodel = PModel_Create(bcircleModel, s_pAnimA, 128.0f);
		effect->pmodel->frame = bcircleModel->sequences[0].last;
		VectorCopy(end, effect->pmodel->position);
		effect->pmodel->drawMode = DRAWMODE_ALPHA;
		matrixFromVectors(start, end, effect->pmodel->basis);
		break;
	case EFX_BCIRCLE:
		s_pAnimA = FXC_GetItemData(FXC_YGSPARK);
		effect->animate = BCircle_Animate;
		effect->draw = BCircle_Draw;
		effect->pmodel = PModel_Create(bcircleModel, s_pAnimA, 128.0f);
		effect->pmodel->frame = bcircleModel->sequences[0].first;
		VectorCopy(end, effect->pmodel->position);
		effect->pmodel->drawMode = DRAWMODE_ALPHA;
		matrixFromVectors(start, end, effect->pmodel->basis);
		break;
	case EFX_PCOLLAPSE:
		s_pAnimA = FXC_GetItemData(FXC_BSPARK);
		effect->animate = PCollapse_Animate;
		effect->draw = PCollapse_Draw;
		effect->pmodel = PModel_Create(collapseModel, s_pAnimA, 512.0f);
		effect->pmodel->frame = cylinderModel->sequences[0].first;
		VectorCopy(end, effect->pmodel->position);
		effect->pmodel->drawMode = DRAWMODE_ALPHA;
		effect->scale = 1;
		effect->size = 0.1f;
		effect->slot = 0;
		matrixFromVectors(start, end, effect->pmodel->basis);
		break;
	case EFX_SPARKBALL:
		effect->animate = Sparkball_Animate;
		effect->draw = Sparkball_Draw;
		break;
	case EFX_SPIKEBALL:
		effect->animate = Spikeball_Animate;
		effect->draw = Spikeball_Draw;
		effect->size = 768.0f;
		break;
	case EFX_CSPHERE:
		effect->animate = CSphere_Animate;
		effect->draw = CSphere_Draw;
		effect->object = GraphObj_Create(discModel);
		effect->object->flags |= OBJF_ALPHA;
		effect->object->frame = discModel->sequences[0].first;
		VectorCopy(start, effect->object->position);
		matrixFromVectors(start, end, effect->object->basis);
		effect->scale = 0.1f;
		break;
	case EFX_SKULL:
		effect->animate = Skull_Animate;
		effect->draw = Skull_Draw;
		effect->object = GraphObj_Create(skullModel);
		effect->object->frame = skullModel->sequences[0].first;
		VectorCopy(start, effect->object->position);
		matrixFromVectors(start, end, effect->object->basis);
		break;
	case EFX_FIST:
		effect->animate = Fist_Animate;
		effect->draw = Fist_Draw;
		effect->object = GraphObj_Create(fistModel);
		effect->object->frame = fistModel->sequences[0].first;
		VectorCopy(start, effect->object->position);
		matrixFromVectors(start, end, effect->object->basis);
		effect->size = 1024.0f;
		break;
	case EFX_LIGHTBEAM:
		effect->animate = LightBeam_Animate;
		effect->draw = LightBeam_Draw;
		if (length > maxDistance) {
			effect->target = -1;
			effect->distance = maxDistance;
		} else
			effect->distance = length;
		effect->elapsedTime = 0;
		effect->distance = length;
		break;
	case EFX_ZAP:
		effect->animate = Zap_Animate;
		effect->draw = Zap_Draw;
		effect->elapsedTime = 0;
		effect->distance = length;
		if (length > maxDistance) {
			effect->target = -1;
			effect->distance = maxDistance;
		} else
			effect->distance = length;
		break;
	case EFX_LIGHTNING:
		effect->animate = Lightning_Animate;
		effect->draw = Lightning_Draw;
		effect->elapsedTime = 0;
		effect->distance = length;
		if (length > maxDistance) {
			effect->target = -1;
			effect->distance = maxDistance;
		} else
			effect->distance = length;
		break;
	case EFX_DRAINLIFE:
		effect->animate = Lightning_Animate;
		effect->draw = Lightning_Draw;
		effect->elapsedTime = 0;
		effect->distance = length;
		if (length > maxDistance) {
			effect->target = -1;
			effect->distance = maxDistance;
		} else
			effect->distance = length;
		break;
	case EFX_FIREWALL:
		effect->animate = FireWall_Animate;
		effect->draw = FireWall_Draw;
		VectorCopy(end, effect->position);
		effect->time = g_fTime_CircleOfFire;
		effect->emitter = -1;
		setColor = 0;
		break;
	case EFX_REALFIRE:
		effect->animate = RealFire_Animate;
		effect->draw = RealFire_Draw;
		effect->distance = length;
		VectorCopy(end, effect->position);
		setColor = 0;
		break;
	case EFX_BURN:
		effect->animate = Burn_Animate;
		effect->draw = Burn_Draw;
		effect->object = GraphObj_Create(burnHoop);
		VectorCopy(start, effect->object->position);
		matrixFromVectors(start, end, effect->object->basis);
		burnHoop->parts->animations->frame = 0;
		break;
	case EFX_ER_EXPLOSION:
		effect->animate = ER_Explosion_Animate;
		effect->draw = ER_Explosion_Draw;
		VectorCopy(end, effect->position);
		break;
	case EFX_FL_EXPLOSION:
		effect->animate = FL_Explosion_Animate;
		effect->draw = FL_Explosion_Draw;
		VectorCopy(end, effect->position);
		break;
	case EFX_FB_EXPLOSION:
		effect->animate = FB_Explosion_Animate;
		effect->draw = FB_Explosion_Draw;
		VectorCopy(end, effect->position);
		break;
	case EFX_STAR_EXPLOSION:
		effect->animate = Star_Explosion_Animate;
		effect->draw = Star_Explosion_Draw;
		VectorCopy(end, effect->position);
		break;
	case EFX_BUBBLES:
		effect->animate = Bubbles_Animate;
		effect->draw = Bubbles_Draw;
		VectorCopy(end, effect->position);
		break;
	case EFX_PLASMA:
		effect->animate = Plasma_Animate;
		effect->draw = Plasma_Draw;
		VectorCopy(end, effect->position);
		break;
	case EFX_ROCKSTORM_EXP:
		effect->animate = RockStorm_ExpAnim;
		effect->draw = RockStorm_ExpDraw;
		VectorCopy(end, effect->position);
		break;
	case EFX_ICESTORM_EXP:
		effect->animate = IceStorm_ExpAnim;
		effect->draw = IceStorm_ExpDraw;
		VectorCopy(end, effect->position);
		break;
	case EFX_BLOODBATH_EXP: case EFX_DAZZLEBATH_EXP:
		effect->animate = BloodBath_ExpAnim;
		effect->draw = BloodBath_ExpDraw;
		VectorCopy(end, effect->position);
		break;
	case EFX_MAGICSHIELD:
		effect->animate = MagicShield_Animate;
		effect->draw = MagicShield_Draw;
		effect->time = g_fTime_MagicShield;
		VectorCopy(end, effect->position);
		effect->phase = 0;
		break;
	case EFX_TMASTER:
		effect->animate = TMaster_Animate;
		effect->draw = TMaster_Draw;
		VectorCopy(end, effect->position);
		effect->time = g_fTime_TwistedMaster;
		effect->phase = 0;
		effect->scale = -1;
		break;
	case EFX_PIXIE:
		effect->animate = Pixie_Animate;
		effect->draw = Pixie_Draw;
		VectorCopy(end, effect->position);
		effect->time = 0;
		effect->phase = 0;
		effect->scale = -1;
		break;
	case EFX_FREEZE:
		effect->animate = Freeze_Animate;
		effect->draw = Freeze_Draw;
		VectorCopy(end, effect->position);
		effect->time = 0;
		effect->phase = 0;
		break;
	case EFX_FIREDROP:
		effect->animate = FireDrop_Animate;
		effect->draw = FireDrop_Draw;
		VectorCopy(end, effect->position);
		effect->time = g_fTime_FlameDrop;
		effect->phase = 0;
		break;
	case EFX_BARREL_EXP: case EFX_CRATE_EXP:
		effect->animate = ExplodingModel_Animate;
		effect->draw = ExplodingModel_Draw;
		model = type == EFX_CRATE_EXP ? crateExpModel : barrelExpModel;
		effect->object = GraphObj_Create(model);
		effect->object->frame = model->sequences[0].first;
		VectorCopy(end, effect->object->position);
		effect->time = 0;
		Identity(effect->object->basis);
		break;
	case EFX_BLIND:
		effect->animate = Blind_Animate;
		effect->draw = Blind_Draw;
		effect->slot = 0;
		effect->position[0] = end[0];
		effect->position[1] = end[1] + 768.0f;
		effect->position[2] = end[2];
		break;
	case EFX_PARTICLECLOUD_GOLD: case EFX_PARTICLECLOUD_GREEN: case EFX_PARTICLECLOUD_BLUE: case EFX_PARTICLECLOUD_RED:
		effect->animate = ParticleCloud_Animate;
		effect->draw = ParticleCloud_Draw;
		effect->phase = 0;
		effect->slot = 0;
		effect->size = 1;
		break;
	case EFX_GASBALL_FIRE: case EFX_GASBALL_PAIN: case EFX_GASBALL_POIS: case EFX_GASBALL_ICE:
		effect->animate = GasBall_Animate;
		effect->draw = GasBall_Draw;
		effect->phase = 0;
		effect->slot = 0;
		effect->size = 0.5f;
		break;
	}

	if (setColor && effect->object)
		effect->object->ambient = -MAX_SHADE;
	effect->timer = 2000;
	effect->sourceAttach = -1;
	effect->targetAttach = -1;
	effect->startHeight = 0;
	effect->startDistance = 768.0f;
	VectorCopy(effect->direction, effect->originalDirection);
	effect->rotation[0] = effect->rotation[1] = effect->rotation[2] = 0;
	return effect;
}

void Effect_Destroy(Effect *effect)
{
	if (effect->object)
		GraphObj_Free(effect->object);
	if (effect->pmodel)
		PModel_Free(effect->pmodel);
	free(effect);
}

void FireBreath_Load(void)
{
}

void FireBreath_Free(void)
{
}

void IceBreath_Load(void)
{
}

void IceBreath_Free(void)
{
}

void PoisonBreath_Load(void)
{
}

void PoisonBreath_Free(void)
{
}

void FBomb_Load(void)
{
}

void FBomb_Free(void)
{
}

void StormSpell_Init(void)
{
	s_FireStorm_Model = EFXModel_Read("fireball.mdl");
	Model_AddAnimTex(s_FireStorm_Model, 0, 0, "efxgfx/fireball.ant");
	s_FireStorm_Alpha = Alpha_Load("efxgfx/fireglow.alf");
	g_FireStorm = calloc(1, sizeof(*g_FireStorm));
	g_FireStorm->object = GraphObj_Create(s_FireStorm_Model);
	g_FireStorm->type = EFX_FIRESTORM;
	g_FireStorm->object->ambient = -MAX_SHADE;

	s_RockStorm_Model = EFXModel_Read("meteor.mdl");
	Model_AddAnimTex(s_RockStorm_Model, 0, 0, "efxgfx/gfire.ant");
	g_RockStorm = calloc(1, sizeof(*g_RockStorm));
	g_RockStorm->object = GraphObj_Create(s_RockStorm_Model);
	g_RockStorm->type = EFX_ROCKSTORM;
	g_RockStorm->object->ambient = -MAX_SHADE;

	s_IceStorm_Model = EFXModel_Read("iceball.mdl");
	Model_AddAnimTex(s_IceStorm_Model, 0, 0, "efxgfx/ispray.ant");
	Model_AddAnimTex(s_IceStorm_Model, 0, 1, "efxgfx/iceball.ant");
	g_IceStorm = calloc(1, sizeof(*g_IceStorm));
	g_IceStorm->object = GraphObj_Create(s_IceStorm_Model);
	g_IceStorm->type = EFX_ICESTORM;
	g_IceStorm->object->ambient = -MAX_SHADE;

	s_BloodBath_Model = EFXModel_Read("bbath.mdl");
	Model_AddAnimTex(s_BloodBath_Model, 0, 0, "efxgfx/bbath.ant");
	g_BloodBath = calloc(1, sizeof(*g_BloodBath));
	g_BloodBath->object = GraphObj_Create(s_BloodBath_Model);
	g_BloodBath->type = EFX_BLOODBATH;
	g_BloodBath->object->ambient = -MAX_SHADE;

	g_DazzleBath = calloc(1, sizeof(*g_DazzleBath));
	g_DazzleBath->type = EFX_DAZZLEBATH;

	s_Viper_Model = EFXModel_Read("viper.mdl");
	g_Viper = calloc(1, sizeof(*g_Viper));
	g_Viper->object = GraphObj_Create(s_Viper_Model);
	g_Viper->type = EFX_BLOODBATH;
	g_Viper->object->ambient = -MAX_SHADE;

	fbirdModel = EFXModel_Read("gfdrag.mdl");
	g_IceRaven = calloc(1, sizeof(*g_IceRaven));
	g_IceRaven->object = GraphObj_Create(fbirdModel);
	g_IceRaven->type = EFX_ICERAVEN;
	g_IceRaven->object->ambient = -MAX_SHADE;
	StormSpell_Clear();
}

void StormSpell_Clear(void)
{
	memset(g_StormSpells, 0, sizeof(g_StormSpells));
	g_NumStormSpells = 0;
}

void StormSpell_Free(void)
{
	GraphObj_Free(g_FireStorm->object);
	free(g_FireStorm);
	g_FireStorm = 0;
	Model_Free(s_FireStorm_Model);
	s_FireStorm_Model = 0;
	Alpha_Free(s_FireStorm_Alpha);
	s_FireStorm_Alpha = 0;
	GraphObj_Free(g_RockStorm->object);
	free(g_RockStorm);
	g_RockStorm = 0;
	Model_Free(s_RockStorm_Model);
	s_RockStorm_Model = 0;
	GraphObj_Free(g_IceStorm->object);
	free(g_IceStorm);
	g_IceStorm = 0;
	Model_Free(s_IceStorm_Model);
	GraphObj_Free(g_BloodBath->object);
	free(g_BloodBath);
	free(g_DazzleBath);
	g_BloodBath = 0;
	g_DazzleBath = 0;
	Model_Free(s_BloodBath_Model);
	GraphObj_Free(g_Viper->object);
	free(g_Viper);
	g_Viper = 0;
	Model_Free(s_Viper_Model);
	GraphObj_Free(g_IceRaven->object);
	free(g_IceRaven);
	g_IceRaven = 0;
	Model_Free(fbirdModel);
}

void StormSpell_Animate(Fireball *storm)
{
	int i;

	if (storm->type == EFX_FIRESTORM) {
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			GraphObj_UpdateAnimTextures(storm->object);
			storm->object->frame++;
			if (storm->object->frame > s_FireStorm_Model->sequences[1].last)
				storm->object->frame = s_FireStorm_Model->sequences[1].first;
		}
	} else if (storm->type == EFX_ROCKSTORM) {
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			GraphObj_UpdateAnimTextures(storm->object);
			storm->object->frame++;
			if (storm->object->frame > s_RockStorm_Model->sequences[1].last)
				storm->object->frame = s_RockStorm_Model->sequences[1].first;
		}
	} else if (storm->type == EFX_ICESTORM) {
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			GraphObj_UpdateAnimTextures(storm->object);
			storm->object->frame++;
			if (storm->object->frame > s_IceStorm_Model->sequences[1].last)
				storm->object->frame = s_IceStorm_Model->sequences[1].first;
		}
	} else if (storm->type == EFX_BLOODBATH) {
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			GraphObj_UpdateAnimTextures(storm->object);
			storm->object->frame++;
			if (storm->object->frame > s_BloodBath_Model->sequences[1].last)
				storm->object->frame = s_BloodBath_Model->sequences[1].first;
		}
	} else if (storm->type == EFX_ICERAVEN) {
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			storm->object->frame += 3;
			if (storm->object->frame > fbirdModel->sequences[0].last)
				storm->object->frame = fbirdModel->sequences[0].first;
		}
	}
}

void FireBreath_Animate(void)
{
	int i, j, step;
	StormSpell *spell;
	Anim *animation;
	StormBit *p;

	for (i = 0; i < MAX_STORMSPELLS; i++) {
		if (!g_StormSpells[i].active)
			continue;
		spell = &g_StormSpells[i];
		switch (spell->type) {
		case EFX_FIREBREATH: case EFX_FIRECLOUD: case EFX_EXPLOSIONRING:
			animation = FXC_GetItemData(FXC_DRAGFIRE);
			break;
		case EFX_ICEBREATH: animation = FXC_GetItemData(FXC_DRAGICE); break;
		case EFX_POISONBREATH: case EFX_POISONCLOUD: animation = FXC_GetItemData(FXC_POIS); break;
		case EFX_SPORECLOUD: animation = FXC_GetItemData(FXC_PART_SPORE); break;
		default: continue;
		}
		spell->animTime += g_sysframetime;
		step = (int)floor(spell->animTime * 16.0f);
		if (step) {
			spell->animTime -= step / 16.0f;
			for (j = 0; j < MAX_STORMBITS; j++) {
				p = &spell->bits[j];
				if (p->flags & STORMF_ACTIVE) {
					p->frame += step;
					p->frame %= animation->nFrames;
				}
			}
		}
	}
}

void FireBomb_Animate(void)
{
	int i, j, step;
	Anim *head, *trail;
	StormSpell *spell;
	StormBit *bit;

	for (i = 0; i < MAX_STORMSPELLS; i++) {
		if (!g_StormSpells[i].active)
			continue;
		spell = &g_StormSpells[i];
		if (spell->type != EFX_FIREBOMB)
			continue;
		head = FXC_GetItemData(FXC_FBOMB);
		trail = FXC_GetItemData(FXC_DRAGFIRE);
		spell->animTime += g_sysframetime;
		step = (int)floor(spell->animTime * 16.0f);
		if (step) {
			spell->animTime -= step / 16.0f;
			for (bit = spell->bits, j = 0; j < MAX_STORMBITS; j++, bit++) {
				if (bit->flags & STORMF_ACTIVE) {
					bit->frame += step;
					if (j == 0)
						bit->frame %= head->nFrames;
					else
						bit->frame %= trail->nFrames;
				}
			}
		}
	}
}

static float FireBreath_GetSize(const StormSpell *spell, const StormBit *particle, int *opacity)
{
	float ratio, size;

	ratio = particle->age / particle->lifetime;
	if (ratio > 1.0f)
		ratio = 1.0f;
	size = (spell->endSize - spell->startSize) * ratio + spell->startSize;
	*opacity = (int)(ratio * 145.0f + 100.0f);
	return size;
}

static float FireCloud_GetSize(const StormSpell *spell, const StormBit *particle, int *opacity)
{
	float ratio, size;

	ratio = particle->lifetime / 1.5f;
	if (ratio > 1.0f)
		ratio = 1.0f;
	size = (spell->endSize - spell->startSize) * ratio + spell->startSize;
	*opacity = (int)(ratio * 145.0f + 100.0f);
	return size;
}

void StormSpell_Draw(Camera *camera)
{
	vec3_t view;
	Anim *animation;
	StormSpell *spell;
	mat3_t matrix;
	Fireball *model;
	StormBit *p;
	CardTexture *texture;
	int opacity, frame, i, j;
	float size, t;

	for (i = 0; i < MAX_STORMSPELLS; i++) {
		if (!g_StormSpells[i].active)
			continue;
		spell = &g_StormSpells[i];
		if (spell->type == EFX_FIREBREATH || spell->type == EFX_ICEBREATH || spell->type == EFX_POISONBREATH) {
			for (j = 0; j < MAX_STORMBITS; j++) {
				p = &spell->bits[j];
				if (!(p->flags & STORMF_ACTIVE))
					continue;
				VectorCopy(p->position, view);
				Camera_TransformVert(camera, view, view);
				if (p->flags & STORMF_FADE) {
					t = p->age / 1.5f;
					if (t > 1.0f)
						t = 1.0f;
					opacity = (int)(240.0f - 240.0f * t);
					size = (spell->startSize - spell->endSize) * t + spell->endSize;
				} else
					size = FireBreath_GetSize(spell, p, &opacity);
				if (spell->type == EFX_FIREBREATH)
					animation = FXC_GetItemData(FXC_DRAGFIRE);
				if (spell->type == EFX_ICEBREATH)
					animation = FXC_GetItemData(FXC_DRAGICE);
				if (spell->type == EFX_POISONBREATH)
					animation = FXC_GetItemData(FXC_POIS);
				if (g_CardFlag)
					s_vTex = &animation->textures[p->frame % animation->nFrames];
				drawSprite(view, &animation->bmps[p->frame % animation->nFrames],
				    size, size, camera, DRAWMODE_ALPHA, opacity);
			}
			continue;
		}
		if (spell->type == EFX_POISONCLOUD || spell->type == EFX_FIRECLOUD || spell->type == EFX_SPORECLOUD) {
			for (j = 0; j < MAX_STORMBITS; j++) {
				p = &spell->bits[j];
				if (!(p->flags & STORMF_ACTIVE))
					continue;
				VectorCopy(p->position, view);
				Camera_TransformVert(camera, view, view);
				if (p->flags & STORMF_FADE) {
					t = p->age / 1.5f;
					if (t > 1.0f)
						t = 1.0f;
					opacity = (int)(240.0f - 240.0f * t);
					size = (spell->startSize - spell->endSize) * t + spell->endSize;
				} else
					size = FireCloud_GetSize(spell, p, &opacity);
				if (spell->type == EFX_FIRECLOUD)
					animation = FXC_GetItemData(FXC_DRAGFIRE);
				else if (spell->type == EFX_POISONCLOUD)
					animation = FXC_GetItemData(FXC_POIS);
				else if (spell->type == EFX_SPORECLOUD)
					animation = FXC_GetItemData(FXC_PART_SPORE);
				if (g_CardFlag)
					s_vTex = &animation->textures[p->frame % animation->nFrames];
				drawSprite(view, &animation->bmps[p->frame % animation->nFrames],
				    size, size, camera, DRAWMODE_ALPHA, opacity);
			}
			continue;
		}
		if (spell->type == EFX_FIREBOMB) {
			p = &spell->bits[0];
			if (p->flags & STORMF_ACTIVE) {
				VectorCopy(p->position, view);
				Camera_TransformVert(camera, view, view);
				view[1] += 200.0f;
				animation = FXC_GetItemData(FXC_FBOMB);
				if (g_CardFlag)
					s_vTex = &animation->textures[p->frame % animation->nFrames];
				transVal = 255;
				drawSprite(view, &animation->bmps[p->frame % animation->nFrames],
				    400.0f, 400.0f, camera, DRAWMODE_MASKED, 255);
			}
			for (j = 1; j < MAX_STORMBITS; j++) {
				p = &spell->bits[j];
				if (!(p->flags & STORMF_ACTIVE))
					continue;
				VectorCopy(p->position, view);
				Camera_TransformVert(camera, view, view);
				animation = FXC_GetItemData(FXC_DRAGFIRE);
				if (g_CardFlag)
					s_vTex = &animation->textures[p->frame % animation->nFrames];
				opacity = (int)(240.0f * p->previous[0]);
				drawSprite(view, &animation->bmps[p->frame % animation->nFrames],
				    400.0f, 400.0f, camera, DRAWMODE_ALPHA, opacity);
			}
			continue;
		}
		if (spell->type == EFX_EXPLOSIONRING) {
			float alpha;
			t = spell->elapsed / spell->duration;
			if (t > 1.0f)
				t = 1.0f;
			for (j = 0; j < MAX_STORMBITS; j++) {
				p = &spell->bits[j];
				if (!(p->flags & STORMF_ACTIVE))
					continue;
				VectorCopy(p->position, view);
				Camera_TransformVert(camera, view, view);
				animation = FXC_GetItemData(FXC_DRAGFIRE);
				if (g_CardFlag) {
					CardTexture *ringTexture;
					int index = p->frame % animation->nFrames;
					ringTexture = animation->textures;
					ringTexture += index;
					s_vTex = ringTexture;
				}
				alpha = 1.0f - t;
				opacity = (int)(alpha * 240.0f);
				size = 768.0f * t + 300.0f;
				drawSprite(view, &animation->bmps[p->frame % animation->nFrames],
				    size, size, camera, DRAWMODE_ALPHA, opacity);
			}
			continue;
		}
		Mat3_Copy(matrix, spell->basis);
		switch (spell->type) {
		case EFX_FLAMESTRIKE: case EFX_FIRESTORM:
			model = g_FireStorm;
			break;
		case EFX_ROCKSTORM: case EFX_METEOR:
			model = g_RockStorm;
			matrix[0][0] = -matrix[0][0];
			matrix[0][1] = -matrix[0][1];
			matrix[0][2] = -matrix[0][2];
			matrix[2][0] = -matrix[2][0];
			matrix[2][1] = -matrix[2][1];
			matrix[2][2] = -matrix[2][2];
			break;
		case EFX_ICESTORM: case EFX_ICEBALL:
			model = g_IceStorm;
			matrix[0][0] = -matrix[0][0];
			matrix[0][1] = -matrix[0][1];
			matrix[0][2] = -matrix[0][2];
			matrix[2][0] = -matrix[2][0];
			matrix[2][1] = -matrix[2][1];
			matrix[2][2] = -matrix[2][2];
			break;
		case EFX_BLOODBATH:
			model = g_BloodBath;
			break;
		case EFX_DAZZLEBATH:
			model = g_DazzleBath;
			break;
		case EFX_VIPER:
			model = g_Viper;
			break;
		case EFX_ICERAVEN:
			model = g_IceRaven;
			break;
		default:
			return;
		}
		if (spell->type == EFX_ICESTORM || spell->type == EFX_FIRESTORM || spell->type == EFX_ROCKSTORM) {
			for (j = 0; j < MAX_STORMBITS; j++) {
				p = &spell->bits[j];
				if (!(p->flags & STORMF_ACTIVE))
					continue;
				VectorCopy(p->position, model->object->position);
				Mat3_Copy(model->object->basis, matrix);
				EFX_Model_Draw(model->object->model, camera, model->object);
			}
		} else if (spell->type == EFX_ICEBALL || spell->type == EFX_METEOR || spell->type == EFX_VIPER ||
		    spell->type == EFX_ICERAVEN || spell->type == EFX_FLAMESTRIKE) {
			p = &spell->bits[0];
			if (p->flags & STORMF_ACTIVE) {
				VectorCopy(p->position, model->object->position);
				Mat3_Copy(model->object->basis, matrix);
				EFX_Model_Draw(model->object->model, camera, model->object);
			}
			for (j = 1; j < MAX_STORMBITS; j++) {
				p = &spell->bits[j];
				if (!(p->flags & STORMF_ACTIVE))
					continue;
				VectorCopy(p->position, view);
				Camera_TransformVert(camera, view, view);
				switch (spell->type) {
				case EFX_ICERAVEN: case EFX_ICEBALL:
					animation = FXC_GetItemData(FXC_DRAGICE);
					break;
				case EFX_METEOR: case EFX_VIPER:
					animation = FXC_GetItemData(FXC_POIS);
					break;
				case EFX_FLAMESTRIKE:
					animation = FXC_GetItemData(FXC_PART_SMOKE);
					break;
				}
				if (g_CardFlag) {
					frame = p->frame % animation->nFrames;
					texture = animation->textures;
					texture += frame;
					s_vTex = texture;
				}
				opacity = (int)(240.0f * p->previous[0]);
				drawSprite(view, &animation->bmps[p->frame % animation->nFrames],
				    400.0f, 400.0f, camera, DRAWMODE_ALPHA, opacity);
			}
		}
	}
}

void StormSpell_New(int type, const vec3_t start, const vec3_t end, float rate,
	float startSize, float speed, float endSize, float duration, int id, int owner, int target, i16 flags)
{
	int slot;
	float distance;
	vec3_t offset, forward, cross, horizontal;
	StormSpell *spell = 0;

	if (g_NumStormSpells >= MAX_STORMSPELLS)
		return;
	for (slot = 0; slot < MAX_STORMSPELLS; slot++)
		if (!g_StormSpells[slot].active) {
			spell = &g_StormSpells[slot];
			break;
		}
	if (!spell)
		return;
	spell->type = type;
	VectorCopy(end, spell->damageCenter);
	VectorCopy(start, spell->center);
	spell->owner = owner;
	spell->spell = id;
	spell->target = target;
	spell->flags = flags;
	spell->rate = rate;
	spell->startSize = startSize;
	spell->speed = speed;
	spell->endSize = endSize;
	spell->duration = duration;
	memset(spell->bits, 0, sizeof(spell->bits));
	spell->count = 0;
	spell->elapsed = 0;
	spell->accum = 0;
	VectorSubtract(spell->center, spell->damageCenter, offset);
	offset[1] = 0;
	distance = VectorMagnitude(offset);
	if (distance > 5000.0f)
		distance = 5000.0f;
	VectorNormalize(offset);
	VectorScale(offset, 5000.0f, offset);
	VectorAdd(spell->damageCenter, offset, spell->center);
	spell->center[1] += 10000.0;
	CameraHit(gTerrain, end, spell->center, 0, 0, 0);
	VectorSubtract(spell->damageCenter, spell->center, forward);
	VectorNormalize(forward);
	horizontal[0] = forward[2];
	horizontal[1] = 0;
	horizontal[2] = -forward[0];
	CrossProduct(forward, horizontal, cross);
	VectorNormalize(cross);
	VectorCopy(horizontal, spell->basis[0]);
	VectorCopy(cross, spell->basis[1]);
	VectorCopy(forward, spell->basis[2]);
	spell->active = 1;
	g_NumStormSpells++;
}

void FireBreath_New(int type, const vec3_t start, const vec3_t end, float rate,
	float startSize, float speed, float endSize, float duration, int id, int owner, int target,
	i16 flags, int attachment)
{
	int slot;
	StormSpell *spell = 0;

	if (g_NumStormSpells < MAX_STORMSPELLS) {
		for (slot = 0; slot < MAX_STORMSPELLS; slot++)
			if (!g_StormSpells[slot].active) {
				spell = &g_StormSpells[slot];
				break;
			}
		if (spell) {
			spell->type = type;
			VectorCopy(end, spell->damageCenter);
			VectorCopy(start, spell->center);
			spell->owner = owner;
			spell->spell = id;
			spell->target = target;
			spell->flags = flags;
			spell->rate = rate;
			spell->startSize = startSize;
			spell->speed = speed;
			spell->endSize = endSize;
			spell->duration = duration;
			memset(spell->bits, 0, sizeof(spell->bits));
			spell->count = 0;
			spell->elapsed = 0;
			spell->accum = 0;
			spell->attachment = attachment;
			spell->animTime = 0;
			FireBreath_ReCalcEndPoints(spell);
			spell->sweepBack = 0;
			spell->sweep = 0;
			spell->time = 0;
			spell->arrived = 0;
			spell->active = 1;
			g_NumStormSpells++;
		}
	}
}

void FireCloud_New(int type, const vec3_t start, const vec3_t end, float rate,
	float startSize, float speed, float endSize, float duration, int id, int owner, int target,
	i16 flags, int clouds)
{
	int i;
	int slot;
	StormSpell *spell = 0;

	if (clouds > 1) {
		clouds--;
		for (i = 0; i < clouds; i++)
			FireCloud_New(type, start, end, rate, startSize, speed, endSize, duration,
			    id, owner, target, flags, 0);
	}
	if (g_NumStormSpells < MAX_STORMSPELLS) {
		for (slot = 0; slot < MAX_STORMSPELLS; slot++)
			if (!g_StormSpells[slot].active) {
				spell = &g_StormSpells[slot];
				break;
			}
		if (spell) {
			spell->type = type;
			VectorCopy(end, spell->damageCenter);
			VectorCopy(start, spell->center);
			spell->owner = owner;
			spell->spell = id;
			spell->target = target;
			spell->flags = flags;
			spell->rate = rate;
			spell->startSize = startSize;
			spell->speed = speed;
			spell->endSize = endSize;
			if (type == EFX_SPORECLOUD)
				spell->duration = g_fTime_SporeCloud;
			else
				spell->duration = g_fTime_GasClouds;
			memset(spell->bits, 0, sizeof(spell->bits));
			spell->count = 0;
			spell->elapsed = 0;
			spell->cloudTime = 0;
			spell->accum = 0;
			spell->animTime = 0;
			spell->attachment = clouds;
			spell->sweepBack = 0;
			spell->sweep = 0;
			VectorCopy(spell->center, spell->lateral);
			spell->time = 0;
			spell->arrived = 0;
			spell->active = 1;
			g_NumStormSpells++;
		}
	}
}

void FireBomb_New(int type, const vec3_t start, const vec3_t end, float rate,
	float startSize, float speed, float endSize, float duration, int id, int owner, int target,
	i16 flags, int attachment)
{
	StormBit *p;
	int slot;
	StormSpell *spell = 0;

	if (g_NumStormSpells < MAX_STORMSPELLS) {
		for (slot = 0; slot < MAX_STORMSPELLS; slot++)
			if (!g_StormSpells[slot].active) {
				spell = &g_StormSpells[slot];
				break;
			}
		if (spell) {
			spell->type = type;
			VectorCopy(end, spell->damageCenter);
			VectorCopy(start, spell->center);
			spell->owner = owner;
			spell->spell = id;
			spell->target = target;
			spell->flags = flags;
			spell->rate = rate;
			spell->startSize = startSize;
			spell->speed = speed;
			spell->endSize = endSize;
			spell->duration = duration;
			memset(spell->bits, 0, sizeof(spell->bits));
			spell->count = 0;
			spell->elapsed = 0;
			spell->accum = 0;
			spell->animTime = 0;
			spell->attachment = attachment;
			FireBreath_ReCalcEndPoints(spell);
			spell->sweepBack = 0;
			spell->sweep = 0;
			spell->time = 0;
			spell->arrived = 0;
			p = &spell->bits[0];
			p->flags = STORMF_ACTIVE;
			p->spell = spell->spell;
			p->owner = spell->owner;
			p->target = spell->target;
			p->age = 0;
			p->lifetime = spell->speed;
			p->frame = 0;
			VectorCopy(spell->center, p->position);
			VectorCopy(spell->center, p->previous);
			VectorSubtract(spell->damageCenter, spell->center, p->direction);
			VectorNormalize(p->direction);
			p->direction[1] -= 1.0f;
			VectorNormalize(p->direction);
			spell->active = 1;
			g_NumStormSpells++;
		}
	}
}

static int IceBall_HandleTrail(StormSpell *spell)
{
	int i, active = 0;
	StormBit *p;

	for (i = 1; i < MAX_STORMBITS; i++) {
		p = &spell->bits[i];
		if (p->flags & STORMF_ACTIVE) {
			active = 1;
			p->lifetime -= g_sysframetime;
			p->position[1] += p->age * g_sysframetime;
			if (p->lifetime < 0)
				p->lifetime = 0;
			p->previous[0] = p->lifetime / 1.5f;
			if (p->lifetime == 0) {
				p->flags = 0;
				spell->count--;
			}
		}
	}
	return active;
}

static void IceBall_CreateTrail(StormSpell *spell)
{
	int i, j, count;
	float distance;
	vec3_t direction;
	StormBit *main, *p;
	Anim *animation = 0;

	switch (spell->type) {
	case EFX_ICERAVEN: case EFX_ICEBALL: animation = FXC_GetItemData(FXC_DRAGICE); break;
	case EFX_METEOR: case EFX_VIPER: animation = FXC_GetItemData(FXC_POIS); break;
	case EFX_FLAMESTRIKE: animation = FXC_GetItemData(FXC_PART_SMOKE); break;
	}
	spell->accum += g_sysframetime;
	count = (int)floor(spell->accum * 10.0f);
	if (!count)
		return;
	spell->accum -= count * 0.1f;
	main = &spell->bits[0];
	for (j = 0; j < count; j++) {
		p = 0;
		for (i = 1; i < MAX_STORMBITS; i++) {
			if (!(spell->bits[i].flags & STORMF_ACTIVE)) {
				p = &spell->bits[i];
				break;
			}
		}
		if (!p)
			continue;
		VectorSubtract(main->previous, main->position, direction);
		VectorNormalize(direction);
		distance = j * 0.1f * main->lifetime;
		if (spell->type == EFX_ICERAVEN)
			distance += 256.0f;
		VectorScale(direction, distance, direction);
		VectorAdd(main->position, direction, p->position);
		p->previous[0] = 1;
		p->age = 64.0f;
		p->flags = STORMF_ACTIVE;
		p->frame = Random(animation->nFrames);
		if (p->frame >= animation->nFrames)
			p->frame = animation->nFrames - 1;
		p->direction[0] = p->direction[2] = 0;
		p->direction[1] = 1;
		p->lifetime = 1.5f;
	}
}

void IceBall_New(int type, const vec3_t start, const vec3_t end, float rate,
	float startSize, float speed, float endSize, float duration, int id, int owner, int target,
	i16 flags, int attachment)
{
	StormBit *p;
	int slot;
	vec3_t horizontal, forward, cross;
	StormSpell *spell = 0;

	if (g_NumStormSpells < MAX_STORMSPELLS) {
		for (slot = 0; slot < MAX_STORMSPELLS; slot++)
			if (!g_StormSpells[slot].active) {
				spell = &g_StormSpells[slot];
				break;
			}
		if (spell) {
			spell->type = type;
			VectorCopy(end, spell->damageCenter);
			VectorCopy(start, spell->center);
			spell->owner = owner;
			spell->spell = id;
			spell->target = target;
			spell->flags = flags;
			spell->rate = rate;
			spell->startSize = startSize;
			spell->speed = speed;
			spell->endSize = endSize;
			spell->duration = duration;
			memset(spell->bits, 0, sizeof(spell->bits));
			spell->count = 0;
			spell->elapsed = 0;
			spell->accum = 0;
			spell->animTime = 0;
			spell->attachment = attachment;
			FireBreath_ReCalcEndPoints(spell);
			spell->sweepBack = 0;
			spell->sweep = 0;
			spell->time = 0;
			spell->arrived = 0;
			p = &spell->bits[0];
			p->flags = STORMF_ACTIVE;
			p->spell = spell->spell;
			p->owner = spell->owner;
			p->target = spell->target;
			p->age = spell->speed;
			p->lifetime = spell->speed;
			p->frame = 0;
			VectorCopy(spell->center, p->position);
			VectorCopy(spell->center, p->previous);
			VectorSubtract(spell->damageCenter, spell->center, p->direction);
			VectorNormalize(p->direction);
			VectorSubtract(spell->damageCenter, spell->center, forward);
			VectorNormalize(forward);
			horizontal[0] = forward[2];
			horizontal[1] = 0;
			horizontal[2] = -forward[0];
			CrossProduct(forward, horizontal, cross);
			VectorNormalize(cross);
			VectorCopy(horizontal, spell->basis[0]);
			VectorCopy(cross, spell->basis[1]);
			VectorCopy(forward, spell->basis[2]);
			spell->active = 1;
			g_NumStormSpells++;
		}
	}
}

static int IceBall_Handle(StormSpell *spell)
{
	int active = 0, target, hit, wasHit, area;
	vec3_t step, start, end, orientation[3];
	StormBit *p;
	float distance;

	if (spell->type != EFX_ICEBALL && spell->type != EFX_METEOR && spell->type != EFX_VIPER &&
	    spell->type != EFX_ICERAVEN && spell->type != EFX_FLAMESTRIKE)
		return 0;
	p = spell->bits;
	if (p->flags & STORMF_ACTIVE) {
		active = 1;
		wasHit = 1;
		if (!(p->flags & STORMF_HIT)) {
			VectorCopy(p->position, p->previous);
			VectorCopy(spell->basis[2], step);
			distance = p->age * g_sysframetime;
			VectorScale(step, distance, step);
			VectorAdd(p->position, step, p->position);
			wasHit = 0;
			area = InBSPArea(p->position);
			if (area == -1)
				area = InBSPBounds(gTerrain, p->position);
			if (area != -1) {
				hit = CameraHit(gTerrain, p->previous, p->position, 0, 0, 0) & COLLIDE_HIT;
				if ((g_EFXFlags[spell->type] & EFXKIND_WATER) && IsLiquid(p->position)) {
					hit |= CameraHitWater(gTerrain, p->previous, p->position, 0, 0, 0, 0) & COLLIDE_HIT;
					if (hit)
						p->flags |= STORMF_WATER;
				}
				if (hit)
					p->flags |= STORMF_HIT;
			} else {
				VectorCopy(p->position, step);
				Terrain_AdjustBase(gTerrain, step, 0);
				if (step[1] > p->position[1])
					p->flags |= STORMF_HIT;
				if (SM_TreeWall_Collide(p->position))
					p->flags |= STORMF_HIT;
				else {
					hit = CameraHit(gTerrain, p->previous, p->position, 0, 0, 0) & COLLIDE_HIT;
					if ((g_EFXFlags[spell->type] & EFXKIND_WATER) && IsLiquid(p->position)) {
						hit |= CameraHitWater(gTerrain, p->previous, p->position, 0, 0, 0, 0) & COLLIDE_HIT;
						if (hit)
							p->flags |= STORMF_WATER;
					}
					if (hit)
						p->flags |= STORMF_HIT;
				}
			}
			VectorCopy(p->position, end);
			VectorCopy(p->previous, start);
			target = SM_Model_Collide(0, start, end, p->owner, p->target, 0);
			if (target != -1) {
				if (target == -2)
					p->target = -1;
				else
					p->target = target;
				p->flags |= STORMF_HIT;
				goto impact;
			}
		}
		SpellEff_AddDynamicLight(p->position);
impact:
		if (!wasHit && (p->flags & STORMF_HIT)) {
			if (p->flags & STORMF_WATER) {
				p->spell = -1;
				jp_CreateEmitter(JPE_STEAM, p->position, s_nullvec, FXC_PART_SMOKE, -1, -1, 1.0f, 0);
				VectorCopy(p->position, step);
				step[1] += 32.0f;
				jp_CreateEmitter(JPE_SPLASH, step, s_nullvec, FXC_PART_WATERDRP, -1, -1, 1.0f, 0);
				Audio__WavePlay_Ex(sfxHandle[SFX_SPLASH], 0, SFXKIND_POINT, -1, step);
			} else {
				if (p->spell != -1) {
					if (!gMultiPlayer || gController)
						SpellCollide(p->spell, p->owner, p->target, p->position);
					p->spell = -1;
				}
				switch (spell->type) {
				case EFX_ICERAVEN: case EFX_ICEBALL:
					EFX_Init(gCamera, EFX_ICESTORM_EXP, p->previous, orientation, p->previous, -1, -1, -1, 0, -1);
					break;
				case EFX_METEOR: case EFX_VIPER:
					EFX_Init(gCamera, EFX_ROCKSTORM_EXP, p->previous, orientation, p->previous, -1, -1, -1, 0, -1);
					break;
				case EFX_FLAMESTRIKE:
					EFX_Init(gCamera, EFX_FB_EXPLOSION, p->previous, orientation, p->previous, -1, -1, -1, 0, -1);
					jp_CreateEmitter(JPE_SPARKS, p->previous, s_nullvec, FXC_PART_GPULSE, -1, -1, 1.0f, 0);
					break;
				}
			}
		}
		if (p->flags & STORMF_HIT) {
			p->flags = 0;
			spell->count--;
		} else
			IceBall_CreateTrail(spell);
	}
	active |= IceBall_HandleTrail(spell);
	return active;
}

void StormSpell_CreateBits(StormSpell *spell)
{
	int angle, count, i, j;
	StormBit *p;
	float distance;
	vec3_t offset;

	if (spell->count >= MAX_STORMBITS || spell->rate <= 0)
		return;
	spell->accum += g_sysframetime;
	count = (int)floor(spell->accum / spell->rate);
	if (!count)
		return;
	spell->accum -= count * spell->rate;
	for (i = 0; i < count; i++) {
		p = 0;
		for (j = 0; j < MAX_STORMBITS; j++) {
			if (!(spell->bits[j].flags & STORMF_ACTIVE)) {
				p = &spell->bits[j];
				break;
			}
		}
		if (!p)
			return;
		angle = Random(1023);
		distance = Random((int)spell->endSize);
		offset[0] = gSin[angle];
		offset[1] = 0;
		offset[2] = gCos[angle];
		VectorScale(offset, distance, offset);
		VectorAdd(spell->center, offset, p->position);
		CameraHit(gTerrain, spell->damageCenter, p->position, 0, 0, 0);
		VectorCopy(p->position, p->previous);
		p->age = Random((int)(spell->speed - spell->startSize)) + spell->startSize;
		p->flags = STORMF_ACTIVE;
		p->spell = spell->spell;
		p->owner = spell->owner;
		p->target = spell->target;
		spell->count++;
	}
}

void FireBreath_CreateBits(StormSpell *spell)
{
	float distance, step, length;
	vec3_t offset, dir;
	long j;
	StormBit *p;
	Anim *animation;
	int i, count;

	if (spell->count >= MAX_STORMBITS || spell->rate <= 0)
		return;
	spell->accum += g_sysframetime;
	count = (int)floor(spell->accum / spell->rate);
	if (!count)
		return;
	spell->accum -= count * spell->rate;
	step = g_sysframetime * 1024.0f;
	if (spell->sweepBack)
		step = -step;
	spell->sweep += step;
	if (spell->sweep <= -512.0f) {
		spell->sweep += -512.0f - spell->sweep;
		spell->sweepBack = 0;
		if (spell->sweep > 512.0f)
			spell->sweep = 512.0f;
	} else if (spell->sweep >= 512.0f) {
		spell->sweep -= spell->sweep - 512.0f;
		spell->sweepBack = 1;
		if (spell->sweep < -512.0f)
			spell->sweep = -512.0f;
	}
	VectorScale(spell->lateral, spell->sweep, offset);
	VectorAdd(offset, spell->damageCenter, offset);
	VectorSubtract(offset, spell->center, dir);
	distance = VectorMagnitude(dir);
	VectorNormalize(dir);
	distance *= 0.75f;
	for (i = 0; i < count; i++) {
		p = 0;
		for (j = 0; j < MAX_STORMBITS; j++) {
			if (!(spell->bits[j].flags & STORMF_ACTIVE)) {
				p = &spell->bits[j];
				break;
			}
		}
		if (!p)
			return;
		length = i * spell->rate * spell->speed;
		VectorScale(dir, length, p->direction);
		VectorAdd(p->direction, spell->center, p->position);
		VectorCopy(p->position, p->previous);
		p->age = 0;
		if (spell->type == EFX_FIREBREATH)
			animation = FXC_GetItemData(FXC_DRAGFIRE);
		else if (spell->type == EFX_ICEBREATH)
			animation = FXC_GetItemData(FXC_DRAGICE);
		else if (spell->type == EFX_POISONBREATH)
			animation = FXC_GetItemData(FXC_POIS);
		p->frame = Random(animation->nFrames);
		if (p->frame >= animation->nFrames)
			p->frame = animation->nFrames - 1;
		VectorCopy(dir, p->direction);
		p->lifetime = distance;
		p->flags = STORMF_ACTIVE;
		p->spell = spell->spell;
		p->owner = spell->owner;
		p->target = spell->target;
		spell->count++;
	}
}

void FireCloud_CreateBits(StormSpell *spell)
{
	long j;
	int i, angle, count, radius;
	Anim *animation;
	StormBit *p;
	float distance, scatter;
	vec3_t offset, dir;

	if (spell->count >= MAX_STORMBITS || spell->rate <= 0)
		return;
	spell->accum += g_sysframetime;
	count = (int)floor(spell->accum / spell->rate);
	if (!count)
		return;
	spell->accum -= count * spell->rate;
	if (spell->elapsed >= 3.0f)
		scatter = 1;
	else {
		scatter = spell->elapsed / 3.0f;
		if (scatter < 0)
			scatter = 0;
	}
	scatter *= 1200.0f;
	if (!spell->arrived) {
		FireCloud_ReCalcEndPoints(spell);
		VectorSubtract(spell->damageCenter, spell->lateral, dir);
		if (VectorMagnitude(dir) < 1024.0f) {
			VectorCopy(spell->damageCenter, spell->lateral);
			spell->arrived = 1;
		}
		if (VectorCompare(dir, s_nullvec)) {
			VectorCopy(spell->damageCenter, spell->lateral);
		} else {
			VectorNormalize(dir);
			VectorScale(dir, g_sysframetime * 4096.0f, dir);
			VectorAdd(dir, spell->lateral, spell->lateral);
		}
	}
	for (i = 0; i < count; i++) {
		p = 0;
		for (j = 0; j < MAX_STORMBITS; j++) {
			if (!(spell->bits[j].flags & STORMF_ACTIVE)) {
				p = &spell->bits[j];
				break;
			}
		}
		if (!p)
			return;
		angle = Random(1023);
		radius = Random((int)scatter);
		offset[0] = gSin[angle];
		offset[1] = 0;
		offset[2] = gCos[angle];
		VectorScale(offset, radius, offset);
		VectorAdd(spell->lateral, offset, p->position);
		p->position[1] += 200.0f - Random(400);
		offset[0] = offset[2] = 0;
		offset[1] = 1;
		distance = i * spell->rate * spell->speed;
		VectorScale(offset, distance, p->direction);
		VectorAdd(p->direction, p->position, p->position);
		VectorCopy(p->position, p->previous);
		switch (spell->type) {
		case EFX_FIRECLOUD: animation = FXC_GetItemData(FXC_DRAGFIRE); break;
		case EFX_POISONCLOUD: animation = FXC_GetItemData(FXC_POIS); break;
		case EFX_SPORECLOUD: animation = FXC_GetItemData(FXC_PART_SPORE); break;
		default: return;
		}
		p->frame = Random(animation->nFrames);
		if (p->frame >= animation->nFrames)
			p->frame = animation->nFrames - 1;
		VectorCopy(offset, p->direction);
		p->lifetime = 0;
		p->age = 0;
		p->flags = STORMF_ACTIVE;
		p->spell = spell->spell;
		p->owner = spell->owner;
		p->target = spell->target;
		spell->count++;
	}
}

int StormSpell_HandleBits(StormSpell *spell)
{
	int target, wasHit, hit, area, i;
	int active = 0;
	vec3_t orientation[3], step, start, end;
	StormBit *p;
	float distance;

	for (i = 0; i < MAX_STORMBITS; i++) {
		p = &spell->bits[i];
		if (!(p->flags & STORMF_ACTIVE))
			continue;
		active = 1;
		wasHit = 1;
		if (!(p->flags & STORMF_HIT)) {
			VectorCopy(p->position, p->previous);
			VectorCopy(spell->basis[2], step);
			distance = p->age * g_sysframetime;
			VectorScale(step, distance, step);
			VectorAdd(p->position, step, p->position);
			wasHit = 0;
			VectorCopy(p->position, end);
			VectorCopy(p->previous, start);
			target = SM_Model_Collide(0, start, end, p->owner, p->target, 0);
			if (target != -1) {
				if (target == -2)
					p->target = -1;
				else
					p->target = target;
				p->flags |= STORMF_HIT;
			} else {
				area = InBSPArea(p->position);
				if (area == -1)
					area = InBSPBounds(gTerrain, p->position);
				if (area != -1) {
					if ((hit = CameraHit(gTerrain, p->previous, p->position, 0, 0, 0) & COLLIDE_HIT) != 0)
						p->flags |= STORMF_HIT;
				} else {
					VectorCopy(p->position, step);
					Terrain_AdjustBase(gTerrain, step, 0);
					if (step[1] > p->position[1])
						p->flags |= STORMF_HIT;
					if (SM_TreeWall_Collide(p->position))
						p->flags |= STORMF_HIT;
					else if ((hit = CameraHit(gTerrain, p->previous, p->position, 0, 0, 0) & COLLIDE_HIT) != 0)
						p->flags |= STORMF_HIT;
				}
			}
		}
		if (!wasHit && (p->flags & STORMF_HIT)) {
			if (p->spell != -1) {
				if (!gMultiPlayer || gController) {
					if (spell->type == EFX_DAZZLEBATH && spell->spell != -1) {
						SpellCollide(spell->spell, p->owner, p->target, spell->damageCenter);
						spell->spell = -1;
					} else if (spell->type != EFX_DAZZLEBATH)
						SpellCollide(p->spell, p->owner, p->target, p->position);
				}
				p->spell = -1;
			}
			switch (spell->type) {
			case EFX_FIRESTORM:
				EFX_Init(gCamera, EFX_FB_EXPLOSION, p->previous, orientation, p->previous, -1, -1, -1, 0, -1);
				jp_CreateEmitter(JPE_SMOKE, p->previous, s_nullvec, FXC_PART_SMOKE, -1, -1, 1.0f, 0);
				break;
			case EFX_ROCKSTORM:
				EFX_Init(gCamera, EFX_ROCKSTORM_EXP, p->previous, orientation, p->previous, -1, -1, -1, 0, -1);
				jp_CreateEmitter(JPE_CLOUD, p->previous, s_nullvec, FXC_POIS, -1, -1, 1.0f, 0);
				break;
			case EFX_ICESTORM:
				EFX_Init(gCamera, EFX_ICESTORM_EXP, p->previous, orientation, p->previous, -1, -1, -1, 0, -1);
				jp_CreateEmitter(JPE_CLOUD, p->previous, s_nullvec, FXC_DRAGICE, -1, -1, 1.0f, 0);
				break;
			case EFX_BLOODBATH:
				jp_CreateEmitter(JPE_BLOODBATH, p->position, s_nullvec, -1, -1, -1, 1.0f, 0);
				EFX_Init(gCamera, EFX_BLOODBATH_EXP, p->previous, orientation, p->previous, -1, -1, -1, 0, -1);
				break;
			case EFX_DAZZLEBATH:
				jp_CreateEmitter(JPE_DAZZLEBATH, p->position, s_nullvec, -1, -1, -1, 1.0f, 0);
				EFX_Init(gCamera, EFX_DAZZLEBATH_EXP, p->previous, orientation, p->previous, -1, -1, -1, 0, -1);
				break;
			}
		}
		if (p->flags & STORMF_HIT) {
			p->flags = 0;
			spell->count--;
		}
	}
	return active;
}

static void FireBreath_NewDirVec(vec3_t dir)
{
	VectorInverse(dir);
	dir[0] += Random(1024) - 512;
	dir[1] += Random(512);
	dir[2] += Random(1024) - 512;
	VectorNormalize(dir);
}

int FireBreath_HandleBits(StormSpell *spell)
{
	vec3_t step;
	float distance;
	StormBit *p;
	vec3_t start, end;
	int active, wasHit, collision, target, i;

	active = 0;
	if (spell->type != EFX_FIREBREATH && spell->type != EFX_ICEBREATH && spell->type != EFX_POISONBREATH)
		return 0;
	for (i = 0; i < MAX_STORMBITS; i++) {
		p = &spell->bits[i];
		if (!(p->flags & STORMF_ACTIVE))
			continue;
		active = 1;
		wasHit = 1;
		if (p->flags & STORMF_FADE) {
			distance = g_sysframetime * 1024.0f;
			VectorCopy(p->position, p->previous);
			p->age += g_sysframetime;
			VectorCopy(p->direction, step);
			VectorScale(step, distance, step);
			VectorAdd(p->position, step, p->position);
		} else if (!(p->flags & STORMF_HIT)) {
			VectorCopy(p->position, p->previous);
			VectorCopy(p->direction, step);
			distance = spell->speed * g_sysframetime;
			VectorScale(step, distance, step);
			VectorAdd(p->position, step, p->position);
			p->age += distance;
			wasHit = 0;
			VectorCopy(p->position, end);
			VectorCopy(p->previous, start);
			target = SM_Model_Collide(0, start, end, p->owner, p->target, 0);
			if (target != -1) {
				if (target == -2)
					p->target = -1;
				else
					p->target = target;
				p->flags |= STORMF_HIT;
			} else {
				collision = InBSPArea(p->position);
				if (collision == -1)
					collision = InBSPBounds(gTerrain, p->position);
				if (collision != -1) {
					if ((collision = CameraHit(gTerrain, p->previous, p->position, 0, 0, 0) & COLLIDE_HIT) != 0) {
						p->target = -1;
						p->flags |= STORMF_HIT;
					}
				} else {
					VectorCopy(p->position, step);
					Terrain_AdjustBase(gTerrain, step, 0);
					if (step[1] > p->position[1])
						p->flags |= STORMF_HIT;
					if (SM_TreeWall_Collide(p->position))
						p->flags |= STORMF_HIT;
					else if ((collision = CameraHit(gTerrain, p->previous, p->position, 0, 0, 0) & COLLIDE_HIT) != 0) {
						p->target = -1;
						p->flags |= STORMF_HIT;
					}
				}
			}
		}
		if (!wasHit && (p->flags & STORMF_HIT) && p->spell != -1 && p->target >= 0) {
			if (!gMultiPlayer || gController)
				SpellCollideAccum(p->spell, p->owner, p->target, p->position, spell->rate, spell->duration);
			p->spell = -1;
		}
		if (p->flags & STORMF_HIT) {
			FireBreath_NewDirVec(p->direction);
			p->flags &= ~(STORMF_HIT | STORMF_FADE);
			p->flags |= STORMF_FADE;
			p->age = 0;
		} else if ((p->flags & STORMF_FADE) && p->age >= 1.5f) {
			p->flags = 0;
			spell->count--;
		}
	}
	return active;
}

static void jp_ApplyRadialDamage(StormSpell *spell)
{
	float distance, reach;
	GraphObj *node;
	int z, height, low, high, actor, x, oz, ox;
	vec3_t delta, base;

	if (spell->spell == -1 || (gMultiPlayer && !gController))
		return;
	OListXZ(spell->damageCenter, &ox, &oz);
	for (z = oz - 1; z <= oz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = ox - 1; x <= ox + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			for (node = OListHeadXZ(x, z); node; node = FindOListNext(node)) {
				if (!(node->objID & OBJID_MONSTER) || node->rot)
					continue;
				actor = node->objID & OBJID_INDEX;
				if (!gMonster[actor].active || gMonster[actor].status >= STATUS_DEAD)
					continue;
				VectorCopy(gMonster[actor].position, base);
				high = (int)(base[1] - (spell->damageCenter[1] + 1200.0f));
				if (high < 0)
					high = 0;
				low = (int)(spell->damageCenter[1] - (base[1] + gMonster[actor].height));
				if (low < 0)
					low = 0;
				if (low > high)
					height = low;
				else
					height = high;
				base[1] = spell->damageCenter[1];
				VectorSubtract(spell->damageCenter, base, delta);
				distance = VectorMagnitude(delta);
				if (distance < 1200.0f && height < 1200) {
					reach = distance > height ? distance : height;
					SpellCollideAccum(spell->spell, spell->owner, actor, spell->damageCenter,
					    reach, spell->duration);
				}
			}
		}
	}
}

int FireCloud_HandleBits(StormSpell *spell)
{
	int i, active = 0;
	vec3_t velocity;
	float distance;
	StormBit *p;

	jp_ApplyRadialDamage(spell);
	for (i = 0; i < MAX_STORMBITS; i++) {
		p = &spell->bits[i];
		if (p->flags & STORMF_ACTIVE) {
			active = 1;
			if (p->flags & STORMF_FADE) {
				VectorCopy(p->position, p->previous);
				p->age += g_sysframetime;
				distance = g_sysframetime * 1024.0f;
				VectorCopy(p->direction, velocity);
				VectorScale(velocity, distance, velocity);
				VectorAdd(p->position, velocity, p->position);
				if (p->age >= 1.5f) {
					p->flags = 0;
					spell->count--;
				}
			} else {
				p->lifetime += g_sysframetime;
				if (p->lifetime >= 1.5f) {
					p->age = 0;
					p->flags |= STORMF_FADE;
				}
			}
		}
	}
	return active;
}

static void FireBomb_CreateTrail(StormSpell *spell)
{
	int i, j, count;
	vec3_t direction;
	StormBit *main, *p;
	Anim *animation;
	float distance;

	animation = FXC_GetItemData(FXC_DRAGFIRE);
	spell->accum += g_sysframetime;
	count = floor(spell->accum * 10.0f);
	if (!count)
		return;
	spell->accum -= count * 0.1f;
	main = spell->bits;
	for (j = 0; j < count; j++) {
		p = 0;
		for (i = 1; i < MAX_STORMBITS; i++) {
			if (!(spell->bits[i].flags & STORMF_ACTIVE)) {
				p = &spell->bits[i];
				break;
			}
		}
		if (!p)
			continue;
		VectorSubtract(main->previous, main->position, direction);
		VectorNormalize(direction);
		distance = j * 0.1f * main->lifetime;
		VectorScale(direction, distance, direction);
		VectorAdd(direction, main->position, p->position);
		p->previous[0] = 1;
		p->age = 1024.0f;
		p->flags = STORMF_ACTIVE;
		p->frame = Random(animation->nFrames);
		if (p->frame >= animation->nFrames)
			p->frame = animation->nFrames - 1;
		p->direction[0] = p->direction[2] = 0;
		p->direction[1] = 1;
		p->lifetime = 1.5f;
	}
}

int FireBomb_HandleTrail(StormSpell *spell)
{
	int i, active = 0;
	StormBit *p;

	for (i = 1; i < MAX_STORMBITS; i++) {
		p = &spell->bits[i];
		if (p->flags & STORMF_ACTIVE) {
			active = 1;
			p->lifetime -= g_sysframetime;
			p->position[1] += p->age * g_sysframetime;
			if (p->lifetime < 0)
				p->lifetime = 0;
			p->previous[0] = p->lifetime / 1.5f;
			if (p->lifetime == 0) {
				p->flags = 0;
				spell->count--;
			}
		}
	}
	return active;
}

int FireBomb_Bouncing(StormSpell *spell)
{
	int active = 0;
	int wasHit, target, area, wall;
	vec3_t orientation[3], start, end, step;
	StormBit *p;
	float distance, fraction;

	if (spell->type != EFX_FIREBOMB)
		return 0;
	p = spell->bits;
	if (p->flags & STORMF_ACTIVE) {
		active = 1;
		wasHit = 1;
		if (!(p->flags & STORMF_HIT)) {
			wasHit = 0;
			VectorCopy(p->position, p->previous);
			VectorCopy(p->direction, step);
			distance = p->lifetime * g_sysframetime;
			VectorScale(step, distance, step);
			VectorAdd(p->position, step, p->position);
			p->position[1] -= pl_gravity * 100.0f * p->age * p->age * g_sysframetime;
			p->age += g_sysframetime;
			fraction = 1.0f - spell->elapsed / spell->duration;
			p->lifetime = spell->speed * fraction * 2.0f;
			if (p->lifetime > spell->speed)
				p->lifetime = spell->speed;
			VectorCopy(p->position, end);
			VectorCopy(p->previous, start);
			target = SM_Model_Collide(0, start, end, p->owner, p->target, 0);
			if (target != -1) {
				if (target == -2)
					p->target = -1;
				else
					p->target = target;
				p->flags |= STORMF_HIT;
			} else if (spell->elapsed >= spell->duration) {
				p->target = -1;
				p->flags |= STORMF_HIT;
			} else {
				area = InBSPArea(p->position);
				if (area == -1)
					area = InBSPBounds(gTerrain, p->position);
				wall = CameraHit(gTerrain, p->previous, p->position, 1, 0, 0) & COLLIDE_HIT;
				if (area == -1)
					Terrain_AdjustBase(gTerrain, p->position, 0);
				if (wall) {
					FireBreath_ReCalcEndPoints(spell);
					VectorSubtract(spell->damageCenter, p->position, p->direction);
					VectorNormalize(p->direction);
					p->direction[1] += fraction;
					VectorNormalize(p->direction);
					p->age = 0;
				}
			}
		}
		if (!wasHit && (p->flags & STORMF_HIT)) {
			if (p->spell != -1) {
				if (!gMultiPlayer || gController)
					SpellCollide(p->spell, p->owner, p->target, p->position);
				p->spell = -1;
			}
			Explosion_SetBase(p->position, p->target);
			EFX_Init(gCamera, EFX_FB_EXPLOSION, p->position, orientation, p->position, -1, -1, -1, 0, -1);
			jp_CreateEmitter(JPE_EXPLOSION, p->position, s_nullvec, -1, -1, -1, 1.0f, 0);
			ExplosionRing_New(EFX_EXPLOSIONRING, p->position, 4096.0f, 2.0f);
		}
		if (p->flags & STORMF_HIT) {
			p->flags = 0;
			spell->count--;
		} else
			FireBomb_CreateTrail(spell);
	}
	active |= FireBomb_HandleTrail(spell);
	return active;
}

static void Explosion_SetBase(vec3_t position, int target)
{
	vec3_t start, end;
	float height;
	Monster *actor;
	int hit, area;

	if (target < 0 || !gMonster[target].active) {
		VectorCopy(position, start);
		VectorCopy(position, end);
		end[1] -= 1024.0f;
		hit = CameraHit(gTerrain, start, end, 0, 0, 0) & COLLIDE_HIT;
		if (hit)
			position[1] = end[1] + 1024.0f;
		area = InBSPArea(position);
		if (area == -1)
			area = InBSPBounds(gTerrain, position);
		if (area == -1) {
			VectorCopy(position, start);
			Terrain_AdjustBase(gTerrain, start, 1);
			start[1] += 1024.0f;
			if (position[1] < start[1])
				position[1] = start[1];
		}
	} else {
		actor = &gMonster[target];
		height = actor->height;
		position[1] = height * 0.5f + actor->position[1];
	}
}

void ExplosionRing_New(int type, const vec3_t center, float speed, float duration)
{
	int i, angle;
	StormSpell *spell = 0;
	StormBit *p;

	if (g_NumStormSpells < MAX_STORMSPELLS) {
		for (i = 0; i < MAX_STORMSPELLS; i++)
			if (!g_StormSpells[i].active) {
				spell = &g_StormSpells[i];
				break;
			}
		if (spell) {
			spell->type = type;
			VectorCopy(center, spell->center);
			spell->speed = speed;
			spell->duration = duration;
			memset(spell->bits, 0, sizeof(spell->bits));
			spell->count = 0;
			spell->elapsed = 0;
			spell->accum = 0;
			spell->animTime = 0;
			s_pAnimA = FXC_GetItemData(FXC_DRAGFIRE);
			angle = 0;
			for (i = 0; i < MAX_STORMBITS; i++) {
				p = &spell->bits[i];
				p->flags = STORMF_ACTIVE;
				VectorCopy(spell->center, p->position);
				p->frame = Random(s_pAnimA->nFrames);
				p->direction[0] = gSin[angle];
				p->direction[1] = 0;
				p->direction[2] = gCos[angle];
				angle += 32;
			}
			spell->active = 1;
			g_NumStormSpells++;
		}
	}
}

int ExplosionRing_Handle(StormSpell *spell)
{
	int i, active = 0;
	StormBit *p;
	vec3_t step;
	float distance = spell->speed * g_sysframetime;

	for (i = 0; i < MAX_STORMBITS; i++) {
		p = &spell->bits[i];
		if (p->flags & STORMF_ACTIVE) {
			VectorScale(p->direction, distance, step);
			VectorAdd(p->position, step, p->position);
			active = 1;
			if (spell->elapsed >= spell->duration) {
				p->flags = 0;
				spell->count--;
			}
		}
	}
	return active;
}

void StormSpell_Handle(void)
{
	int i;
	StormSpell *spell;

	if (g_FireStorm)
		StormSpell_Animate(g_FireStorm);
	if (g_RockStorm)
		StormSpell_Animate(g_RockStorm);
	if (g_IceStorm)
		StormSpell_Animate(g_IceStorm);
	if (g_BloodBath)
		StormSpell_Animate(g_BloodBath);
	if (g_IceRaven)
		StormSpell_Animate(g_IceRaven);
	FireBreath_Animate();
	FireBomb_Animate();
	for (i = 0; i < MAX_STORMSPELLS; i++) {
		if (!g_StormSpells[i].active)
			continue;
		spell = &g_StormSpells[i];
		switch (spell->type) {
		case EFX_FIRESTORM: case EFX_ROCKSTORM: case EFX_ICESTORM: case EFX_BLOODBATH: case EFX_DAZZLEBATH:
			if (spell->elapsed < spell->duration)
				StormSpell_CreateBits(spell);
			if (!StormSpell_HandleBits(spell) && spell->elapsed >= spell->duration) {
				spell->active = 0;
				g_NumStormSpells--;
			}
			break;
		case EFX_ICEBREATH: case EFX_FIREBREATH: case EFX_POISONBREATH:
			FireBreath_ReCalcEndPoints(spell);
			if (spell->elapsed < spell->duration)
				FireBreath_CreateBits(spell);
			if (!FireBreath_HandleBits(spell) && spell->elapsed >= spell->duration) {
				spell->active = 0;
				g_NumStormSpells--;
			}
			break;
		case EFX_POISONCLOUD: case EFX_FIRECLOUD: case EFX_SPORECLOUD:
			spell->cloudTime += g_sysframetime;
			if (spell->cloudTime < spell->duration)
				FireCloud_CreateBits(spell);
			if (!FireCloud_HandleBits(spell) && spell->cloudTime >= spell->duration) {
				spell->active = 0;
				g_NumStormSpells--;
			}
			break;
		case EFX_FIREBOMB:
			if (!FireBomb_Bouncing(spell)) {
				spell->active = 0;
				g_NumStormSpells--;
			}
			break;
		case EFX_EXPLOSIONRING:
			if (!ExplosionRing_Handle(spell)) {
				spell->active = 0;
				g_NumStormSpells--;
			}
			break;
		case EFX_FLAMESTRIKE: case EFX_ICERAVEN: case EFX_ICEBALL: case EFX_METEOR: case EFX_VIPER:
			if (!IceBall_Handle(spell)) {
				spell->active = 0;
				g_NumStormSpells--;
			}
			break;
		}
		spell->elapsed += g_sysframetime;
		spell->time += g_sysframetime;
	}
}

static void RockStorm_ExpAnim(Effect *effect)
{
	int i;

	s_pAnimB = FXC_GetItemData(FXC_METEOREX);
	for (i = 0; i < g_EFX_Frame_Count; i++) {
		if (++effect->frame >= s_pAnimB->nFrames) {
			effect->frame = 0;
			effect->state = EFXSTATE_DONE;
		}
	}
}

static void RockStorm_ExpDraw(Effect *effect, Camera *camera)
{
	vec3_t point;

	s_pAnimB = FXC_GetItemData(FXC_METEOREX);
	VectorCopy(effect->position, point);
	point[1] += 256.0;
	Camera_TransformVert(camera, point, point);
	if (s_pAnimB->bmps) {
		if (g_CardFlag)
			s_vTex = &s_pAnimB->textures[effect->frame % s_pAnimB->nFrames];
		if (g_CardFlag && s_vTex->format == CARDTEX_COMPRESSED)
			drawSpriteAnim(point, &s_pAnimB->bmps[effect->frame % s_pAnimB->nFrames],
			    camera, 4096.0f, 0.5f, 0.5f);
		else
			drawSprite(point, &s_pAnimB->bmps[effect->frame % s_pAnimB->nFrames],
			    1024.0f, 1024.0f, camera, DRAWMODE_ALPHA, 255);
	} else {
		DrawTransAnim(point, &s_pAnimB->spans[effect->frame % s_pAnimB->nFrames],
		    camera, 4096.0f, 0.5f, 0.5f);
	}
}

static void IceStorm_ExpAnim(Effect *effect)
{
	int i;

	s_pAnimC = FXC_GetItemData(FXC_IEXPLODE);
	for (i = 0; i < g_EFX_Frame_Count; i++) {
		if (++effect->frame >= s_pAnimC->nFrames) {
			effect->frame = 0;
			effect->state = EFXSTATE_DONE;
		}
	}
}

static void IceStorm_ExpDraw(Effect *effect, Camera *camera)
{
	vec3_t point;

	s_pAnimC = FXC_GetItemData(FXC_IEXPLODE);
	VectorCopy(effect->position, point);
	point[1] += 256.0;
	Camera_TransformVert(camera, point, point);
	if (s_pAnimC->bmps) {
		if (g_CardFlag)
			s_vTex = &s_pAnimC->textures[effect->frame % s_pAnimC->nFrames];
		if (g_CardFlag && s_vTex->format == CARDTEX_COMPRESSED)
			drawSpriteAnim(point, &s_pAnimC->bmps[effect->frame % s_pAnimC->nFrames],
			    camera, 4096.0f, 0.5f, 0.5f);
		else
			drawSprite(point, &s_pAnimC->bmps[effect->frame % s_pAnimC->nFrames],
			    1024.0f, 1024.0f, camera, DRAWMODE_ALPHA, 255);
	} else {
		DrawTransAnim(point, &s_pAnimC->spans[effect->frame % s_pAnimC->nFrames],
		    camera, 4096.0f, 0.5f, 0.5f);
	}
}

static void BloodBath_ExpAnim(Effect *effect)
{
	int i;
	Anim *animation;

	if (effect->type == EFX_BLOODBATH_EXP)
		animation = FXC_GetItemData(FXC_BBEXP);
	else
		animation = FXC_GetItemData(FXC_FLASH);
	for (i = 0; i < g_EFX_Frame_Count; i++) {
		if (++effect->frame >= animation->nFrames) {
			effect->frame = 0;
			effect->state = EFXSTATE_DONE;
		}
	}
}

static void BloodBath_ExpDraw(Effect *effect, Camera *camera)
{
	vec3_t point;
	Anim *animation;
	float size;
	int mode, alpha;

	if (effect->type == EFX_BLOODBATH_EXP) {
		animation = FXC_GetItemData(FXC_BBEXP);
		size = 1024.0f;
		mode = DRAWMODE_MASKED;
		alpha = 255;
	} else {
		animation = FXC_GetItemData(FXC_FLASH);
		size = 650.0f;
		mode = DRAWMODE_ALPHA;
		alpha = 255;
	}
	VectorCopy(effect->position, point);
	point[1] += 256.0;
	Camera_TransformVert(camera, point, point);
	if (animation->bmps) {
		if (g_CardFlag)
			s_vTex = &animation->textures[effect->frame % animation->nFrames];
		if (g_CardFlag && s_vTex->format == CARDTEX_COMPRESSED)
			drawSpriteAnim(point, &animation->bmps[effect->frame % animation->nFrames],
			    camera, size * 4.0f, 0.5f, 0.5f);
		else
			drawSprite(point, &animation->bmps[effect->frame % animation->nFrames],
			    size, size, camera, mode, alpha);
	} else {
		DrawTransAnim(point, &animation->spans[effect->frame % animation->nFrames],
		    camera, size * 4.0f, 0.5f, 0.5f);
	}
}

void MagicShield_Load(void)
{
}

void MagicShield_Free(void)
{
}

void MagicShield_Animate(Effect *effect)
{
	int i;
	float fraction;

	s_pAnimC = FXC_GetItemData(FXC_EYE);
	for (i = 0; i < g_EFX_Frame_Count; i++)
		if (++effect->frame >= s_pAnimC->nFrames)
			effect->frame = 0;
	fraction = (g_fTime_MagicShield - effect->time) / 3.0f;
	if (fraction > 1.0f)
		effect->size = 240.0f;
	else
		effect->size = fraction * 240.0f;
	effect->time -= g_fTime_Decrement;
	if (effect->time <= 0)
		effect->state = EFXSTATE_DONE;
}

void MagicShield_Draw(Effect *effect, Camera *camera)
{
	vec3_t position;
	mat3_t matrix;
	Monster *target;

	s_pAnimC = FXC_GetItemData(FXC_EYE);
	if (effect->target < 0 || !gMonster[effect->target].active) {
		effect->state = EFXSTATE_DONE;
		return;
	}
	target = &gMonster[effect->target];
	VectorCopy(target->position, position);
	position[1] += target->height * 0.5;
	Identity(matrix);
	if (!effect->phase)
		effect->phase = 1;
	if (!gPCCamFlag && effect->target == gCamMan)
		return;
	VectorCopy(target->position, position);
	position[1] += target->height + 200.0f;
	Camera_TransformVert(camera, position, position);
	if (g_CardFlag)
		s_vTex = &s_pAnimC->textures[effect->frame % s_pAnimC->nFrames];
	drawSprite(position, &s_pAnimC->bmps[effect->frame % s_pAnimC->nFrames],
	    192, 192, camera, DRAWMODE_ALPHA, (int)effect->size);
}

void TMaster_Load(void)
{
	g_TMaster = Bitmap_LoadFromBMP("efxgfx/tmaster.bmp");
	g_TMaster->palette = Pal16_Load("efxgfx/tmaster.p16");
	if (g_CardFlag)
		g_vTex_TMaster = CC_CreateTextureFromBMP(g_TMaster, 0);
}

void TMaster_Free(void)
{
	Bitmap_Free(g_TMaster);
	g_TMaster = 0;
	if (g_CardFlag) {
		RELEASE(g_vTex_TMaster->surface);
		RELEASE(g_vTex_TMaster->texture);
		RELEASE(g_vTex_TMaster->material);
		free(g_vTex_TMaster);
		g_vTex_TMaster = 0;
	}
}

void TMaster_Animate(Effect *effect)
{
	float fraction, step, next;
	Monster *owner;

	if (effect->owner == -1 || !(owner = &gMonster[effect->owner])->active || owner->status >= STATUS_DEAD) {
		effect->state = EFXSTATE_DONE;
		return;
	}
	fraction = (g_fTime_TwistedMaster - effect->time) / 3.0f;
	if (fraction < 1.0f) {
		effect->scale = -1.0f;
		effect->size = fraction * 180.0f;
	} else {
		step = g_sysframetime * 150.0f * effect->scale;
		for (;;) {
			next = step + effect->size;
			if (next > 180.0f) {
				effect->size = 180.0f;
				step = 180.0f - (step + effect->size);
				effect->scale = -1.0f;
			} else if (next < 60.0f) {
				effect->size = 60.0f;
				step = 60.0f - (step + effect->size);
				effect->scale = 1.0f;
			} else {
				effect->size = next;
				break;
			}
		}
	}
	effect->time -= g_fTime_Decrement;
	if (effect->time <= 0)
		effect->state = EFXSTATE_DONE;
}

void TMaster_Draw(Effect *effect, Camera *camera)
{
	vec3_t position;
	mat3_t matrix;
	Monster *target;

	if (effect->target < 0 || !gMonster[effect->target].active) {
		effect->state = EFXSTATE_DONE;
		return;
	}
	target = &gMonster[effect->target];
	if (target->status >= STATUS_DEAD) {
		effect->state = EFXSTATE_DONE;
		return;
	}
	VectorCopy(target->position, position);
	position[1] += target->height * 0.5;
	Identity(matrix);
	if (!effect->phase) {
		EFX_Init(camera, EFX_SLEEP, position, &matrix, position, -1, -1, -1, 0, -1);
		effect->phase = 1;
	}
	if (!gPCCamFlag && effect->target == gCamMan)
		return;
	VectorCopy(target->position, position);
	position[1] += target->height + 256.0f;
	Camera_TransformVert(camera, position, position);
	if (g_CardFlag)
		s_vTex = g_vTex_TMaster;
	transVal = effect->size;
	drawSprite(position, g_TMaster, g_TMaster->size.width * 2, g_TMaster->size.height * 2, camera,
	    DRAWMODE_TRANSLUCENT, 255);
}

void Pixie_Animate(Effect *effect)
{
	vec3_t center, orbit;
	Monster *target;
	int index;
	float angle, height;

	if (effect->target >= 0 && gMonster[effect->target].active) {
		target = &gMonster[effect->target];
		height = target->height < 2048.0f ? 2048.0f : target->height;
		VectorCopy(target->position, center);
		center[1] += height;
		CameraHit(gTerrain, target->position, center, 0, 0, 0);
		if (!effect->phase) {
			index = Random(1023);
			orbit[0] = gSin[index];
			orbit[1] = 0;
			orbit[2] = gCos[index];
			effect->size = index;
			VectorScale(orbit, 256.0f, effect->position);
			VectorAdd(effect->position, center, effect->position);
			effect->emitter = jp_CreateEmitter(JPE_PIXIE, effect->position, s_nullvec, -1, -1, -1, 1.0f, 0);
			effect->phase = 1;
		}
		angle = effect->size + g_sysframetime * 500.0f;
		index = (int)floor(angle);
		angle -= index;
		index &= ANGLE_MASK;
		effect->size = index;
		effect->size += angle;
		orbit[0] = sin(effect->size * 6.28 / 1024.0);
		orbit[1] = 0;
		orbit[2] = cos(effect->size * 6.28 / 1024.0);
		VectorScale(orbit, 256.0f, effect->position);
		VectorAdd(effect->position, center, effect->position);
		jp_UpdateEmitterData(effect->emitter, JPU_POSITION, effect->position, effect->direction);
		effect->time += g_sysframetime;
		if ((!gMultiPlayer || gController) && effect->time >= 1.0f && effect->spell != -1) {
			SpellCollide(effect->spell, effect->owner, effect->target, effect->position);
			effect->spell = -1;
		}
		if (effect->time <= 10.0f)
			return;
	}
	jp_UpdateEmitterData(effect->emitter, JPU_STOP, s_nullvec, s_nullvec);
	effect->emitter = 0;
	effect->state = EFXSTATE_DONE;
}

void Pixie_Draw(Effect *effect, Camera *camera)
{
}

void Exploding_Model_Load(void)
{
	crateExpModel = EFXModel_Read("crate-exploding.mdl");
	barrelExpModel = EFXModel_Read("barrel-exploding.mdl");
}

void Exploding_Model_Free(void)
{
	Model_Free(crateExpModel);
	Model_Free(barrelExpModel);
}

static void ExplodingModel_Draw(Effect *effect, Camera *camera)
{
	Model *model = effect->type == EFX_CRATE_EXP ? crateExpModel : barrelExpModel;

	EFX_Model_Draw(model, camera, effect->object);
}

static void ExplodingModel_Animate(Effect *effect)
{
	int i;
	Model *model = effect->type == EFX_CRATE_EXP ? crateExpModel : barrelExpModel;

	for (i = 0; i < g_EFX_Frame_Count; i++) {
		effect->object->frame++;
		if (effect->object->frame > model->sequences[0].last) {
			effect->object->frame = model->sequences[0].last;
			effect->state = EFXSTATE_DONE;
			break;
		}
	}
}

void Blind_Animate(Effect *effect)
{
	int i;
	Anim *animation = FXC_GetItemData(FXC_FLASH);

	switch (effect->phase) {
	case 0:
		if ((!gMultiPlayer || gController) && effect->spell != -1) {
			SpellCollide(effect->spell, effect->owner, effect->target, effect->position);
			effect->spell = -1;
		}
		jp_CreateEmitter(JPE_DAZZLEBATH, effect->position, s_nullvec, -1, -1, -1, 1.0f, 0);
		effect->phase = 1;
		break;
	case 1:
		for (i = 0; i < g_EFX_Frame_Count; i++) {
			if (++effect->frame >= animation->nFrames) {
				effect->frame = 0;
				effect->state = EFXSTATE_DONE;
			}
		}
		break;
	}
}

void Blind_Draw(Effect *effect, Camera *camera)
{
	vec3_t view;
	Anim *animation = FXC_GetItemData(FXC_FLASH);

	Camera_TransformVert(camera, effect->position, view);
	view[2] -= 512.0;
	if (animation->bmps) {
		if (g_CardFlag)
			s_vTex = &animation->textures[effect->frame % animation->nFrames];
		if (g_CardFlag && s_vTex->format == CARDTEX_COMPRESSED)
			drawSpriteAnim(view, &animation->bmps[effect->frame % animation->nFrames],
			    camera, effect->scale * 4.0f, 0.5f, 0.5f);
		else
			drawSprite(view, &animation->bmps[effect->frame % animation->nFrames],
			    650.0f, 650.0f, camera, DRAWMODE_ALPHA, 255);
	} else {
		DrawTransAnim(view, &animation->spans[effect->frame % animation->nFrames],
		    camera, effect->scale * 4.0f, 0.5f, 0.5f);
	}
}

void ParticleCloud_Animate(Effect *effect)
{
	switch (effect->phase) {
	case 0:
		if (!effect->slot) {
			switch (effect->type) {
			case EFX_PARTICLECLOUD_GOLD:
				effect->emitter = jp_CreateEmitter(JPE_PARTICLECLOUD, effect->position, s_nullvec, FXC_PART_GSTAR,
				    FXC_PART_GPULSE, -1, 1.0f, 0);
				break;
			case EFX_PARTICLECLOUD_GREEN:
				effect->emitter = jp_CreateEmitter(JPE_PARTICLECLOUD, effect->position, s_nullvec, FXC_PART_GRSTAR,
				    FXC_PART_GRPULSE, -1, 1.0f, 0);
				break;
			case EFX_PARTICLECLOUD_BLUE:
				effect->emitter = jp_CreateEmitter(JPE_PARTICLECLOUD, effect->position, s_nullvec, FXC_PART_BSTAR,
				    FXC_PART_BPULSE, -1, 1.0f, 0);
				break;
			case EFX_PARTICLECLOUD_RED:
				effect->emitter = jp_CreateEmitter(JPE_PARTICLECLOUD, effect->position, s_nullvec, FXC_PART_RSTAR,
				    FXC_PART_RPULSE, -1, 1.0f, 0);
				break;
			}
			effect->slot = 1;
		}
		jp_UpdateEmitterData(effect->emitter, JPU_POSITION, effect->position, s_nullvec);
		EFX_Throttle(effect);
		MobileReCalcEndPoints(effect);
		Spell_Track(effect, -1.0f);
		if (EFX_Move_Collide(effect))
			effect->phase = 1;
		break;
	case 1:
		effect->size -= g_sysframetime;
		if (effect->size <= 0) {
			effect->state = EFXSTATE_DONE;
			jp_UpdateEmitterData(effect->emitter, JPU_STOP, s_nullvec, s_nullvec);
			effect->emitter = 0;
		}
	}
}

void ParticleCloud_Draw(Effect *effect, Camera *camera)
{
}

void GasBall_Animate(Effect *effect)
{
	vec3_t center;
	int i;
	Monster *actor;

	switch (effect->phase) {
	case 0:
		VectorCopy(effect->position, center);
		if (!effect->slot) {
			switch (effect->type) {
			case EFX_GASBALL_FIRE:
				effect->emitter = jp_CreateEmitter(JPE_GASBALL, effect->position, s_nullvec,
				    FXC_PART_FIRE, -1, -1, 1.0f, 0);
				break;
			case EFX_GASBALL_POIS:
				effect->emitter = jp_CreateEmitter(JPE_GASBALL, effect->position, s_nullvec,
				    FXC_PART_POIS, -1, -1, 1.0f, 0);
				break;
			case EFX_GASBALL_PAIN:
				effect->emitter = jp_CreateEmitter(JPE_GASBALL, effect->position, s_nullvec,
				    FXC_PART_PAIN, -1, -1, 1.0f, 0);
				break;
			case EFX_GASBALL_ICE:
				effect->emitter = jp_CreateEmitter(JPE_GASBALL, effect->position, s_nullvec,
				    FXC_PART_ICE, -1, -1, 1.0f, 0);
				break;
			}
			effect->slot = 1;
		}
		jp_UpdateEmitterData(effect->emitter, JPU_POSITION, effect->position, s_nullvec);
		EFX_Throttle(effect);
		MobileReCalcEndPoints(effect);
		Spell_Track(effect, -1.0f);
		if (EFX_Move_Collide(effect)) {
			effect->state = EFXSTATE_HIT;
			effect->phase = 1;
			if (effect->target >= 0 && (actor = &gMonster[effect->target])->active) {
				VectorCopy(actor->position, center);
				center[1] = effect->position[1];
			} else
				VectorCopy(effect->position, center);
			switch (effect->type) {
			case EFX_GASBALL_FIRE:
				FXC_GetItemData(FXC_PART_SMOKE);
				jp_CreateEmitter(JPE_SMOKE, center, s_nullvec, FXC_PART_SMOKE, -1, -1, 1.0f, 0);
				break;
			case EFX_GASBALL_POIS:
				FXC_GetItemData(FXC_POIS);
				jp_CreateEmitter(JPE_CLOUD, center, s_nullvec, FXC_POIS, -1, -1, 1.0f, 0);
				break;
			case EFX_GASBALL_ICE:
				FXC_GetItemData(FXC_DRAGICE);
				jp_CreateEmitter(JPE_CLOUD, center, s_nullvec, FXC_DRAGICE, -1, -1, 1.0f, 0);
			}
		}
		break;
	case 1:
		effect->size -= g_sysframetime;
		if (effect->size < 0) {
			jp_UpdateEmitterData(effect->emitter, JPU_STOP, s_nullvec, s_nullvec);
			effect->emitter = 0;
			effect->state = EFXSTATE_DONE;
			effect->frame = 0;
		} else {
			EFX_Throttle(effect);
			MobileReCalcEndPoints(effect);
			jp_UpdateEmitterData(effect->emitter, JPU_POSITION, effect->position, s_nullvec);
		}
		if (effect->type == EFX_GASBALL_PAIN) {
			s_pAnimD = FXC_GetItemData(FXC_PAINEXP);
			for (i = 0; i < g_EFX_Frame_Count; i++)
				if (++effect->frame >= s_pAnimD->nFrames) {
					effect->frame = s_pAnimD->nFrames - 1;
					break;
				}
		}
	}
}

void GasBall_Draw(Effect *effect, Camera *camera)
{
	vec3_t point;

	if (effect->phase != 1)
		return;
	Vec3_MulScalarCopy(effect->direction, effect->distance, point);
	Vec3_AddVec3(point, effect->position);
	Camera_TransformVert(camera, point, point);
	switch (effect->type) {
	case EFX_GASBALL_PAIN:
		s_pAnimD = FXC_GetItemData(FXC_PAINEXP);
		if (!s_pAnimD->bmps || effect->frame >= s_pAnimD->nFrames)
			return;
		if (g_CardFlag)
			s_vTex = &s_pAnimD->textures[effect->frame % s_pAnimD->nFrames];
		point[2] -= 256.0;
		drawSprite(point, &s_pAnimD->bmps[effect->frame % s_pAnimD->nFrames], 1024.0f, 1024.0f,
		    camera, DRAWMODE_ALPHA, 255);
	}
}

void Freeze_Animate(Effect *effect)
{
	Monster *target;

	if (effect->target < 0 || !gMonster[effect->target].active)
		return;
	target = &gMonster[effect->target];
	if (effect->phase == 0) {
		VectorCopy(target->position, effect->position);
		effect->emitter = jp_CreateEmitter(JPE_FREEZE, effect->position, s_nullvec, FXC_DRAGICE, -1, -1, 1.0f, 0);
		effect->phase = 1;
		if ((!gMultiPlayer || gController) && effect->spell != -1) {
			SpellCollide(effect->spell, effect->owner, effect->target, effect->position);
			effect->spell = -1;
		}
	}
	effect->state = EFXSTATE_DONE;
}

void Freeze_Draw(Effect *effect, Camera *camera)
{
}

void SpellEff_CreateExplosion(int type, const vec3_t position)
{
	mat3_t matrix;

	Identity(matrix);
	switch (type) {
	case EFX_ROCKSTORM_EXP:
		EFX_Init(gCamera, type, position, &matrix, position, -1, -1, -1, 0, -1);
		break;
	case EFX_ICESTORM_EXP:
		EFX_Init(gCamera, type, position, &matrix, position, -1, -1, -1, 0, -1);
		break;
	case EFX_FB_EXPLOSION:
		EFX_Init(gCamera, type, position, &matrix, position, -1, -1, -1, 0, -1);
		jp_CreateEmitter(JPE_SPARKS, position, s_nullvec, FXC_PART_GPULSE, -1, -1, 1.0f, 0);
		break;
	case EFX_EXPLOSIONRING:
		EFX_Init(gCamera, EFX_FB_EXPLOSION, position, &matrix, position, -1, -1, -1, 0, -1);
		jp_CreateEmitter(JPE_EXPLOSION, position, s_nullvec, -1, -1, -1, 1.0f, 0);
		ExplosionRing_New(type, position, 4096.0f, 2.0f);
		break;
	}
}

void FireDrop_Animate(Effect *effect)
{
	vec3_t pos;
	StormSpell spell;

	effect->time -= g_sysframetime;
	if (effect->time <= 0 && effect->phase) {
		jp_UpdateEmitterData(effect->emitter, JPU_STOP, s_nullvec, s_nullvec);
		effect->emitter = 0;
		effect->state = EFXSTATE_DONE;
	}
	if (effect->phase == 0) {
		VectorCopy(effect->position, pos);
		D6_AdjustBase(gTerrain, pos, 196.0f);
		effect->emitter = jp_CreateEmitter(JPE_FLAME, pos, s_nullvec, FXC_DRAGFIRE, -1, -1, 1.0f, JPF_ENDLESS);
		effect->phase = 1;
	} else if (effect->spell != -1) {
		spell.spell = effect->spell;
		spell.owner = effect->owner;
		VectorCopy(effect->position, spell.damageCenter);
		spell.duration = 15.0f;
		jp_ApplyRadialDamage(&spell);
	}
}

void FireDrop_Draw(Effect *effect, Camera *camera)
{
}

void SpellEff_AddDynamicLight(const vec3_t position)
{
	vec3_t color;
	int area = InBSPArea(position);

	if (area == -1)
		area = InBSPBounds(gTerrain, position);
	if (area != -1) {
		if (g_CardFlag || bspListBSP[area]->light_flag) {
			color[0] = color[1] = color[2] = 255.0f;
			Add_DynamicLight(bspListBSP[area], position, 128.0f, 5.0f, color);
		} else {
			ptl_add(bspListBSP[area], position, 128.0f, 5.0f);
		}
		ptl_add_objlight(0, position, 4096.0f, 5.0f);
		if (bspListBSP[area]->exterior)
			terlight_add(gTerrain, position, 2048.0f, 5.0f);
	} else {
		terlight_add(gTerrain, position, 2048.0f, 5.0f);
	}
}

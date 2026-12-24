#include <stddef.h>
#include "effect.h"
#include "spells.h"
#include "alpha.h"
#include "cardctrl.h"
#include "collisio.h"
#include "combat.h"
#include "d6glob.h"
#include "dynlight.h"
#include "frate.h"
#include "globals.h"
#include "pointlgt.h"
#include "spelleff.h"
#include "terrain.h"
#include "vector.h"
#include "efx.h"

extern int InBSPArea(const vec3_t);

int gEffectAnimateClock = 0;
int g_EFX_Frame_Count = 0;
int g_EFXRAM = 0;
Effect *gEffect[MAX_EFX];
Fireball *gFirebomb, *gFireball;

int FindEffectSlot(void)
{
	long i;

	for (i = 0; i < MAX_EFX; i++)
		if (!gEffect[i])
			return i;
	return -1;
}

void DrawSpellEFX(Camera *context)
{
	int i;

	for (i = 0; i < MAX_EFX; i++) {
		if (gEffect[i] && !(gEffect[i]->flags & EFXF_DRAWLAST))
			gEffect[i]->draw(gEffect[i], context);
	}
	for (i = 0; i < MAX_EFX; i++) {
		if (gEffect[i] && (gEffect[i]->flags & EFXF_DRAWLAST))
			gEffect[i]->draw(gEffect[i], context);
	}
}

void EFX_Finish(int i)
{
	if (gEffect[i])
		gEffect[i]->phase = 1;
}

void EFX_End(int i)
{
	if (gEffect[i]) {
		Effect_Destroy(gEffect[i]);
		gEffect[i] = 0;
	}
}

void HandleSpellEFX(Camera *camera)
{
	int frames = 0, i, area;
	vec3_t end, color;

	gEffectAnimateClock += g_frameMS;
	while (gEffectAnimateClock > 100) {
		gEffectAnimateClock -= 100;
		frames++;
	}
	g_EFX_Frame_Count = frames;
	for (i = 0; i < MAX_EFX; i++) {
		if (!gEffect[i])
			continue;
		gEffect[i]->animate(gEffect[i]);
		if (gEffect[i]->state > EFXSTATE_ACTIVE) {
			if (gEffect[i]->spell != -1) {
				Vec3_MulScalarCopy(gEffect[i]->direction, gEffect[i]->distance, end);
				Vec3_AddVec3(end, gEffect[i]->position);
				if (!gMultiPlayer || gController)
					SpellCollide(gEffect[i]->spell, gEffect[i]->owner, gEffect[i]->target, end);
				if (gEffect[i]->type != EFX_FIREWALL)
					gEffect[i]->spell = -1;
			}
			if (gEffect[i]->state > EFXSTATE_HIT) {
				Effect_Destroy(gEffect[i]);
				gEffect[i] = 0;
			}
		}
		if (!gEffect[i])
			continue;
		if (gEffect[i]->type == EFX_BLOODC1 || gEffect[i]->type == EFX_BLOODC2 ||
		    gEffect[i]->type == EFX_BLOODC3 || gEffect[i]->type == EFX_BONE ||
		    gEffect[i]->type == EFX_SLIME || gEffect[i]->type == EFX_BUBBLES ||
		    gEffect[i]->type == EFX_GBLOOD || gEffect[i]->type == EFX_PLASMA)
			continue;
		area = InBSPArea(gEffect[i]->position);
		if (area == -1)
			area = InBSPBounds(gTerrain, gEffect[i]->position);
		if (area != -1) {
			if (g_CardFlag || bspListBSP[area]->light_flag) {
				color[0] = color[1] = color[2] = 255;
				Add_DynamicLight(bspListBSP[area], gEffect[i]->position, 128, 5, color);
			} else
				ptl_add(bspListBSP[area], gEffect[i]->position, 128, 5);
			ptl_add_objlight(0, gEffect[i]->position, 4096, 5);
			if (bspListBSP[area]->exterior)
				terlight_add(gTerrain, gEffect[i]->position, 2048, 5);
		} else
			terlight_add(gTerrain, gEffect[i]->position, 2048, 5);
		if (gEffect[i]->type == EFX_LIGHTNING || gEffect[i]->type == EFX_ZAP ||
		    gEffect[i]->type == EFX_GAZE || gEffect[i]->type == EFX_ICEBREATH ||
		    gEffect[i]->type == EFX_FIREBREATH) {
			Vec3_MulScalarCopy(gEffect[i]->direction, gEffect[i]->distance, end);
			Vec3_AddVec3(end, gEffect[i]->position);
			if (area != -1) {
				if (g_CardFlag || bspListBSP[area]->light_flag) {
					color[0] = color[1] = color[2] = 255;
					Add_DynamicLight(bspListBSP[area], end, 128, 5, color);
				} else
					ptl_add(bspListBSP[area], end, 128, 5);
				ptl_add_objlight(0, end, 4096, 5);
				if (bspListBSP[area]->exterior)
					terlight_add(gTerrain, gEffect[i]->position, 2048, 5);
			} else
				terlight_add(gTerrain, end, 2048, 5);
		}
	}
}

void ClearEFX(void)
{
	int i;

	for (i = 0; i < MAX_EFX; i++)
		EFX_End(i);
}

void InitEFX(void)
{
	unsigned i;

	gFireball = 0;
	g_EFXRAM = 0;
	Fireball_Load();
	gFireball = Fireball_Create(FIREBALL_NORMAL);
	gFirebomb = Fireball_Create(FIREBALL_BOMB);
	g_EFXRAM = 0;
	Star_Explosion_Load();
	g_EFXRAM = 0;
	DrainLife_Load();
	g_EFXRAM = 0;
	Lightning_Load();
	g_EFXRAM = 0;
	MMissile_Load();
	g_EFXRAM = 0;
	Burn_Load();
	g_EFXRAM = 0;
	Firebird_Load();
	g_EFXRAM = 0;
	Zap_Load();
	g_EFXRAM = 0;
	LightBeam_Load();
	g_EFXRAM = 0;
	Fist_Load();
	g_EFXRAM = 0;
	Skull_Load();
	g_EFXRAM = 0;
	CSphere_Load();
	g_EFXRAM = 0;
	Sparkball_Load();
	g_EFXRAM = 0;
	Spikeball_Load();
	g_EFXRAM = 0;
	PCylinder_Load();
	g_EFXRAM = 0;
	PCollapse_Load();
	g_EFXRAM = 0;
	BCircle_Load();
	g_EFXRAM = 0;
	Eyeball_Load();
	g_EFXRAM = 0;
	Light_Load();
	g_EFXRAM = 0;
	Butflow_Load();
	g_EFXRAM = 0;
	Vortex_Load();
	g_EFXRAM = 0;
	Vomit_Load();
	g_EFXRAM = 0;
	Gaze_Load();
	g_EFXRAM = 0;
	Scream_Load();
	g_EFXRAM = 0;
	Flare_Load();
	g_EFXRAM = 0;
	Breath_Load();
	g_EFXRAM = 0;
	Dispell_Load();
	g_EFXRAM = 0;
	Blood_Load();
	g_EFXRAM = 0;
	Nuke_Load();
	g_EFXRAM = 0;
	Portal_Load();
	g_EFXRAM = 0;
	FireWall_Load();
	g_EFXRAM = 0;
	Bubbles_Load();
	g_EFXRAM = 0;
	BlessCross_Load();
	g_EFXRAM = 0;
	MagicShield_Load();
	g_EFXRAM = 0;
	TMaster_Load();
	InitPlasma();
	for (i = 0; i < MAX_EFX; i++)
		gEffect[i] = 0;
	Alpha_Init();
	g_EFXRAM = 0;
	StormSpell_Init();
	Exploding_Model_Load();
}

void DoneEFX(void)
{
	unsigned i;

	for (i = 0; i < MAX_EFX; i++)
		EFX_End(i);
	Star_Explosion_Free();
	DrainLife_Free();
	MMissile_Free();
	Burn_Free();
	Firebird_Free();
	Zap_Free();
	LightBeam_Free();
	Fist_Free();
	Skull_Free();
	CSphere_Free();
	Sparkball_Free();
	Spikeball_Free();
	PCylinder_Free();
	PCollapse_Free();
	BCircle_Free();
	Eyeball_Free();
	Light_Free();
	Butflow_Free();
	Vortex_Free();
	Vomit_Free();
	Gaze_Free();
	Scream_Free();
	Flare_Free();
	Breath_Free();
	Dispell_Free();
	Blood_Free();
	Nuke_Free();
	Portal_Free();
	FireWall_Free();
	Bubbles_Free();
	BlessCross_Free();
	MagicShield_Free();
	TMaster_Free();
	DeInitPlasma();
	if (gFireball) {
		Fireball_Destroy(gFireball);
		Fireball_Destroy(gFirebomb);
		Fireball_Free();
	}
	StormSpell_Free();
	Exploding_Model_Free();
}

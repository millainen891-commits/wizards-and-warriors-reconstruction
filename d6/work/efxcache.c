#include <stdio.h>
#include <string.h>
#include "animtex.h"
#include "cardctrl.h"
#include "cardutil.h"
#include "d6glob.h"
#include "msgreq.h"
#include "winmain.h"
#include "efxcache.h"

static int s_EFXCacheSize = 0;
static int s_EFXCacheMaxSize = 0;
static int s_EFXCacheNew = 0;
static int s_EFXCacheOldest = 0;
static FXCItem s_EFXList[NUM_EFX];
static int s_EFXCache[NUM_EFX];

static long FXC_FileSize(FILE *file)
{
	long saved = ftell(file), end;

	fseek(file, 0, SEEK_END);
	end = ftell(file);
	fseek(file, saved, SEEK_SET);
	return end;
}

static void FXC_GetFilename(int id, char *name)
{
	switch (id) {
	case FXC_DRAGFIRE:
		strcpy(name, "efxgfx/dragfire.ant");
		break;
	case FXC_DRAGICE:
		strcpy(name, "efxgfx/dragice.ant");
		break;
	case FXC_POIS:
		strcpy(name, "efxgfx/pois.ant");
		break;
	case FXC_FBOMB:
		strcpy(name, "efxgfx/fbomb.ant");
		break;
	case FXC_PORTAL:
		strcpy(name, "efxgfx/portal.ant");
		break;
	case FXC_NUKEATOM:
		strcpy(name, "efxgfx/nukeatom.ant");
		break;
	case FXC_SHROOM:
		strcpy(name, "efxgfx/shroom.ant");
		break;
	case FXC_BLOODC1:
		strcpy(name, "efxgfx/bloodc1.ant");
		break;
	case FXC_BLOODC2:
		strcpy(name, "efxgfx/bloodc2.ant");
		break;
	case FXC_BONEC1:
		strcpy(name, "efxgfx/bonec1.ant");
		break;
	case FXC_SLIMEC1:
		strcpy(name, "efxgfx/slimec1.ant");
		break;
	case FXC_GBLOOD:
		strcpy(name, "efxgfx/gblood.ant");
		break;
	case FXC_FIREWALL:
		strcpy(name, "efxgfx/firewall.ant");
		break;
	case FXC_DISPELL:
		strcpy(name, "efxgfx/dispell.ant");
		break;
	case FXC_POOF:
		strcpy(name, "efxgfx/poof.ant");
		break;
	case FXC_HBREATH:
		strcpy(name, "efxgfx/hbreath.ant");
		break;
	case FXC_DBREATH:
		strcpy(name, "efxgfx/dbreath.ant");
		break;
	case FXC_GAZE:
		strcpy(name, "efxgfx/gaze.ant");
		break;
	case FXC_GAZEGLOW:
		strcpy(name, "efxgfx/gazeglow.ant");
		break;
	case FXC_SLIMESPIT:
		strcpy(name, "efxgfx/slimespit.ant");
		break;
	case FXC_LIGHT:
		strcpy(name, "efxgfx/light.ant");
		break;
	case FXC_BURNEX:
		strcpy(name, "efxgfx/burnex.ant");
		break;
	case FXC_BLUELIGHT:
		strcpy(name, "efxgfx/bluelight.ant");
		break;
	case FXC_PAINEX:
		strcpy(name, "efxgfx/painex.ant");
		break;
	case FXC_PAINEXP:
		strcpy(name, "efxgfx/painexp.ant");
		break;
	case FXC_BLESS:
		strcpy(name, "efxgfx/bless.ant");
		break;
	case FXC_SPIKEBALL:
		strcpy(name, "efxgfx/spikeball.ant");
		break;
	case FXC_SPARKBALL:
		strcpy(name, "efxgfx/sparkball.ant");
		break;
	case FXC_SPARKEX:
		strcpy(name, "efxgfx/sparkex.ant");
		break;
	case FXC_YELLOWEXP:
		strcpy(name, "efxgfx/yellowexp.ant");
		break;
	case FXC_ZAP:
		strcpy(name, "efxgfx/zap.ant");
		break;
	case FXC_ZAPGLOW:
		strcpy(name, "efxgfx/zapglow.ant");
		break;
	case FXC_LIGHTBEAM:
		strcpy(name, "efxgfx/lightbeam.ant");
		break;
	case FXC_GREENEXP:
		strcpy(name, "efxgfx/greenexp.ant");
		break;
	case FXC_MMEX:
		strcpy(name, "efxgfx/mmex.ant");
		break;
	case FXC_LIGHTNING:
		strcpy(name, "efxgfx/lightning.ant");
		break;
	case FXC_LIGHTNGLOW:
		strcpy(name, "efxgfx/lightnglow.ant");
		break;
	case FXC_DRAIN:
		strcpy(name, "efxgfx/drain.ant");
		break;
	case FXC_DRAINGLOW:
		strcpy(name, "efxgfx/drainglow.ant");
		break;
	case FXC_VOMIT:
		strcpy(name, "efxgfx/vomit.ant");
		break;
	case FXC_EYE:
		strcpy(name, "efxgfx/eye.ant");
		break;
	case FXC_PSPARK:
		strcpy(name, "efxgfx/pspark.ant");
		break;
	case FXC_YSPARK:
		strcpy(name, "efxgfx/yspark.ant");
		break;
	case FXC_RSPARK:
		strcpy(name, "efxgfx/rspark.ant");
		break;
	case FXC_BSPARK:
		strcpy(name, "efxgfx/bspark.ant");
		break;
	case FXC_GSPARK:
		strcpy(name, "efxgfx/gspark.ant");
		break;
	case FXC_GBSPARK:
		strcpy(name, "efxgfx/gbspark.ant");
		break;
	case FXC_PPSPARK:
		strcpy(name, "efxgfx/ppspark.ant");
		break;
	case FXC_PRSPARK:
		strcpy(name, "efxgfx/prspark.ant");
		break;
	case FXC_YGSPARK:
		strcpy(name, "efxgfx/ygspark.ant");
		break;
	case FXC_EXPLOSION:
		strcpy(name, "efxgfx/explosion.ant");
		break;
	case FXC_METEOREX:
		strcpy(name, "efxgfx/meteorex.ant");
		break;
	case FXC_IEXPLODE:
		strcpy(name, "efxgfx/iexplode.ant");
		break;
	case FXC_BBEXP:
		strcpy(name, "efxgfx/bbexp.ant");
		break;
	case FXC_FLASH:
		strcpy(name, "efxgfx/flash.ant");
		break;
	case FXC_PART_BBLOBA:
		strcpy(name, "efxgfx/particle/bblobA.ant");
		break;
	case FXC_PART_BBLOBB:
		strcpy(name, "efxgfx/particle/bblobB.ant");
		break;
	case FXC_PART_GBLOBA:
		strcpy(name, "efxgfx/particle/gblobA.ant");
		break;
	case FXC_PART_GBLOBB:
		strcpy(name, "efxgfx/particle/gblobB.ant");
		break;
	case FXC_PART_GRBLOBA:
		strcpy(name, "efxgfx/particle/grblobA.ant");
		break;
	case FXC_PART_GRBLOBB:
		strcpy(name, "efxgfx/particle/grblobB.ant");
		break;
	case FXC_PART_RBLOBA:
		strcpy(name, "efxgfx/particle/rblobA.ant");
		break;
	case FXC_PART_RBLOBB:
		strcpy(name, "efxgfx/particle/rblobB.ant");
		break;
	case FXC_PART_BBOLTA:
		strcpy(name, "efxgfx/particle/bboltA.ant");
		break;
	case FXC_PART_BBOLTB:
		strcpy(name, "efxgfx/particle/bboltB.ant");
		break;
	case FXC_PART_BBOLTC:
		strcpy(name, "efxgfx/particle/bboltC.ant");
		break;
	case FXC_PART_GBOLTA:
		strcpy(name, "efxgfx/particle/gboltA.ant");
		break;
	case FXC_PART_GBOLTB:
		strcpy(name, "efxgfx/particle/gboltB.ant");
		break;
	case FXC_PART_GBOLTC:
		strcpy(name, "efxgfx/particle/gboltC.ant");
		break;
	case FXC_PART_MBOLTA:
		strcpy(name, "efxgfx/particle/mboltA.ant");
		break;
	case FXC_PART_MBOLTB:
		strcpy(name, "efxgfx/particle/mboltB.ant");
		break;
	case FXC_PART_MBOLTC:
		strcpy(name, "efxgfx/particle/mboltC.ant");
		break;
	case FXC_PART_BPULSE:
		strcpy(name, "efxgfx/particle/bpulse.ant");
		break;
	case FXC_PART_GPULSE:
		strcpy(name, "efxgfx/particle/gpulse.ant");
		break;
	case FXC_PART_GRPULSE:
		strcpy(name, "efxgfx/particle/grpulse.ant");
		break;
	case FXC_PART_RPULSE:
		strcpy(name, "efxgfx/particle/rpulse.ant");
		break;
	case FXC_PART_BSTAR:
		strcpy(name, "efxgfx/particle/bstar.ant");
		break;
	case FXC_PART_GSTAR:
		strcpy(name, "efxgfx/particle/gstar.ant");
		break;
	case FXC_PART_GRSTAR:
		strcpy(name, "efxgfx/particle/grstar.ant");
		break;
	case FXC_PART_RSTAR:
		strcpy(name, "efxgfx/particle/rstar.ant");
		break;
	case FXC_PART_FIRE:
		strcpy(name, "efxgfx/particle/fire.ant");
		break;
	case FXC_PART_POIS:
		strcpy(name, "efxgfx/particle/pois.ant");
		break;
	case FXC_PART_PAIN:
		strcpy(name, "efxgfx/particle/pain.ant");
		break;
	case FXC_PART_ICE:
		strcpy(name, "efxgfx/particle/ice.ant");
		break;
	case FXC_PART_FLYA:
		strcpy(name, "efxgfx/particle/flya.ant");
		break;
	case FXC_PART_FLYB:
		strcpy(name, "efxgfx/particle/flyb.ant");
		break;
	case FXC_PART_FLYC:
		strcpy(name, "efxgfx/particle/flyc.ant");
		break;
	case FXC_PART_SMOKE:
		strcpy(name, "efxgfx/particle/smoke.ant");
		break;
	case FXC_PART_MMA:
		strcpy(name, "efxgfx/particle/mmA.ant");
		break;
	case FXC_PART_MMB:
		strcpy(name, "efxgfx/particle/mmB.ant");
		break;
	case FXC_PART_MMC:
		strcpy(name, "efxgfx/particle/mmC.ant");
		break;
	case FXC_PART_WATERDRP:
		strcpy(name, "efxgfx/particle/waterdrp.ant");
		break;
	case FXC_PART_SPORE:
		strcpy(name, "efxgfx/particle/spore.ant");
		break;
	default:
		name[0] = 0;
		break;
	}
}

static Anim *FXC_AnimTexLoad(const char *name, int card)
{
	Anim *anim;

	if (g_CardFlag && card) {
		anim = Anim_CA_Load(name, 1, 0.5f);
		return anim;
	}
	anim = Anim_Load(name, 1, 0.5f);
	return anim;
}

static Anim *FXC_AnimTexLoadEx(const char *name, int card, u8 option, float scale)
{
	Anim *anim;

	if (g_CardFlag && card) {
		anim = Anim_CA_Load(name, option, scale);
		return anim;
	}
	anim = Anim_Load(name, option, scale);
	return anim;
}

static int FXC_GetSize(int id)
{
	char filename[256];
	int dims[2], frames, width, height, signature, size;
	u16 dimension;
	float scale;
	FILE *file;

	if (id < 0 || id >= NUM_EFX)
		return 0;
	if (g_CardFlag) {
		switch (id) {
		case FXC_PART_BBLOBA:
		case FXC_PART_BBLOBB:
		case FXC_PART_GBLOBA:
		case FXC_PART_GBLOBB:
		case FXC_PART_GRBLOBA:
		case FXC_PART_GRBLOBB:
		case FXC_PART_RBLOBA:
		case FXC_PART_RBLOBB:
		case FXC_PART_BBOLTA:
		case FXC_PART_BBOLTB:
		case FXC_PART_BBOLTC:
		case FXC_PART_GBOLTA:
		case FXC_PART_GBOLTB:
		case FXC_PART_GBOLTC:
		case FXC_PART_MBOLTA:
		case FXC_PART_MBOLTB:
		case FXC_PART_MBOLTC:
		case FXC_PART_BPULSE:
		case FXC_PART_GPULSE:
		case FXC_PART_GRPULSE:
		case FXC_PART_RPULSE:
		case FXC_PART_BSTAR:
		case FXC_PART_GSTAR:
		case FXC_PART_GRSTAR:
		case FXC_PART_RSTAR:
		case FXC_PART_FIRE:
		case FXC_PART_POIS:
		case FXC_PART_PAIN:
		case FXC_PART_ICE:
		case FXC_PART_FLYA:
		case FXC_PART_FLYB:
		case FXC_PART_FLYC:
		case FXC_PART_SMOKE:
		case FXC_PART_MMA:
		case FXC_PART_MMB:
		case FXC_PART_MMC:
		case FXC_PART_WATERDRP:
		case FXC_PART_SPORE:
			scale = 1.0f;
			break;
		case FXC_DRAGFIRE:
		case FXC_DRAGICE:
		case FXC_POIS:
		case FXC_PORTAL:
		case FXC_DISPELL:
		case FXC_GAZEGLOW:
		case FXC_SLIMESPIT:
		case FXC_LIGHT:
		case FXC_BURNEX:
		case FXC_BLUELIGHT:
		case FXC_PAINEX:
		case FXC_PAINEXP:
		case FXC_BLESS:
		case FXC_SPARKEX:
		case FXC_YELLOWEXP:
		case FXC_ZAP:
		case FXC_ZAPGLOW:
		case FXC_GREENEXP:
		case FXC_MMEX:
		case FXC_LIGHTNGLOW:
		case FXC_DRAINGLOW:
		case FXC_VOMIT:
		case FXC_EYE:
		case FXC_PSPARK:
		case FXC_YSPARK:
		case FXC_RSPARK:
		case FXC_BSPARK:
		case FXC_GSPARK:
		case FXC_GBSPARK:
		case FXC_PPSPARK:
		case FXC_PRSPARK:
		case FXC_YGSPARK:
		case FXC_EXPLOSION:
		case FXC_METEOREX:
		case FXC_IEXPLODE:
		case FXC_BBEXP:
		case FXC_FLASH:
		case FXC_FBOMB:
		case FXC_NUKEATOM:
		case FXC_SHROOM:
		case FXC_BLOODC1:
		case FXC_BLOODC2:
		case FXC_BONEC1:
		case FXC_SLIMEC1:
		case FXC_GBLOOD:
		case FXC_FIREWALL:
		case FXC_POOF:
		case FXC_HBREATH:
		case FXC_DBREATH:
		case FXC_GAZE:
		case FXC_SPIKEBALL:
		case FXC_SPARKBALL:
		case FXC_LIGHTBEAM:
		case FXC_LIGHTNING:
		case FXC_DRAIN:
		default:
			scale = 0.5f;
			break;
		}
	}
	FXC_GetFilename(id, filename);
	file = fopen(filename, "rb");
	if (!file)
		return 0;
	size = FXC_FileSize(file);
	fread(&signature, 4, 1, file);
	if (signature != IDANIM && signature != IDANIM_COMPRESSED) {
		fclose(file);
		return 0;
	}
	fread(&frames, 4, 1, file);
	if (signature != IDANIM_COMPRESSED) {
		fread(&width, 4, 1, file);
		fread(&height, 4, 1, file);
	} else {
		fread(&dimension, 2, 1, file);
		width = dimension;
		fread(&dimension, 2, 1, file);
		height = dimension;
		if (!g_CardFlag) {
			width = size;
			height = 1;
			frames = 1;
		}
	}
	if (!g_CardFlag) {
		size = frames * width * height;
	} else {
		CC_GetVidSize(width, height, dims, scale);
		size = frames * dims[0] * dims[1] * 2;
	}
	fclose(file);
	return size;
}

static void FXC_Add(int id)
{
	if (id < 0 || id >= NUM_EFX)
		return;
	if (s_EFXCache[s_EFXCacheNew] != -1) {
		sprintf(zStr, "s_EFXCache %d not -1", id);
		D6Err(zStr);
		return;
	}
	s_EFXCache[s_EFXCacheNew] = id;
	s_EFXCacheNew++;
	if (s_EFXCacheNew >= NUM_EFX)
		s_EFXCacheNew = 0;
	s_EFXCacheSize += s_EFXList[id].size;
}

static void FXC_FreeItemData(int id)
{
	FXCItem *item;

	if (id < 0 || id >= NUM_EFX)
		return;
	item = &s_EFXList[id];
	if (item->flags & FXCF_LOADED)
		Anim_Free(item->data);
	item->data = NULL;
	item->flags = 0;
}

Anim *FXC_GetItemData(int id)
{
	char filename[256];
	FXCItem *item;

	if (id < 0 || id >= NUM_EFX)
		return NULL;
	item = &s_EFXList[id];
	if (item->flags & FXCF_LOADED)
		return item->data;
	FXC_GetFilename(id, filename);
	switch (id) {
	case FXC_DRAGFIRE:
	case FXC_DRAGICE:
	case FXC_POIS:
	case FXC_PORTAL:
	case FXC_DISPELL:
	case FXC_GAZEGLOW:
	case FXC_SLIMESPIT:
	case FXC_LIGHT:
	case FXC_BURNEX:
	case FXC_BLUELIGHT:
	case FXC_PAINEX:
	case FXC_PAINEXP:
	case FXC_BLESS:
	case FXC_SPARKEX:
	case FXC_YELLOWEXP:
	case FXC_ZAP:
	case FXC_ZAPGLOW:
	case FXC_GREENEXP:
	case FXC_MMEX:
	case FXC_LIGHTNGLOW:
	case FXC_DRAINGLOW:
	case FXC_VOMIT:
	case FXC_EYE:
	case FXC_PSPARK:
	case FXC_YSPARK:
	case FXC_RSPARK:
	case FXC_BSPARK:
	case FXC_GSPARK:
	case FXC_GBSPARK:
	case FXC_PPSPARK:
	case FXC_PRSPARK:
	case FXC_YGSPARK:
	case FXC_EXPLOSION:
	case FXC_METEOREX:
	case FXC_IEXPLODE:
	case FXC_BBEXP:
	case FXC_FLASH:
		item->data = FXC_AnimTexLoad(filename, 1);
		break;
	case FXC_FBOMB:
	case FXC_NUKEATOM:
	case FXC_SHROOM:
	case FXC_BLOODC1:
	case FXC_BLOODC2:
	case FXC_BONEC1:
	case FXC_SLIMEC1:
	case FXC_GBLOOD:
	case FXC_FIREWALL:
	case FXC_POOF:
	case FXC_HBREATH:
	case FXC_DBREATH:
	case FXC_GAZE:
	case FXC_SPIKEBALL:
	case FXC_SPARKBALL:
	case FXC_LIGHTBEAM:
	case FXC_LIGHTNING:
	case FXC_DRAIN:
		item->data = FXC_AnimTexLoad(filename, 0);
		break;
	case FXC_PART_BBLOBA:
	case FXC_PART_BBLOBB:
	case FXC_PART_GBLOBA:
	case FXC_PART_GBLOBB:
	case FXC_PART_GRBLOBA:
	case FXC_PART_GRBLOBB:
	case FXC_PART_RBLOBA:
	case FXC_PART_RBLOBB:
	case FXC_PART_BBOLTA:
	case FXC_PART_BBOLTB:
	case FXC_PART_BBOLTC:
	case FXC_PART_GBOLTA:
	case FXC_PART_GBOLTB:
	case FXC_PART_GBOLTC:
	case FXC_PART_MBOLTA:
	case FXC_PART_MBOLTB:
	case FXC_PART_MBOLTC:
	case FXC_PART_BPULSE:
	case FXC_PART_GPULSE:
	case FXC_PART_GRPULSE:
	case FXC_PART_RPULSE:
	case FXC_PART_BSTAR:
	case FXC_PART_GSTAR:
	case FXC_PART_GRSTAR:
	case FXC_PART_RSTAR:
	case FXC_PART_FIRE:
	case FXC_PART_POIS:
	case FXC_PART_PAIN:
	case FXC_PART_ICE:
	case FXC_PART_FLYA:
	case FXC_PART_FLYB:
	case FXC_PART_FLYC:
	case FXC_PART_SMOKE:
	case FXC_PART_MMA:
	case FXC_PART_MMB:
	case FXC_PART_MMC:
	case FXC_PART_WATERDRP:
	case FXC_PART_SPORE:
		item->data = FXC_AnimTexLoadEx(filename, 1, 1, 1.0f);
		break;
	default:
		item->data = NULL;
		break;
	}
	if (!item->data)
		D6Debug("ERROR: EFXCACHE GetItemData() == NULL", 1);
	item->flags |= FXCF_LOADED;
	FXC_Add(id);
	return item->data;
}

void FXC_PurgeToMaxSize(void)
{
	int id;

	if (s_EFXCacheSize <= s_EFXCacheMaxSize)
		return;
	if (s_EFXCacheOldest == s_EFXCacheNew)
		return;
	while (s_EFXCacheSize > s_EFXCacheMaxSize) {
		if (s_EFXCache[s_EFXCacheOldest] != -1) {
			id = s_EFXCache[s_EFXCacheOldest];
			FXC_FreeItemData(id);
			s_EFXCache[s_EFXCacheOldest] = -1;
			s_EFXCacheSize -= s_EFXList[id].size;
		}
		s_EFXCacheOldest++;
		if (s_EFXCacheOldest >= NUM_EFX)
			s_EFXCacheOldest = 0;
		if (s_EFXCacheOldest == s_EFXCacheNew)
			break;
	}
}

void FXC_PurgeAll(void)
{
	int i;

	for (i = 0; i < NUM_EFX; i++) {
		s_EFXCache[i] = -1;
		FXC_FreeItemData(i);
	}
	s_EFXCacheSize = 0;
	s_EFXCacheNew = 0;
	s_EFXCacheOldest = 0;
}

void FXC_InitEFXList(void)
{
	int i;
	FXCItem *item;

	for (i = 0, item = s_EFXList; i < NUM_EFX; i++, item++) {
		s_EFXCache[i] = -1;
		item->flags = 0;
		item->size = FXC_GetSize(i);
		item->data = NULL;
	}
	s_EFXCacheSize = 0;
	s_EFXCacheNew = 0;
	s_EFXCacheOldest = 0;
	if (g_CardFlag)
		s_EFXCacheMaxSize = 0x180000;
	else
		s_EFXCacheMaxSize = 0x100000;
}

int FXC_GetCacheSize(void)
{
	return s_EFXCacheSize;
}

#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <io.h>
#include <stdlib.h>
#include <math.h>
#include <fcntl.h>
#include "effect.h"
#include "graphobj.h"
#include "model.h"
#include "objext.h"
#include "segwrite.h"
#include "soundfx.h"
#include "spoke.h"
#include "asets.h"
#include "atmos.h"
#include "atqlist.h"
#include "audioc.h"
#include "bentname.h"
#include "collisio.h"
#include "combat.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "d6string.h"
#include "deep6.h"
#include "efx.h"
#include "entity.h"
#include "frate.h"
#include "genenc.h"
#include "globals.h"
#include "msgreq.h"
#include "nav_sys.h"
#include "olist.h"
#include "particle.h"
#include "pcskill.h"
#include "pushy.h"
#include "scenload.h"
#include "soundefx.h"
#include "pctalk.h"
#include "palette.h"
#include "spells.h"
#include "terrain.h"
#include "textmsg.h"
#include "townsmit.h"
#include "treasure.h"
#include "vector.h"
#include "wclock.h"
#include "wcoll.h"
#include "winmain.h"
#include "netmsg.h"
#include "events.h"

#define MAX_PROPSFX (1024)

#define MAX_LIGHTBEAM (13)
#define MAX_OBELISK (10)

#define POOL_HEAL (0)
#define POOL_POISON (2)
#define POOL_DRAIN (3)

#define FIRE_BURN (0)
#define FIRE_HEAL (1)
#define FIRE_LAVA (2)

#define PROPANIM_SEQUENCE (1)
#define PROPANIM_TEXTURES (2)
#define PROPANIM_MOVE (4)

typedef struct {
	int object;
	i16 sound;
	i16 active;
	int radius;
	int duplicate;
} PropSound;

typedef struct { u8 desired, handle; } BeamSlot;

Switch *tSwitch[MAX_SWITCHES];
BoundRec *BoundArea[MAX_BOUNDAREAS];
u8 WState[SPOKE_NUMOF][MAX_WSTATE];

int WOccupied[SPOKE_NUMOF][MAX_WOCCUPIED];
PropAnimation PropAnimData[MAX_PROPANIM];

int gSpecialsN;
int gTriggerN;
int gBoundAreaN;
u8 *evcode;
u8 *boundbuff;
u8 *specbuff;
i16 qPrev[MAX_QEVENTS];
SpecialRec *Special[MAX_SPECIALS];
TriggerRec *Trigger[MAX_TRIGGERS];

int evdeclx;
u8 *trigbuff;
u8 *switchbuff;
QEvent qEvent[MAX_QEVENTS];
i16 qNext[MAX_QEVENTS];
int evdecldatacount[MAX_EVENTDECL];
int evdecl[MAX_EVENTDECL];
int evdecldata[MAX_EVENTDECL];
char evdeclname[MAX_EVENTDECL][42];
extern void ExecuteEventCode(int, int, int *);

char *UCStr(char *str)
{
	char *start = str;

	for (; *str; str++)
		if (*str >= 'a' && *str <= 'z')
			*str -= 'a' - 'A';
	return start;
}

int CmpStr(const char *candidate, const char *reference)
{
	char buffer[256];
	u32 n = strlen(reference);

	strncpy(buffer, candidate, n);
	buffer[n] = 0;
	UCStr(buffer);
	return strncmp(buffer, reference, n);
}

vec3_t gBeamVec[MAX_LIGHTBEAM];
vec3_t AltarBound[2];
i16 qSaveNext[MAX_QEVENTS];
vec3_t AltarProx[2];

BeamSlot gLightBeam[MAX_LIGHTBEAM];
PropSound PropSFXData[MAX_PROPSFX];
vec3_t ObeliskBound[MAX_OBELISK][2];
int bMonNum[MAX_MONSTER];

int LoadEventDCL(const char *name)
{
	int fd = open(name, O_RDONLY | O_BINARY);

	if (fd == -1) {
		sprintf(zStr, "DEEP6: Open Error On %s", name);
		D6Err(zStr);
	}
	read(fd, &evdeclx, sizeof evdeclx);
	if (evdeclx >= MAX_EVENTDECL)
		D6Err("DEEP6: MAX_EVENTDECL EXCEEDED!");
	read(fd, evdecl, sizeof evdecl);
	read(fd, evdeclname, sizeof evdeclname);
	read(fd, evdecldata, sizeof evdecldata);
	read(fd, evdecldatacount, sizeof evdecldatacount);
	return close(fd);
}

int FindEventAddress(const char *name)
{
	int i;

	for (i = 0; i < evdeclx; i++)
		if (!CmpStr(name, evdeclname[i]))
			return i;
	sprintf(zStr, "DEEP6: Trigger Link Error On Event <%s>", name);
	D6Err(zStr);
	return 0;
}

void LoadTriggerData(const char *name)
{
	int i;
	FILE *fp = fopen(name, "rb");

	if (!fp) {
		sprintf(zStr, "DEEP6: Open Error On %s", name);
		D6Err(zStr);
	}
	fseek(fp, 0, SEEK_SET);
	fread(&gTriggerN, sizeof gTriggerN, 1, fp);
	if (gTriggerN >= MAX_TRIGGERS) {
		sprintf(zStr, "DEEP6: MAX TRIGGERS EXCEEDED");
		D6Err(zStr);
	}
	trigbuff = D6malloc((gTriggerN + 1) * sizeof(TriggerRec));
	for (i = 0; i < gTriggerN + 1; i++) {
		Trigger[i] = (TriggerRec *)trigbuff + i;
		if (i > 0) {
			fseek(fp, i * sizeof(TriggerRec), SEEK_SET);
			fread(Trigger[i], sizeof(TriggerRec), 1, fp);
			Trigger[i]->declaration = FindEventAddress(Trigger[i]->eventName);
			Trigger[i]->address = evdecl[Trigger[i]->declaration];
			Trigger[i]->data_count = evdecldatacount[Trigger[i]->declaration];
		}
	}
	fclose(fp);
	if (gSpokeNumber == SPOKE_SHRINE) {
		Trigger[97]->enabled = 1;
		Trigger[97]->once = 0;
	}
}

void LoadBoundAreaData(const char *name)
{
	int bsp, i, k;
	FILE *fp = fopen(name, "rb");

	if (!fp) {
		sprintf(zStr, "DEEP6: Open Error On %s", name);
		D6Err(zStr);
	}
	fseek(fp, 0, SEEK_SET);
	fread(&gBoundAreaN, sizeof gBoundAreaN, 1, fp);
	if (gBoundAreaN >= MAX_BOUNDAREAS) {
		sprintf(zStr, "DEEP6: MAX BOUNDAREAS EXCEEDED");
		D6Err(zStr);
	}
	boundbuff = D6malloc((gBoundAreaN + 1) * sizeof(BoundRec));
	for (i = 0; i < gBoundAreaN + 1; i++) {
		BoundArea[i] = (BoundRec *)boundbuff + i;
		if (i > 0) {
			fseek(fp, i * sizeof(BoundRec), SEEK_SET);
			fread(BoundArea[i], sizeof(BoundRec), 1, fp);
			if (BoundArea[i]->bsp != -1) {
				bsp = BoundArea[i]->bsp;
				if (bsp >= MAX_TERRAIN_BSPS) {
					sprintf(zStr, "DEEP6: BOUNDAREA BSP INVALID : %d", bsp);
					D6Err(zStr);
				}
				if (bsp < bspListN && bspListBSP[bsp]) {
					for (k = 0; k < 3; k++) {
						BoundArea[i]->minimum[k] = bspListBSP[bsp]->origin[k] + BoundArea[i]->minimum[k];
						BoundArea[i]->maximum[k] += bspListBSP[bsp]->origin[k];
					}
				}
			}
		}
	}
	fclose(fp);
}

void LoadSpecials(const char *name)
{
	int i;
	FILE *fp = fopen(name, "rb");

	if (!fp) {
		sprintf(zStr, "DEEP6: Open Error On %s", name);
		D6Err(zStr);
	}
	fseek(fp, 0, SEEK_SET);
	fread(&gSpecialsN, sizeof gSpecialsN, 1, fp);
	if (gSpecialsN >= MAX_SPECIALS) {
		sprintf(zStr, "DEEP6: MAX SPECIALS EXCEEDED");
		D6Err(zStr);
	}
	specbuff = D6malloc((gSpecialsN + 1) * sizeof(SpecialRec));
	for (i = 0; i < gSpecialsN + 1; i++) {
		Special[i] = (SpecialRec *)specbuff + i;
		if (i > 0) {
			fseek(fp, i * sizeof(SpecialRec), SEEK_SET);
			fread(Special[i], sizeof(SpecialRec), 1, fp);
		}
	}
	fclose(fp);
}

void LoadSwitches(const char *name)
{
	int i, obj;
	u32 tag;
	FILE *fp = fopen(name, "rb");

	if (!fp) {
		sprintf(zStr, "DEEP6: Open Error On %s", name);
		D6Err(zStr);
	}
	fseek(fp, 0, SEEK_SET);
	fread(&gNumSwitches, sizeof gNumSwitches, 1, fp);
	if (gNumSwitches >= MAX_SWITCHES - 1) {
		sprintf(zStr, "DEEP6: MAX SWITCHES EXCEEDED");
		D6Err(zStr);
	}
	switchbuff = D6malloc((gNumSwitches + 1) * sizeof(Switch));
	for (i = 0; i < gNumSwitches + 1; i++) {
		tSwitch[i] = (Switch *)switchbuff + i;
		if (i > 0) {
			fseek(fp, i * sizeof(Switch), SEEK_SET);
			fread(tSwitch[i], sizeof(Switch), 1, fp);
			tSwitch[i]->unlocked = 0;
			if (tSwitch[i]->state) {
				WState[gSpokeNumber][tSwitch[i]->stateIndex] = tSwitch[i]->state;
				if (!tSwitch[i]->object)
					continue;
				tag = gOBJTag[GetObjNum(tSwitch[i]->object)];
				if (tag & OBJID_PROP) {
					obj = tag & OBJID_INDEX;
					if (gTerrObj[obj]) {
						if (tSwitch[i]->flags & SWITCHF_ANIMATE)
							gTerrObj[obj]->frame = gTerrObj[obj]->model->sequences[PROPSEQ_OPEN].last;
						if (tSwitch[i]->flags & SWITCHF_SHOWPOLYS)
							GraphObj_HidePolys(gTerrObj[obj], 1, 1);
					}
				}
			}
		}
	}
	fclose(fp);
}

#define EVENT_WORD(pc) (*(i16 *)(evcode + (pc)))
#define EVENT_LONG(pc) (*(int *)(evcode + (pc)))
#define GET_EDATA(var, edata) { (var) = (edata)[EVENT_WORD(address)]; address += sizeof(i16); }

#define MAX_SFXREC (90)

typedef struct {
	i16 start;
	i16 middle;
	i16 end;
} SFXRec;

typedef struct {
	Dice dice;
	u16 mode;
	int time;
} Hazard;

typedef struct {
	int enabled;
	u32 color;
	float nearDistance;
	float farDistance;
	int radius;
	vec3_t origin;
} EventFog;

int gNumSwitches = 0, gPropAnimN = 0, gPropSFXN = 0;
int qEventHead = -1, qEventTail = -1;
EventFog gFogData[2] = {
	{ 0, 0xffffff, 16384.0f, 5120.0f, 32768, { 217088.0f, 0.0f, 83968.0f } },
	{ -1 }
};

Hazard PoolData[32] = {
	{ { 0, 0, 0 }, POOL_HEAL, 5000 },
	{ { 2, 60, 0 }, POOL_POISON, 1000 },
	{ { 0, 0, 0 }, POOL_DRAIN, 5000 }
};

Hazard FireData[32] = {
	{ { 1, 3, 0 }, FIRE_BURN, 500 },
	{ { 1, 3, 0 }, FIRE_HEAL, 500 },
	{ { 2, 3, 4 }, FIRE_LAVA, 500 },
	{ { 2, 3, 4 }, FIRE_BURN, 500 }
};

int gLavaProtFlag = 0;
vec3_t gBeamFixed[MAX_LIGHTBEAM] = {
	{ -7168, -10400, -2016 },
	{ -8208, -12416, -4080 },
	{ -8704, -12800, -8192 },
	{ -3072, -12800, -8192 },
	{ -3072, -12800, -5120 },
	{ 0, -12800, -5120 },
	{ 0, -16384, -14336 },
	{ 0, -16384, -18432 },
	{ -6656, -17408, -18432 },
	{ -6656, -20480, -26624 },
	{ -6656, -21504, -30720 },
	{ -12288, -22528, -30720 },
	{ -23552, -21184, -30720 }
};

vec3_t ObeliskFixed[MAX_OBELISK][2] = {
	{ { -8976, -14096, -8448 }, { -8464, -10592, -7936 } },
	{ { -3328, -14096, -8448 }, { -2816, -10592, -7936 } },
	{ { -3328, -14096, -5376 }, { -2816, -10592, -4864 } },
	{ { -256, -14096, -5376 }, { 256, -10592, -4864 } },
	{ { -256, -17632, -14592 }, { 256, -15360, -14080 } },
	{ { -256, -17632, -18688 }, { 256, -15360, -18176 } },
	{ { -6912, -18912, -18688 }, { -6400, -16192, -18176 } },
	{ { -6912, -21776, -26880 }, { -6400, -19440, -26368 } },
	{ { -6912, -22816, -30976 }, { -6400, -20256, -30464 } },
	{ { -12544, -23968, -30976 }, { -12032, -21264, -30464 } }
};

vec3_t AltarFixed[2] = {
	{ -23808, -23040, -32256 },
	{ -21760, -19456, -29184 }
};

vec3_t AltarProxFixed[2] = {
	{ -26624, -23040, -34816 },
	{ -20480, -19456, -27392 }
};

SFXRec gSfxControl[MAX_SFXREC] = {
	{ 0, 0, 0 },
	{ SFX_CASTLE_A1, 0, SFX_CASTLE_A2 },
	{ SFX_IRONGATE_A, 0, SFX_IRONGATE_B },
	{ SFX_TEMPLEDOOR_A_1, 0, SFX_TEMPLEDOOR_A_2 },
	{ SFX_BOOKCASE_A, 0, SFX_BOOKCASE_B },
	{ SFX_LIFT_II_START, 0, SFX_LIFT_II_STOP },
	{ SFX_TEETER, 0, 0 },
	{ SFX_HUGESTONEWALL_A, 0, SFX_HUGESTONEWALL_B },
	{ SFX_POOLDOOR, 0, 0 },
	{ SFX_SUSDOOR_A, 0, SFX_SUSDOOR_B },
	{ SFX_CRYPTDOOR_A_1, 0, SFX_CRYPTDOOR_A_2 },
	{ SFX_STONESWORDS, 0, 0 },
	{ SFX_POOLPLANK, 0, 0 },
	{ SFX_PENDULUM, 0, 0 },
	{ SFX_RUINSTONEDOOR, 0, SFX_HUGESTONE_D_2 },
	{ SFX_RUINS_A_1, 0, SFX_RUINS_A_2 },
	{ SFX_BRICKWATERDOOR_A, 0, SFX_BRICKWATERDOOR_B },
	{ SFX_GRATEFALL, 0, 0 },
	{ SFX_MARBLE1, 0, SFX_PRISON_A_2 },
	{ SFX_IRONGATEWATER3_A, 0, SFX_IRONGATEWATER3_B },
	{ SFX_HUGESTONE_D_1, 0, SFX_HUGESTONE_D_2 },
	{ SFX_SMALLIFT_START, 0, SFX_SMALLIFT_START2 },
	{ SFX_TILETRAPDOOR, 0, 0 },
	{ SFX_TEMPLEDOOR_C_1, 0, SFX_STEELDOOR_B },
	{ SFX_LARGEBARREL, 0, SFX_SMALLBARREL },
	{ SFX_BOOKVATOR_START, 0, SFX_BOOKVATOR_STOP },
	{ SFX_RUINS_E_1, 0, SFX_RUINS_E_2 },
	{ SFX_CRYPTDOOR_B_1, 0, SFX_CRYPTDOOR_B_2 },
	{ SFX_CRYPTDOOR_A_1, 0, SFX_CRYPTDOOR_A_2 },
	{ SFX_STONELEVATORDOOR_A, 0, SFX_SMALLSTONEDOOR_B },
	{ SFX_STONELEVATORSTART, 0, SFX_STONELEVATORSTOP },
	{ SFX_IRONGATEWATER_A, 0, SFX_IRONGATEWATER_B },
	{ SFX_MINE_A_1, 0, SFX_MINE_A_2 },
	{ SFX_MINELEVATOR_START, 0, SFX_MINELEVATOR_STOP },
	{ SFX_IRONGATE_A, 0, SFX_MINEGATE },
	{ SFX_MINE_E_1, 0, SFX_MINE_E_2 },
	{ SFX_SMALLSTONEDOOR_A, 0, SFX_SMALLSTONEDOOR_B },
	{ SFX_SINGLEWOODOOR_B, 0, SFX_CRYPTDOOR_A_2 },
	{ SFX_WENCH_START, 0, SFX_WENCH_STOP },
	{ SFX_ROCKSLIDE, 0, 0 },
	{ SFX_BIGWOOD_A, 0, SFX_BIGWOOD_B },
	{ SFX_PRISON_A_1, 0, SFX_PRISON_A_2 },
	{ SFX_PRISON_B_1, 0, SFX_PRISON_B_2 },
	{ SFX_STONECIRCLE, 0, 0 },
	{ SFX_HUGEIRONGATE_A, 0, SFX_HUGEIRONGATE_B },
	{ SFX_HUGEWOODGRATE_A, 0, SFX_HUGEWOODGRATE_B },
	{ SFX_CRUSHER1_A, 0, SFX_CRUSHER1_B },
	{ SFX_POMMEL1, 0, 0 },
	{ SFX_STEELSPIKE, 0, 0 },
	{ SFX_PADDLEWHEELS, 0, 0 },
	{ SFX_TILETRAPDOOR, 0, 0 },
	{ SFX_WATER1, 0, 0 },
	{ SFX_TRAPDOOR2, 0, 0 },
	{ SFX_FOUNTAIN2, 0, SFX_CRUSHER1_B },
	{ SFX_BIGWOOD_A, 0, SFX_BIGWOOD_B },
	{ SFX_DEADBOLT, 0, 0 },
	{ SFX_ROTATE_A_LOOP, 0, SFX_ROTATE_B },
	{ SFX_TRAPDOOR2, 0, 0 },
	{ SFX_CRUSHER2_A, 0, SFX_CRUSHER2_B },
	{ SFX_CRUSHER3_A, 0, SFX_CRUSHER3_B },
	{ SFX_RUINSIRONGATE_A, 0, SFX_RUINSIRONGATE_B },
	{ SFX_STONELIFT_A, 0, SFX_STONELIFT_B },
	{ SFX_MARBLECRYPT, 0, 0 },
	{ SFX_RUINS_A_1, 0, SFX_RUINS_F_2 },
	{ SFX_SINGLEWOODOOR_B, 0, SFX_RUINSWINDOW_B },
	{ SFX_HUGEWOODGRATE_A, 0, SFX_HUGEWOODGRATE_B },
	{ SFX_STEELSPIKE2, 0, 0 },
	{ SFX_WOODBEAM_A, 0, SFX_WOODBEAM_B },
	{ SFX_LIGHT, 0, 0 },
	{ SFX_BOLT, 0, 0 },
	{ SFX_PILLARFALL, 0, 0 },
	{ SFX_SUNKEN1_A, 0, SFX_SUNKEN1_B },
	{ SFX_IRONGATEWATER_A, 0, SFX_IRONGATEWATER_B },
	{ SFX_IRONGATEWATER2, 0, 0 },
	{ SFX_POOLDOOR, 0, SFX_IRONGATEWATER_B },
	{ SFX_PILLARFALL2, 0, 0 },
	{ SFX_CRABCAGE, 0, SFX_CRABCAGE_2 },
	{ SFX_MARBLE1, 0, 0 },
	{ SFX_CARTRAIL_A, 0, SFX_CARTRAIL_B },
	{ SFX_ROOMSPIN, 0, 0 },
	{ SFX_WENCH_START, 0, SFX_WENCH_STOP },
	{ SFX_CAVELEVATOR_START, 0, SFX_CAVELEVATOR_STOP },
	{ SFX_ROPE, 0, 0 },
	{ SFX_WOODGEARS, 0, 0 },
	{ SFX_TREASURE, 0, 0 },
	{ SFX_WENCH_START, 0, SFX_WENCH_STOP },
	{ SFX_CAVELEVATOR_START, 0, SFX_CAVELEVATOR_STOP },
	{ SFX_ROPE, 0, 0 },
	{ SFX_WOODGEARS, 0, 0 },
	{ 0, 0, 0 }
};

int propAnimTimer = 0;
static float dadd[3] = { 0, 1, -1 };
int bMonN = 0;

void PropAnimate(int i)
{
	GraphObj *object = gTerrObj[PropAnimData[i].object];
	int seq;

	if (!object)
		return;
	seq = PropAnimData[i].sequence;
	if (object->model->sequences[seq].first > object->model->sequences[seq].last) {
		object->frame--;
		if (object->frame >= object->model->sequences[seq].last)
			return;
		if (PropAnimData[i].nextSequence)
			PropAnimData[i].sequence = PropAnimData[i].nextSequence;
	} else {
		object->frame++;
		if (object->frame <= object->model->sequences[seq].last)
			return;
		if (PropAnimData[i].nextSequence)
			PropAnimData[i].sequence = PropAnimData[i].nextSequence;
	}
	object->frame = object->model->sequences[PropAnimData[i].sequence].first;
}

void PropMove(GraphObj *object, int speed, const vec3_t to)
{
	vec4_t delta;
	vec3_t step;
	float distance;

	if (!object)
		return;
	distance = (float)speed * g_frameMS / gUPDFreq;
	DeltaVec(delta, object->position, to);
	if (distance > delta[3])
		distance = delta[3];
	RemOList(object, object->position);
	VectorSubtract(to, object->position, step);
	VectorNormalize(step);
	VectorScale(step, distance, step);
	Vec3_AddVec3(object->position, step);
	GraphObj_CalcCollBase(object, object->position);
	Terrain_MoveObject(gTerrain, object, object->position);
	AddOList(object, object->position);
	if (gMultiPlayer && gController) {
		g_pushlist = object;
		object->pushNext = 0;
		NetMsg_PUSHPACK(object);
	}
	DeltaVec(delta, object->position, to);
	if (delta[3] < 1.0)
		RemovePropAnimAnt(object);
}

void DoPropAnimation(void)
{
	int i;

	if (propAnimTimer > g_frameMS)
		propAnimTimer -= g_frameMS;
	else {
		propAnimTimer = 62;
		for (i = 0; i < gPropAnimN; i++) {
			if (PropAnimData[i].flags & PROPANIM_SEQUENCE)
				PropAnimate(i);
			if (PropAnimData[i].flags & PROPANIM_TEXTURES)
				GraphObj_UpdateAnimTextures(PropAnimData[i].graph);
			if ((PropAnimData[i].flags & PROPANIM_MOVE) && gTerrObj[PropAnimData[i].object])
				PropMove(gTerrObj[PropAnimData[i].object], PropAnimData[i].nextSequence,
				         PropAnimData[i].destination);
		}
	}
}

void RemovePropAnimAnt(GraphObj *object)
{
	int i, j, remove;

	for (i = 0; i < gPropAnimN;) {
		remove = 0;
		if ((PropAnimData[i].flags & PROPANIM_SEQUENCE) && gTerrObj[PropAnimData[i].object] == object)
			remove = 1;
		if ((PropAnimData[i].flags & PROPANIM_TEXTURES) && PropAnimData[i].graph == object)
			remove = 1;
		if ((PropAnimData[i].flags & PROPANIM_MOVE) && gTerrObj[PropAnimData[i].object] == object)
			remove = 1;
		if (remove) {
			gPropAnimN--;
			for (j = i; j < gPropAnimN; j++)
				memcpy(&PropAnimData[j], &PropAnimData[j + 1], sizeof(PropAnimation));
		} else
			i++;
	}
}

void SetPropAnt(GraphObj *object)
{
	GraphObj_RandomAnimTextures(object);
	PropAnimData[gPropAnimN].graph = object;
	PropAnimData[gPropAnimN].flags = PROPANIM_TEXTURES;
	if (++gPropAnimN >= MAX_PROPANIM)
		gPropAnimN--;
}

void SetPropAnim(int object, int sequence, int next)
{
	GraphObj *prop = gTerrObj[object];

	PropAnimData[gPropAnimN].object = object;
	PropAnimData[gPropAnimN].sequence = sequence;
	PropAnimData[gPropAnimN].nextSequence = next;
	PropAnimData[gPropAnimN].flags = PROPANIM_SEQUENCE;
	prop->frame = prop->model->sequences[sequence].first;
	if (++gPropAnimN >= MAX_PROPANIM)
		gPropAnimN--;
}

void SetPropMove(int object, int speed, const vec3_t to)
{
	PropAnimData[gPropAnimN].object = object;
	PropAnimData[gPropAnimN].sequence = 0;
	PropAnimData[gPropAnimN].nextSequence = speed;
	VectorCopy(to, PropAnimData[gPropAnimN].destination);
	PropAnimData[gPropAnimN].flags = PROPANIM_MOVE;
	if (++gPropAnimN >= MAX_PROPANIM)
		gPropAnimN--;
}

void DoPropSFX(int listener)
{
	int j, i, id;
	float radius;
	vec4_t delta;
	vec3_t offset;

	for (i = 0; i < gPropSFXN;) {
		id = PropSFXData[i].object;
		if (!gTerrObj[id]) {
			gPropSFXN--;
			for (j = i; j < gPropSFXN; j++)
				memcpy(&PropSFXData[j], &PropSFXData[j + 1], sizeof(PropSound));
		} else {
			DeltaVec(delta, gTerrObj[id]->position, gMonster[listener].position);
			radius = PropSFXData[i].radius;
			if (delta[3] < radius) {
				if (PropSFXData[i].active != 1) {
					offset[0] = 0;
					offset[1] = gTerrObj[id]->model->height;
					offset[2] = radius;
					PropSFXData[i].duplicate = Audio__WavePlay_Ex(
						sfxHandle[PropSFXData[i].sound], 1, SFXKIND_PROP, id, offset);
					PropSFXData[i].active = 1;
				}
			} else if (PropSFXData[i].active) {
				Audio__WaveStopDup(sfxHandle[PropSFXData[i].sound], PropSFXData[i].duplicate);
				PropSFXData[i].active = 0;
			}
			i++;
		}
	}
}

void KillPropSFX(void)
{
	int i;

	for (i = 0; i < gPropSFXN; i++) {
		if (PropSFXData[i].active) {
			Audio__WaveStopDup(sfxHandle[PropSFXData[i].sound], PropSFXData[i].duplicate);
			PropSFXData[i].active = 0;
		}
	}
	gPropSFXN = 0;
}

void RemovePropSFX(GraphObj *object)
{
	int i, j;

	for (i = 0; i < gPropSFXN;) {
		if (gTerrObj[PropAnimData[i].object] == object) {
			gPropSFXN--;
			for (j = i; j < gPropSFXN; j++) {
				memcpy(&PropSFXData[j], &PropSFXData[j + 1], sizeof(PropSound));
			}
		} else {
			i++;
		}
	}
}

void SetPropSFX(int object, int sound, int radius)
{
	if (radius > 0) {
		PropSFXData[gPropSFXN].object = object;
		PropSFXData[gPropSFXN].sound = sound;
		PropSFXData[gPropSFXN].radius = radius;
		PropSFXData[gPropSFXN].active = 0;
		PropSFXData[gPropSFXN].duplicate = 0;
		if (++gPropSFXN >= MAX_PROPSFX)
			gPropSFXN--;
	}
}

void DoRadialFog(int mode)
{
}

void EventSpell(int effect, int sound, int spell, const vec3_t from, int actor, vec3_t target, int effectOnly)
{
	mat3_t matrix;

	if (actor != -1) {
		VectorCopy(gMonster[actor].position, target);
		target[1] += gMonster[actor].height * 3 / 4;
	}
	VecBaseToDestDirMat(from, target, matrix);
	NetMsg_SFX_Ex(sound, SFXKIND_POINT, -1, target);
	NetMsg_EFX(effect, from, matrix, target, -1, actor, ItemSpell(spell), effectOnly != 0, -1);
}

void HitLinkSwitch(int source, int slot, int state)
{
	int id;

	if (slot == source)
		return;
	if (source == -1) {
		source = slot;
		if (tSwitch[slot]->stateIndex >= 0)
			WState[gSpokeNumber][tSwitch[slot]->stateIndex] = state;
	}
	if (tSwitch[slot]->state != state) {
		tSwitch[slot]->state = state;
		if (tSwitch[slot]->once)
			tSwitch[slot]->enabled = 0;
		if (tSwitch[slot]->isBsp != 1) {
			id = gOBJTag[GetObjNum(tSwitch[slot]->object)] & OBJID_INDEX;
			if (tSwitch[slot]->state) {
				if (tSwitch[slot]->flags & SWITCHF_ANIMATE)
					ATQAnimSet(gTerrObj[id], PROPSEQ_OPEN);
				if (!(tSwitch[slot]->flags & SWITCHF_STAYOPEN) && (tSwitch[slot]->flags & SWITCHF_SHOWPOLYS))
					GraphObj_HidePolys(gTerrObj[id], 1, 1);
			} else {
				if ((tSwitch[slot]->flags & SWITCHF_ANIMATE) && ASetLoaded(gTerrObj[id], PROPSEQ_CLOSE))
					ATQAnimSet(gTerrObj[id], PROPSEQ_CLOSE);
				if (!(tSwitch[slot]->flags & SWITCHF_STAYOPEN) && (tSwitch[slot]->flags & SWITCHF_SHOWPOLYS))
					GraphObj_HidePolys(gTerrObj[id], 1, 0);
			}
		}
	}
	if (tSwitch[slot]->link)
		HitLinkSwitch(source, tSwitch[slot]->link, tSwitch[slot]->state);
}

void SetLinkStateOpposed(int key)
{
	int i;

	for (i = 1; i < gTriggerN + 1; i++)
		if (Trigger[i]->enabled && Trigger[i]->stateIndex == key)
			Trigger[i]->lastState = !WState[gSpokeNumber][key];
}

void SetLinkSwitch(int source, int i, int state)
{
	int id;

	if (i == source)
		return;
	if (source == -1) {
		source = i;
		if (tSwitch[i]->stateIndex >= 0) {
			WState[gSpokeNumber][tSwitch[i]->stateIndex] = state;
			SetLinkStateOpposed(tSwitch[i]->stateIndex);
		}
	}
	if (tSwitch[i]->state != state) {
		tSwitch[i]->state = state;
		if (tSwitch[i]->once)
			tSwitch[i]->enabled = 0;
		if (tSwitch[i]->isBsp != 1) {
			id = gOBJTag[GetObjNum(tSwitch[i]->object)] & OBJID_INDEX;
			if (tSwitch[i]->state) {
				if (tSwitch[i]->flags & SWITCHF_ANIMATE)
					gTerrObj[id]->frame = gTerrObj[id]->model->sequences[PROPSEQ_OPEN].last;
				if (tSwitch[i]->flags & SWITCHF_SHOWPOLYS)
					GraphObj_HidePolys(gTerrObj[id], 1, 1);
				if (tSwitch[i]->flags & SWITCHF_STAYOPEN)
					tSwitch[i]->unlocked = tSwitch[i]->key;
			} else {
				if ((tSwitch[i]->flags & SWITCHF_ANIMATE) && ASetLoaded(gTerrObj[id], PROPSEQ_CLOSE))
					gTerrObj[id]->frame = gTerrObj[id]->model->sequences[PROPSEQ_CLOSE].last;
				if (tSwitch[i]->flags & SWITCHF_SHOWPOLYS)
					GraphObj_HidePolys(gTerrObj[id], 1, 0);
			}
		}
	}
	if (tSwitch[i]->link)
		SetLinkSwitch(source, tSwitch[i]->link, tSwitch[i]->state);
}

int SwitchItemOK(int player, int required, int slot)
{
	int item;
	char name[40];

	if (player < 0 || player >= MAX_PC || !gMonster[player].active || gMonster[player].status)
		return 0;
	if (slot == -1) {
		NetMsg_PCTALK(player, PCTALK_NEEDSOMETHING, "");
		return 0;
	}
	item = pc[player].inventory[slot].id;
	if (item) {
		ItemName(player, item, slot, name);
		if (item == required) {
			NetMsg_PCTALK(player, PCTALK_TRYING, name);
			return 1;
		}
		NetMsg_PCTALK(player, PCTALK_NOEFFECT, name);
	}
	return 0;
}

void SetItemStats(int player, int slot, int spell, int count, int sides, int bonus,
				  int level, int hitBonus, int charges)
{
	ItemSlot *item = &pc[player].inventory[slot];

	sprintf(item->enchant.name, "%s (+)", Item[item->id].name);
	item->enchant.spell = spell;
	item->quantity = charges;
	item->enchant.damage.count = count;
	item->enchant.damage.sides = sides;
	item->enchant.damage.bonus = bonus;
	item->enchant.enchantLevel = level;
	item->enchant.hitBonus = hitBonus;
	NetMsg_PCITEM(pc[player].owner, player, slot, item);
}

void HitTheSwitch(int player, int tag, int slot, int opened)
{
	TriggerRec *trigger;
	int itemId, isBsp, enchanted, bsp, check, entity, object, i;
	vec3_t pos;

	if (gMultiPlayer && !gController)
		return;
	if (tag & TARGET_BSPENTITY) {
		isBsp = 1;
		bsp = TARGET_BSP(tag);
		entity = tag & OBJID_INDEX;
		object = 0;
	} else {
		isBsp = 0;
		object = tag & OBJID_INDEX;
	}
	for (i = 1; i <= gNumSwitches; i++) {
		if (tSwitch[i]->isBsp != isBsp)
			continue;
		if (isBsp == 1) {
			if (ENTITY_BSP(tSwitch[i]->object) != bsp || ENTITY_NUM(tSwitch[i]->object) != entity)
				continue;
		} else if (gOBJTag[GetObjNum(tSwitch[i]->object)] != tag) {
			continue;
		}
		if (gSpokeNumber == SPOKE_PYRAMID && i == 12 && slot != -1) {
			enchanted = 0;
			if (pc[player].inventory[slot].id == ITEMID_MAVINSWORD) {
				WState[gSpokeNumber][74] = 1;
				pc[player].inventory[slot].flags |= INV_BLACKFIRE;
				SetItemStats(player, slot, SPELL_MAVINSWORD, 4, 6, 8, 5, 5, 25);
				enchanted = 1;
			} else if (pc[player].inventory[slot].id == ITEMID_STAFFOFDEATH) {
				WState[gSpokeNumber][77] = 1;
				pc[player].inventory[slot].flags |= INV_BLACKFIRE;
				SetItemStats(player, slot, SPELL_WORDOFDEATH, 2, 9, 8, 4, 4, 25);
				enchanted = 1;
			}
			if (enchanted)
				return;
		}
		if (tSwitch[i]->enabled) {
			if ((!tSwitch[i]->state || (tSwitch[i]->flags & SWITCHF_LOCKBACK)) && !tSwitch[i]->unlocked && tSwitch[i]->key > 0) {
				if (!opened || !(tSwitch[i]->flags & SWITCHF_PICKLOCK))
					check = 1;
				else
					check = 0;
				if (check && !SwitchItemOK(player, tSwitch[i]->key, slot))
					return;
			}
			tSwitch[i]->state ^= 1;
			if (gSpokeNumber == SPOKE_PYRAMID && i == 12 && tSwitch[i]->state && pc[player].gender == GENDER_FEMALE &&
				!pc[player].questFlags[21]) {
				pc[player].questFlags[21] = 1;
				if (gMultiPlayer && gController)
					NetMsg_PCQFLAG(player, 21);
			}
			if (!tSwitch[i]->unlocked) {
				if (tSwitch[i]->key && (tSwitch[i]->state || (tSwitch[i]->flags & SWITCHF_LOCKBACK)) &&
				    (tSwitch[i]->flags & SWITCHF_USEUPKEY)) {
					if (slot == -1)
						return;
					itemId = pc[player].inventory[slot].id;
					if (itemId == tSwitch[i]->key) {
						if (Item[itemId].flags & ITEM_STACK) {
							if (pc[player].inventory[slot].quantity > 0)
								pc[player].inventory[slot].quantity--;
							else
								pc[player].inventory[slot].quantity = 0;
						} else
							pc[player].inventory[slot].quantity = 0;
						if (!pc[player].inventory[slot].quantity)
							NetMsg_ZEROINVITEM(player, slot);
					}
				}
				if (tSwitch[i]->state) {
					if (tSwitch[i]->key &&
					    ((tSwitch[i]->flags & SWITCHF_USEUPKEY) || (opened && (tSwitch[i]->flags & SWITCHF_PICKLOCK))) &&
						(tSwitch[i]->flags & SWITCHF_STAYOPEN))
						tSwitch[i]->unlocked = tSwitch[i]->key;
					if (isBsp != 1 && (tSwitch[i]->flags & SWITCHF_SHOWPOLYS)) {
						GraphObj_HidePolys(gTerrObj[object], 1, 1);
						NetMsg_XPOLYS(object, 1, 1);
					}
				} else {
					if (tSwitch[i]->key && (tSwitch[i]->flags & SWITCHF_RETURNKEY))
						NetMsg_GIVEITEMTOPC(player, tSwitch[i]->key, GIVE_FOUND, NULL);
					if (isBsp != 1 && (tSwitch[i]->flags & SWITCHF_SHOWPOLYS)) {
						GraphObj_HidePolys(gTerrObj[object], 1, 0);
						NetMsg_XPOLYS(object, 1, 0);
					}
				}
			}
			if (tSwitch[i]->stateIndex >= 0) {
				WState[gSpokeNumber][tSwitch[i]->stateIndex] = tSwitch[i]->state;
			} else {
				trigger = Trigger[abs(tSwitch[i]->stateIndex)];
				ExecuteEventCode(trigger->address, player, trigger->operands);
			}
			if (tSwitch[i]->once)
				tSwitch[i]->enabled = 0;
			if (tSwitch[i]->sound) {
				if (isBsp == 1) {
					GetEntityWorldPos(bspListBSP[bsp], entity, pos);
					NetMsg_SFX_Ex(tSwitch[i]->sound, SFXKIND_BSPENTITY, ENTITY_ID(bsp, entity), pos);
				} else {
					pos[0] = 0.0f;
					pos[1] = gTerrObj[object]->model->height;
					pos[2] = PROPSFX_RANGE;
					NetMsg_SFX_Ex(tSwitch[i]->sound, SFXKIND_PROP, object, pos);
				}
			} else if (!isBsp && Prop[gTerrObjData[object]]->sound > 0) {
				pos[0] = 0.0f;
				pos[1] = gTerrObj[object]->model->height;
				pos[2] = PROPSFX_RANGE;
				NetMsg_SFX_Ex(Prop[gTerrObjData[object]]->sound, SFXKIND_PROP, object, pos);
			}
			if (isBsp != 1 && (tSwitch[i]->flags & SWITCHF_ANIMATE)) {
				if (tSwitch[i]->state || !ASetLoaded(gTerrObj[object], PROPSEQ_CLOSE))
					ATQAnimSet(gTerrObj[object], PROPSEQ_OPEN);
				else
					ATQAnimSet(gTerrObj[object], PROPSEQ_CLOSE);
			}
			if (tSwitch[i]->link)
				HitLinkSwitch(i, tSwitch[i]->link, tSwitch[i]->state);
			NetMsg_PCTALK(player, PCTALK_OKAY, "");
		} else {
			if (isBsp == 0)
				strcpy(zStr, Prop[gTerrObjData[object]]->name);
			else if (isBsp == 1)
				GetBspEntityName(ENTITY_ID(bsp, entity), zStr);
			NetMsg_PCTALK(player, PCTALK_NOTWORKING, zStr);
		}
	}
}

int UsingTheRightKey(int player, int tag, int slot)
{
	int i, entity, bsp, isBsp;

	if (slot == -1)
		return 0;
	if (tag & TARGET_BSPENTITY) {
		bsp = TARGET_BSP(tag);
		entity = tag & OBJID_INDEX;
		isBsp = 1;
	} else {
		isBsp = 0;
	}
	for (i = 1; i <= gNumSwitches; i++) {
		if (tSwitch[i]->isBsp != isBsp)
			continue;
		if (isBsp == 1) {
			if (ENTITY_BSP(tSwitch[i]->object) != bsp || ENTITY_NUM(tSwitch[i]->object) != entity)
				continue;
		} else if (gOBJTag[GetObjNum(tSwitch[i]->object)] != tag) {
			continue;
		}
		if (tSwitch[i]->key > 0 && pc[player].inventory[slot].id == tSwitch[i]->key)
			return 1;
	}
	return 0;
}

void LoadSFXRecord(int i)
{
	int sound;

	if (i >= 1) {
		sound = gSfxControl[i].start;
		if (sound > 0)
			LoadNonResidentSound(sound);
		sound = gSfxControl[i].end;
		if (sound > 0)
			LoadNonResidentSound(sound);
	}
}

void LoadBSPEntitySFX(void)
{
	int *edata, i, done, address, next, words, queued;
	i16 op;

	for (i = 1; i < gTriggerN + 1; i++) {
		address = Trigger[i]->address;
		done = 0;
		edata = Trigger[i]->operands;
		do {
			op = EVENT_WORD(address);
			address += sizeof(i16);
			queued = 0;
			if (op & EV_QUEUED) {
				queued = 1;
				op &= ~EV_QUEUED;
			}
			words = EVENT_WORD(address);
			address += sizeof(i16);
			next = address + words * sizeof(i16);
			if (queued)
				next += sizeof(int);
			switch (op) {
			case EV_END:
				done = 1;
				break;
			case EV_GOTO: case EV_IFSTATE: case EV_IFHAVEITEM: case EV_IFPARTYINBOUNDS:
			case EV_IFUSINGITEM: case EV_IFNOTOCCUPIED: case EV_IFOCCUPIED: case EV_IFOBJINBOUNDS:
			case EV_IFSWITCH: case EV_IFEQUIPPED: case EV_IFMONEXIST:
				next += sizeof(int);
				break;
			case EV_OPENDOOR: case EV_CLOSEDOOR:
				address += 3 * sizeof(i16);
				LoadSFXRecord(edata[EVENT_WORD(address)]);
				break;
			case EV_OPENDBLDOOR: case EV_CLOSEDBLDOOR:
				address += 4 * sizeof(i16);
				LoadSFXRecord(edata[EVENT_WORD(address)]);
				break;
			case EV_MOVEENTITY:
				address += 6 * sizeof(i16);
				LoadSFXRecord(edata[EVENT_WORD(address)]);
				break;
			}
			address = next;
		} while (!done);
	}
}

void SendBSPEntityData(int recipient)
{
	int i, done, *edata, address, next, id, bsp, nav, second, words;
	int queued, flag;
	float position;
	i16 op;

	for (i = 1; i < gTriggerN + 1; i++) {
		address = Trigger[i]->address;
		done = 0;
		edata = Trigger[i]->operands;
		do {
			op = EVENT_WORD(address);
			address += sizeof(i16);
			queued = 0;
			if (op & EV_QUEUED) {
				queued = 1;
				op &= ~EV_QUEUED;
			}
			words = EVENT_WORD(address);
			address += sizeof(i16);
			next = address + words * sizeof(i16);
			if (queued)
				next += sizeof(int);
			switch (op) {
			case EV_END:
				done = 1;
				break;
			case EV_GOTO: case EV_IFSTATE: case EV_IFHAVEITEM: case EV_IFPARTYINBOUNDS:
			case EV_IFUSINGITEM: case EV_IFNOTOCCUPIED: case EV_IFOCCUPIED: case EV_IFOBJINBOUNDS:
			case EV_IFSWITCH: case EV_IFEQUIPPED: case EV_IFMONEXIST:
				next += sizeof(int);
				break;
			case EV_OPENDOOR: case EV_CLOSEDOOR: case EV_MOVEENTITY:
				GET_EDATA(id, edata);
				address += sizeof(i16);
				GET_EDATA(nav, edata);
				bsp = ENTITY_BSP(id);
				id = ENTITY_NUM(id);
				if (bspListBSP[bsp]) {
					MoveEntity(bspListBSP[bsp], id, 0.0f, 1, MOVENT_QUERY, &position);
					flag = 0;
					if (nav > 0)
						nav = GetNavPntIdx(bspListBSP[bsp], nav);
					if (nav > 0 && (bspListBSP[bsp]->navpnts[nav].flags & NAV_BLOCKED))
						flag = 1;
					NetMsg_ADDGENTPACK(recipient, bsp, id, position, nav, flag);
				}
				break;
			case EV_OPENDBLDOOR: case EV_CLOSEDBLDOOR:
				GET_EDATA(id, edata);
				GET_EDATA(second, edata);
				address += sizeof(i16);
				GET_EDATA(nav, edata);
				bsp = ENTITY_BSP(id);
				id = ENTITY_NUM(id);
				second = ENTITY_NUM(second);
				if (bspListBSP[bsp]) {
					MoveEntity(bspListBSP[bsp], id, 0.0f, 1, MOVENT_QUERY, &position);
					flag = 0;
					if (nav > 0)
						nav = GetNavPntIdx(bspListBSP[bsp], nav);
					if (nav > 0 && (bspListBSP[bsp]->navpnts[nav].flags & NAV_BLOCKED))
						flag = 1;
					NetMsg_ADDGENTPACK(recipient, bsp, id, position, nav, flag);
					MoveEntity(bspListBSP[bsp], second, 0.0f, 1, MOVENT_QUERY, &position);
					NetMsg_ADDGENTPACK(recipient, bsp, second, position, 0, 0);
				}
				break;
			}
			address = next;
		} while (!done);
	}
	NetMsg_FLUSHGENTPACK(recipient);
}

void SendSWITCHData(int recipient)
{
	u8 groups[4];
	i16 any, frame;
	int count, j, id, i;
	u32 tag;

	for (i = 1; i <= gNumSwitches; i++) {
		tag = gOBJTag[GetObjNum(tSwitch[i]->object)];
		id = tag & OBJID_INDEX;
		any = 0;
		memset(groups, 0, sizeof(groups));

		count = gTerrObj[id]->model->parts->nGroups;
		if (count > 4)
			count = 4;

		for (j = 1; j < count; j++) {
			groups[j] = gTerrObj[id]->visibility[j];
			if (groups[j])
				any = 1;
		}

		frame = gTerrObj[id]->frame;
		if (any || frame)
			NetMsg_ADDSWITCHPACK(recipient, id, any, frame, groups);
	}
	NetMsg_FLUSHSWITCHPACK(recipient);
}

void SegWrite_BSPEntityData(FILE *file)
{
	i16 op;
	int nav, done, queued, *edata, address, next, id, second, flag, words;
	int i, bsp;
	float position;

	SegHeader.entityOffset = ftell(file);
	SegHeader.entityCount = 0;

	for (i = 1; i < gTriggerN + 1; i++) {
		address = Trigger[i]->address;
		done = 0;
		edata = Trigger[i]->operands;
		do {
			op = EVENT_WORD(address);
			address += sizeof(i16);
			queued = 0;
			if (op & EV_QUEUED) {
				queued = 1;
				op &= ~EV_QUEUED;
			}
			words = EVENT_WORD(address);
			address += sizeof(i16);
			next = address + words * sizeof(i16);
			if (queued)
				next += sizeof(int);
			switch (op) {
			case EV_END:
				done = 1;
				break;
			case EV_GOTO: case EV_IFSTATE: case EV_IFHAVEITEM: case EV_IFPARTYINBOUNDS:
			case EV_IFUSINGITEM: case EV_IFNOTOCCUPIED: case EV_IFOCCUPIED: case EV_IFOBJINBOUNDS:
			case EV_IFSWITCH: case EV_IFEQUIPPED: case EV_IFMONEXIST:
				next += sizeof(int);
				break;
			case EV_OPENDOOR: case EV_CLOSEDOOR: case EV_MOVEENTITY:
				GET_EDATA(id, edata);
				address += sizeof(i16);
				GET_EDATA(nav, edata);
				bsp = ENTITY_BSP(id);
				id = ENTITY_NUM(id);
				if (bspListBSP[bsp]) {
					MoveEntity(bspListBSP[bsp], id, 0.0f, 1, MOVENT_QUERY, &position);
					flag = 0;
					if (nav > 0)
						nav = GetNavPntIdx(bspListBSP[bsp], nav);
					if (nav > 0 && (bspListBSP[bsp]->navpnts[nav].flags & NAV_BLOCKED))
						flag = 1;
					SegWrite_EntData(file, bsp, id, position, nav, flag);
				}
				break;
			case EV_OPENDBLDOOR: case EV_CLOSEDBLDOOR:
				GET_EDATA(id, edata);
				GET_EDATA(second, edata);
				address += sizeof(i16);
				GET_EDATA(nav, edata);
				bsp = ENTITY_BSP(id);
				id = ENTITY_NUM(id);
				second = ENTITY_NUM(second);
				if (bspListBSP[bsp]) {
					MoveEntity(bspListBSP[bsp], id, 0.0f, 1, MOVENT_QUERY, &position);
					flag = 0;
					if (nav > 0)
						nav = GetNavPntIdx(bspListBSP[bsp], nav);
					if (nav > 0 && (bspListBSP[bsp]->navpnts[nav].flags & NAV_BLOCKED))
						flag = 1;
					SegWrite_EntData(file, bsp, id, position, nav, flag);
					MoveEntity(bspListBSP[bsp], second, 0.0f, 1, MOVENT_QUERY, &position);
					SegWrite_EntData(file, bsp, second, position, 0, 0);
				}
				break;
			}
			address = next;
		} while (!done);
	}
}

void InitEventQueue(void)
{
	qEventHead = -1;
	qEventTail = -1;
	memset(qEvent, 0, sizeof qEvent);
}

void AddQEvent(int pc, int player, int *edata)
{
	long i;

	for (i = 0; i < MAX_QEVENTS; i++)
		if (!qEvent[i].active)
			break;
	if (i >= MAX_QEVENTS) {
		sprintf(zStr, "DEEP6: ERROR - MAX_QEVENTS Exceeded");
		D6Err(zStr);
	}
	if (qEventHead == -1) {
		qEventTail = qEventHead = i;
		qPrev[i] = -1;
		qNext[i] = -1;
	} else {
		if (qEventTail == -1) {
			sprintf(zStr, "DEEP6: ERROR - AddQEvent (qEventTAIL==-1)");
			D6Err(zStr);
		}
		qNext[qEventTail] = i;
		qPrev[i] = qEventTail;
		qNext[i] = -1;
		qEventTail = i;
	}
	memset(&qEvent[i], 0, sizeof qEvent[i]);
	qEvent[i].pc = pc;
	qEvent[i].active = 1;
	qEvent[i].started = 0;
	qEvent[i].edata = edata;
	qEvent[i].player = player;
}

void RemQEvent(int slot)
{
	if (qNext[slot] == -1)
		qEventTail = qPrev[slot];
	if (qPrev[slot] == -1)
		qEventHead = qNext[slot];
	if (qPrev[slot] != -1)
		qNext[qPrev[slot]] = qNext[slot];
	if (qNext[slot] != -1)
		qPrev[qNext[slot]] = qPrev[slot];
	qEvent[slot].active = 0;
}

void PurgeQEvent(int entity)
{
	int slot, next, address, id;
	i16 op;

	for (slot = qEventHead; slot != -1; slot = next) {
		next = qNext[slot];
		if (!qEvent[slot].active) {
			sprintf(zStr, "DEEP6:(PurgeQEvent) Non-Active QEvent in Queue");
			D6Debug(zStr, 0);
		}
		address = qEvent[slot].pc;
		op = EVENT_WORD(address);
		address += sizeof(i16);
		if (op & EV_QUEUED)
			op &= ~EV_QUEUED;
		else {
			sprintf(zStr, "DEEP6: ERROR - Non-Queue Event in Queue");
			D6Err(zStr);
		}
		address += sizeof(i16);
		switch (op) {
		case EV_OPENDOOR: case EV_CLOSEDOOR: case EV_OPENDBLDOOR: case EV_CLOSEDBLDOOR: case EV_MOVEENTITY:
			GET_EDATA(id, qEvent[slot].edata);
			if (id == entity)
				RemQEvent(slot);
			break;
		}
	}
}

int CheckQEvent(int entity)
{
	int slot, next, address, id;
	i16 op;

	for (slot = qEventHead; slot != -1; slot = next) {
		next = qNext[slot];
		if (!qEvent[slot].active) {
			sprintf(zStr, "DEEP6:(CheckQEvent) Non-Active QEvent in Queue");
			D6Debug(zStr, 0);
		}
		address = qEvent[slot].pc;
		op = EVENT_WORD(address);
		address += sizeof(i16);
		if (op & EV_QUEUED)
			op &= ~EV_QUEUED;
		else {
			sprintf(zStr, "DEEP6: ERROR - Non-Queue Event in Queue");
			D6Err(zStr);
		}
		address += sizeof(i16);
		switch (op) {
		case EV_OPENDOOR: case EV_CLOSEDOOR: case EV_OPENDBLDOOR: case EV_CLOSEDBLDOOR: case EV_MOVEENTITY:
			GET_EDATA(id, qEvent[slot].edata);
			if (id == entity)
				return 0;
			break;
		}
	}
	return 1;
}

int FetchQEventReturnAddress(int address)
{
	int words;

	address += sizeof(i16);
	words = EVENT_WORD(address);
	address += sizeof(i16);
	address += words * sizeof(i16);
	return EVENT_LONG(address);
}

void QEventDone(int slot, int pc)
{
	int resume = FetchQEventReturnAddress(pc);
	int *edata;
	int player;

	if (!qEvent[slot].active) {
		sprintf(zStr, "DEEP6:(QEventDone<PRE) Non-Active QEvent in Queue");
		D6Debug(zStr, 0);
	}
	player = qEvent[slot].player;
	edata = qEvent[slot].edata;
	RemQEvent(slot);
	ExecuteEventCode(resume, player, edata);
}

extern int Random(int);

void InPool(int pool, int player)
{
	long i;

	if (player < 0 || player >= MAX_PC || !gMonster[player].active)
		return;
	PCPoolFlag[player] = 1;
	if (PCPoolTime[player] > g_frameMS) {
		PCPoolTime[player] -= g_frameMS;
		return;
	}
	PCPoolTime[player] = PoolData[pool].time;
	switch (PoolData[pool].mode) {
	case POOL_HEAL: case POOL_DRAIN:
		if (PoolData[pool].mode == POOL_DRAIN && player < MAX_PC && gMonster[player].maxHP > 2) {
			gMonster[player].maxHP -= Random(3);
			if (gMonster[player].maxHP < 1)
				gMonster[player].maxHP = 1;
			pc[player].maxHP = gMonster[player].maxHP;
		}
		gMonster[player].currentHP = gMonster[player].maxHP;
		pc[player].currentHP = pc[player].maxHP;
		gMonster[player].status = STATUS_OK;
		pc[player].status = STATUS_OK;
		for (i = 0; i < SCHOOL_NUMOF; i++)
			pc[player].mana[i] = pc[player].maxMana[i];
		NetMsg_SFX_Ex(SFX_HEAL, SFXKIND_MONSTER, player, NULL);
		sprintf(zStr, spokestr[50], pc[player].name);
		CombatMessage(0, zStr, 1000, COLOR_WHITE);
		break;
	case 1:
		break;
	case POOL_POISON:
		PoisonMonster(player, player, PoolData[pool].dice.count, PoolData[pool].dice.sides, zStr);
		NetMsg_SFX_Ex(SFX_WEAKEN, SFXKIND_MONSTER, player, NULL);
		sprintf(zStr, spokestr[51], pc[player].name);
		CombatMessage(0, zStr, 1000, COLOR_WHITE);
		break;
	}
	NetMsg_PMAN(player);
	gPartyU[player] = 1;
}

void InFire(int fire, int player)
{
	char message[256];
	int active, roll;

	if (player < 0 || player >= MAX_PC || !gMonster[player].active)
		return;
	PCFireFlag[player] = 1;
	active = gMonster[player].status < STATUS_DEAD;
	if (FireData[fire].mode != FIRE_LAVA && gMonster[player].status)
		return;
	if (PCFireTime[player] > g_frameMS) {
		PCFireTime[player] -= g_frameMS;
		return;
	}
	PCFireTime[player] = FireData[fire].time;
	if (!(FireData[fire].mode == FIRE_LAVA && !active)) {
		message[0] = 0;
		switch (FireData[fire].mode) {
		case FIRE_BURN:
			if (gMonster[player].enchantFlags & ENCHANTF_LAVAWALK) {
				if (!gLavaProtFlag) {
					sprintf(zStr, spokestr[87], MyName(player));
					CombatMessage(0, zStr, 1000, COLOR_WHITE);
					gLavaProtFlag = 1;
				}
				return;
			}
			roll = DiceRoll(FireData[fire].dice);
			sprintf(zStr, spokestr[52], MyName(player));
			DamageMonster(player, roll, -1, message, SFX_SPARKS, RESIST_FIRE);
			CombatMessage(0, zStr, 1000, COLOR_WHITE);
			if (message[0])
				CombatMessage(0, message, 1000, COLOR_WHITE);
			break;
		case FIRE_HEAL:
			if (!gMonster[player].status) {
				gMonster[player].currentHP += DiceRoll(FireData[fire].dice);
				if (gMonster[player].currentHP > gMonster[player].maxHP)
					gMonster[player].currentHP = gMonster[player].maxHP;
				pc[player].currentHP = gMonster[player].currentHP;
				NetMsg_SFX_Ex(SFX_HEAL, SFXKIND_MONSTER, player, NULL);
				sprintf(zStr, spokestr[53], MyName(player));
				CombatMessage(0, zStr, 1000, COLOR_WHITE);
			}
			break;
		case FIRE_LAVA:
			if (gMonster[player].enchantFlags & ENCHANTF_LAVAWALK) {
				if (!gLavaProtFlag) {
					sprintf(zStr, spokestr[87], MyName(player));
					CombatMessage(0, zStr, 1000, COLOR_WHITE);
					gLavaProtFlag = 1;
				}
				return;
			}
			roll = DiceRoll(FireData[fire].dice);
			sprintf(zStr, spokestr[54], MyName(player));
			DamageMonster(player, roll, -1, message, SFX_FIREBALL, RESIST_FIRE);
			CombatMessage(0, zStr, 1000, COLOR_WHITE);
			if (message[0])
				CombatMessage(0, message, 1000, COLOR_WHITE);
			break;
		}
	}
	if (active) {
		gPartyU[player] = 1;
		NetMsg_PMAN(player);
	}
}

int FindValidBspSpace(BSPFile *bsp, const vec3_t base, vec3_t delta, int spacing)
{
	vec3_t point, local;
	int z, y, x;

	for (z = 0; z < 3; z++) {
		delta[2] = dadd[z] * spacing;
		for (x = 0; x < 3; x++) {
			delta[0] = dadd[x] * spacing;
			for (y = 0; y < 3; y++) {
				delta[1] = dadd[y] * spacing;
				VectorAdd(base, delta, point);
				World2BspTrans(bsp, point, local);
				if (ValidBSPPoint(bsp, local, 0, 0))
					return 1;
			}
		}
	}
	return 0;
}

int FindValidOBJSpace(BSPFile *bsp, const vec3_t base, vec3_t delta, int spacing, float radius)
{
	vec3_t point;
	int x, z;

	for (z = 0; z < 3; z++) {
		delta[2] = spacing * dadd[z];
		for (x = 0; x < 3; x++) {
			delta[0] = spacing * dadd[x];
			VectorAdd(base, delta, point);
			if (ObjectSpaceOK(point, radius, bsp))
				return 1;
		}
	}
	return 0;
}

extern int InBSPArea(const vec3_t);
extern PCMount gPCMount[];

void TranslateToBSP(int index, int bspNum, int destNav, int lastNav)
{
	Monster *actor;
	int old;
	int found = 0;
	float spacing;
	vec3_t delta;

	if (index < 0 || !gMonster[index].active || gMonster[index].mount != -1)
		return;
	old = InBSPArea(gMonster[index].position);
	if (old == -1 || old == bspNum)
		return;
	actor = &gMonster[index];
	if (destNav)
		actor->path.destNav = destNav;
	else
		actor->path.destNav = 0;
	if (lastNav)
		actor->path.lastNav = lastNav;
	else
		actor->path.lastNav = actor->path.linkNav;
	actor->path.destTnav = 0;
	actor->path.lastTnav = 0;
	actor->path.linkNav = 0;
	actor->path.timer = 0;
	actor->path.waitTime = 0;
	actor->path.waitNav = 0;
	RemOList(actor->object, actor->position);
	Vec3_SubVec3(actor->position, bspListBSP[old]->origin);
	Vec3_AddVec3(actor->position, bspListBSP[bspNum]->origin);
	spacing = 16.0f;
	do {
		delta[0] = 0;
		delta[1] = 0;
		delta[2] = 0;
		if (spacing < 128.0)
			spacing *= 2.0f;
		else
			spacing += 128.0;
		found = FindValidBspSpace(bspListBSP[bspNum], actor->position, delta, spacing);
	} while (!found && spacing < 1024.0);
	if (found) {
		VectorAdd(actor->position, delta, actor->position);
	}
	AddOList(actor->object, actor->position);
	GraphObj_CalcCollBase(actor->object, actor->position);
	SetMonsterGraphObject(index);
	if (gMonster[index].mountSlot != -1)
		SetMonsterMount(index, gMonster[index].mountSlot);
	if (index == gCamMan)
		gResetSkyFlag = 1;
	NetMsg_MONXLATE(index);
}

void MoveToNavPoint(int index, const vec3_t target, float speed, int nav, int face)
{
	Monster *actor;
	vec3_t direction;
	vec4_t delta;
	MoveRequest move;

	if (index < 0 || !gMonster[index].active || gMonster[index].mount != -1)
		return;
	actor = &gMonster[index];
	actor->path.waitTime = 0;
	actor->path.destNav = 0;
	actor->path.lastNav = 0;
	actor->path.destTnav = 0;
	actor->path.lastTnav = 0;
	actor->path.linkNav = 0;
	actor->path.waitNav = 0;
	VectorSubtract(target, actor->object->collBase, direction);
	VectorNormalize(direction);
	speed = g_frameMS * speed / gUPDFreq;
	DeltaVec(delta, actor->object->collBase, target);
	if (speed > delta[3])
		speed = delta[3];
	VectorScale(direction, speed, direction);
	move.object = actor->object;
	VectorCopy(actor->position, move.old);
	Vec3_AddVec3(actor->position, direction);
	if (actor->flags & MONF_INANIMATE)
		D6_AdjustBase(gTerrain, actor->position, 0.0f);
	if (actor->npcId == NPC_GEZERREDRA1)
		actor->motion |= MOTION_NOGRAVITY;
	move.stepHeight = MOVE_STEPHEIGHT;
	move.flags = MOVEF_SLIDE;
	if (face)
		MonsterRotate(index, VecAngle(move.old[0], move.old[2],
									  actor->position[0], actor->position[2]));
	world_move(&move);
	if (gMultiPlayer && gController)
		NetMsg_PUSHPACK(g_pushlist);
	CheckPushyExtObjects(g_pushlist);
	if (gMonster[index].mountSlot != -1) {
		gPCMount[gMonster[index].mountSlot].steering = 1;
		SetMonsterMount(index, gMonster[index].mountSlot);
	}
	SetMonsterGraphObject(index);
	if (gMonster[index].definition && (gMonster[index].definition->flags & MONREC_MOUNT) &&
	    gMonster[index].status == STATUS_INANIMATE) {
		gCartMON = index;
		gNewCartSFX = SFX_MINECART_LOOP1;
	}
	NetMsg_MONXLATE(index);
}

void RotateToNavPoint(int index, vec3_t target)
{
	Monster *actor;
	int heading;

	if (index < 0 || !gMonster[index].active || gMonster[index].mount != -1)
		return;
	actor = &gMonster[index];
	if (actor->flags & MONF_INANIMATE)
		D6_AdjustBase(gTerrain, target, 0.0f);
	heading = VecAngle(actor->position[0], actor->position[2], target[0], target[2]);
	if (heading != gMonster[index].rotation[1]) {
		MonsterRotate(index, heading);
		if (gMonster[index].mountSlot != -1)
			SetMonsterMount(index, gMonster[index].mountSlot);
		SetMonsterGraphObject(index);
		NetMsg_MONXLATE(index);
	}
}

void TeleportMonsterToBase(int index, const vec3_t point)
{
	Monster *actor = &gMonster[index];

	actor->path.timer = 0;
	actor->path.waitTime = 0;
	actor->path.destNav = 0;
	actor->path.lastNav = 0;
	actor->path.destTnav = 0;
	actor->path.lastTnav = 0;
	actor->path.linkNav = 0;
	actor->path.waitNav = 0;
	RemOList(actor->object, actor->position);
	VectorCopy(point, actor->position);
	AddOList(actor->object, actor->position);
	GraphObj_CalcCollBase(actor->object, actor->position);
	SetMonsterGraphObject(index);
	if (gMonster[index].mountSlot != -1)
		SetMonsterMount(index, gMonster[index].mountSlot);
	VectorCopy(gMonster[index].position, gMonster[index].goal);
	gMonster[index].path.timer = 0;
	if (index == gCamMan)
		gResetSkyFlag = 1;
	NetMsg_MONXLATE(index);
}

void Teleport(int index, int bspNum, vec3_t target)
{
	int found;
	BSPFile *bsp;
	vec3_t delta, base;
	float spacing;

	if (index < 0 || !gMonster[index].active || gMonster[index].mount != -1)
		return;
	bsp = NULL;
	if (InBSPArea(gMonster[index].position) != bspNum)
		return;
	if (bspNum != -1)
		bsp = bspListBSP[bspNum];
	VectorCopy(target, base);
	base[1] += gMonster[index].object->model->height;
	spacing = 128.0f;
	do {
		delta[0] = 0;
		delta[1] = 0;
		delta[2] = 0;
		spacing += 128.0;
		found = FindValidOBJSpace(bsp, base, delta, spacing, gMonster[index].object->model->radius);
	} while (!found && spacing < 4096.0);
	if (found) {
		VectorAdd(base, delta, base);
	}
	D6_AdjustBase(gTerrain, base, 0.0f);
	if (base[1] < target[1])
		base[1] = target[1];
	VectorCopy(base, target);
	TeleportMonsterToBase(index, target);
}

void LadderClimb(int index, int prop, int propB, int propC, int propD)
{
	vec4_t delta;
	vec3_t pos;
	int n, props[4], i, found, heading;

	if (index == -1)
		return;

	n = 0;
	if (prop && gTerrObj[prop])
		props[n++] = prop;
	if (propB && gTerrObj[propB])
		props[n++] = propB;
	if (propC && gTerrObj[propC])
		props[n++] = propC;
	if (propD && gTerrObj[propD])
		props[n++] = propD;
	if (!n)
		return;

	found = 0;
	for (i = 0; i < n && !found; i++) {
		prop = props[i];
		VectorCopy(gTerrObj[prop]->position, pos);
		pos[1] = gMonster[index].position[1];
		DeltaVec(delta, gMonster[index].position, pos);
		if (fabs(delta[3]) <= gMonster[index].object->model->radius
				+ gTerrObj[prop]->model->radius + 128.0)
			found = 1;
	}

	if (found) {
		found = 0;
		for (i = 0; i < n && !found; i++) {
			prop = props[i];
			heading = VecAngle(gMonster[index].position[0], gMonster[index].position[2],
				gTerrObj[prop]->position[0], gTerrObj[prop]->position[2]);
			if (abs(VecAngleDif(gMonster[index].rotation[1], heading)) <= 96)
				found = 1;
		}

		if (found) {
			gMonster[index].motion |= MOTION_NOGRAVITY | MOTION_LADDER;
			gMonster[index].object->velocity = 0;
		}
	}
}

void EndTheGame(int endNum)
{
	if (endNum < 0 || endNum > 2)
		endNum = 0;
	gEventMovieFlag = endNum + 1;
	gTownNumber = TOWN_BRIMLOCH;
	gGameState = GS_LEAVESPOKE;
}

u32 DisablePCAop(int, int, u32);

void ExecuteEventCode(int address, int player, int *edata)
{
	int arg1;
	vec3_t rotation, point;
	int ready;
	vec3_t target;
	char text[256];
	int arg4;
	char report[256];
	i16 op;
	int arg2, start, i, slot, arg5, arg3;
	u32 controller;
	int arg7, arg6, done = 0;

	do {
		start = address;
		op = EVENT_WORD(address);
		address += sizeof(i16);
		if (op & EV_QUEUED)
			op &= ~EV_QUEUED;
		address += sizeof(i16);
		switch (op) {
		case EV_IFSTATE:
			GET_EDATA(arg1, edata);
			if (WState[gSpokeNumber][arg1])
				address = EVENT_LONG(address);
			else
				address += sizeof(int);
			break;
		case EV_GOTO:
			address = EVENT_LONG(address);
			break;
		case EV_OPENDOOR:
			PurgeQEvent(edata[EVENT_WORD(address)]);
			edata[EDATA_SFXON] = 0;
			edata[EDATA_REVERSED] = 0;
			AddQEvent(start, player, edata);
			done = 1;
			break;
		case EV_CLOSEDOOR:
			PurgeQEvent(edata[EVENT_WORD(address)]);
			edata[EDATA_SFXON] = 0;
			edata[EDATA_REVERSED] = 0;
			AddQEvent(start, player, edata);
			done = 1;
			break;
		case EV_DELAY:
			AddQEvent(start, player, edata);
			done = 1;
			break;
		case EV_SETWSTATE:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			WState[gSpokeNumber][arg1] = arg2;
			break;
		case EV_TOGGLEWSTATE:
			GET_EDATA(arg1, edata);
			WState[gSpokeNumber][arg1] ^= 1;
			break;
		case EV_SETASWITCH:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			HitLinkSwitch(-1, arg1, arg2);
			break;
		case EV_TOGGLESWITCH:
			GET_EDATA(arg1, edata);
			arg2 = tSwitch[arg1]->state ^ 1;
			HitLinkSwitch(-1, arg1, arg2);
			break;
		case EV_ACTIVATEEVENT:
			GET_EDATA(arg1, edata);
			Trigger[arg1]->enabled = 1;
			break;
		case EV_DEACTIVATEEVENT:
			GET_EDATA(arg1, edata);
			Trigger[arg1]->enabled = 0;
			break;
		case EV_ENABLEBOUNDS:
			GET_EDATA(arg1, edata);
			BoundArea[arg1]->enabled = 1;
			if (BoundArea[arg1]->once == ONCE_PERPLAYER)
				BoundArea[arg1]->enabled = ENABLED_ALLPLAYERS;
			break;
		case EV_DISABLEBOUNDS:
			GET_EDATA(arg1, edata);
			BoundArea[arg1]->enabled = 0;
			break;
		case EV_ENABLEASWITCH:
			GET_EDATA(arg1, edata);
			tSwitch[arg1]->enabled = 1;
			break;
		case EV_DISABLEASWITCH:
			GET_EDATA(arg1, edata);
			tSwitch[arg1]->enabled = 0;
			break;
		case EV_SETOBJECT:
			GET_EDATA(arg1, edata);
			GET_EDATA(point[0], edata);
			GET_EDATA(point[1], edata);
			GET_EDATA(point[2], edata);
			GET_EDATA(arg2, edata);
			if (arg2 != -1) {
				if (!bspListBSP[arg2])
					D6Err("DEEP6: SETOBJECT BSP IS NULL");
				Vec3_AddVec3(point, bspListBSP[arg2]->origin);
			}
			PutItemInTheWorld(arg1, point, 256.0f, 64, LOADITEM_ADJUSTBASE | LOADITEM_PHYSICS, 0);
			break;
		case 19: case 20: case 21: case 22: case 24: case 26:
		case 29: case 31: case 32:
			break;
		case EV_GIVEPCABIL:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			GET_EDATA(arg3, edata);

			if (player < 0 || player >= MAX_PC)
				break;
			if (!gMonster[player].active || gMonster[player].status != STATUS_OK)
				break;
			if (pc[player].questFlags[arg3])
				arg1 = GIVEABIL_CURE;
			if (arg1 == GIVEABIL_TRAIT) {
				if (arg2 == GIVEABIL_BYROLE) {
					arg2 = 0;
					switch (pc[player].role) {
					case ROLE_WARRIOR: case ROLE_RANGER: case ROLE_SAMURAI: case ROLE_PALADIN: case ROLE_BARBARIAN: case ROLE_MONK:
					case ROLE_NINJA: case ROLE_ASSASSIN: case ROLE_ZENMASTER: case ROLE_VALKYRIE:
						if (!Random(2))
							arg2 = TRAIT_GIANTSTRIKE;
						else
							arg2 = TRAIT_BERSERK;
						break;
					case ROLE_WIZARD: case ROLE_PRIEST: case ROLE_ROGUE: case ROLE_BARD: case ROLE_WARLOCK:
						arg1 = GIVEABIL_ABILITY;
						arg2 = ABILITY_FORTITUDE;
						break;
					}
				}
				if (arg1 == GIVEABIL_TRAIT && Random(2)) {
					arg1 = GIVEABIL_ABILITY;
					arg2 = ABILITY_FORTITUDE;
				}
				if (arg1 == GIVEABIL_TRAIT && HasTrait(player, arg2))
					arg1 = GIVEABIL_CURE;
			}
			switch (arg1) {
			case GIVEABIL_CURE:
				NetMsg_SFX(SFX_HEAL);
				gMonster[player].currentHP = gMonster[player].maxHP;
				ManaFood(player, 0);
				CureMonster(player, CURE_AFRAID);
				CureMonster(player, CURE_BLIND);
				CureMonster(player, CURE_POISONED);
				CureMonster(player, CURE_SILENCED);
				CureMonster(player, CURE_DISEASED);
				CureMonster(player, CURE_ILL);
				CureMonster(player, CURE_POSSESSED);
				CureMonster(player, CURE_CURSED);
				CureMonster(player, CURE_INSANE);
				NetMsg_PMAN(player);
				break;
			case GIVEABIL_MAXHP:
				NetMsg_SFX(SFX_RESURRECT);
				if (arg2 < 0)
					sprintf(zStr, combatstr[180], MyName(player), arg2);
				else if (arg2 > 0)
					sprintf(zStr, combatstr[179], MyName(player), arg2);
				CombatMessage(0, zStr, 1000, COLOR_WHITE);
				gMonster[player].maxHP += arg2;
				if (gMonster[player].maxHP < 1)
					gMonster[player].maxHP = 1;
				if (gMonster[player].currentHP > gMonster[player].maxHP)
					gMonster[player].currentHP = gMonster[player].maxHP;
				pc[player].maxHP = gMonster[player].maxHP;
				pc[player].currentHP = gMonster[player].currentHP;
				NetMsg_PMAN(player);
				break;
			case GIVEABIL_ABILITY:
				if (arg2 < 0 || arg2 >= ABILITY_NUMOF)
					arg2 = Random(ABILITY_NUMOF);
				NetMsg_SFX(SFX_RESURRECT);
				sprintf(zStr, combatstr[181], MyName(player), abilstr[arg2]);
				CombatMessage(0, zStr, 1000, COLOR_WHITE);
				pc[player].ability[arg2]++;
				gMonster[player].ability[arg2] = pc[player].ability[arg2];
				NetMsg_PCDATA(player);
				break;
			case GIVEABIL_TRAIT:
				NetMsg_SFX(SFX_RESURRECT);
				sprintf(zStr, combatstr[183], MyName(player), epowerstr[arg2]);
				CombatMessage(0, zStr, 1000, COLOR_WHITE);
				GivePCTrait(&pc[player], arg2);
				NetMsg_PCDATA(player);
			case 4:
				break;
			}
			if (!pc[player].questFlags[arg3]) {
				pc[player].questFlags[arg3] = 1;
				if (gMultiPlayer && gController)
					NetMsg_PCQFLAG(player, arg3);
			}
			break;
		case EV_SETWEATHER:
			GET_EDATA(arg1, edata);
			gWeather = arg1;
			break;
		case EV_GENMONSTER:
			GET_EDATA(arg1, edata);
			GET_EDATA(point[0], edata);
			GET_EDATA(point[1], edata);
			GET_EDATA(point[2], edata);
			GET_EDATA(arg2, edata);
			if (arg2 != -1) {
				if (!bspListBSP[arg2])
					D6Err("DEEP6: GENMONSTER BSP IS NULL");
				Vec3_AddVec3(point, bspListBSP[arg2]->origin);
			}
			GET_EDATA(arg3, edata);
			GET_EDATA(arg4, edata);
			GenerateEncounter(FindATarget(gPCaop), point, 1, arg1, arg3, arg4);
			TrackTheMonsters();
			break;
		case EV_TEXTMSG:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			controller = 0;
			if (player >= 0 && player < MAX_PC)
				controller = pc[player].owner;
			NetMsg_TEXTMSG(controller, arg1, arg2);
			break;
		case EV_IFHAVEITEM:
			GET_EDATA(arg1, edata);
			i = 0;
			if (player >= 0 && player <= MAX_PC && PCHaveItem(&pc[player], arg1) != -1)
				i = 1;
			if (i)
				address = EVENT_LONG(address);
			else
				address += sizeof(int);
			break;
		case EV_GOTOBSPONLY: case EV_GOTOBSPTERR:
			GET_EDATA(arg1, edata);
			if (!bspListBSP[arg1])
				D6Err("DEEP6: XLATETOBSP BSP IS NULL");
			GET_EDATA(arg2, edata);
			GET_EDATA(arg3, edata);
			if (arg2)
				arg2 = GetNavPntIdx(bspListBSP[arg1], arg2);
			if (arg3)
				arg3 = GetNavPntIdx(bspListBSP[arg1], arg3);
			TranslateToBSP(player, arg1, arg2, arg3);
			break;
		case EV_OPENDBLDOOR:
			PurgeQEvent(edata[EVENT_WORD(address)]);
			edata[EDATA_SFXON] = 0;
			edata[EDATA_REVERSED] = 0;
			AddQEvent(start, player, edata);
			done = 1;
			break;
		case EV_CLOSEDBLDOOR:
			PurgeQEvent(edata[EVENT_WORD(address)]);
			edata[EDATA_SFXON] = 0;
			edata[EDATA_REVERSED] = 0;
			AddQEvent(start, player, edata);
			done = 1;
			break;
		case EV_RELEASEMONGROUP:
			for (i = 0; i < 4; i++) {
				GET_EDATA(arg1, edata);
				if (arg1 > 0) {
					arg2 = gOBJTag[GetObjNum(arg1)] & OBJID_INDEX;
					if (gMonster[arg2].active && !gMonster[arg2].status && gMonster[arg2].mode == MODE_HOLD) {
						gMonster[arg2].mode = gMonster[arg2].nextMode;
						DelHoldTrigger(arg2);
						Monster_SetTarget(arg2, FindATarget(gPCaop), 1);
					}
				}
			}
			break;
		case EV_OBJECTEFX:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			GET_EDATA(arg3, edata);
			GET_EDATA(arg4, edata);
			arg4 = gOBJTag[GetObjNum(arg4)] & OBJID_INDEX;
			GET_EDATA(arg5, edata);
			VectorCopy(gTerrObj[arg4]->position, point);
			point[1] += arg5;
			EventSpell(arg1, arg2, arg3, gTerrObj[arg4]->position, -1, point, 1);
			break;
		case EV_MAGICPOOL:
			GET_EDATA(arg1, edata);
			if (player != -1)
				InPool(arg1, player);
			break;
		case EV_MAGICFIRE:
			GET_EDATA(arg1, edata);
			if (player != -1)
				InFire(arg1, player);
			break;
		case EV_TWIDDLEPROP:
			GET_EDATA(arg1, edata);
			arg1 = gOBJTag[GetObjNum(arg1)] & OBJID_INDEX;
			GET_EDATA(arg2, edata);
			GET_EDATA(arg3, edata);
			NetMsg_OBJTWID(arg1, arg2, arg3);
			break;
		case EV_LOADSEGMENT:
			GET_EDATA(gSegLoadSeg, edata);
			GET_EDATA(gSegLoadBsp, edata);
			GET_EDATA(gSegLoadSwitch, edata);
			GET_EDATA(gSegLoadStatus, edata);
			GET_EDATA(gSegLoadBounds, edata);
			break;
		case EV_IFPARTYINBOUNDS:
			GET_EDATA(arg1, edata);
			arg2 = 1;
			for (i = 0; i < MAX_PC; i++) {
				if (!gMonster[i].active)
					continue;
				if (gMonster[i].position[0] < BoundArea[arg1]->minimum[0] || gMonster[i].position[0] > BoundArea[arg1]->maximum[0] ||
					gMonster[i].position[1] < BoundArea[arg1]->minimum[1] || gMonster[i].position[1] > BoundArea[arg1]->maximum[1] ||
					gMonster[i].position[2] < BoundArea[arg1]->minimum[2] || gMonster[i].position[2] > BoundArea[arg1]->maximum[2])
					arg2 = 0;
			}
			if (arg2)
				address = EVENT_LONG(address);
			else
				address += sizeof(int);
			break;
		case EV_IFUSINGITEM:
			GET_EDATA(arg1, edata);
			arg6 = 0;
			if (player >= 0 && player < MAX_PC && gPCReadyMode[player] == ACTION_USE) {
				ready = gPCReadyData[player];
				if (ready != -1 && pc[player].inventory[ready].id == arg1)
					arg6 = 1;
			}
			if (arg6)
				address = EVENT_LONG(address);
			else
				address += sizeof(int);
			break;
		case EV_DAMAGE:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			if (player == -1)
				break;
			arg1 = arg1 * 4 / 3 - Random(arg1 / 2);
			if (DamageMonster(player, arg1, -1, report, SFX_STAB, -1)) {
				sprintf(text, spokestr[55], MyName(player), arg1);
				CombatMessage(0, text, 1000, COLOR_WHITE);
				if (report[0])
					CombatMessage(0, report, 1000, COLOR_WHITE);
			}
			if (arg2 && !gMonster[player].status) {
				text[0] = 0;
				PoisonMonster(player, player, arg2, 30, text);
				if (text[0])
					CombatMessage(0, text, 1000, COLOR_WHITE);
			}
			break;
		case EV_MESSAGE:
			GET_EDATA(arg1, edata);
			if (arg1) {
				CopyTextMsg(text, arg1);
				CombatMessage(0, text, 1000, COLOR_WHITE);
			}
			break;
		case EV_MOVEENTITY:
			PurgeQEvent(edata[EVENT_WORD(address)]);
			edata[EDATA_SFXON] = 0;
			edata[EDATA_REVERSED] = 0;
			AddQEvent(start, player, edata);
		case EV_END: case EV_EXIT:
			done = 1;
			break;
		case EV_TAKEITEM:
			GET_EDATA(arg1, edata);
			if (player < 0 || player > MAX_PC || gPCReadyMode[player] != ACTION_USE)
				break;
			slot = gPCReadyData[player];
			if (slot == -1 || pc[player].inventory[slot].id != arg1)
				break;
			NetMsg_ZEROINVITEM(player, slot);
			break;
		case EV_USEUPITEM:
			GET_EDATA(arg1, edata);
			if (player < 0 || player >= MAX_PC || gPCReadyMode[player] != ACTION_USE)
				break;
			slot = gPCReadyData[player];
			if (slot == -1 || pc[player].inventory[slot].id != arg1)
				break;
			arg6 = 1;
			if (pc[player].inventory[slot].quantity > 0) {
				pc[player].inventory[slot].quantity--;
				if (pc[player].inventory[slot].quantity > 0)
					arg6 = 0;
			}
			if (arg6)
				NetMsg_ZEROINVITEM(player, slot);
			break;
		case EV_IFNOTOCCUPIED:
			GET_EDATA(arg1, edata);
			arg2 = WOccupied[gSpokeNumber][arg1];
			arg6 = 0;
			if (!arg2)
				arg6 = 1;
			else if (!gTerrObj[arg2]) {
				arg6 = 1;
				WOccupied[gSpokeNumber][arg1] = 0;
			}
			if (arg6)
				address = EVENT_LONG(address);
			else
				address += sizeof(int);
			break;
		case EV_IFOCCUPIED:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg3, edata);
			arg2 = WOccupied[gSpokeNumber][arg1];
			i = 0;
			if (arg2 && gTerrObj[arg2] && (arg3 == -1 || gTerrObjData[arg2] == arg3))
				i = 1;
			if (i)
				address = EVENT_LONG(address);
			else
				address += sizeof(int);
			break;
		case EV_SETOCCUPIED:
			GET_EDATA(arg1, edata);
			GET_EDATA(point[0], edata);
			GET_EDATA(point[1], edata);
			GET_EDATA(point[2], edata);
			GET_EDATA(arg2, edata);
			if (arg2 != -1) {
				if (!bspListBSP[arg2])
					D6Err("DEEP6: SETOBJECT BSP IS NULL");
				Vec3_AddVec3(point, bspListBSP[arg2]->origin);
			}
			GET_EDATA(arg3, edata);
			GET_EDATA(arg4, edata);
			GET_EDATA(arg5, edata);
			if (!WOccupied[gSpokeNumber][arg3]) {
				WOccupied[gSpokeNumber][arg3] = PutItemInTheWorld(arg1, point, 256.0f, 0, LOADITEM_ADJUSTBASE | LOADITEM_PHYSICS, 0);
				slot = WOccupied[gSpokeNumber][arg3];
				if (gTerrObj[slot]) {
					gTerrObj[slot]->rotation[1] = arg4;
					GraphObj_UpdateMatrix(gTerrObj[slot]);
					if (arg5)
						gTerrObj[slot]->flags |= OBJF_FIXED;
				}
			} else {
				D6Debug("SETOCCUPIED ALREADY OCCUPIED!!!", 1);
			}
			break;
		case EV_TAKEOCCUPIED:
			GET_EDATA(arg1, edata);
			arg2 = WOccupied[gSpokeNumber][arg1];
			if (arg2) {
				if (gTerrObj[arg2])
					NetMsg_DELTERROBJ(arg2);
				WOccupied[gSpokeNumber][arg1] = 0;
			}
			break;
		case EV_DESTTOOBJEFX: case EV_DESTTOOBJSPELL:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			GET_EDATA(arg3, edata);
			GET_EDATA(arg4, edata);
			arg4 = gOBJTag[GetObjNum(arg4)] & OBJID_INDEX;
			GET_EDATA(arg5, edata);
			VectorCopy(gTerrObj[arg4]->position, point);
			point[1] += arg5;
			GET_EDATA(target[0], edata);
			GET_EDATA(target[1], edata);
			GET_EDATA(target[2], edata);
			GET_EDATA(arg6, edata);
			if (arg6 != -1) {
				if (!bspListBSP[arg6])
					D6Err("DEEP6: SETOBJECT BSP IS NULL");
				Vec3_AddVec3(target, bspListBSP[arg6]->origin);
			}
			EventSpell(arg1, arg2, arg3, target, -1, point, op == EV_DESTTOOBJEFX);
			break;
		case EV_CALLEVENT:
			GET_EDATA(arg1, edata);
			if (arg1) {
				ExecuteEventCode(Trigger[arg1]->address, player, Trigger[arg1]->operands);
				if (player >= 0 && player < MAX_PC)
					Trigger[arg1]->enabled = DisablePCAop(player, Trigger[arg1]->once, Trigger[arg1]->enabled);
				else if (Trigger[arg1]->once)
					Trigger[arg1]->enabled = 0;
			}
			break;
		case EV_SETNOTSTATE:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			if (arg2)
				WState[gSpokeNumber][arg1] = 0;
			else
				WState[gSpokeNumber][arg1] = 1;
			break;
		case EV_MOVETONAVPOINT:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			GET_EDATA(arg3, edata);
			if (arg1 != -1) {
				arg2 = GetNavPntIdx(bspListBSP[arg1], arg2);
				if (arg2 > 0) {
					VectorCopy(bspListBSP[arg1]->navpnts[arg2].xyz, point);
					MoveToNavPoint(player, point, arg3, arg2, 1);
				}
			} else {
				VectorCopy(TnavPnt[arg2].xyz, point);
				MoveToNavPoint(player, point, arg3, arg2, 1);
			}
			break;
		case EV_TESTSTATECOMBO:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			GET_EDATA(arg3, edata);
			GET_EDATA(arg4, edata);
			GET_EDATA(arg5, edata);
			GET_EDATA(arg6, edata);
			GET_EDATA(arg7, edata);
			if (WState[gSpokeNumber][arg1] * 1000 + WState[gSpokeNumber][arg2] * 100 +
				WState[gSpokeNumber][arg3] * 10 + WState[gSpokeNumber][arg4] == arg5)
				WState[gSpokeNumber][arg6] = arg7;
			break;
		case EV_TELEPORT:
			GET_EDATA(point[0], edata);
			GET_EDATA(point[1], edata);
			GET_EDATA(point[2], edata);
			GET_EDATA(arg1, edata);
			if (arg1 != -1) {
				if (!bspListBSP[arg1])
					D6Err("DEEP6: TELEPORT BSP IS NULL");
				Vec3_AddVec3(point, bspListBSP[arg1]->origin);
			}
			Teleport(player, arg1, point);
			break;
		case EV_IFOBJINBOUNDS:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg3, edata);
			arg1 = gOBJTag[GetObjNum(arg1)] & OBJID_INDEX;
			i = 0;
			if (gMonster[arg1].active &&
				gMonster[arg1].position[0] >= BoundArea[arg3]->minimum[0] && gMonster[arg1].position[0] <= BoundArea[arg3]->maximum[0] &&
				gMonster[arg1].position[1] >= BoundArea[arg3]->minimum[1] && gMonster[arg1].position[1] <= BoundArea[arg3]->maximum[1] &&
				gMonster[arg1].position[2] >= BoundArea[arg3]->minimum[2] && gMonster[arg1].position[2] <= BoundArea[arg3]->maximum[2])
				i = 1;
			if (i)
				address = EVENT_LONG(address);
			else
				address += sizeof(int);
			break;
		case EV_ROTATETONAVPOINT:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			if (arg1 == -1)
				break;
			arg2 = GetNavPntIdx(bspListBSP[arg1], arg2);
			if (arg2 > 0) {
				VectorCopy(bspListBSP[arg1]->navpnts[arg2].xyz, point);
				RotateToNavPoint(player, point);
			}
			break;
		case EV_SWITCHTOSTATE:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			arg2 = WState[gSpokeNumber][arg2] != 0;
			HitLinkSwitch(-1, arg1, arg2);
			break;
		case EV_STATETOSWITCH:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			WState[gSpokeNumber][arg1] = tSwitch[arg2]->state;
			break;
		case EV_PROPANIM:
			GET_EDATA(arg1, edata);
			arg1 = gOBJTag[GetObjNum(arg1)] & OBJID_INDEX;
			GET_EDATA(arg2, edata);
			if (gTerrObj[arg1]) {
				ATQAnimSet(gTerrObj[arg1], arg2);
				if (gTerrObjData[arg1] == PROP_TROLLYSIGNAL && Prop[gTerrObjData[arg1]]->sound > 0) {
					point[0] = 0;
					point[1] = gTerrObj[arg1]->model->height;
					point[2] = PROPSFX_RANGE;
					NetMsg_SFX_Ex(Prop[gTerrObjData[arg1]]->sound, SFXKIND_PROP, arg1, point);
				}
			}
			break;
		case EV_SWAP2PROPS:
			GET_EDATA(arg1, edata);
			arg1 = gOBJTag[GetObjNum(arg1)] & OBJID_INDEX;
			GET_EDATA(arg2, edata);
			arg2 = gOBJTag[GetObjNum(arg2)] & OBJID_INDEX;
			if (!gTerrObj[arg1] || !gTerrObj[arg2])
				break;
			VectorCopy(gTerrObj[arg1]->position, point);
			RemOList(gTerrObj[arg1], gTerrObj[arg1]->position);
			RemOList(gTerrObj[arg2], gTerrObj[arg2]->position);
			VectorCopy(gTerrObj[arg2]->position, gTerrObj[arg1]->position);
			VectorCopy(point, gTerrObj[arg2]->position);
			GraphObj_CalcCollBase(gTerrObj[arg1], gTerrObj[arg1]->position);
			GraphObj_CalcCollBase(gTerrObj[arg2], gTerrObj[arg2]->position);
			Terrain_MoveObject(gTerrain, gTerrObj[arg1], gTerrObj[arg1]->position);
			AddOList(gTerrObj[arg1], gTerrObj[arg1]->position);
			Terrain_MoveObject(gTerrain, gTerrObj[arg2], gTerrObj[arg2]->position);
			AddOList(gTerrObj[arg2], gTerrObj[arg2]->position);
			if (gMultiPlayer && gController) {
				g_pushlist = gTerrObj[arg1];
				gTerrObj[arg1]->pushNext = gTerrObj[arg2];
				gTerrObj[arg2]->pushNext = 0;
				NetMsg_PUSHPACK(g_pushlist);
			}
			break;
		case EV_OBJECTSPELLMONSTER:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			GET_EDATA(arg3, edata);
			GET_EDATA(arg4, edata);
			arg4 = gOBJTag[GetObjNum(arg4)] & OBJID_INDEX;
			GET_EDATA(arg5, edata);
			if (player < 0 || !gMonster[player].active || gMonster[player].status)
				break;
			VectorCopy(gTerrObj[arg4]->position, target);
			target[1] += arg5;
			EventSpell(arg1, arg2, arg3, target, player, gMonster[player].position, 0);
			break;
		case EV_IFSWITCH:
			GET_EDATA(arg1, edata);
			if (tSwitch[arg1]->state)
				address = EVENT_LONG(address);
			else
				address += sizeof(int);
			break;
		case EV_PLAYSOUND:
			GET_EDATA(arg1, edata);
			NetMsg_SFX(arg1);
			break;
		case EV_NOFACETONAVPOINT:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			GET_EDATA(arg3, edata);
			if (arg1 == -1)
				break;
			arg2 = GetNavPntIdx(bspListBSP[arg1], arg2);
			if (arg2 > 0) {
				VectorCopy(bspListBSP[arg1]->navpnts[arg2].xyz, point);
				MoveToNavPoint(player, point, arg3, arg2, 0);
			}
			break;
		case EV_XPOLY:
			GET_EDATA(arg1, edata);
			arg1 = gOBJTag[GetObjNum(arg1)] & OBJID_INDEX;
			GET_EDATA(arg2, edata);
			GET_EDATA(arg3, edata);
			if (gTerrObj[arg1]) {
				if (arg2 > gTerrObj[arg1]->model->parts->nGroups)
					arg2 = gTerrObj[arg1]->model->parts->nGroups;
				if (arg2 > 4)
					arg2 = 4;
				GraphObj_HidePolys(gTerrObj[arg1], arg2, arg3);
				NetMsg_XPOLYS(arg1, arg2, arg3);
			}
			break;
		case EV_TRANSFORMMASK:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			for (i = 0; i < gTerrObjN; i++) {
				if (gTerrObj[i] && gTerrObjData[i] == arg1) {
					gTerrObjData[i] = arg2;
					if (gTerrObjExt[i] && gTerrObjExt[i]->type == OEXT_ITEM) {
						gTerrObjExt[i]->item.id = arg2;
						strcpy(gTerrObjExt[i]->item.enchant.name, Item[arg2].name);
					}
				}
			}
			break;
		case EV_YSETOCCUPIED:
			GET_EDATA(arg1, edata);
			GET_EDATA(point[0], edata);
			GET_EDATA(point[1], edata);
			GET_EDATA(point[2], edata);
			GET_EDATA(arg2, edata);
			if (arg2 != -1) {
				if (!bspListBSP[arg2])
					D6Err("DEEP6: SETOBJECT BSP IS NULL");
				Vec3_AddVec3(point, bspListBSP[arg2]->origin);
			}
			GET_EDATA(arg3, edata);
			GET_EDATA(arg4, edata);
			GET_EDATA(arg5, edata);
			GET_EDATA(arg7, edata);
			if (!WOccupied[gSpokeNumber][arg3]) {
				WOccupied[gSpokeNumber][arg3] = PutItemInTheWorld(arg1, point, 256.0f, 0, LOADITEM_ADJUSTBASE, 0);
				slot = WOccupied[gSpokeNumber][arg3];
				if (gTerrObj[slot]) {
					gTerrObj[slot]->position[1] += arg7;
					Terrain_MoveObject(gTerrain, gTerrObj[slot], gTerrObj[slot]->position);
					GraphObj_CalcCollBase(gTerrObj[slot], gTerrObj[slot]->position);
					gTerrObj[slot]->rotation[1] = arg4;
					GraphObj_UpdateMatrix(gTerrObj[slot]);
					if (arg5)
						gTerrObj[slot]->flags |= OBJF_FIXED;
				}
			} else {
				D6Debug("YSETOCCUPIED ALREADY OCCUPIED!!!", 1);
			}
			break;
		case EV_TELEPORTMONSTER:
			GET_EDATA(point[0], edata);
			GET_EDATA(point[1], edata);
			GET_EDATA(point[2], edata);
			GET_EDATA(arg1, edata);
			if (arg1 != -1) {
				if (!bspListBSP[arg1])
					D6Err("DEEP6: TELEPORT BSP IS NULL");
				Vec3_AddVec3(point, bspListBSP[arg1]->origin);
			}
			GET_EDATA(arg2, edata);
			arg2 = gOBJTag[GetObjNum(arg2)] & OBJID_INDEX;
			Teleport(arg2, arg1, point);
			break;
		case EV_CLIMBLADDER:
			GET_EDATA(arg1, edata);
			arg1 = gOBJTag[GetObjNum(arg1)] & OBJID_INDEX;
			GET_EDATA(arg2, edata);
			arg2 = gOBJTag[GetObjNum(arg2)] & OBJID_INDEX;
			GET_EDATA(arg3, edata);
			arg3 = gOBJTag[GetObjNum(arg3)] & OBJID_INDEX;
			GET_EDATA(arg4, edata);
			arg4 = gOBJTag[GetObjNum(arg4)] & OBJID_INDEX;
			LadderClimb(player, arg1, arg2, arg3, arg4);
			break;
		case EV_SPAWNMONSTER:
			GET_EDATA(arg1, edata);
			GET_EDATA(point[0], edata);
			GET_EDATA(point[1], edata);
			GET_EDATA(point[2], edata);
			GET_EDATA(arg2, edata);
			if (arg2 != -1) {
				if (!bspListBSP[arg2])
					D6Err("DEEP6: GENMONSTER BSP IS NULL");
				Vec3_AddVec3(point, bspListBSP[arg2]->origin);
			}
			rotation[0] = 0;
			rotation[2] = 0;
			GET_EDATA(rotation[1], edata);
			GET_EDATA(arg3, edata);
			GET_EDATA(arg4, edata);
			if (player == -1)
				SpawnMonster(FindATarget(gPCaop), point, rotation, arg1, arg3, arg4);
			else
				SpawnMonster(player, point, rotation, arg1, arg3, arg4);
			break;
		case EV_SETNAV:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg3, edata);
			GET_EDATA(arg2, edata);
			if (arg1 > 0)
				arg1 = GetNavPntIdx(bspListBSP[arg3], arg1);
			if (arg1 > 0) {
				if (arg2)
					bspListBSP[arg3]->navpnts[arg1].flags |= NAV_BLOCKED;
				else
					bspListBSP[arg3]->navpnts[arg1].flags &= ~NAV_BLOCKED;
			}
			break;
		case EV_SPECIALEFFECT:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			GET_EDATA(arg3, edata);
			GET_EDATA(point[0], edata);
			GET_EDATA(point[1], edata);
			GET_EDATA(point[2], edata);
			GET_EDATA(target[0], edata);
			GET_EDATA(target[1], edata);
			GET_EDATA(target[2], edata);
			GET_EDATA(arg4, edata);
			if (arg4 != -1) {
				if (!bspListBSP[arg4])
					D6Err("DEEP6: SETOBJECT BSP IS NULL");
				Vec3_AddVec3(point, bspListBSP[arg4]->origin);
				Vec3_AddVec3(target, bspListBSP[arg4]->origin);
			}
			EventSpell(arg1, arg2, arg3, point, -1, target, arg3 == -1);
			break;
		case EV_ENTERTOWN:
			GET_EDATA(arg1, edata);
			if (arg1 >= 0 && arg1 <= 2) {
				gTownNumber = arg1;
				gGameState = GS_LEAVESPOKE;
			}
			break;
		case EV_CHANGEITEM:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			if (player < 0 || player > MAX_PC || gPCReadyMode[player] != ACTION_USE)
				break;
			slot = gPCReadyData[player];
			if (slot == -1 || pc[player].inventory[slot].id != arg1)
				break;
			NetMsg_I2ITEM(player, slot, arg2, 1);
			break;
		case EV_IFEQUIPPED:
			GET_EDATA(arg1, edata);
			i = 0;
			if (player >= 0 && player <= MAX_PC && PCHaveEquipped(&pc[player], arg1) != -1)
				i = 1;
			if (i)
				address = EVENT_LONG(address);
			else
				address += sizeof(int);
			break;
		case EV_MOVEPROP:
			GET_EDATA(arg1, edata);
			arg1 = gOBJTag[GetObjNum(arg1)] & OBJID_INDEX;
			GET_EDATA(point[0], edata);
			GET_EDATA(point[1], edata);
			GET_EDATA(point[2], edata);
			GET_EDATA(arg2, edata);
			if (arg2 != -1) {
				if (!bspListBSP[arg2])
					D6Err("DEEP6: MOVEPROP BSP IS NULL");
				Vec3_AddVec3(point, bspListBSP[arg2]->origin);
			}
			if (gTerrObj[arg1]) {
				RemOList(gTerrObj[arg1], gTerrObj[arg1]->position);
				VectorCopy(point, gTerrObj[arg1]->position);
				GraphObj_CalcCollBase(gTerrObj[arg1], gTerrObj[arg1]->position);
				Terrain_MoveObject(gTerrain, gTerrObj[arg1], gTerrObj[arg1]->position);
				AddOList(gTerrObj[arg1], gTerrObj[arg1]->position);
				if (gMultiPlayer && gController) {
					g_pushlist = gTerrObj[arg1];
					gTerrObj[arg1]->pushNext = 0;
					NetMsg_PUSHPACK(g_pushlist);
				}
			}
			break;
		case EV_SETQUESTREG:
			GET_EDATA(arg1, edata);
			GET_EDATA(arg2, edata);
			GET_EDATA(arg3, edata);
			if (player >= 0 && player <= MAX_PC && pc[player].questFlags[arg1] == arg2) {
				pc[player].questFlags[arg1] = arg3;
				if (gMultiPlayer && gController)
					NetMsg_PCQFLAG(player, arg1);
			}
			break;
		case EV_GAMEOVER:
			GET_EDATA(arg1, edata);
			EndTheGame(arg1);
			break;
		case EV_IFMONEXIST:
			GET_EDATA(arg1, edata);
			arg2 = 0;
			for (i = MAX_PC; i < gCreaturesN && !arg2; i++)
				if (gMonster[i].active && gMonster[i].monsterId == arg1 && gMonster[i].status < STATUS_DEAD &&
					!(gMonster[i].flags & MONF_VANISHED))
					arg2 = 1;
			if (arg2)
				address = EVENT_LONG(address);
			else
				address += sizeof(int);
			break;
		case EV_PROPWALK:
			GET_EDATA(arg1, edata);
			arg1 = gOBJTag[GetObjNum(arg1)] & OBJID_INDEX;
			GET_EDATA(point[0], edata);
			GET_EDATA(point[1], edata);
			GET_EDATA(point[2], edata);
			GET_EDATA(arg2, edata);
			if (arg2 != -1) {
				if (!bspListBSP[arg2])
					D6Err("DEEP6: PROPWALK BSP IS NULL");
				Vec3_AddVec3(point, bspListBSP[arg2]->origin);
			}
			GET_EDATA(arg3, edata);
			SetPropMove(arg1, arg3, point);
			break;
		default:
			sprintf(zStr, "DEEP6: EVENT CMD ERROR (%d)", op);
			D6Err(zStr);
			break;
		}
	} while (!done);
}

void CheckCrushItem(int item, int state, GraphObj *object)
{
	GraphObj *previous = NULL;
	int removed, id;

	while (object) {
		removed = 0;
		if (object->objID & OBJID_ITEM) {
			id = object->objID & OBJID_INDEX;
			if (gTerrObjData[id] == item) {
				if (!previous)
					g_pushlist = object->pushNext;
				else
					previous->pushNext = object->pushNext;
				object = object->pushNext;
				removed = 1;
				WState[gSpokeNumber][state] = 1;
				NetMsg_SFX_Ex(SFX_STAB, SFXKIND_MONSTER, id, NULL);
				NetMsg_DELTERROBJ(id);
			}
		}
		if (!removed) {
			previous = object;
			object = object->pushNext;
		}
	}
}

void BACheckCrushItem(int item, int state, int bound, GraphObj *first)
{
	int i, id;
	GraphObj *object, *p;

	CheckCrushItem(item, state, first);
	for (i = 0; i < gTerrObjN; i++) {
		if (!gTerrObj[i])
			continue;
		object = gTerrObj[i];
		if (!(object->objID & OBJID_ITEM))
			continue;
		id = object->objID & OBJID_INDEX;
		if (gTerrObjData[id] != item)
			continue;
		if (object->position[0] >= BoundArea[bound]->minimum[0] && object->position[0] <= BoundArea[bound]->maximum[0] &&
			object->position[1] >= BoundArea[bound]->minimum[1] && object->position[1] <= BoundArea[bound]->maximum[1] &&
			object->position[2] >= BoundArea[bound]->minimum[2] && object->position[2] <= BoundArea[bound]->maximum[2]) {
			if (object == g_pushlist) {
				g_pushlist = g_pushlist->pushNext;
			} else {
				for (p = g_pushlist; p; p = p->pushNext) {
					if (p->pushNext == object) {
						p->pushNext = object->pushNext;
						break;
					}
				}
			}
			WState[gSpokeNumber][state] = 1;
			NetMsg_SFX_Ex(SFX_STAB, SFXKIND_POINT, -1, object->position);
			NetMsg_DELTERROBJ(id);
		}
	}
}

#define ENTITYSFX_START (0)
#define ENTITYSFX_END (1)

int EventEntitySFX(int bsp, int entity, int sound)
{
	vec3_t pos;
	vec4_t delta;

	GetEntityWorldPos(bspListBSP[bsp], entity, pos);
	DeltaVec(delta, pos, gMonster[gCamMan].object->collBase);
	if (delta[3] > PROPSFX_RANGE)
		return -1;
	return Audio__WavePlay_Ex(sfxHandle[sound], 0, SFXKIND_BSPENTITY, ENTITY_ID(bsp, entity), pos);
}

int EventStopSound(int sound, int duplicate)
{
	return Audio__WaveStopDup(sound, duplicate);
}

void DoEventEntitySFX(int bsp, int entity, int record, int mode, int slot)
{
	switch (mode) {
	case ENTITYSFX_START:
		if (qEvent[slot].edata[EDATA_SFXON])
			break;
		qEvent[slot].edata[EDATA_SFXDUP] = -1;
		if (record && gSfxControl[record].start) {
			qEvent[slot].edata[EDATA_SFX] = gSfxControl[record].start;
			qEvent[slot].edata[EDATA_SFXDUP] = EventEntitySFX(bsp, entity, gSfxControl[record].start);
		}
		qEvent[slot].edata[EDATA_SFXON] = 1;
		break;
	case ENTITYSFX_END:
		if (record && gSfxControl[record].end) {
			if (qEvent[slot].edata[EDATA_SFXDUP] != -1)
				EventStopSound(sfxHandle[qEvent[slot].edata[EDATA_SFX]], qEvent[slot].edata[EDATA_SFXDUP]);
			qEvent[slot].edata[EDATA_SFX] = gSfxControl[record].end;
			qEvent[slot].edata[EDATA_SFXDUP] = EventEntitySFX(bsp, entity, gSfxControl[record].end);
		}
		qEvent[slot].edata[EDATA_SFXON] = 0;
		break;
	}
}

void ProcessEventQueue(void)
{
	int moveSound;
	float closePairStep;
	int openPairNav, slot, moveAccum, openPairId, reversed;
	float openStep;
	int moveNav, moveId, speed, openSound, bsp;
	i16 op;
	float moveStep;
	int closePairId, openPairSecond, closeNav, closePairSound;
	float closeStep;
	int closeSound, result, address, next, start, closeId, closePairNav, moveDir;
	int openNav;
	float position, openPairStep;
	int openPairSound, maxMove, closePairSecond, openId;

	slot = qEventHead;
	memcpy(qSaveNext, qNext, sizeof(qNext));
	while (slot != -1) {
		next = qSaveNext[slot];
		if (!qEvent[slot].active) {
			sprintf(zStr, "DEEP6:(ProcessEvQueue) Non-Active QEvent in Queue");
			D6Debug(zStr, 0);
			next = -1;
		} else {
			start = address = qEvent[slot].pc;
			op = EVENT_WORD(address);
			address += sizeof(i16);
			if (op & EV_QUEUED) {
				op &= ~EV_QUEUED;
			} else {
				sprintf(zStr, "DEEP6: ERROR - Non-Queue Event in Queue");
				D6Err(zStr);
			}
			address += sizeof(i16);
			switch (op) {
			case EV_OPENDOOR:
				GET_EDATA(openId, qEvent[slot].edata);
				GET_EDATA(speed, qEvent[slot].edata);
				openStep = (float)speed * g_frameMS / gUPDFreq;
				GET_EDATA(openNav, qEvent[slot].edata);
				GET_EDATA(openSound, qEvent[slot].edata);

				bsp = ENTITY_BSP(openId);
				openId = ENTITY_NUM(openId);
				if (!bspListBSP[bsp])
					break;

				if (!qEvent[slot].edata[EDATA_REVERSED]) {
					result = MoveEntity(bspListBSP[bsp], openId, openStep, 1, MOVENT_OPEN, &position);
					DoEventEntitySFX(bsp, openId, openSound, ENTITYSFX_START, slot);
					if (result & MOVENT_OPENED) {
						if (openNav > 0)
							openNav = GetNavPntIdx(bspListBSP[bsp], openNav);
						if (openNav > 0)
							bspListBSP[bsp]->navpnts[openNav].flags &= ~NAV_BLOCKED;
						NetMsg_MOVENT(bsp, openId, position, openNav, 0, g_pushlist);
						DoEventEntitySFX(bsp, openId, openSound, ENTITYSFX_END, slot);
						QEventDone(slot, start);
					} else {
						NetMsg_MOVENT(bsp, openId, position, 0, 0, g_pushlist);
						if (g_EntityStopFlag) {
							qEvent[slot].edata[EDATA_REVERSED] = 1;
							qEvent[slot].edata[EDATA_SFXON] = 0;
						}
					}
				} else {
					result = MoveEntity(bspListBSP[bsp], openId, openStep, 1, MOVENT_CLOSE, &position);
					DoEventEntitySFX(bsp, openId, openSound, ENTITYSFX_START, slot);
					if (result & MOVENT_CLOSED) {
						if (openNav > 0)
							openNav = GetNavPntIdx(bspListBSP[bsp], openNav);
						if (openNav > 0)
							bspListBSP[bsp]->navpnts[openNav].flags |= NAV_BLOCKED;
						NetMsg_MOVENT(bsp, openId, position, openNav, 1, g_pushlist);
						DoEventEntitySFX(bsp, openId, openSound, ENTITYSFX_END, slot);
						qEvent[slot].edata[EDATA_REVERSED] = 0;
						qEvent[slot].edata[EDATA_SFXON] = 0;
					} else {
						NetMsg_MOVENT(bsp, openId, position, 0, 0, g_pushlist);
						if (g_EntityStopFlag) {
							qEvent[slot].edata[EDATA_REVERSED] = 0;
							qEvent[slot].edata[EDATA_SFXON] = 0;
						}
					}
				}
				break;
			case EV_CLOSEDOOR:
				GET_EDATA(closeId, qEvent[slot].edata);
				GET_EDATA(speed, qEvent[slot].edata);
				closeStep = (float)speed * g_frameMS / gUPDFreq;
				GET_EDATA(closeNav, qEvent[slot].edata);
				GET_EDATA(closeSound, qEvent[slot].edata);

				bsp = ENTITY_BSP(closeId);
				closeId = ENTITY_NUM(closeId);
				if (!bspListBSP[bsp])
					break;

				if (!qEvent[slot].edata[EDATA_REVERSED]) {
					result = MoveEntity(bspListBSP[bsp], closeId, closeStep, 1, MOVENT_CLOSE, &position);
					DoEventEntitySFX(bsp, closeId, closeSound, ENTITYSFX_START, slot);
					if (result & MOVENT_CLOSED) {
						if (closeNav > 0)
							closeNav = GetNavPntIdx(bspListBSP[bsp], closeNav);
						if (closeNav > 0)
							bspListBSP[bsp]->navpnts[closeNav].flags |= NAV_BLOCKED;
						NetMsg_MOVENT(bsp, closeId, position, closeNav, 1, g_pushlist);
						DoEventEntitySFX(bsp, closeId, closeSound, ENTITYSFX_END, slot);
						QEventDone(slot, start);
					} else {
						NetMsg_MOVENT(bsp, closeId, position, 0, 0, g_pushlist);
						if (g_EntityStopFlag) {
							qEvent[slot].edata[EDATA_REVERSED] = 1;
							qEvent[slot].edata[EDATA_SFXON] = 0;
						}
					}
				} else {
					result = MoveEntity(bspListBSP[bsp], closeId, closeStep, 1, MOVENT_OPEN, &position);
					DoEventEntitySFX(bsp, closeId, closeSound, ENTITYSFX_START, slot);
					if (result & MOVENT_OPENED) {
						if (closeNav > 0)
							closeNav = GetNavPntIdx(bspListBSP[bsp], closeNav);
						if (closeNav > 0)
							bspListBSP[bsp]->navpnts[closeNav].flags &= ~NAV_BLOCKED;
						NetMsg_MOVENT(bsp, closeId, position, closeNav, 0, g_pushlist);
						DoEventEntitySFX(bsp, closeId, closeSound, ENTITYSFX_END, slot);
						qEvent[slot].edata[EDATA_REVERSED] = 0;
						qEvent[slot].edata[EDATA_SFXON] = 0;
					} else {
						NetMsg_MOVENT(bsp, closeId, position, 0, 0, g_pushlist);
						if (g_EntityStopFlag) {
							qEvent[slot].edata[EDATA_REVERSED] = 0;
							qEvent[slot].edata[EDATA_SFXON] = 0;
						}
					}
				}
				break;
			case EV_DELAY:
				if (!qEvent[slot].started) {
					qEvent[slot].started = 1;
					GET_EDATA(qEvent[slot].delay, qEvent[slot].edata);
				}
				if (qEvent[slot].delay <= g_frameMS)
					QEventDone(slot, start);
				else
					qEvent[slot].delay -= g_frameMS;
				break;
			case EV_OPENDBLDOOR:
				GET_EDATA(openPairId, qEvent[slot].edata);
				GET_EDATA(openPairSecond, qEvent[slot].edata);
				GET_EDATA(speed, qEvent[slot].edata);
				openPairStep = (float)speed * g_frameMS / gUPDFreq;
				GET_EDATA(openPairNav, qEvent[slot].edata);
				GET_EDATA(openPairSound, qEvent[slot].edata);

				bsp = ENTITY_BSP(openPairId);
				openPairId = ENTITY_NUM(openPairId);
				openPairSecond = ENTITY_NUM(openPairSecond);
				if (!bspListBSP[bsp])
					break;

				if (!qEvent[slot].edata[EDATA_REVERSED]) {
					result = MoveEntity(bspListBSP[bsp], openPairId, openPairStep, 1, MOVENT_OPEN, &position);
					DoEventEntitySFX(bsp, openPairId, openPairSound, ENTITYSFX_START, slot);
					if (result & MOVENT_OPENED) {
						if (openPairNav > 0)
							openPairNav = GetNavPntIdx(bspListBSP[bsp], openPairNav);
						if (openPairNav > 0)
							bspListBSP[bsp]->navpnts[openPairNav].flags &= ~NAV_BLOCKED;
						NetMsg_MOVENT(bsp, openPairId, position, openPairNav, 0, g_pushlist);
						MoveEntity(bspListBSP[bsp], openPairSecond, openPairStep, 1, MOVENT_OPEN, &position);
						NetMsg_MOVENT(bsp, openPairSecond, position, 0, 0, g_pushlist);
						DoEventEntitySFX(bsp, openPairId, openPairSound, ENTITYSFX_END, slot);
						QEventDone(slot, start);
					} else {
						NetMsg_MOVENT(bsp, openPairId, position, 0, 0, g_pushlist);
						if (g_EntityStopFlag) {
							qEvent[slot].edata[EDATA_REVERSED] = 1;
							qEvent[slot].edata[EDATA_SFXON] = 0;
						} else {
							MoveEntity(bspListBSP[bsp], openPairSecond, openPairStep, 1, MOVENT_OPEN, &position);
							NetMsg_MOVENT(bsp, openPairSecond, position, 0, 0, g_pushlist);
							if (g_EntityStopFlag) {
								qEvent[slot].edata[EDATA_REVERSED] = 1;
								qEvent[slot].edata[EDATA_SFXON] = 0;
							}
						}
					}
				} else {
					result = MoveEntity(bspListBSP[bsp], openPairId, openPairStep, 1, MOVENT_CLOSE, &position);
					DoEventEntitySFX(bsp, openPairId, openPairSound, ENTITYSFX_START, slot);
					if (result & MOVENT_CLOSED) {
						if (openPairNav > 0)
							openPairNav = GetNavPntIdx(bspListBSP[bsp], openPairNav);
						if (openPairNav > 0)
							bspListBSP[bsp]->navpnts[openPairNav].flags |= NAV_BLOCKED;
						NetMsg_MOVENT(bsp, openPairId, position, openPairNav, 1, g_pushlist);
						MoveEntity(bspListBSP[bsp], openPairSecond, openPairStep, 1, MOVENT_CLOSE, &position);
						NetMsg_MOVENT(bsp, openPairSecond, position, 0, 0, g_pushlist);
						DoEventEntitySFX(bsp, openPairId, openPairSound, ENTITYSFX_END, slot);
						qEvent[slot].edata[EDATA_REVERSED] = 0;
						qEvent[slot].edata[EDATA_SFXON] = 0;
					} else {
						NetMsg_MOVENT(bsp, openPairId, position, 0, 0, g_pushlist);
						if (g_EntityStopFlag) {
							qEvent[slot].edata[EDATA_REVERSED] = 0;
							qEvent[slot].edata[EDATA_SFXON] = 0;
						} else {
							MoveEntity(bspListBSP[bsp], openPairSecond, openPairStep, 1, MOVENT_CLOSE, &position);
							NetMsg_MOVENT(bsp, openPairSecond, position, 0, 0, g_pushlist);
							if (g_EntityStopFlag) {
								qEvent[slot].edata[EDATA_REVERSED] = 0;
								qEvent[slot].edata[EDATA_SFXON] = 0;
							}
						}
					}
				}
				break;
			case EV_CLOSEDBLDOOR:
				GET_EDATA(closePairId, qEvent[slot].edata);
				GET_EDATA(closePairSecond, qEvent[slot].edata);
				GET_EDATA(speed, qEvent[slot].edata);
				closePairStep = (float)speed * g_frameMS / gUPDFreq;
				GET_EDATA(closePairNav, qEvent[slot].edata);
				GET_EDATA(closePairSound, qEvent[slot].edata);

				bsp = ENTITY_BSP(closePairId);
				closePairId = ENTITY_NUM(closePairId);
				closePairSecond = ENTITY_NUM(closePairSecond);
				if (!bspListBSP[bsp])
					break;

				if (!qEvent[slot].edata[EDATA_REVERSED]) {
					result = MoveEntity(bspListBSP[bsp], closePairId, closePairStep, 1, MOVENT_CLOSE, &position);
					DoEventEntitySFX(bsp, closePairId, closePairSound, ENTITYSFX_START, slot);
					if (result & MOVENT_CLOSED) {
						if (closePairNav > 0)
							closePairNav = GetNavPntIdx(bspListBSP[bsp], closePairNav);
						if (closePairNav > 0)
							bspListBSP[bsp]->navpnts[closePairNav].flags |= NAV_BLOCKED;
						NetMsg_MOVENT(bsp, closePairId, position, closePairNav, 1, g_pushlist);
						MoveEntity(bspListBSP[bsp], closePairSecond, closePairStep, 1, MOVENT_CLOSE, &position);
						NetMsg_MOVENT(bsp, closePairSecond, position, 0, 0, g_pushlist);
						DoEventEntitySFX(bsp, closePairId, closePairSound, ENTITYSFX_END, slot);
						QEventDone(slot, start);
					} else {
						NetMsg_MOVENT(bsp, closePairId, position, 0, 0, g_pushlist);
						if (g_EntityStopFlag) {
							qEvent[slot].edata[EDATA_REVERSED] = 1;
							qEvent[slot].edata[EDATA_SFXON] = 0;
						} else {
							MoveEntity(bspListBSP[bsp], closePairSecond, closePairStep, 1, MOVENT_CLOSE, &position);
							NetMsg_MOVENT(bsp, closePairSecond, position, 0, 0, g_pushlist);
							if (g_EntityStopFlag) {
								qEvent[slot].edata[EDATA_REVERSED] = 1;
								qEvent[slot].edata[EDATA_SFXON] = 0;
							}
						}
					}
				} else {
					result = MoveEntity(bspListBSP[bsp], closePairId, closePairStep, 1, MOVENT_OPEN, &position);
					DoEventEntitySFX(bsp, closePairId, closePairSound, ENTITYSFX_START, slot);
					if (result & MOVENT_OPENED) {
						if (closePairNav > 0)
							closePairNav = GetNavPntIdx(bspListBSP[bsp], closePairNav);
						if (closePairNav > 0)
							bspListBSP[bsp]->navpnts[closePairNav].flags &= ~NAV_BLOCKED;
						NetMsg_MOVENT(bsp, closePairId, position, closePairNav, 0, g_pushlist);
						MoveEntity(bspListBSP[bsp], closePairSecond, closePairStep, 1, MOVENT_OPEN, &position);
						NetMsg_MOVENT(bsp, closePairSecond, position, 0, 0, g_pushlist);
						DoEventEntitySFX(bsp, closePairId, closePairSound, ENTITYSFX_END, slot);
						qEvent[slot].edata[EDATA_REVERSED] = 0;
						qEvent[slot].edata[EDATA_SFXON] = 0;
					} else {
						NetMsg_MOVENT(bsp, closePairId, position, 0, 0, g_pushlist);
						if (g_EntityStopFlag) {
							qEvent[slot].edata[EDATA_REVERSED] = 0;
							qEvent[slot].edata[EDATA_SFXON] = 0;
						} else {
							MoveEntity(bspListBSP[bsp], closePairSecond, closePairStep, 1, MOVENT_OPEN, &position);
							NetMsg_MOVENT(bsp, closePairSecond, position, 0, 0, g_pushlist);
							if (g_EntityStopFlag) {
								qEvent[slot].edata[EDATA_REVERSED] = 0;
								qEvent[slot].edata[EDATA_SFXON] = 0;
							}
						}
					}
				}
				break;
			case EV_MOVEENTITY:
				GET_EDATA(moveId, qEvent[slot].edata);
				GET_EDATA(speed, qEvent[slot].edata);
				moveStep = (float)speed * g_frameMS / gUPDFreq;
				GET_EDATA(moveNav, qEvent[slot].edata);
				GET_EDATA(maxMove, qEvent[slot].edata);
				moveAccum = EVENT_WORD(address);
				address += sizeof(i16);
				moveDir = EVENT_WORD(address);
				address += sizeof(i16);
				reversed = qEvent[slot].edata[moveDir];
				GET_EDATA(moveSound, qEvent[slot].edata);

				bsp = ENTITY_BSP(moveId);
				moveId = ENTITY_NUM(moveId);
				if (!bspListBSP[bsp])
					break;

				if (!reversed) {
					result = MoveEntity(bspListBSP[bsp], moveId, moveStep, 1, MOVENT_OPEN, &position);
					DoEventEntitySFX(bsp, moveId, moveSound, ENTITYSFX_START, slot);
					if (result & MOVENT_OPENED) {
						qEvent[slot].edata[moveAccum] = 0;
						qEvent[slot].edata[moveDir] = 1;
						if (moveNav > 0)
							moveNav = GetNavPntIdx(bspListBSP[bsp], moveNav);
						if (moveNav > 0)
							bspListBSP[bsp]->navpnts[moveNav].flags &= ~NAV_BLOCKED;
						NetMsg_MOVENT(bsp, moveId, position, moveNav, 0, g_pushlist);
						DoEventEntitySFX(bsp, moveId, moveSound, ENTITYSFX_END, slot);
						QEventDone(slot, start);
					} else {
						qEvent[slot].edata[moveAccum] += speed;
						if (qEvent[slot].edata[moveAccum] >= maxMove) {
							qEvent[slot].edata[moveAccum] = 0;
							QEventDone(slot, start);
						} else if (g_EntityStopFlag) {
							qEvent[slot].edata[moveDir] = 1;
							qEvent[slot].edata[EDATA_SFXON] = 0;
						}
						NetMsg_MOVENT(bsp, moveId, position, 0, 0, g_pushlist);
					}
				} else {
					result = MoveEntity(bspListBSP[bsp], moveId, moveStep, 1, MOVENT_CLOSE, &position);
					DoEventEntitySFX(bsp, moveId, moveSound, ENTITYSFX_START, slot);
					if (result & MOVENT_CLOSED) {
						if (gSpokeNumber == SPOKE_TEMPLE && bsp == 2 && moveId == 17)
							BACheckCrushItem(ITEMID_SPIDEREGG, 89, 23, g_pushlist);
						qEvent[slot].edata[moveAccum] = 0;
						qEvent[slot].edata[moveDir] = 0;
						if (moveNav > 0)
							moveNav = GetNavPntIdx(bspListBSP[bsp], moveNav);
						if (moveNav > 0)
							bspListBSP[bsp]->navpnts[moveNav].flags |= NAV_BLOCKED;
						NetMsg_MOVENT(bsp, moveId, position, moveNav, 1, g_pushlist);
						DoEventEntitySFX(bsp, moveId, moveSound, ENTITYSFX_END, slot);
						QEventDone(slot, start);
					} else {
						qEvent[slot].edata[moveAccum] += speed;
						if (qEvent[slot].edata[moveAccum] >= maxMove) {
							qEvent[slot].edata[moveAccum] = 0;
							QEventDone(slot, start);
						} else if (g_EntityStopFlag) {
							qEvent[slot].edata[moveDir] = 0;
							qEvent[slot].edata[EDATA_SFXON] = 0;
						}
						NetMsg_MOVENT(bsp, moveId, position, 0, 0, g_pushlist);
					}
				}
				break;
			default:
				sprintf(zStr, "DEEP6: QEVENT CMD ERROR (%d)", op);
				D6Err(zStr);
				break;
			}
		}
		if (next != -1 && !qEvent[next].active) {
			if (qEvent[slot].active && qNext[slot] == next) {
				sprintf(zStr, "DEEP6:(ProcEvQueue) Non-Active nextN STILL LINKED!");
				D6Debug(zStr, 0);
			}
			next = -1;
		}
		slot = next;
	}
}

int EventLoadCode(const char *name)
{
	int fd = open(name, O_RDONLY | O_BINARY);
	int bytes;

	if (fd == -1) {
		sprintf(zStr, "DEEP6: Open Error On %s", name);
		D6Err(zStr);
	}
	bytes = lseek(fd, 0, SEEK_END);
	evcode = D6malloc(bytes);
	if (!evcode) {
		sprintf(zStr, "DEEP6: Malloc Error EVENTCODE (Need %d Bytes)", bytes);
		D6Err(zStr);
	}
	lseek(fd, 0, SEEK_SET);
	read(fd, evcode, bytes);
	return close(fd);
}

void EventUnloadCode(void)
{
	free(evcode);
}

u32 ActivePCAop(int slot, u32 enabled, int once)
{
	int player;
	int active;

	if (once != ONCE_PERPLAYER)
		return enabled;
	active = 0;
	if (slot < MAX_PC) {
		player = PlayerIndex(pc[slot].owner);
		if (player != -1)
			active = (1u << player) & enabled;
	}
	return active;
}

u32 DisablePCAop(int slot, int once, u32 enabled)
{
	int player;

	if (once == 0)
		return enabled;
	if (once == 1)
		return 0;
	if (slot < MAX_PC) {
		player = PlayerIndex(pc[slot].owner);
		if (player != -1)
			enabled &= ~(1u << player);
	}
	return enabled;
}

extern void ProcessEventQueue(void);

void CheckStates(void)
{
	int i, run, state;

	for (i = 1; i < gTriggerN + 1; i++) {
		if (!Trigger[i]->enabled)
			continue;
		state = Trigger[i]->stateIndex;
		if (WState[gSpokeNumber][state] == Trigger[i]->lastState)
			continue;
		Trigger[i]->lastState = WState[gSpokeNumber][state];
		run = 0;
		switch (Trigger[i]->mode) {
		case TRIGGER_CHANGED: run = 1; break;
		case TRIGGER_SET: if (WState[gSpokeNumber][state]) run = 1; break;
		case TRIGGER_CLEARED: if (!WState[gSpokeNumber][state]) run = 1; break;
		}
		if (run) {
			ExecuteEventCode(Trigger[i]->address, -1, Trigger[i]->operands);
			if (Trigger[i]->once)
				Trigger[i]->enabled = 0;
		}
	}
}

void CheckBounds(void)
{
	int j, actor, i, player, first, end, fauna, found, fire, trigger;
	int occupied;

	for (i = 1; i < gBoundAreaN + 1; i++) {
		if (!BoundArea[i]->enabled)
			continue;
		found = 0;
		bMonN = 0;
		end = 0;
		first = 0;
		fauna = 0;
		switch (BoundArea[i]->kind) {
		case BOUND_PLAYERS:
			for (player = 0; player < MAX_PLAYERS; player++) {
				if (gPlayerIds[player] > 0) {
					actor = gPlayerPCAop[player];
					if (!gMonster[actor].active || gMonster[actor].status)
						continue;
					if (gMonster[actor].position[0] < BoundArea[i]->minimum[0])
						continue;
					if (gMonster[actor].position[0] > BoundArea[i]->maximum[0])
						continue;
					if (gMonster[actor].position[1] < BoundArea[i]->minimum[1])
						continue;
					if (gMonster[actor].position[1] > BoundArea[i]->maximum[1])
						continue;
					if (gMonster[actor].position[2] < BoundArea[i]->minimum[2])
						continue;
					if (gMonster[actor].position[2] > BoundArea[i]->maximum[2])
						continue;
					found = 1;
					bMonNum[bMonN++] = actor;
				}
			}
			break;
		case BOUND_PARTY:
			first = 0;
			end = MAX_PC;
			break;
		case BOUND_CREATURES:
			first = 0;
			end = gCreaturesN;
			break;
		case BOUND_MONSTERS:
			first = MAX_PC;
			end = gCreaturesN;
			break;
		case BOUND_OBJECT:
			first = gOBJTag[GetObjNum(BoundArea[i]->object)] & OBJID_INDEX;
			end = first + 1;
			break;
		case BOUND_FAUNA:
			first = 0;
			fauna = 1;
			end = gCreaturesN;
			break;
		}
		if (end) {
			for (actor = first; actor < end; actor++) {
				if (!fauna && (gMonster[actor].flags & MONF_FAUNA))
					continue;
				if (!gMonster[actor].active)
					continue;
				if (gMonster[actor].status && gMonster[actor].status != STATUS_INANIMATE)
					continue;
				if (gMonster[actor].position[0] < BoundArea[i]->minimum[0])
					continue;
				if (gMonster[actor].position[0] > BoundArea[i]->maximum[0])
					continue;
				if (gMonster[actor].position[1] < BoundArea[i]->minimum[1])
					continue;
				if (gMonster[actor].position[1] > BoundArea[i]->maximum[1])
					continue;
				if (gMonster[actor].position[2] < BoundArea[i]->minimum[2])
					continue;
				if (gMonster[actor].position[2] > BoundArea[i]->maximum[2])
					continue;
				found = 1;
				bMonNum[bMonN++] = actor;
			}
		}
		if (BoundArea[i]->trigger > 0) {
			if (found) {
				trigger = BoundArea[i]->trigger;
				occupied = 0;
				for (j = 0; j < bMonN; j++) {
					if (!ActivePCAop(bMonNum[j], Trigger[trigger]->enabled, Trigger[trigger]->once))
						continue;
					fire = 1;
					if (Trigger[trigger]->mode == TRIGGER_SET && bMonNum[j] < MAX_PC) {
						player = PlayerIndex(pc[bMonNum[j]].owner);
						if (player != -1) {
							occupied |= 1 << player;
							if (BoundArea[i]->occupants & (1 << player))
								fire = 0;
						}
					}
					if (fire) {
						ExecuteEventCode(Trigger[trigger]->address, bMonNum[j], Trigger[trigger]->operands);
						Trigger[trigger]->enabled = DisablePCAop(bMonNum[j], Trigger[trigger]->once, Trigger[trigger]->enabled);
						BoundArea[i]->enabled = DisablePCAop(bMonNum[j], BoundArea[i]->once, BoundArea[i]->enabled);
					}
				}
				BoundArea[i]->occupants = occupied;
			} else {
				BoundArea[i]->occupants = 0;
			}
		} else {
			WState[gSpokeNumber][BoundArea[i]->stateIndex] = found;
			if (found && BoundArea[i]->once)
				BoundArea[i]->enabled = 0;
		}
	}
}

void CheckSpecials(void)
{
	int i, j, k, trigger, condition, obj, actor;

	for (i = 1; i < gSpecialsN + 1; i++) {
		if (!Special[i]->enabled)
			continue;
		condition = 0;
		switch (Special[i]->kind) {
		case SPECIAL_CLOCK:
			if (Special[i]->values[0] > Special[i]->values[1]) {
				if (gWorldClock >= Special[i]->values[0] || gWorldClock < Special[i]->values[1])
					condition = 1;
			} else if (gWorldClock >= Special[i]->values[0] && gWorldClock < Special[i]->values[1]) {
				condition = 1;
			}
			break;
		case SPECIAL_KILLED:
			condition = 1;
			for (j = 0; j < 4 && condition; j++) {
				if (Special[i]->values[j] > 0) {
					obj = GetObjNum(Special[i]->values[j]);
					if (gOBJTag[obj] & OBJID_MONSTER) {
						actor = gOBJTag[obj] & OBJID_INDEX;
						if (gMonster[actor].active && gMonster[actor].status < STATUS_DEAD)
							condition = 0;
					}
				}
			}
			break;
		case SPECIAL_HAVEITEM:
			for (k = 0; k < gPartyN && !condition; k++)
				if (PCHaveItem(&pc[gPartyI[k]], Special[i]->values[0]) >= 0)
					condition = 1;
			break;
		}
		if (Special[i]->trigger > 0) {
			if (!condition)
				continue;
			trigger = Special[i]->trigger;
			if (!Trigger[trigger]->enabled)
				continue;
			ExecuteEventCode(Trigger[trigger]->address, -1, Trigger[trigger]->operands);
			if (Trigger[trigger]->once)
				Trigger[trigger]->enabled = 0;
			if (Special[i]->once)
				Special[i]->enabled = 0;
		} else {
			WState[gSpokeNumber][Special[i]->stateIndex] = condition;
			if (condition && Special[i]->once)
				Special[i]->enabled = 0;
		}
	}
}

void InitObelisks(void)
{
	int i, j, k, bsp;

	memset(gLightBeam, 0, sizeof gLightBeam);
	if (gSpokeNumber != SPOKE_SHRINE)
		return;
	bsp = 1;
	if (bsp >= bspListN || !bspListBSP[bsp]) {
		D6Debug("DEEP6: INIT_OBELISK SHRINE BSP NOT LOADED!", 1);
		return;
	}
	for (j = 0; j < MAX_LIGHTBEAM; j++)
		for (k = 0; k < 3; k++)
			gBeamVec[j][k] = gBeamFixed[j][k] + bspListBSP[bsp]->origin[k];
	for (i = 0; i < MAX_OBELISK; i++)
		for (j = 0; j < 2; j++)
			for (k = 0; k < 3; k++)
				ObeliskBound[i][j][k] = ObeliskFixed[i][j][k] + bspListBSP[bsp]->origin[k];
	for (i = 0; i < 2; i++)
		for (k = 0; k < 3; k++)
			AltarBound[i][k] = AltarFixed[i][k] + bspListBSP[bsp]->origin[k];
	for (i = 0; i < 2; i++)
		for (k = 0; k < 3; k++)
			AltarProx[i][k] = AltarProxFixed[i][k] + bspListBSP[bsp]->origin[k];
}

void InitEvents(void)
{
	int i;
	char name[80];

	gPropAnimN = 0;
	gPropSFXN = 0;
	gNumSwitches = gSpecialsN = gBoundAreaN = gTriggerN = 0;
	LoadEventDCL("EVENTS.DCL");
	EventLoadCode("EVENTS.COD");
	sprintf(name, "D6TRIG%02d.DAT", gSpokeNumber);
	LoadTriggerData(name);
	sprintf(name, "D6BOUN%02d.DAT", gSpokeNumber);
	LoadBoundAreaData(name);
	sprintf(name, "D6SPEC%02d.DAT", gSpokeNumber);
	LoadSpecials(name);
	sprintf(name, "D6SWIT%02d.DAT", gSpokeNumber);
	LoadSwitches(name);
	InitEventQueue();
	memset(WOccupied[gSpokeNumber], 0, sizeof WOccupied[0]);
	InitObelisks();
	for (i = 0; i < MAX_PC; i++) {
		PCPoolTime[i] = 5000;
		PCPoolFlag[i] = 0;
		PCFireTime[i] = 0;
		PCFireFlag[i] = 0;
	}
	gLavaProtFlag = 0;
	for (i = 1; i < gBoundAreaN + 1; i++) {
		if (BoundArea[i]->once == ONCE_PERPLAYER) {
			if (BoundArea[i]->enabled)
				BoundArea[i]->enabled = ENABLED_ALLPLAYERS;
			if (BoundArea[i]->trigger > 0 && Trigger[BoundArea[i]->trigger]->enabled)
				Trigger[BoundArea[i]->trigger]->enabled = ENABLED_ALLPLAYERS;
		}
	}
}

int AltarClear(void)
{
	float radius, height;
	int i, member;

	for (i = 0; i < gCreaturesN; i++) {
		if (gMonster[i].active && gMonster[i].status < STATUS_DEAD) {
			radius = gMonster[i].object->model->radius;
			height = gMonster[i].object->model->height * 2.0f;
			if (gMonster[i].position[0] + radius >= AltarBound[0][0] &&
				gMonster[i].position[0] - radius < AltarBound[1][0] &&
				gMonster[i].position[1] + height >= AltarBound[0][1] &&
				gMonster[i].position[1] < AltarBound[1][1] &&
				gMonster[i].position[2] + radius >= AltarBound[0][2] &&
				gMonster[i].position[2] - radius < AltarBound[1][2])
				return 0;
		}
	}
	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (gMonster[member].active && gMonster[member].status < STATUS_DEAD &&
			gMonster[member].position[0] >= AltarProx[0][0] &&
			gMonster[member].position[0] < AltarProx[1][0] &&
			gMonster[member].position[1] >= AltarProx[0][1] &&
			gMonster[member].position[1] < AltarProx[1][1] &&
			gMonster[member].position[2] >= AltarProx[0][2] &&
			gMonster[member].position[2] < AltarProx[1][2])
			return 1;
	}
	return 0;
}

int ObeliskInBounds(int box)
{
	int i;
	GraphObj *object;

	for (i = gFirstTerrObject; i < gTerrObjN; i++) {
		if (!gTerrObj[i] || gTerrObjData[i] != PROP_OBELISK)
			continue;
		object = gTerrObj[i];
		if (!(object->objID & OBJID_PROP))
			continue;
		if (object->position[0] >= ObeliskBound[box][0][0] &&
		    object->position[0] < ObeliskBound[box][1][0] &&
		    object->position[1] >= ObeliskBound[box][0][1] &&
		    object->position[1] < ObeliskBound[box][1][1] &&
		    object->position[2] >= ObeliskBound[box][0][2] &&
		    object->position[2] < ObeliskBound[box][1][2])
			return 1;
	}
	return 0;
}

void HandleObelisks(void)
{
	int i, j;
	vec3_t from, to;
	mat3_t matrix;

	WState[SPOKE_SHRINE][53] = WOccupied[SPOKE_SHRINE][4] != 0;
	WState[SPOKE_SHRINE][51] = WOccupied[SPOKE_SHRINE][3] != 0;
	for (i = 0; i < MAX_LIGHTBEAM; i++)
		gLightBeam[i].desired = 0;
	gLightBeam[0].desired = 1;
	if (WState[SPOKE_SHRINE][53]) {
		gLightBeam[1].desired = 1;
		for (i = 0; i < MAX_OBELISK; i++) {
			if (!ObeliskInBounds(i))
				break;
			gLightBeam[i + 2].desired = 1;
		}
	}
	for (i = 0; i < MAX_LIGHTBEAM; i++) {
		if (gLightBeam[i].desired) {
			if (!gLightBeam[i].handle) {
				VectorCopy(gBeamVec[i], from);
				VectorCopy(gBeamVec[i + 1], to);
				gLightBeam[i].handle = EFX_Init(EFX_Camera, EFX_LIGHTBEAM, from, matrix, to, -1, -1, -1, 0, -1);
				gLightBeam[i].handle++;
				return;
			}
			if (gEffect[gLightBeam[i].handle - 1]->target >= 0)
				for (j = i + 1; j < MAX_LIGHTBEAM; j++)
					gLightBeam[j].desired = 0;
			if (i == 11 && WState[SPOKE_SHRINE][51] && AltarClear())
				WState[SPOKE_SHRINE][100] = 1;
		} else {
			if (gLightBeam[i].handle) {
				EFX_End(gLightBeam[i].handle - 1);
				gLightBeam[i].handle = 0;
			}
			for (j = i + 1; j < MAX_LIGHTBEAM; j++)
				gLightBeam[j].desired = 0;
		}
	}
}

void ProcessHardEvents(void)
{
	switch (gSpokeNumber) {
	case SPOKE_SHRINE:
		HandleObelisks();
		break;
	}
}

void CheckEvents(void)
{
	long i;

	DoPropSFX(gCamMan);
	DoPropAnimation();
	if (gMultiPlayer && !gController)
		return;
	for (i = 0; i < MAX_PC; i++) {
		if (!PCPoolFlag[i])
			PCPoolTime[i] = 5000;
		PCPoolFlag[i] = 0;
		if (!PCFireFlag[i])
			PCFireTime[i] = 0;
		PCFireFlag[i] = 0;
	}
	CheckBounds();
	CheckSpecials();
	CheckStates();
	ProcessEventQueue();
	ProcessHardEvents();
	if (gLavaProtFlag) {
		gLavaProtFlag = 0;
		for (i = 0; i < MAX_PC; i++) {
			if (PCFireFlag[i])
				gLavaProtFlag = 1;
		}
	}
}

void DoneEvents(void)
{
	KillPropSFX();
	EventUnloadCode();
	free(switchbuff);
	free(specbuff);
	free(boundbuff);
	free(trigbuff);
}

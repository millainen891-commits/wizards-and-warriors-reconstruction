#include <stddef.h>
#include <fcntl.h>
#include <io.h>
#include <stdio.h>
#include <string.h>
#include "events.h"
#include "graphobj.h"
#include "terrain.h"
#include "objext.h"
#include "worldobj.h"
#include "spoke.h"
#include "bsp.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "deep6.h"
#include "mdldata.h"
#include "minegrup.h"
#include "msgreq.h"
#include "olist.h"
#include "propefx.h"
#include "soundefx.h"
#include "vector.h"
#include "winmain.h"
#include "efxcache.h"
#include "jhp_part.h"
#include "scenload.h"

ObjExt *gTerrObjExt[MAX_WORLDOBJECTS];
int gBspObjFirst[MAX_TERRAIN_BSPS];
GraphObj *gTerrObj[MAX_WORLDOBJECTS];
int gTerrObjData[MAX_WORLDOBJECTS];
PropRec *Prop[MAX_PROPS];
u16 terrnavid2idx[MAX_TNAV_LOOKUP];
u32 gOBJTag[MAX_WORLDTAGS];
NavPoint *TnavPnt;

Model *gItemModel[ITEMMDL_NUMOF];
i16 gHelmModelIdx[MAX_HELMMODELS];
Model *gPropModel[PROPMDL_NUMOF];

extern int FindFreeTerrObj(void);

extern int Random(int);
extern int InBSPArea(const vec3_t);

extern void PropEFX_ActivateEmitter(short, int);
extern Alpha *g_particleAlpha[];

int gTerrObjN = 0, gFirstTerrObject = 0, gStaticFlag = 0, gTerrNavN = 0;
int gNumHelmModels = 0, gNumHelms = 0, gBspObjNext = 0, gTerrBspsN = 0;

int GetObjNum(int id)
{
	int area = ENTITY_BSP(id);

	if (area) {
		if (area == MAX_TERRAIN_BSPS)
			area = 0;
		id = gBspObjFirst[area] + ENTITY_NUM(id);
	}
	return id;
}

int LoadProp(int index)
{
	char file[80];
	int fd, count;
	PropRec *prop;

	if (index >= MAX_PROPS) {
		sprintf(zStr, "DEEP6: Error - MAX_PROPS EXCEEDED! RECNO = %d", index);
		D6Debug(zStr, 1);
		return -1;
	}
	if (Prop[index])
		return 0;
	strcpy(file, "D6PROP.DAT");
	fd = open(file, O_RDONLY | O_BINARY);
	if (fd == -1) {
		sprintf(zStr, "DEEP6: ERROR! Can't Open %s", file);
		D6Err(zStr);
	}
	lseek(fd, 0, SEEK_SET);
	read(fd, &count, sizeof(count));
	if (index < 1 || index > count) {
		sprintf(zStr, "DEEP6: Error - INVALID PROP RECNO = %d", index);
		D6Debug(zStr, 1);
		return -1;
	}
	prop = D6malloc(sizeof(PropRec));
	if (!prop)
		D6Err("DEEP6: LOADPROP MALLOC ERROR");
	lseek(fd, index * sizeof(PropRec), SEEK_SET);
	read(fd, prop, sizeof(PropRec));
	close(fd);
	Prop[index] = prop;
	return 0;
}

int bX[MAX_TERRAIN_BSPS], bY[MAX_TERRAIN_BSPS];

int slot[MAX_TERRAIN_BSPS], offY[MAX_TERRAIN_BSPS], offX[MAX_TERRAIN_BSPS], offZ[MAX_TERRAIN_BSPS];
char bspname[MAX_TERRAIN_BSPS][20];
int bH[MAX_TERRAIN_BSPS], bW[MAX_TERRAIN_BSPS];

void LoadItemObject(int index, int item, const float *position, const float *rotation, int flags)
{
	char path[256];
	int ext;
	int model, area, animated;
	GraphObj *object;
	vec3_t adjusted;

	if (item < 1 || item > gNumItems) {
		sprintf(zStr, "DEEP6: Invalid ITEM RECORD FOR OBJECT: %d", item);
		D6Err(zStr);
		return;
	}
	model = Item[item].model;
	if (model >= ITEMMDL_NUMOF) {
		D6Err("Deep6: Error - LoadItemObject oindex>ITEMMDL_NUMOF");
		return;
	}
	if (!gItemModel[model]) {
		sprintf(path, "item/%s", ItemMDLData[model].name);
		gItemModel[model] = Model_Read(path, MODELREAD_NORMAL, 0, gDataSetFlag, gAttachSetFlag, 0.5f);
		for (ext = ItemMDLData[model].extension; ext; ext = MDLExtend[ext].next) {
			switch (MDLExtend[ext].type) {
			case MDLEXT_ANIMTEX:
				sprintf(path, "EFXGFX/%s", MDLExtend[ext].name);
				Model_AddAnimTex(gItemModel[model], 0, MDLExtend[ext].slot, path);
				break;
			}
		}
	}
	animated = 0;
	for (ext = ItemMDLData[model].extension; ext; ext = MDLExtend[ext].next) {
		switch (MDLExtend[ext].type) {
		case MDLEXT_ANIMTEX:
			animated = 1;
			break;
		}
	}
	object = GraphObj_Create(gItemModel[model]);
	memcpy(object->position, position, sizeof(object->position));
	memcpy(object->rotation, rotation, sizeof(object->rotation));
	GraphObj_UpdateMatrix(object);
	area = InBSPArea(object->position);
	if (item == ITEMID_MAVINSWORD)
		flags = 0;
	if (flags & LOADITEM_ADJUSTBASE) {
		if (area != -1) {
			VectorCopy(object->position, adjusted);
			D6_AdjustBase(gTerrain, adjusted, 1.0f);
			if (adjusted[1] < object->position[1] && !(flags & LOADITEM_PHYSICS))
				VectorCopy(adjusted, object->position);
		} else if (object->position[1] == 0.0f)
			D6_AdjustBase(gTerrain, object->position, 128.0f);
	}
	if (area != -1)
		bsp_floatlava(bspListBSP[area], object->position);
	if (!(flags & LOADITEM_PHYSICS))
		object->flags |= OBJF_NOPHYSICS;
	object->flags |= OBJF_STATIC;
	object->velocity = 0;
	Terrain_MoveObject(gTerrain, object, object->position);
	object->objID = OBJID_ITEM + index;
	object->type = OBJTYPE_ITEM;
	AddOList(object, object->position);
	GraphObj_CalcCollBase(object, object->position);
	gTerrObj[index] = object;
	gTerrObjData[index] = item;
	gTerrObjExt[index] = 0;
	if (animated)
		SetPropAnt(object);
}

int MaxMonsRecord(void)
{
	char file[80];
	int fd, count;

	strcpy(file, "D6MONS.DAT");
	fd = open(file, O_RDONLY | O_BINARY);
	if (fd == -1) {
		sprintf(zStr, "DEEP6: Open Error On %s", file);
		D6Err(zStr);
	}
	lseek(fd, 0, SEEK_SET);
	read(fd, &count, sizeof(count));
	close(fd);
	return count;
}

int MaxPropRecord(void)
{
	char file[80];
	int fd, count;

	strcpy(file, "D6PROP.DAT");
	fd = open(file, O_RDONLY | O_BINARY);
	if (fd == -1) {
		sprintf(zStr, "DEEP6: ERROR! Can't Open %s", file);
		D6Err(zStr);
	}
	lseek(fd, 0, SEEK_SET);
	read(fd, &count, sizeof(count));
	close(fd);
	return count;
}

int MaxItemRecord(void)
{
	return gNumItems;
}

void LoadShipWheelAttachObject(int model, GraphObj *parent, int attachment, int id)
{
	char path[256];
	GraphObj *object;

	if (model >= ITEMMDL_NUMOF) {
		D6Err("Deep6: Error - LoadShipWheelAttachObject oindex>ITEMMDL_NUMOF");
		return;
	}
	if (!gItemModel[model]) {
		sprintf(path, "item/%s", ItemMDLData[model].name);
		gItemModel[model] = Model_Read(path, MODELREAD_NORMAL, 0, gDataSetFlag, gAttachSetFlag, 0.5f);
	}
	object = GraphObj_Create(gItemModel[model]);
	object->type = OBJTYPE_ITEM;
	object->objID = OBJID_SHIPWHEEL + id;
	GraphObj_AttachObject(parent, attachment, object);
}

int LoadPropObject(int index, int id, vec3_t position, vec3_t rotation, int place)
{
	GraphObj *object;
	int model;
	char path[256];
	int ext, alpha, i, readFlag;
	vec3_t point, origin;

	if (LoadProp(id)) {
		sprintf(zStr, "DEEP6: Error Loading PROP RECNO# %d", id);
		D6Debug(zStr, 1);
		return -1;
	}
	model = Prop[id]->model;
	if (model >= PROPMDL_NUMOF) {
		D6Debug("Deep6: Error - LoadPropObject oindex>PROPMDL_NUMOF", 1);
		return -1;
	}
	if (model == 230)
		readFlag = MODELREAD_NORMAL;
	if (!gPropModel[model]) {
		readFlag = MODELREAD_NORMAL;
		for (ext = PropMDLData[model].extension; ext; ext = MDLExtend[ext].next)
			switch (MDLExtend[ext].type) {
			case MDLEXT_TREE:
				readFlag = MODELREAD_TREE;
				break;
			}
		sprintf(path, "prop/%s", PropMDLData[model].name);
		gPropModel[model] = Model_Read(path, readFlag, 0, gDataSetFlag, gAttachSetFlag, 0.5f);
		for (ext = PropMDLData[model].extension; ext; ext = MDLExtend[ext].next) {
			switch (MDLExtend[ext].type) {
			case MDLEXT_ANIMTEX:
				sprintf(path, "EFXGFX/%s", MDLExtend[ext].name);
				Model_AddAnimTex(gPropModel[model], 0, MDLExtend[ext].slot, path);
				break;
			case MDLEXT_ALPHA:
				alpha = MDLExtend[ext].slot;
				do {
					Model_AlphaAttach(gPropModel[model], g_particleAlpha[MDLExAlpha[alpha].alpha],
					    MDLExAlpha[alpha].size, MDLExAlpha[alpha].position);
					alpha = MDLExAlpha[alpha].next;
				} while (alpha);
				break;
			}
		}
		if (Prop[id]->flags & PROPF_RADIUS)
			gPropModel[model]->radius = Prop[id]->radius;
		if (Prop[id]->flags & PROPF_YLOCKSPRITE)
			Part_YLockSprite(gPropModel[model], 0, 1);
		if (Prop[id]->flags & PROPF_PERSPECTIVE)
			Part_PerspectiveFlag(gPropModel[model], -1, 1);
		else if (Prop[id]->flags & PROPF_PERSPECTIVE0)
			Part_PerspectiveFlag(gPropModel[model], 0, 1);
		if (Prop[id]->flags & PROPF_FLOATPART)
			Part_FloatFlag(gPropModel[model], 0, 1);
	}
	object = GraphObj_Create(gPropModel[model]);
	memcpy(object->position, position, sizeof(object->position));
	memcpy(object->rotation, rotation, sizeof(object->rotation));
	GraphObj_UpdateMatrix(object);
	if (!gStaticFlag && Prop[id]->weight > 0.0f)
		place = 0;
	if (place) {
		if (InBSPArea(object->position) != -1) {
			if (Prop[id]->flags & PROPF_ADJUSTBASE)
				D6_AdjustBase(gTerrain, object->position, 0.0f);
		} else if (object->position[1] == 0.0f) {
			D6_AdjustBase(gTerrain, object->position, 0.0f);
			if (Prop[id]->flags & PROPF_LEVEL) {
				for (i = 0; i < 4; i++) {
					VectorCopy(object->position, point);
					switch (i) {
					case 0:
						point[0] -= 640.0f;
						break;
					case 1:
						point[0] += 640.0f;
						break;
					case 2:
						point[2] -= 640.0f;
						break;
					case 3:
						point[2] += 640.0f;
						break;
					}
					D6_AdjustBase(gTerrain, point, 0.0f);
					if (point[1] < object->position[1])
						object->position[1] = point[1];
				}
				object->position[1] -= 192.0f;
			}
		}
	}
	object->flags |= OBJF_STATIC;
	if (Prop[id]->flags & PROPF_FULLBRIGHT)
		object->flags |= OBJF_FULLBRIGHT;
	Terrain_MoveObject(gTerrain, object, object->position);
	object->objID = OBJID_PROP + index;
	object->type = Prop[id]->objectType;
	if (Prop[id]->flags & PROPF_CHEST)
		GraphObj_HidePolys(object, 1, 1);
	if (!(Prop[id]->flags & PROPF_SELECT))
		object->flags &= ~OBJF_SELECT;
	if (Prop[id]->flags & PROPF_DEEPHULL)
		object->flags |= OBJF_DEEPHULL;
	AddOList(object, object->position);
	GraphObj_CalcCollBase(object, object->position);
	gTerrObj[index] = object;
	gTerrObjData[index] = id;
	gTerrObjExt[index] = 0;
	if (Prop[id]->flags & PROPF_ANIM)
		SetPropAnim(index, 0, 0);
	if (Prop[id]->flags & PROPF_ANT)
		SetPropAnt(object);
	if (id == PROP_BLACKFIRE) {
		point[0] = 0;
		point[1] = 1;
		point[2] = 0;
		VectorCopy(object->position, origin);
		origin[1] += 1024.0f;
		object->emitter = PropEFX_CreateEmitter(JPE_FLAME, origin, point, FXC_DRAGICE, -1, -1, 1);
	}
	if (id == PROP_MYSTICFIRE) {
		point[0] = 0;
		point[1] = 1;
		point[2] = 0;
		object->emitter = PropEFX_CreateEmitter(JPE_FLAME, object->position, point, FXC_DRAGFIRE, -1, -1, 1);
		if (object->emitter != -1)
			PropEFX_ModelDrawON(object->emitter, 0);
	}
	if (Prop[id]->sound > 0) {
		LoadNonResidentSound(Prop[id]->sound);
		if (Prop[id]->soundRate > 0)
			SetPropSFX(index, Prop[id]->sound, Prop[id]->soundRate);
	}
	return 0;
}

u8 InTerrainWaterTile(Terrain *terrain, const vec3_t pos)
{
	int x = (int)pos[0] >> TILE_SHIFT;
	int z = (int)pos[2] >> TILE_SHIFT;

	if (x >= 0 && x < terrain->width && z >= 0 && z < terrain->height) {
		if (Terrain_XYToTile(terrain, x, z)->water)
			return 1;
		return 0;
	}
	return 2;
}

u8 InBspWater(BSPFile *bsp, const vec3_t pos)
{
	int contents = bsp_getleafcontents(bsp, pos);

	if (contents == CONTENTS_WATER)
		return 1;
	if (contents == CONTENTS_LAVA)
		return 3;
	return 0;
}

void AdjustBspNavPnts(BSPFile *bsp)
{
	int i;
	int water;

	if (!bsp)
		return;
	for (i = 1; i < bsp->numnavpnts; i++) {
		if (bsp->navpnts[i].flags & NAV_PASSAGE)
			bsp->navpnts[i].flags |= NAV_NOSTOP;
		water = InBspWater(bsp, bsp->navpnts[i].xyz);
		if (water & 1)
			bsp->navpnts[i].flags |= NAV_WATER;
		if (water & 2)
			bsp->navpnts[i].flags |= NAV_LAVA;
	}
}

void AdjustTerrainNavPnts(void)
{
	int i;
	int water;

	for (i = 1; i < gTerrNavN; i++) {
		if (!terrnavid2idx[i])
			continue;
		D6_AdjustBase(gTerrain, TnavPnt[i].xyz, 1024.0f);
		if (TnavPnt[i].flags & NAV_PASSAGE)
			TnavPnt[i].flags |= NAV_NOSTOP;
		water = InTerrainWaterTile(gTerrain, TnavPnt[i].xyz);
		if (water & 1)
			TnavPnt[i].flags |= NAV_WATER;
		if (water & 2)
			TnavPnt[i].flags |= NAV_LAVA;
	}
}

void LoadTerrainNavPnts(const char *name)
{
	FILE *file;
	WorldNavRec record;
	int i;
	long j;
	unsigned type;

	gTerrNavN = 0;
	TnavPnt = NULL;
	for (j = 0; j < MAX_TNAV_LOOKUP; j++)
		terrnavid2idx[j] = 0;
	if (!name)
		return;
	file = fopen(name, "rb");
	if (!file) {
		sprintf(zStr, "DEEP6: Open Error On %s", name);
		D6Err(zStr);
		return;
	}
	fread(&record, sizeof(record), 1, file);
	gTerrNavN = record.tag;
	TnavPnt = D6calloc(gTerrNavN, sizeof(NavPoint));
	terrnavid2idx[0] = 0;
	for (i = 1; i < gTerrNavN; i++) {
		fread(&record, sizeof(record), 1, file);
		type = WORLDREC_TYPE(record.tag);
		terrnavid2idx[i] = 0;
		if (type != WORLDREC_NAV)
			continue;
		VectorCopy(record.position, TnavPnt[i].xyz);
		TnavPnt[i].clearance = record.clearance;
		for (j = 0; j < MAX_NAVLINKS; j++)
			TnavPnt[i].neighbours[j] = record.neighbours[j];
		TnavPnt[i].flags = record.flags;
		TnavPnt[i].flags &= ~NAV_WATER;
		TnavPnt[i].flags &= ~NAV_LAVA;
		TnavPnt[i].id = record.id;
		if (i >= MAX_TNAV_LOOKUP)
			D6Err("Terrain Nav ID > MAX_TNAV_LOOKUP");
		terrnavid2idx[i] = i;
	}
	fclose(file);
}

void LoadTerrainBsps(const char *name)
{
	int count, id;
	WorldObjRec record;
	u8 seen[MAX_TERRAIN_BSPS];
	int i, n;
	FILE *file;

	file = fopen(name, "rb");
	if (!file) {
		sprintf(zStr, "DEEP6: Open Error On %s", name);
		D6Err(zStr);
		return;
	}
	fread(&record, sizeof(record), 1, file);
	count = record.tag - 1;
	gTerrBspsN = 0;
	n = 0;
	memset(seen, 0, sizeof(seen));
	for (i = 1; i <= count; i++) {
		fread(&record, sizeof(record), 1, file);
		if (WORLDREC_TYPE(record.tag) != WORLDREC_BSP)
			continue;
		id = record.param[0];
		if (id < 0 || id >= MAX_TERRAIN_BSPS) {
			sprintf(zStr, "DEEP6: TERRAIN BSP SLOT# %d INVALID", id);
			D6Err(zStr);
		} else if (seen[id]) {
			sprintf(zStr, "DEEP6: TERRAIN BSP SLOT# %d ALREADY IN USE", id);
			D6Err(zStr);
		}
		strcpy(bspname[id], record.name);
		slot[id] = record.param[0];
		offX[id] = record.param[1];
		offY[id] = record.param[2];
		offZ[id] = record.param[3];
		bX[id] = (int)record.position[0] / TILE_SIZE;
		bY[id] = (int)record.position[2] / TILE_SIZE;
		bW[id] = record.rotation[0];
		bH[id] = record.rotation[2];
		seen[id] = 1;
		n++;
	}
	fclose(file);
	for (i = 0; i < n; i++) {
		if (!seen[i]) {
			sprintf(zStr, "DEEP6: Bsp Slot Not Loaded! Slot:%d", i);
			D6Err(zStr);
		}
	}
	gTerrBspsN = n;
	for (i = 0; i < n; i++)
		Terrain_BSPLoad(gTerrain, bspname[i], bX[i], bY[i], bW[i], bH[i],
		    offX[i], offY[i], offZ[i], offX[i], offZ[i], 1);
}

void InitWorldObjects(void)
{
	long i;

	gStaticFlag = 0;
	gTerrObjN = 0;
	gFirstTerrObject = 0;
	gBspObjNext = 0;
	gPropAnimN = 0;
	for (i = 0; i < MAX_TERRAIN_BSPS; i++)
		gBspObjFirst[i] = 0;
	gCreaturesN = MAX_PC;
	memset(gOBJTag, 0, sizeof(gOBJTag));
	for (i = 0; i < MAX_WORLDOBJECTS; i++) {
		gTerrObj[i] = 0;
		gTerrObjData[i] = 0;
		gTerrObjExt[i] = 0;
	}
	for (i = 0; i < ITEMMDL_NUMOF; i++)
		gItemModel[i] = 0;
	for (i = 0; i < PROPMDL_NUMOF; i++)
		gPropModel[i] = 0;
	for (i = 0; i < MAX_PROPS; i++)
		Prop[i] = 0;
}

void LoadTerrainObjects(const char *name)
{
	WorldObjRec record;
	FILE *file;
	int count, i, type, definition;

	file = fopen(name, "rb");
	if (!file) {
		sprintf(zStr, "DEEP6: Open Error On %s", name);
		D6Err(zStr);
		return;
	}
	fread(&record, sizeof(record), 1, file);
	gBspObjNext = record.tag;
	gOBJTag[0] = 0;
	count = record.tag - 1;
	for (i = 1; i <= count; i++) {
		fread(&record, sizeof(record), 1, file);
		type = WORLDREC_TYPE(record.tag);
		definition = WORLDREC_NUMBER(record.tag);
		gOBJTag[i] = 0;
		if (i >= MAX_WORLDTAGS)
			D6Err("DEEP6: ERROR - MAX_WORLDTAGS EXCEEDED!");
		switch (type) {
		case WORLDREC_BSP:
		default:
			break;
		case WORLDREC_ITEM:
			LoadItemObject(gTerrObjN, definition, record.position, record.rotation, LOADITEM_ADJUSTBASE | LOADITEM_PHYSICS);
			gOBJTag[i] = OBJID_ITEM + gTerrObjN;
			if (++gTerrObjN >= MAX_WORLDOBJECTS)
				D6Err("DEEP6: LoadTerrObjects - MAX WORLDOBJECTS EXCEEDED!");
			break;
		case WORLDREC_PROP:
			if (LoadPropObject(gTerrObjN, definition, record.position, record.rotation, 1)) {
				sprintf(zStr, "DEEP6: LoadPropObject() ERR ID=%d BASE=%5.2f %5.2f %5.2f",
				    i, record.position[0], record.position[1], record.position[2]);
				D6Err(zStr);
			}
			gOBJTag[i] = OBJID_PROP + gTerrObjN;
			if (record.param[0]) {
				gTerrObj[gTerrObjN]->visible = 0;
				if (definition == PROP_MYSTICFIRE && gTerrObj[gTerrObjN]->emitter != -1)
					PropEFX_ActivateEmitter(gTerrObj[gTerrObjN]->emitter, 0);
			}
			if (++gTerrObjN >= MAX_WORLDOBJECTS)
				D6Err("DEEP6: LoadTerrObjects - MAX WORLDOBJECTS EXCEEDED!");
			break;
		case WORLDREC_MONSTER:
			MonsterEntry(gCreaturesN, definition, record.position, record.rotation, record.param[0]);
			gOBJTag[i] = OBJID_MONSTER + gCreaturesN;
			if (++gCreaturesN >= MAX_MONSTER - 40)
				D6Err("DEEP6: LoadTerrObjects - MAX_MONSTER EXCEEDED!");
			break;
		}
	}
	fclose(file);
}

void LoadStaticObjects(const char *name)
{
	WorldObjRec record;
	int choices[32];
	int count, types, i, id, type;
	FILE *file = fopen(name, "rb");

	if (!file) {
		gFirstTerrObject = gTerrObjN;
		return;
	}
	fread(&record, sizeof(record), 1, file);
	count = record.tag - 1;
	switch (gSpokeNumber) {
	case SPOKE_OUTDOOR1:
	default:
		choices[0] = PROP_FORESTTREE;
		choices[1] = PROP_CEDARTREE;
		choices[2] = PROP_WILLOW;
		choices[3] = PROP_SEQUOIATREE;
		choices[4] = PROP_BIRCH;
		types = 5;
		break;
	case SPOKE_OUTDOOR2:
		choices[0] = PROP_PALMTREE1;
		choices[1] = PROP_PALMTREE2;
		choices[2] = PROP_PALMTREE3;
		types = 3;
	}
	gStaticFlag = 1;
	for (i = 1; i <= count; i++) {
		fread(&record, sizeof(record), 1, file);
		type = WORLDREC_TYPE(record.tag);
		id = choices[Random(types)];
		if (type == WORLDREC_STATIC) {
			if (LoadPropObject(gTerrObjN, id, record.position, record.rotation, 1)) {
				sprintf(zStr, "DEEP6: LoadPropObject() ERR ID=%d BASE=%5.2f %5.2f %5.2f",
				    i, record.position[0], record.position[1], record.position[2]);
				D6Err(zStr);
			}
			if (++gTerrObjN >= MAX_WORLDOBJECTS)
				D6Err("DEEP6: LoadTerrObjects - MAX WORLDOBJECTS EXCEEDED!");
		}
	}
	fclose(file);
	gStaticFlag = 0;
	gFirstTerrObject = gTerrObjN;
}

void LoadBspObjects(const char *name, int area)
{
	int count, i, type, tag, definition, mine;
	WorldObjRec record;
	vec3_t local;
	char path[80];
	FILE *file;

	gBspObjFirst[area] = gBspObjNext;
	sprintf(path, "%s.BOL", name);
	file = fopen(path, "rb");
	if (!file)
		return;
	fread(&record, sizeof(record), 1, file);
	count = record.tag - 1;
	gBspObjNext += record.tag;
	mine = 0;
	InitMineGrups();
	for (i = 1; i <= count; i++) {
		fread(&record, sizeof(record), 1, file);
		definition = WORLDREC_NUMBER(record.tag);
		type = WORLDREC_TYPE(record.tag);
		tag = gBspObjFirst[area] + i;
		if (tag >= MAX_WORLDTAGS)
			D6Err("DEEP6: ERROR - MAX_WORLDTAGS EXCEEDED!");
		gOBJTag[tag] = 0;
		Vec3_AddVec3(record.position, bspListBSP[area]->origin);
		switch (type) {
		case WORLDREC_BSP:
		default:
			break;
		case WORLDREC_ITEM:
			LoadItemObject(gTerrObjN, definition, record.position, record.rotation, LOADITEM_ADJUSTBASE | LOADITEM_PHYSICS);
			gOBJTag[tag] = OBJID_ITEM + gTerrObjN;
			if (++gTerrObjN >= MAX_WORLDOBJECTS)
				D6Err("DEEP6: LoadTerrObjects - MAX WORLDOBJECTS EXCEEDED!");
			break;
		case WORLDREC_PROP:
			if (LoadPropObject(gTerrObjN, definition, record.position, record.rotation, 1)) {
				VectorCopy(record.position, local);
				Vec3_SubVec3(local, bspListBSP[area]->origin);
				sprintf(zStr, "DEEP6: LoadPropObject() ERR ID=%d BASE=%5.2f %5.2f %5.2f",
				    i, local[0], local[1], local[2]);
				D6Err(zStr);
			}
			gOBJTag[tag] = OBJID_PROP + gTerrObjN;
			if (record.param[0] > 0 && gSpokeNumber == SPOKE_MINES) {
				AddPropToMineGrup(gTerrObj[gTerrObjN], record.param[0]);
				mine = 1;
			}
			if (record.param[3]) {
				gTerrObj[gTerrObjN]->visible = 0;
				if (definition == PROP_MYSTICFIRE && gTerrObj[gTerrObjN]->emitter != -1)
					PropEFX_ActivateEmitter(gTerrObj[gTerrObjN]->emitter, 0);
			}
			if (++gTerrObjN >= MAX_WORLDOBJECTS)
				D6Err("DEEP6: LoadTerrObjects - MAX WORLDOBJECTS EXCEEDED!");
			break;
		case WORLDREC_MONSTER:
			MonsterEntry(gCreaturesN, definition, record.position, record.rotation, record.param[0]);
			gOBJTag[tag] = OBJID_MONSTER + gCreaturesN;
			if (++gCreaturesN >= MAX_MONSTER - 40)
				D6Err("DEEP6: LoadBspObjects - MAX_MONSTER EXCEEDED!");
			break;
		}
	}
	fclose(file);
	if (mine)
		CreateMineGrups();
}

void LoadAllBspObjects(void)
{
	int i;

	for (i = 0; i < gTerrBspsN; i++)
		LoadBspObjects(bspname[i], i);
}

void FreeTerrainObjects(void)
{
	long i;

	for (i = 0; i < gTerrObjN; i++) {
		if (gTerrObj[i]) {
			GraphObj_Free(gTerrObj[i]);
			gTerrObj[i] = 0;
		}
		if (gTerrObjExt[i]) {
			ObjExt_Free(gTerrObjExt[i]);
			gTerrObjExt[i] = 0;
		}
	}
	for (i = 0; i < ITEMMDL_NUMOF; i++) {
		if (gItemModel[i]) {
			Model_Free(gItemModel[i]);
			gItemModel[i] = 0;
		}
	}
	for (i = 0; i < PROPMDL_NUMOF; i++) {
		if (gPropModel[i]) {
			Model_Free(gPropModel[i]);
			gPropModel[i] = 0;
		}
	}
	for (i = 0; i < MAX_PROPS; i++) {
		if (Prop[i]) {
			free(Prop[i]);
			Prop[i] = 0;
		}
	}
	gTerrObjN = 0;
	gBspObjNext = 0;
	gTerrNavN = 0;
	if (TnavPnt) {
		free(TnavPnt);
		TnavPnt = 0;
	}
}

int CreateItemObject(int item, const float *position, const float *angles, int flags)
{
	int index = FindFreeTerrObj();

	if (index == -1) {
		index = gTerrObjN;
		gTerrObjN++;
		if (gTerrObjN >= MAX_WORLDOBJECTS)
			D6Err("DEEP6: CreateItemObject - MAX_WORLDOBJECTS EXCEEDED!");
	}
	LoadItemObject(index, item, position, angles, flags);
	return index;
}

int CreateMonsterObject(int monster, const vec3_t position, vec3_t angles, int target, int flags)
{
	int index = gCreaturesN;

	MonsterEntry(index, monster, position, angles, flags);
	Monster_SetTarget(gCreaturesN, target, 1);
	if (++gCreaturesN >= MAX_MONSTER)
		D6Err("DEEP6: CreateMonsterObject - MAX_MONSTER EXCEEDED!");
	return index;
}

int RECreateMonsterObject(int index, int monster, const vec3_t position, vec3_t angles, int target, int flags)
{
	MonsterEntry(index, monster, position, angles, flags);
	Monster_SetTarget(index, target, 1);
	return index;
}

int FindFreeTerrObj(void)
{
	int i;

	for (i = gFirstTerrObject; i < gTerrObjN; i++) {
		if (!gTerrObj[i])
			return i;
	}
	return -1;
}

void LoadAttachItemObject(int model, int actor, int attachment, int item)
{
	char path[256];
	int ext;
	int animated;
	GraphObj *object;

	if (model >= ITEMMDL_NUMOF) {
		D6Err("Deep6: Error - LoadAttachItemObject oindex>ITEMMDL_NUMOF");
		return;
	}
	if (!GraphObj_ValidAttach(gMonster[actor].object, attachment))
		return;

	if (!gItemModel[model]) {
		sprintf(path, "item/%s", ItemMDLData[model].name);
		gItemModel[model] = Model_Read(path, MODELREAD_NORMAL, 0, gDataSetFlag, gAttachSetFlag, 0.5f);
		for (ext = ItemMDLData[model].extension; ext; ext = MDLExtend[ext].next) {
			switch (MDLExtend[ext].type) {
			case MDLEXT_ANIMTEX:
				sprintf(path, "EFXGFX/%s", MDLExtend[ext].name);
				Model_AddAnimTex(gItemModel[model], 0, MDLExtend[ext].slot, path);
				break;
			}
		}
	}
	animated = 0;
	for (ext = ItemMDLData[model].extension; ext; ext = MDLExtend[ext].next) {
		switch (MDLExtend[ext].type) {
		case MDLEXT_ANIMTEX:
			animated = 1;
			break;
		}
	}
	object = GraphObj_Create(gItemModel[model]);
	if (animated)
		GraphObj_RandomAnimTextures(object);
	object->objID = OBJID_ATTACH + item;
	object->flags |= OBJF_NOPHYSICS;
	object->type = OBJTYPE_ITEM;
	object->velocity = 0;
	GraphObj_AttachObject(gMonster[actor].object, attachment, object);
}

int AttachToItemObject(GraphObj *object)
{
	int index, item;

	if (!(object->objID & OBJID_ATTACH))
		D6Err("DEEP6: ATTACHTOITEMOBJECT Object Not Attachment!");
	index = FindFreeTerrObj();
	if (index == -1) {
		index = gTerrObjN;
		gTerrObjN++;
		if (gTerrObjN >= MAX_WORLDOBJECTS)
			D6Err("DEEP6: AttachToItemObject - MAX_WORLDOBJECTS EXCEEDED!");
	}
	item = object->objID & OBJID_INDEX;
	object->type = OBJTYPE_ITEM;
	object->objID = OBJID_ITEM + index;
	object->velocity = 0;
	gTerrObj[index] = object;
	gTerrObjData[index] = item;
	gTerrObjExt[index] = object->ext;
	if (gTerrObjExt[index])
		gTerrObjExt[index]->index = index;
	object->ext = 0;
	return index;
}

int FindHelmModelIdx(int wanted)
{
	int i;

	for (i = 0; i < gNumHelmModels; i++) {
		if (gHelmModelIdx[i] == wanted)
			return i;
	}
	return -1;
}

HelmData *GetHelmData(int model, int helm)
{
	int i = FindHelmModelIdx(model);
	int fd;
	HelmData *record;

	if (i == -1)
		return 0;
	fd = open("D6HELM.DAT", O_RDONLY | O_BINARY);
	if (fd == -1)
		D6Err("DEEP6: Error! Can't Open D6HELM.DAT");
	record = D6malloc(sizeof(HelmData));
	lseek(fd, 264 + sizeof(HelmData) * (i * HELMTYPE_NUMOF + helm), SEEK_SET);
	read(fd, record, sizeof(HelmData));
	close(fd);
	return record;
}

void InitHelmData(void)
{
	int fd;

	gNumHelmModels = 0;
	fd = open("D6HELM.DAT", O_RDONLY | O_BINARY);
	if (fd == -1)
		D6Err("DEEP6: Error! Can't Open D6HELM.DAT");
	read(fd, &gNumHelmModels, sizeof(gNumHelmModels));
	read(fd, &gNumHelms, sizeof(gNumHelms));
	read(fd, gHelmModelIdx, sizeof(gHelmModelIdx));
	close(fd);
	if (gNumHelms != HELMTYPE_NUMOF) {
		sprintf(zStr, "Error! HELMDATA->NumHelms=%d != HELMTYPE_NUMOF:%d", gNumHelms, HELMTYPE_NUMOF);
		D6Err(zStr);
	}
}

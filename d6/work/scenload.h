#ifndef WW_SCENLOAD_H
#define WW_SCENLOAD_H

#include "d6types.h"
#include "worldobj.h"

#define MAX_HELMMODELS (128)

#define LOADITEM_ADJUSTBASE (1)
#define LOADITEM_PHYSICS (2)

extern int gTerrObjN;
extern int gFirstTerrObject;
extern int gTerrNavN;
extern int gBspObjNext;

int GetObjNum(int id);
extern ObjExt *gTerrObjExt[MAX_WORLDOBJECTS];
extern int gBspObjFirst[MAX_TERRAIN_BSPS];
extern GraphObj *gTerrObj[MAX_WORLDOBJECTS];
extern int gTerrObjData[MAX_WORLDOBJECTS];
extern PropRec *Prop[MAX_PROPS];
extern u16 terrnavid2idx[MAX_TNAV_LOOKUP];
extern u32 gOBJTag[MAX_WORLDTAGS];
extern NavPoint *TnavPnt;
void LoadItemObject(int index, int item, const float *position, const float *rotation, int flags);
void LoadShipWheelAttachObject(int model, GraphObj *parent, int attachment, int id);
int LoadPropObject(int index, int id, vec3_t position, vec3_t rotation, int place);
void AdjustBspNavPnts(BSPFile *bsp);
void AdjustTerrainNavPnts(void);
void LoadTerrainNavPnts(const char *name);
void LoadTerrainBsps(const char *name);
void InitWorldObjects(void);
void LoadTerrainObjects(const char *name);
void LoadStaticObjects(const char *name);
void LoadBspObjects(const char *name, int area);
void LoadAllBspObjects(void);
void FreeTerrainObjects(void);
int CreateItemObject(int item, const float *position, const float *angles, int flags);
int CreateMonsterObject(int monster, const vec3_t position, vec3_t angles, int target, int flags);
int RECreateMonsterObject(int index, int monster, const vec3_t position, vec3_t angles, int target, int flags);
void LoadAttachItemObject(int model, int actor, int attachment, int item);
int AttachToItemObject(GraphObj *object);
HelmData *GetHelmData(int model, int helm);
void InitHelmData(void);

#endif

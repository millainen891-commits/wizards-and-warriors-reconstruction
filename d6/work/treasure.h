#ifndef WW_TREASURE_H
#define WW_TREASURE_H

#include "d6types.h"
#include "mathlib.h"

extern int gWorldItemIdx;
extern int WorldItemList[512];

void DoneTreasureLists(void);
void LoadTreasureLists(const char *name);
int GetTreasureListItem(int *choices, i16 chance1, i16 chance2);
void InitWorldItemList(void);
void AddWorldItemList(int object);
void PurgeWorldItemList(int budget);
int BoxItemInTheWorld(int item, const vec3_t origin, const vec3_t angles, int spread);
int PutItemInTheWorld(int item, vec3_t origin, float height, int spread, int mode, ItemSlot *payload);
int DropItemInTheWorld(int type, vec3_t at, int spread, ItemSlot *item);
void DeleteTerrObject(int object);
void DropArrowAttachments(int owner);
void AddMonTreasure(TreasureRec *source, int owner);
void DropMonReqItems(int owner);

#endif

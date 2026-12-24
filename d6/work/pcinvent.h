#ifndef WW_PCINVENT_H
#define WW_PCINVENT_H

#include "d6types.h"
#include "shop.h"

extern int gINVType;
extern int gOpenPackSlot;

void IDAllOfAKind(PC *pc, int id);
void PCShopBoxDisplay(PC *pc, int item, int slot, int mode);
void InitShopBoxDisplay(void);
void CheckShopBoxDisplay(void);
extern ShopBoxRec gShopBoxRec;
void DrawShopBoxDisplay(void);
int ItemIsRestricted(PC *pc, int item);
int EncumberClass(PC *pc);
int CheckInventoryGrid(int origin, int width, int height);
void MakeInventoryGrid(PC *pc);
int MakeInventory(PC *pc, int type, int field, int first, int top, int draw);
int TryToGroupItem(PC *pc, int slot);
int UseRequest(PC *pc, int redraw, int field);
int LPCSTATUSPrevButton(int member);
int LPCSTATUSNextButton(int member);
int PCOKToSelect(int member);
int PCSTATUSPrevButton(int member);
int PCSTATUSNextButton(int member);
int PCInventory(PC *pcRecord, int index, int context);

#endif

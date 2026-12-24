#ifndef WW_TOWNMAGE_H
#define WW_TOWNMAGE_H

#include "d6types.h"

extern int gEnchantItem;
extern int gEnchantItemSlot;

int ICanEnchant(int pc, int id, int slot, int mode);
void GetItemEnchantFlags(int pc, int id, int slot, int mode);
void GetEnchantItemName(PC *pc, const char *prompt, ItemSlot *slot);
int CalcEnchantItemValue(PC *player, int id, int slot);
void EnchantItemText(int pc, int type, int update, int mode);
int BlessEnchantItem(int pc, int type, int mode);
void Deep6Mage(void);
void ConvertPCENCHANTInventoryToSmit(int pc, int view);

#endif

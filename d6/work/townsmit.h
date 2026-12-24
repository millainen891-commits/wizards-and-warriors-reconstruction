#ifndef WW_TOWNSMIT_H
#define WW_TOWNSMIT_H

#include "d6types.h"
#include "bitmap.h"
#include "item.h"
#include "shop.h"

extern Bmp16 *gShopBack;
extern int trainTypeN;
extern int itemEnchantN;
extern int gBlockInput;

void RemoveAllRestrictedItems(PC *player, int member);
void ShopScrollDialog(int pc, void (*redraw)(int));
void Shop2ScrollDialog(int pc, void (*redraw)(int, int), int page);
void Shop3ScrollDialog(int pc, void (*redraw)(int, int, int), int page, int view);
void DrawScrollGold(int pc);
void PressITEMREQButt(int id, int index);
int NewITEMREQ(int view, int field, int page);
int RoleNumPages(void);
void PressROLEREQButt(int id, int index);
int NewROLEREQ(int field, int page);
int NewTRAINREQ(int field, int page);
int NewENCHANTREQ(int field, int id, int page);
void PressARROWButt(Bmp16 *arrow, Bmp16 *pressed, int index);
void MakeARROWButt(int index, int value, Bmp16 *arrow, int x, int y);
int GetNewInvSlot(PC *player, int item);
void ItemToInv(ItemSlot *slot, int id, int mode);
int GiveItemToPC(PC *player, int network, int id, int mode, ItemSlot *source, int *gold);
int TakeItemFromPC(PC *player, int network, int id);
extern StockEntry gSmitInfo[SHOPLIST_NUMOF][MAX_SHOPITEM];
extern int correspondingPCSlot[256];
extern i16 gSmitIDENTIFY[4][256];
extern int gArrowButtN;
extern int gArrowButtI;
extern int gSellFlag;
int PCHaveItem(PC *player, int item);
int PCHaveEquipped(PC *player, int item);
void TakeQTYFromPC(PC *player, int id, int amount);
int PCHaveQTY(PC *player, int item);
int CountPCGold(PC *player);
int TakePCGold(PC *player, int network, int amount);
int GivePCGold(PC *player, int network, int amount);
void PoolPCGold(PC *player, int network);
int IsItemUsableByPC(PC *player, int id);
int GetSaleItemPrice(PC *player, int id, int slot, int action);
void Deep6GUILDSpecial(int guild);
int BuyItem(int view, int pc, int row);
int SellItem(int view, int pc, int row);
int RepairItem(int view, int pc, int row);
int IdentifyItem(int view, int pc, int row);
char *SmitItemName(int pc, int id, int slot, char *name);
void ItemText(PC *customer, int id, int update, int slot);
int SmitNumPages(int town);
void BuySellText(int mode, int update);
extern TrainType trainType[114];
void GuildOptionText(int pc, int option, int update);
void BuyText(int pc, int update);
void SellText(int pc, int update);
void RepairText(int pc, int update);
void IdentifyText(int pc, int update);
int CheckBlockInput(int field);
void Deep6Smit(void);
void ConvertPCInventoryToSmit(int pc, int view);
void ConvertPCIDInventoryToSmit(int pc, int view);
void AddItemToSmitInventory(int town, int item);
void PutItemInSmitInventory(ItemSlot *slot);

#endif

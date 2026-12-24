#ifndef WW_SHOPBALL_H
#define WW_SHOPBALL_H

#include "d6types.h"
#include "bitmap.h"
#include "shop.h"

void UpdateRefList(void);
void SB_EraseTag(int refresh);
void SB_FreeTag(void);
void SB_DrawTag(int refresh);
void ShopTag(int field, int icon);
void ButtonTag(int field, int xOffset, int yOffset, const char *text);
void SB_MakeTagArea(int field, int x, int y, int width, int height);
void SB_DoneTagArea(int refresh);
void RefreshShopBalls(void);
extern int gTagFlag;
extern int gJumpModule;
extern int gJumpTime;
extern Bmp16 *gShopBall[SHOPBALL_NUMOF][NUM_BALLSTATES];
extern int gShopOpButtI;
extern int gShopButtI;
extern int gShopButtN;
extern SBTag SB_Tag;
extern i16 gShopOpGlow[8];
extern i16 gShopOpPress[8];
extern i16 gShopOpVal[8];
extern int gShopOpButtN;
void EraseShopBalls(int refresh);
void InitShopOp(void);
void ClearShopOpGlow(void);
void UpdateShopBalls(int first, int count, int refresh);
int SetSHOPOPField(int icon, int value, const char *text, int x, int y, int field);

#endif

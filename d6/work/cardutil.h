#ifndef WW_CARDUTIL_H
#define WW_CARDUTIL_H

#include "d6types.h"
#include "bitmap.h"
#include "card.h"
#include "pal16.h"

extern DrawAPI g_DDapi;

void CC_AvailVidMem(void);
void CC_AvailVidMemEx(const char *description);
int CC_Init_DirectDraw(DrawAPI *api);
int CC_CheckForD3D(void);
int CC_SetForMovie(DrawAPI *api);
int CC_SetForGame(DrawAPI *api);
void CC_Release_DirectDraw(DrawAPI *api);
CardTexture *CC_CreateLiquidVTex(void);
int CC_CreateD3DMipMap(Texture *bitmap, int level);
int CC_CreateLMapCache(void);
int CC_ClearLMapCache(void);
int CC_FreeLMapCache(void);
CardTexture *CC_SetLMapCache(LightMap *map);
void CC_FreeMipStagingSurfaces(void);
int CC_CreateMipStagingSurfaces(void);
int CC_CopyMipMap(Texture *texture, Pal16 *palette, int level);
void CC_ScaleCopyTexture2Alpha444(u16 *dest, int *size, Alpha *bitmap);
int CC_CreateAnimTexture(Bitmap *bitmap, CardTexture *texture, float scale);
int CC_Create_CA_AnimTexture(Bitmap *bitmap, CardTexture *texture, float scale);
int CC_CreatePartTexture(Bitmap *bitmap, int *size, CardTexture *texture);
int CC_UpdatePartTexture(Bitmap *bitmap, CardTexture *texture);
int CC_InitAlphaTex(Alpha *bitmap, int *size);
void CC_CopyBMP2VTEX(Bitmap *bitmap, CardTexture *texture, int brightness);
int CC_CreateBlankTexture(int width, int height, CardTexture *texture);
CardTexture *CC_CreateTextureFromBMP(Bitmap *bitmap, int level);
void CC_GetVidSize(int width, int height, int *size, float scale);
CardTexture *CC_CreateWorldTex(int width, int height);
void CC_ClearWCache(void);
CardTexture *CC_SetWorldCache_Terrain(TerMip *texture, int requested);
CardTexture *CC_SetWorldCache_BSP(Texture *texture, Pal16 *palette, int requested);

#endif

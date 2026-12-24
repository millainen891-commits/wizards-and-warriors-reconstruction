#ifndef WW_CARDCTRL_H
#define WW_CARDCTRL_H

#include "d6types.h"
#include "bitmap.h"
#include "canvas.h"
#include "card.h"
#include "model.h"
#include "pal16.h"
#include "rect.h"

#define MAX_CARDRECTS (256)
#define NUM_BIGPANELS (4)
#define NUM_SMALLPANELS (5)

#define CARDTIMER_OFF (0)
#define CARDTIMER_START (1)
#define CARDTIMER_STOP (2)

#define SCENE_NOVIEW (0)
#define SCENE_SMALLVIEW (1)
#define SCENE_WORLDVIEW (2)

typedef struct CardRect {
	struct CardRect *next;
	struct CardRect *prev;
	int remaining;
	int overlay;
	int unk_0010;
	int x;
	int y;
	int width;
	int height;
} CardRect;

extern CardRect g_CardRects[MAX_CARDRECTS];
extern ModSelect g_ModSelList[MAX_MODSEL];
extern int g_NumModSel;
extern int g_CardFlag;
extern int g_CardSceneActive;
extern int g_CardOrderFlag;
extern int g_CardFreezeFix;
extern int g_CardFreezeCount;
extern int g_CardResolution;
extern float g_CardResScale;
extern int g_CardWidth;
extern int g_CardHeight;
extern float g_CardClip[2];
extern int g_CardNoUnderwater;
extern int g_CardForceOverlay;
extern Snapshot *g_PCSnapPTR;
extern int g_bPCModelDrawing;
extern int bDirect3DCapable;
extern int g_CardDupBackBuffer;
extern int s_NumTWater;

int Card_Init_DD_D3D(void);
void Card_Destroy_DD_D3D(void);
int Card_SetForMovie(void);
int Card_SetForGame(void);
void Card_UpdateLiquid(u8 *pixels, Pal16 *palette, int kind);
int Card_DrawBSPWaterPoly(BSPPoly *poly, vec2_t *uv, unsigned kind, u32 alpha);
int Card_DrawTri(BSPPoly *poly, vec2_t *uv, vec2_t *light_uv, Texture *world, Pal16 *palette, int level,
	LightMap *lightmap);
int Card_DrawVLitTri(BSPPoly *poly, vec2_t *uv, Texture *world, Pal16 *palette, int level, LightMap *lightmap);
int Card_DrawModelTri(vec4_t *verts, vec2_t *uv, CardTexture *texture, u32 gray, int flags, int mode,
	float red, float green, float blue);
void Card_NewModelDraw(int perspective);
void Card_ClearBuffers(int mode, int x, int y, int width, int height, u32 red, u32 green, u32 blue, float
	depth);
void Card_InitScene(void);
void Card_RenderScene(void);
int Card_Initialize(void);
void Card_SetAlphaType(int mode);
void Card_SetFogColor(int color);
void Card_StateDefaults(void);
void Card_LoadBSPLightMaps(BSPFile *bsp);
void Card_FreeBSPLightMaps(BSPFile *bsp);
void Card_LoadPartTextures(Model *model, Part *part);
void Card_UpdatePartTextures(Model *model, Part *part);
void Card_FreePartTextures(Part *part);
void Card_FreePartTexture(CardTexture *item);
int Card_FlushLCache(void);
void Card_SetZBufferUpdate(int enable);
void Card_InitWaterDraw(void);
void Card_InitAlphaTex(Alpha *map);
void Card_FreeAlphaTex(Alpha *map);
void Card_DrawAlphaTex(Alpha *bitmap, Camera *unused, int left, int top, int right, int bottom, float z);
void Card_BlitSnapshot(Snapshot *snapshot);
void Card_UpdateRects(void);
void Card_UpdateOverlays(void);
void Card_PurgeCardRects(void);
void Card_FindSelectedModel(int x, int y);
void Card_CreateAnimTextures(Anim *anim, float scale);
void Card_Create_CA_AnimTextures(Anim *anim, float scale);
void Card_BackBufferToCanvas_Area(int left, int top, int right, int bottom);
void Card_CanvasToBackBuffer_Area(int x, int y, int width, int height);
void Card_CompleteScene(int mode);
void Card_CompleteScene_Copy(int mode, int x, int y, int width, int height);
void Card_CompleteScene_SnapCopy(int mode, int x, int y, int width, int height, Snapshot *snapshot);
void Card_ExpendUpdateRects(void);
void Card_FlushWCache(void);
void Card_DrawTerrainPoly(TerrainPoly *poly);
void Card_LoadTreeWall(Bitmap *bitmap, int index);
void Card_DrawTreeSprite(CardTexture *texture, Trans *optional_bitmap, Canvas *optional_canvas, int x, int y,
	int width, int height, u8 shade, float depth);
void Card_FreeWCacheSlot_BSP(Texture *texture);
void Card_StoreTWaterPoly(TerrainPoly *poly, u32 alpha);
void Card_TWaterDraw(void);
void Card_CreateShadowMap(int index, Bitmap *bitmap);
void Card_FreeShadowMaps(void);
int Card_GetTimerState(void);
void Card_SetTimerThread(int state);
void Card_RPal_Init(void);
void Card_RPal_Add(Pal16 *palette);
void Card_RPal_Update(int color, int amount);
void Card_LMapCache_Remove(LightMap *map);
void Card_SetClipRect(Rect *rect);
void Card_UpdateCycle(int count);
void Card_FreeCardTexItems(CardTexture *item);

#endif

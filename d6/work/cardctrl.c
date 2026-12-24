#include <stddef.h>
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "anim.h"
#include "bspdraw.h"
#include "graphobj.h"
#include "atmos.h"
#include "bsp.h"
#include "cardlite.h"
#include "cardutil.h"
#include "config.h"
#include "d3dtimer.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "d6win95.h"
#include "efx.h"
#include "efxcache.h"
#include "frate.h"
#include "globals.h"
#include "jhp_part.h"
#include "logfile.h"
#include "mousetim.h"
#include "mpoly.h"
#include "msgreq.h"
#include "particle.h"
#include "pixcolor.h"
#include "propefx.h"
#include "rpal.h"
#include "screen.h"
#include "scrncap.h"
#include "spelleff.h"
#include "wlight.h"
#include "cardctrl.h"

Rect g_CardClipRect;

#define MAX_TWATER (1024)
#define MAX_CCRPAL (128)
#define MAX_CARDPOLYVERTS (32)

typedef struct {
	int alphaBlend;
	int alphaTest;
	int alphaRef;
	int alphaFunc;
	int zWrite;
	int zFunc;
	int perspective;
	int colorKey;
	int magFilter;
	int minFilter;
	int cull;
	int fog;
	int fogColor;
	int fogMode;
	float fogStart;
	float fogEnd;
} CardSettings;

typedef struct {
	int a;
	int b;
	int c;
} Triangle;

CardRect g_CardRects[MAX_CARDRECTS];
ModSelect g_ModSelList[MAX_MODSEL];

static int s_numtris;
int g_CardFogBase = 0;
int g_NumModSel = 0, g_ModSelType = 0;
CardRect *g_CRList = 0, *g_CRListEND = 0;
int g_CardFlag = 0, g_CardSceneActive = 0, g_CardScreenShot = 0;
int g_CardOrderFlag = 1, g_CardFreezeFix = 0, g_CardFreezeCount = 0;
int g_CardResolution = 0;
float g_CardResScale = 1.0f;
int g_CardWidth = 640, g_CardHeight = 480;
float g_CardClip[2] = {639.5f, 479.5f};
int g_CardTimer_STATE = 0;
volatile int g_CardTimer_REQUEST = 0;
CardSettings g_CardSettings;
int g_CardTimer_iId = 0, g_CardTimer_Working = 0, g_CardTimer_Restart = 0;
int g_CardNoUnderwater = 0, g_CardForceOverlay = 0;
Snapshot *g_PCSnapPTR = 0;
int g_bPCModelDrawing = 0, bDirect3DCapable = 0, g_CardDupBackBuffer = 0;
int s_NumTWater = 0;
static LPDIRECTDRAWSURFACE4 s_DDCanvas = 0;
static LPDIRECT3DTEXTURE2 s_lastMTex = 0;
static int s_transVal[9] = {255, 224, 192, 160, 128, 96, 64, 32, 0};
static int s_transAmt = 0, s_numCCRPal = 0, s_GameMode = -1;
static int iBigPanelsUsed[NUM_BIGPANELS] = {0}, iSmallPanelsUsed[NUM_SMALLPANELS] = {0};
static int s_bZWriteEnabled = 0, s_ZCompare = D3DCMP_GREATEREQUAL, s_AlphaRefValue = 128;
extern DWORD D3DTimer_GetState(void);
extern void D3DTimer_SetState(DWORD state);
extern HRESULT Card_EndScene(void);
static void Card_ConvertPanels(void);
extern int Card_InitTimerThread(void);
static void Card_InitPanels(void);

#define RENDER_STATE(key, value) context->lpD3DDevice->lpVtbl->SetRenderState(context->lpD3DDevice, key, value)

void Card_KillTimerThread(void);

#define SCALED(v) ((int)floor((v) * g_CardResScale + 0.5f))

void __stdcall Card_TimerProc(u32 id, u32 msg, u32 user, u32 time1, u32 time2);
extern HWND gHWnd;

void Card_SpriteAlphaDraw(vec4_t *verts, vec2_t *uv, CardTexture *texture, u32 alpha);

#define FOG_ALPHA(rhw) ((int)(GetFogPercent(rhw) * gSkyColorPerc) + g_CardFogBase)

extern int a_fadeValue;

static Pal16 *s_CCRPal[MAX_CCRPAL];
static D3DTLVERTEX s_TWater[MAX_TWATER][3];
static Triangle s_ptri[MAX_CARDPOLYVERTS];

void Card_DebugFileInit(void)
{
}

void Card_DebugFilePrint(const char *format, ...)
{
}

static void Card_Software_Compliant(void)
{
	DDSURFACEDESC2 ddsd;
	DDCOLORKEY ddck;

	LogFile("Card_Software_Compliant(): Begin");
	if (gCanvas->surface) {
		free(gCanvas->surface);
		gCanvas->surface = 0;
	}
	if (!gPalette)
		gPalette = Palette_Load("deep6.pal");
	gDefaultPal16 = Pal16_Calculate(gPalette->colors);
	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_CKSRCBLT;
	ddsd.dwWidth = SCREEN_WIDTH;
	ddsd.dwHeight = SCREEN_HEIGHT;
	ddsd.ddsCaps.dwCaps = DDSCAPS_SYSTEMMEMORY;
	ddsd.ddckCKSrcBlt.dwColorSpaceLowValue = gDefaultPal16->shade[MAX_SHADE][COLOR_KEY];
	ddsd.ddckCKSrcBlt.dwColorSpaceHighValue = gDefaultPal16->shade[MAX_SHADE][COLOR_KEY];
	if (g_DDapi.lpDD4->lpVtbl->CreateSurface(g_DDapi.lpDD4, &ddsd, &s_DDCanvas, NULL) != DD_OK)
		return;
	ddck.dwColorSpaceLowValue = gDefaultPal16->shade[MAX_SHADE][COLOR_KEY];
	ddck.dwColorSpaceHighValue = gDefaultPal16->shade[MAX_SHADE][COLOR_KEY];
	s_DDCanvas->lpVtbl->SetColorKey(s_DDCanvas, DDCKEY_SRCBLT, &ddck);
	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	if (s_DDCanvas->lpVtbl->Lock(s_DDCanvas, NULL, &ddsd, DDLOCK_WAIT, NULL) != DD_OK)
		return;
	s_DDCanvas->lpVtbl->Unlock(s_DDCanvas, NULL);
	gCanvas->size.width = SCREEN_WIDTH;
	gCanvas->size.height = SCREEN_HEIGHT;
	gCanvas->floatWidth = gCanvas->size.width;
	gCanvas->floatHeight = gCanvas->size.height;
	gCanvas->halfWidth = gCanvas->size.width >> 1;
	gCanvas->halfHeight = gCanvas->size.height >> 1;
	gCanvas->pitch = ddsd.lPitch;
	gCanvas->clip.top = gCanvas->clip.left = 0;
	gCanvas->clip.right = gCanvas->size.width;
	gCanvas->clip.bottom = gCanvas->size.height;
	gCanvas->surface = ddsd.lpSurface;
	gCanvasPri->size.width = gScreenSize.width <= SCREEN_WIDTH ? gScreenSize.width : SCREEN_WIDTH;
	gCanvasPri->size.height = gScreenSize.height <= SCREEN_HEIGHT ? gScreenSize.height : SCREEN_HEIGHT;
	gCanvasPri->floatWidth = gCanvasPri->size.width;
	gCanvasPri->floatHeight = gCanvasPri->size.height;
	gCanvasPri->halfWidth = gCanvasPri->size.width >> 1;
	gCanvasPri->halfHeight = gCanvasPri->size.height >> 1;
	gCanvasPri->pitch = SCREEN_PITCH;
	gCanvasPri->clip.top = gCanvasPri->clip.left = 0;
	gCanvasPri->clip.right = gCanvasPri->size.width;
	gCanvasPri->clip.bottom = gCanvasPri->size.height;
	gCanvasPri->surface = gCanvas->surface;
}

int Card_Init_DD_D3D(void)
{
	LogFile("Card_Init_DD_D3D(): Begin");
	g_PixColor_ACTIVE = 0;
	g_modtexmip = 0;
	memset(&g_DDapi, 0, sizeof(g_DDapi));
	if (!CC_Init_DirectDraw(&g_DDapi)) {
		CC_Release_DirectDraw(&g_DDapi);
		g_CardFlag = 0;
		bForceDriver = 1;
		iForceDriverNum = 0;
		ConfigGamma_Load();
		return 0;
	}
	LogFile("CC_Init_DirectDraw(): Done");
	Card_Software_Compliant();
	LogFile("Card_Software_Compliant(): Done");
	CC_AvailVidMem();
	Card_InitPanels();
	return 1;
}

void Card_Destroy_DD_D3D(void)
{
	RenderContext *context;
	WorldSlot *slot;
	int i, j;

	LogFile("Card_Destroy_DD_D3D(): Begin");
	context = g_DDapi.context;
	Card_KillTimerThread();
	LogFile("\tCard_KillTimerThread(): Done");
	Card_EndScene();
	for (i = 0; i < MAX_TREEWALLS; i++) {
		RELEASE(context->wall[i]->surface);
		RELEASE(context->wall[i]->texture);
		RELEASE(context->wall[i]->material);
		free(context->wall[i]);
		context->wall[i] = NULL;
	}
	LogFile("\tTreewalls released...");
	for (i = 0; i < MAX_WCACHE; i++) {
		slot = &context->worldCache[i];
		if (slot->terrain)
			slot->terrain->slot = NULL;
		slot->terrain = NULL;
		if (slot->bsp)
			slot->bsp->slot = NULL;
		slot->bsp = NULL;
		for (j = 0; j < MIPLEVELS; j++) {
			RELEASE(slot->mip[j]->surface);
			RELEASE(slot->mip[j]->texture);
			RELEASE(slot->mip[j]->material);
		}
	}
	LogFile("\tWorldCache released...");
	RELEASE(context->liquid[CARDLIQUID_WATER]->surface);
	RELEASE(context->liquid[CARDLIQUID_WATER]->texture);
	RELEASE(context->liquid[CARDLIQUID_WATER]->material);
	free(context->liquid[CARDLIQUID_WATER]);
	context->liquid[CARDLIQUID_WATER] = NULL;
	RELEASE(context->liquid[CARDLIQUID_LAVA]->surface);
	RELEASE(context->liquid[CARDLIQUID_LAVA]->texture);
	RELEASE(context->liquid[CARDLIQUID_LAVA]->material);
	free(context->liquid[CARDLIQUID_LAVA]);
	context->liquid[CARDLIQUID_LAVA] = NULL;
	LogFile("\tWater&Lava surfs released...");
	CC_FreeLMapCache();
	LogFile("\tLMapCache released...");
	CC_FreeMipStagingSurfaces();
	LogFile("\tMipStagingSurfs released...");
	RELEASE(s_DDCanvas);
	LogFile("\ts_DDCanvas released...");
	gCanvas->surface = 0;
	gCanvasPri->surface = 0;
	CC_Release_DirectDraw(&g_DDapi);
	LogFile("\tCC_Release_DirectDraw(): Done");
}

int Card_SetForMovie(void)
{
	RenderContext *context = g_DDapi.context;
	DrawAPI *api = &g_DDapi;
	WorldSlot *slot;
	int best, i, j;

	Model_DestroyNULLModel();
	PropEFX_Destroy();
	jp_FreeEmitterSys();
	FreeParticleSystem();
	DoneEFX();
	FXC_PurgeAll();
	for (i = 0; i < MAX_TREEWALLS; i++) {
		RELEASE(context->wall[i]->surface);
		RELEASE(context->wall[i]->texture);
		RELEASE(context->wall[i]->material);
		free(context->wall[i]);
		context->wall[i] = NULL;
	}
	for (i = 0; i < MAX_WCACHE; i++) {
		slot = &context->worldCache[i];
		if (slot->terrain)
			slot->terrain->slot = NULL;
		slot->terrain = NULL;
		if (slot->bsp)
			slot->bsp->slot = NULL;
		slot->bsp = NULL;
		for (j = 0; j < MIPLEVELS; j++) {
			RELEASE(slot->mip[j]->surface);
			RELEASE(slot->mip[j]->texture);
			RELEASE(slot->mip[j]->material);
		}
	}
	RELEASE(context->liquid[CARDLIQUID_WATER]->surface);
	RELEASE(context->liquid[CARDLIQUID_WATER]->texture);
	RELEASE(context->liquid[CARDLIQUID_WATER]->material);
	free(context->liquid[CARDLIQUID_WATER]);
	context->liquid[CARDLIQUID_WATER] = NULL;
	RELEASE(context->liquid[CARDLIQUID_LAVA]->surface);
	RELEASE(context->liquid[CARDLIQUID_LAVA]->texture);
	RELEASE(context->liquid[CARDLIQUID_LAVA]->material);
	free(context->liquid[CARDLIQUID_LAVA]);
	context->liquid[CARDLIQUID_LAVA] = NULL;
	CC_FreeLMapCache();
	CC_FreeMipStagingSurfaces();
	best = -1;
	for (i = 0; i < api->NumModes; i++) {
		if (api->Mode[i].w == 320 && api->Mode[i].h == 240 && api->Mode[i].bpp >= 16) {
			if (best < 0 || api->Mode[i].bpp > api->Mode[best].bpp)
				best = i;
		}
	}
	if (best < 0)
		return 0;
	s_GameMode = api->CurrMode;
	api->CurrMode = best;
	if (!CC_SetForMovie(&g_DDapi))
		return 0;
	return 1;
}

int Card_SetForGame(void)
{
	RenderContext *context = g_DDapi.context;
	WorldSlot *slot;
	int i, j;

	g_DDapi.CurrMode = s_GameMode;
	s_GameMode = -1;
	if (!CC_SetForGame(&g_DDapi))
		return 0;
	g_CardSettings.fogColor = 0;
	CC_CreateMipStagingSurfaces();
	CC_CreateLMapCache();
	context->liquid[CARDLIQUID_WATER] = CC_CreateLiquidVTex();
	context->liquid[CARDLIQUID_LAVA] = CC_CreateLiquidVTex();
	for (i = 0; i < MAX_WCACHE; i++) {
		slot = &context->worldCache[i];
		for (j = 0; j < MIPLEVELS; j++)
			slot->mip[j] = CC_CreateWorldTex(WORLDTEX_SIZE >> j, WORLDTEX_SIZE >> j);
		slot->terrain = NULL;
		slot->bsp = NULL;
	}
	context->worldIndex = 0;
	context->wall[WALL_FORWAL] = CC_CreateWorldTex(64, 256);
	context->wall[WALL_FORWAL + 1] = CC_CreateWorldTex(64, 256);
	context->wall[WALL_FORWAL + 2] = CC_CreateWorldTex(64, 256);
	context->wall[WALL_FORWAL + 3] = CC_CreateWorldTex(64, 256);
	context->wall[WALL_FORCAN] = CC_CreateWorldTex(128, 128);
	context->wall[WALL_CASWAL] = CC_CreateWorldTex(64, 256);
	context->wall[WALL_CASCAN] = CC_CreateWorldTex(128, 128);
	FXC_InitEFXList();
	InitAtmos();
	InitEFX();
	InitParticleSystem();
	jp_InitEmitterSys();
	jp_InitEmitterDescriptions();
	jp_ResetEmitterSys();
	PropEFX_Init();
	Model_CreateNULLModel();
	FireWall_InitItemLists();
	Card_ClearBuffers(CARDCLEAR_ALL, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 0, 0, 0.0f);
	return 1;
}

HRESULT Card_FlipForMovie(void)
{
	HRESULT status = g_DDapi.lpFrontBuffer->lpVtbl->Flip(g_DDapi.lpFrontBuffer, NULL, DDFLIP_WAIT | DDFLIP_NOVSYNC);

	if (status == DDERR_SURFACELOST) {
		g_DDapi.lpFrontBuffer->lpVtbl->Restore(g_DDapi.lpFrontBuffer);
		status = g_DDapi.lpBackBuffer->lpVtbl->Restore(g_DDapi.lpBackBuffer);
	}
	return status;
}

static int Card_SetPolyTris(BSPPoly *poly)
{
	int markerSum, j, anchor, next, last;
	int marked, unmarked, count;

	marked = unmarked = count = 0;
	for (next = 0; next < poly->numverts; next++) {
		if (poly->verts[next].marker)
			++marked;
		else
			++unmarked;
	}

	anchor = 0;
	next = 1;
	last = poly->numverts - 1;
	while (marked) {
		markerSum = poly->verts[next].marker;
		markerSum += poly->verts[last].marker;
		if (markerSum != 2 || marked > 3) {
			--marked;
			if (!poly->verts[next].marker) {
				poly->verts[next].marker = 1;
				--unmarked;
				++marked;
			}
			if (!poly->verts[last].marker) {
				poly->verts[last].marker = 1;
				--unmarked;
				++marked;
			}
			s_ptri[count].a = anchor;
			s_ptri[count].b = next;
			s_ptri[count].c = last;
			++count;
			anchor = next;
			next = (next + 1) % poly->numverts;
		} else if (!unmarked) {
			s_ptri[count].a = anchor;
			s_ptri[count].b = next;
			s_ptri[count].c = last;
			++count;
			marked = 0;
		} else {
			for (j = 0; j < unmarked + 1; ++j) {
				s_ptri[count].a = anchor;
				s_ptri[count].b = next;
				next = (next + 1) % poly->numverts;
				s_ptri[count].c = next;
				++count;
			}
			marked = unmarked = 0;
		}
	}
	return count;
}

void Card_UpdateLiquid(u8 *pixels, Pal16 *palette, int kind)
{
	RenderContext *context = g_DDapi.context;
	DDSURFACEDESC2 ddsd;
	HRESULT result;
	int i;
	u16 *out, *colors;

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	if (kind == CARDLIQUID_WATER)
		result = context->liquid[CARDLIQUID_WATER]->surface->lpVtbl->Lock(context->liquid[CARDLIQUID_WATER]->surface,
		    NULL, &ddsd, DDLOCK_WAIT, NULL);
	else if (kind == CARDLIQUID_LAVA)
		result = context->liquid[CARDLIQUID_LAVA]->surface->lpVtbl->Lock(context->liquid[CARDLIQUID_LAVA]->surface,
		    NULL, &ddsd, DDLOCK_WAIT, NULL);
	if (result == DD_OK) {
		out = ddsd.lpSurface;
		colors = palette->shade[MAX_SHADE];
		for (i = 0; i < LIQUIDTEX_SIZE * LIQUIDTEX_SIZE; i++)
			*out++ = colors[*pixels++];
		if (kind == CARDLIQUID_WATER)
			context->liquid[CARDLIQUID_WATER]->surface->lpVtbl->Unlock(context->liquid[CARDLIQUID_WATER]->surface,
			    NULL);
		else if (kind == CARDLIQUID_LAVA)
			context->liquid[CARDLIQUID_LAVA]->surface->lpVtbl->Unlock(context->liquid[CARDLIQUID_LAVA]->surface, NULL);
	}
}

int Card_DrawBSPWaterPoly(BSPPoly *poly, vec2_t *uv, unsigned kind, u32 alpha)
{
	int i;
	D3DTLVERTEX vertices[MAX_CARDPOLYVERTS];
	RenderContext *context = g_DDapi.context;
	D3DTLVERTEX tri[3];
	CardTexture *texture;

	if (poly->numverts > MAX_CARDPOLYVERTS || poly->numverts < 3)
		return 1;
	switch (kind) {
	case LIQUID_WATER:
		texture = context->liquid[CARDLIQUID_WATER];
		break;
	case LIQUID_LAVA:
		texture = context->liquid[CARDLIQUID_LAVA];
		break;
	default:
		return 1;
	}
	if (!texture)
		return 1;
	context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture);
	for (i = 0; i < poly->numverts; i++) {
		vertices[i].sx = poly->verts[i].xyz[0];
		vertices[i].sy = poly->verts[i].xyz[1];
		if (vertices[i].sx < 0.0f)
			vertices[i].sx = 0.0f;
		if (vertices[i].sx > g_CardClip[0])
			vertices[i].sx = g_CardClip[0];
		if (vertices[i].sy < 0.0f)
			vertices[i].sy = 0.0f;
		if (vertices[i].sy > g_CardClip[1])
			vertices[i].sy = g_CardClip[1];
		vertices[i].rhw = vertices[i].sz = 1.0f / poly->verts[i].xyz[2];
		vertices[i].tu = uv[i][0];
		vertices[i].tv = uv[i][1];
		vertices[i].color = RGBA_MAKE(192, 192, 128, alpha);
		vertices[i].specular = RGBA_MAKE(255, 255, 255, FOG_ALPHA(vertices[i].rhw));
	}
	s_numtris = Card_SetPolyTris(poly);
	for (i = 0; i < s_numtris; i++) {
		memcpy(&tri[0], &vertices[s_ptri[i].a], sizeof(D3DTLVERTEX));
		memcpy(&tri[1], &vertices[s_ptri[i].b], sizeof(D3DTLVERTEX));
		memcpy(&tri[2], &vertices[s_ptri[i].c], sizeof(D3DTLVERTEX));
		context->lpD3DDevice->lpVtbl->DrawPrimitive(context->lpD3DDevice, D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, tri, 3,
		    D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT);
	}
	return 1;
}

static int Card_TexturePass(Texture *texture, Pal16 *palette, int count, D3DTLVERTEX *vertices,
	vec2_t *uv, int level, LightMap *lightmap)
{
	D3DTLVERTEX tri[3];
	int i;
	RenderContext *context = g_DDapi.context;
	CardTexture *mip = CC_SetWorldCache_BSP(texture, palette, level);

	if (!mip)
		return 0;
	context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, mip->texture);
	for (i = 0; i < count; i++) {
		vertices[i].tu = uv[i][0];
		vertices[i].tv = uv[i][1];
	}
	RENDER_STATE(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
	RENDER_STATE(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
	for (i = 0; i < s_numtris; i++) {
		memcpy(&tri[0], &vertices[s_ptri[i].a], sizeof(D3DTLVERTEX));
		memcpy(&tri[1], &vertices[s_ptri[i].b], sizeof(D3DTLVERTEX));
		memcpy(&tri[2], &vertices[s_ptri[i].c], sizeof(D3DTLVERTEX));
		context->lpD3DDevice->lpVtbl->DrawPrimitive(context->lpD3DDevice, D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, tri, 3,
		    D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT);
	}
	return 1;
}

int Card_DrawTri(BSPPoly *poly, vec2_t *uv, vec2_t *light_uv,
	Texture *world, Pal16 *palette, int level, LightMap *lightmap)
{
	RenderContext *context = g_DDapi.context;
	CardTexture *texture;
	D3DTLVERTEX vertices[MAX_CARDPOLYVERTS];
	int i;
	D3DTLVERTEX tri[3];

	if (poly->numverts > MAX_CARDPOLYVERTS || poly->numverts < 3)
		return 1;
	texture = CC_SetLMapCache(lightmap);
	if (!texture)
		return 1;
	context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture);
	for (i = 0; i < poly->numverts; i++) {
		vertices[i].sx = poly->verts[i].xyz[0];
		vertices[i].sy = poly->verts[i].xyz[1];
		if (vertices[i].sx < 0.0f)
			vertices[i].sx = 0.0f;
		if (vertices[i].sx > g_CardClip[0])
			vertices[i].sx = g_CardClip[0];
		if (vertices[i].sy < 0.0f)
			vertices[i].sy = 0.0f;
		if (vertices[i].sy > g_CardClip[1])
			vertices[i].sy = g_CardClip[1];
		vertices[i].rhw = vertices[i].sz = 1.0f / poly->verts[i].xyz[2];
		vertices[i].tu = light_uv[i][0];
		vertices[i].tv = light_uv[i][1];
		vertices[i].color = RGBA_MAKE(255, 255, 255, 255);
		vertices[i].specular = RGBA_MAKE(255, 255, 255, FOG_ALPHA(vertices[i].rhw));
	}
	RENDER_STATE(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
	RENDER_STATE(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
	s_numtris = Card_SetPolyTris(poly);
	for (i = 0; i < s_numtris; i++) {
		memcpy(&tri[0], &vertices[s_ptri[i].a], sizeof(D3DTLVERTEX));
		memcpy(&tri[1], &vertices[s_ptri[i].b], sizeof(D3DTLVERTEX));
		memcpy(&tri[2], &vertices[s_ptri[i].c], sizeof(D3DTLVERTEX));
		context->lpD3DDevice->lpVtbl->DrawPrimitive(context->lpD3DDevice, D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, tri, 3,
		    D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT);
	}
	Card_TexturePass(world, palette, poly->numverts, vertices, uv, level, lightmap);
	g_CardSettings.alphaBlend = TRUE;
	g_CardSettings.zWrite = TRUE;
	return 1;
}

int Card_DrawVLitTri(BSPPoly *poly, vec2_t *uv, Texture *world,
	Pal16 *palette, int level, LightMap *lightmap)
{
	CardTexture *texture;
	u32 shade;
	int i;
	float depth;
	RenderContext *context = g_DDapi.context;
	D3DTLVERTEX vertices[MAX_CARDPOLYVERTS], tri[3];

	if (poly->numverts > MAX_CARDPOLYVERTS || poly->numverts < 3)
		return 1;
	texture = CC_SetWorldCache_BSP(world, palette, level);
	if (!texture)
		return 1;
	context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture);
	for (i = 0; i < poly->numverts; i++) {
		vertices[i].sx = poly->verts[i].xyz[0];
		vertices[i].sy = poly->verts[i].xyz[1];
		if (vertices[i].sx < 0.0f)
			vertices[i].sx = 0.0f;
		if (vertices[i].sx > g_CardClip[0])
			vertices[i].sx = g_CardClip[0];
		if (vertices[i].sy < 0.0f)
			vertices[i].sy = 0.0f;
		if (vertices[i].sy > g_CardClip[1])
			vertices[i].sy = g_CardClip[1];
		vertices[i].rhw = vertices[i].sz = 1.0f / poly->verts[i].xyz[2];
		vertices[i].tu = uv[i][0];
		vertices[i].tv = uv[i][1];
		shade = (int)poly->verts[i].light;
		vertices[i].color = RGBA_MAKE(shade, shade, shade, 255);
		vertices[i].specular = RGBA_MAKE(shade, shade, shade, FOG_ALPHA(vertices[i].rhw));
	}
	if (g_CardSettings.alphaBlend) {
		RENDER_STATE(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
		g_CardSettings.alphaBlend = FALSE;
	}
	if (!g_CardSettings.zWrite) {
		RENDER_STATE(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
		g_CardSettings.zWrite = TRUE;
	}
	s_numtris = Card_SetPolyTris(poly);
	for (i = 0; i < s_numtris; i++) {
		memcpy(&tri[0], &vertices[s_ptri[i].a], sizeof(D3DTLVERTEX));
		memcpy(&tri[1], &vertices[s_ptri[i].b], sizeof(D3DTLVERTEX));
		memcpy(&tri[2], &vertices[s_ptri[i].c], sizeof(D3DTLVERTEX));
		context->lpD3DDevice->lpVtbl->DrawPrimitive(context->lpD3DDevice, D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, tri, 3,
		    D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT);
	}
	return 1;
}

void Card_NewModelDraw(int perspective)
{
	RenderContext *context = g_DDapi.context;
	CardSettings *settings = &g_CardSettings;

	if (settings->alphaBlend) {
		RENDER_STATE(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
		settings->alphaBlend = FALSE;
	}
	if (settings->alphaTest) {
		RENDER_STATE(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
		settings->alphaTest = FALSE;
	}
	if (settings->alphaRef != 128) {
		RENDER_STATE(D3DRENDERSTATE_ALPHAREF, 128);
		settings->alphaRef = 128;
	}
	if (settings->alphaFunc != D3DCMP_GREATEREQUAL) {
		RENDER_STATE(D3DRENDERSTATE_ALPHAFUNC, D3DCMP_GREATEREQUAL);
		settings->alphaFunc = D3DCMP_GREATEREQUAL;
	}
	if (!settings->zWrite) {
		RENDER_STATE(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
		settings->zWrite = TRUE;
	}
	if (settings->zFunc != D3DCMP_GREATEREQUAL) {
		RENDER_STATE(D3DRENDERSTATE_ZFUNC, D3DCMP_GREATEREQUAL);
		settings->zFunc = D3DCMP_GREATEREQUAL;
	}
	if (settings->perspective != perspective) {
		RENDER_STATE(D3DRENDERSTATE_TEXTUREPERSPECTIVE, perspective);
		settings->perspective = perspective;
	}
	if (settings->colorKey) {
		RENDER_STATE(D3DRENDERSTATE_COLORKEYENABLE, FALSE);
		settings->colorKey = FALSE;
	}
	if (settings->magFilter != D3DFILTER_LINEAR) {
		RENDER_STATE(D3DRENDERSTATE_TEXTUREMAG, D3DFILTER_LINEAR);
		settings->magFilter = D3DFILTER_LINEAR;
	}
	if (settings->minFilter != D3DFILTER_LINEAR) {
		RENDER_STATE(D3DRENDERSTATE_TEXTUREMIN, D3DFILTER_LINEAR);
		settings->minFilter = D3DFILTER_LINEAR;
	}
	s_lastMTex = 0;
}

int Card_DrawModelTri(vec4_t *verts, vec2_t *uv, CardTexture *texture,
	u32 gray, int flags, int mode, float red, float green, float blue)
{
	int alpha, fog, test, fade, i, opacity;
	CardSettings *settings = &g_CardSettings;
	float light;
	RenderContext *context;
	D3DTLVERTEX tri[3];

	if (mode & TL_SHADOW) {
		mode &= ~TL_SHADOW;
		gray = 0;
	}

	if (texture->format == CARDTEX_CA) {
		switch (mode) {
		case TL_ALPHA:
			opacity = a_fadeValue;
			break;
		case TL_87:
			opacity = 224;
			break;
		case TL_75:
			opacity = 192;
			break;
		case TL_62:
			opacity = 160;
			break;
		case TL_50:
			opacity = 128;
			break;
		case TL_37:
			opacity = 96;
			break;
		case TL_25:
			opacity = 64;
			break;
		case TL_12:
			opacity = 32;
			break;
		case TL_INVISIBLE:
			opacity = 0;
			break;
		case 0:
		default:
			opacity = 255;
			break;
		}
		Card_SpriteAlphaDraw(verts, uv, texture, opacity);
		return 1;
	}
	context = g_DDapi.context;
	s_transAmt = 255;
	if (texture->texture != s_lastMTex) {
		context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture);
		s_lastMTex = texture->texture;
	}

	if (flags & POLYF_DOUBLESIDED) {
		if (g_CardSettings.cull != D3DCULL_NONE) {
			RENDER_STATE(D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
			g_CardSettings.cull = D3DCULL_NONE;
		}
	} else {
		if (g_CardSettings.cull != D3DCULL_CCW) {
			RENDER_STATE(D3DRENDERSTATE_CULLMODE, D3DCULL_CCW);
			g_CardSettings.cull = D3DCULL_CCW;
		}
	}

	test = (flags & POLYF_MASKED) != 0;
	if ((flags & POLYF_TL50) && !mode) {
		s_transAmt = 128;
		fade = 1;
	} else if (mode) {
		fade = 1;
		i = mode * sizeof(int);
		s_transAmt = *(int *)((u8 *)s_transVal + i);
	} else {
		fade = 0;
	}

	if (fade || test) {
		if (!g_CardSettings.alphaBlend) {
			RENDER_STATE(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
			g_CardSettings.alphaBlend = TRUE;
		}
		if (test) {
			if (settings->alphaRef != 1) {
				settings->alphaRef = 1;
				RENDER_STATE(D3DRENDERSTATE_ALPHAREF, settings->alphaRef);
			}
			if (!g_CardSettings.alphaTest) {
				RENDER_STATE(D3DRENDERSTATE_ALPHATESTENABLE, TRUE);
				g_CardSettings.alphaTest = TRUE;
			}
		} else {
			if (g_CardSettings.alphaTest) {
				RENDER_STATE(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
				g_CardSettings.alphaTest = FALSE;
			}
		}
	} else {
		if (g_CardSettings.alphaBlend) {
			RENDER_STATE(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
			g_CardSettings.alphaBlend = FALSE;
		}
		if (g_CardSettings.alphaTest) {
			RENDER_STATE(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
			g_CardSettings.alphaTest = FALSE;
		}
	}

	for (i = 0; i < 3; i++) {
		tri[i].sx = verts[i][0];
		tri[i].sy = verts[i][1];
		tri[i].rhw = tri[i].sz = 1.0 / (verts[i][2] / 16.0);
		tri[i].tu = uv[i][0];
		tri[i].tv = uv[i][1];
		fog = FOG_ALPHA(tri[i].rhw) << 24;
		alpha = s_transAmt << 24;
		if (g_OldLightStyle) {
			tri[i].color = alpha | (gray << 16) | (gray << 8) | gray;
			tri[i].specular = fog | (gray << 16) | (gray << 8) | gray;
		} else {
			light = verts[i][3];
			tri[i].color = alpha | ((int)(red * light) << 16) | ((int)(green * light) << 8) |
			    (int)(blue * light);
			tri[i].specular = fog | ((int)(red * light) << 16) | ((int)(green * light) << 8) |
			    (int)(blue * light);
		}
	}

	context->lpD3DDevice->lpVtbl->DrawPrimitive(context->lpD3DDevice, D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, tri, 3,
	    D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT);
	if (settings->alphaRef != 128) {
		settings->alphaRef = 128;
		RENDER_STATE(D3DRENDERSTATE_ALPHAREF, settings->alphaRef);
	}
	return 1;
}

void Card_ClearBuffers(int mode, int x, int y, int width, int height, u32 red, u32 green, u32 blue, float depth)
{
	RenderContext *context = g_DDapi.context;
	RECT area;
	LPDIRECT3DVIEWPORT3 viewport;
	u32 flags, color;
	int right, bottom;

	switch (mode) {
	case CARDCLEAR_ALL: flags = D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER; break;
	case CARDCLEAR_ZBUFFER: flags = D3DCLEAR_ZBUFFER; break;
	case CARDCLEAR_TARGET: flags = D3DCLEAR_TARGET; break;
	}
	bottom = y + height;
	right = x + width;
	if (g_CardResScale == 1.0f) {
		area.left = x;
		area.top = y;
		area.right = right;
		area.bottom = bottom;
	} else {
		area.left = SCALED(x);
		area.top = SCALED(y);
		area.right = SCALED(right);
		area.bottom = SCALED(bottom);
	}
	color = RGBA_MAKE(red, green, blue, 255);
	viewport = context->lpD3DViewport;
	viewport->lpVtbl->Clear2(viewport, 1, (LPD3DRECT)&area, flags,
	    color, depth, 0);
}

void Card_InitScene(void)
{
	RenderContext *context = g_DDapi.context;

	if (Card_GetTimerState()) {
		Card_SetTimerThread(CARDTIMER_OFF);
		g_bTimerCanRestart = 1;
		g_bTimerTryRestart = 1;
	} else {
		g_bTimerCanRestart = 0;
		g_bTimerTryRestart = 0;
	}
	Card_StateDefaults();
	if (!g_CardSceneActive) {
		context->lpD3DDevice->lpVtbl->BeginScene(context->lpD3DDevice);
		if (g_CardOrderFlag < 0)
			Card_UpdateRects();
		Card_PurgeCardRects();
	}
	g_CardSceneActive = 1;
}

HRESULT Card_EndScene(void)
{
	RenderContext *context = g_DDapi.context;

	return context->lpD3DDevice->lpVtbl->EndScene(context->lpD3DDevice);
}

void Card_RenderScene(void)
{
	RECT source, destination;
	HRESULT status;
	POINT origin;

	if (!gScreenType) {
		if (!g_DDapi.lpFrontBuffer)
			return;
		D3D_MouseProc();
		GetClientRect(gHWnd, &destination);
		origin.x = origin.y = 0;
		ClientToScreen(gHWnd, &origin);
		source.left = source.top = 0;
		source.right = destination.right;
		source.bottom = destination.bottom;
		destination.left += origin.x;
		destination.right += origin.x;
		destination.top += origin.y;
		destination.bottom += origin.y;
		status = g_DDapi.lpFrontBuffer->lpVtbl->Blt(g_DDapi.lpFrontBuffer, &destination, g_DDapi.lpBackBuffer,
		    &source, DDBLT_WAIT, NULL);
		if (status == DDERR_SURFACELOST) {
			g_DDapi.lpFrontBuffer->lpVtbl->Restore(g_DDapi.lpFrontBuffer);
			g_DDapi.lpBackBuffer->lpVtbl->Restore(g_DDapi.lpBackBuffer);
			g_DDapi.lpZBuffer->lpVtbl->Restore(g_DDapi.lpZBuffer);
		}
		D3D_EraseMouse();
		g_bPCModelDrawing = 0;
	} else {
		if (g_CardFreezeFix) {
			if (g_CardFreezeFix == 1) {
				source.left = SMALLVIEW_X;
				source.top = SMALLVIEW_Y;
				source.right = SMALLVIEW_RIGHT;
				source.bottom = SMALLVIEW_BOTTOM;
				destination.left = SCALED(source.left);
				destination.top = SCALED(source.top);
				destination.right = SCALED(source.right);
				destination.bottom = SCALED(source.bottom);
			} else if (g_CardFreezeFix == 2) {
				source.left = SMALLVIEW_X;
				source.top = SMALLVIEW_Y;
				source.right = SMALLVIEW_RIGHT;
				source.bottom = SMALLVIEW_BOTTOM;
				destination.left = SCALED(source.left);
				destination.top = SCALED(source.top);
				destination.right = SCALED(source.right);
				destination.bottom = SCALED(source.bottom);
			} else {
				goto flip;
			}
			if (g_CardFreezeCount) {
				s_DDCanvas->lpVtbl->Blt(s_DDCanvas, &source, g_DDapi.lpBackBuffer, &destination, DDBLT_WAIT, NULL);
				g_CardFreezeCount--;
			} else {
				g_DDapi.lpBackBuffer->lpVtbl->Blt(g_DDapi.lpBackBuffer, &destination, s_DDCanvas,
				    &source, DDBLT_WAIT, NULL);
			}
		}
flip:
		D3D_MouseProc();
		status = g_DDapi.lpFrontBuffer->lpVtbl->Flip(g_DDapi.lpFrontBuffer, NULL, DDFLIP_WAIT | DDFLIP_NOVSYNC);
		if (status == DDERR_SURFACELOST) {
			g_DDapi.lpFrontBuffer->lpVtbl->Restore(g_DDapi.lpFrontBuffer);
			g_DDapi.lpBackBuffer->lpVtbl->Restore(g_DDapi.lpBackBuffer);
			g_DDapi.lpZBuffer->lpVtbl->Restore(g_DDapi.lpZBuffer);
			return;
		}
		if (status != DD_OK)
			return;
		g_DDapi.CurrBackBuffer = 1 - g_DDapi.CurrBackBuffer;
		D3D_EraseMouse();
		g_bPCModelDrawing = 0;
	}
}

void Card_LoadD3DMipMap(Texture *texture, Pal16 *palette, int level)
{
	if (texture->mipmap[level])
		CC_CopyMipMap(texture, palette, level);
}

void Card_CreateD3DMipMap(Texture *texture, int level)
{
	texture->mipmap[level] = malloc(sizeof(CardTexture));
	memset(texture->mipmap[level], 0, sizeof(CardTexture));
	CC_CreateD3DMipMap(texture, level);
}

void Card_FreeD3DMipMap(Texture *texture)
{
	int i;

	for (i = 0; i < MIPLEVELS; i++) {
		RELEASE(texture->mipmap[i]->surface);
		RELEASE(texture->mipmap[i]->texture);
		RELEASE(texture->mipmap[i]->material);
		free(texture->mipmap[i]);
		texture->mipmap[i] = 0;
	}
}

int Card_Initialize(void)
{
	RenderContext *context;
	WorldSlot *slot;
	int i, j;

	LogFile("Card_Initialize(): Begin");
	context = g_DDapi.context;
	g_CardSettings.fogColor = 0;
	CC_CreateMipStagingSurfaces();
	CC_CreateLMapCache();
	context->liquid[CARDLIQUID_WATER] = CC_CreateLiquidVTex();
	context->liquid[CARDLIQUID_LAVA] = CC_CreateLiquidVTex();
	for (i = 0; i < MAX_WCACHE; i++) {
		slot = &context->worldCache[i];
		for (j = 0; j < MIPLEVELS; j++)
			slot->mip[j] = CC_CreateWorldTex(WORLDTEX_SIZE >> j, WORLDTEX_SIZE >> j);
		slot->terrain = NULL;
		slot->bsp = NULL;
	}
	context->wall[WALL_FORWAL] = CC_CreateWorldTex(64, 256);
	context->wall[WALL_FORWAL + 1] = CC_CreateWorldTex(64, 256);
	context->wall[WALL_FORWAL + 2] = CC_CreateWorldTex(64, 256);
	context->wall[WALL_FORWAL + 3] = CC_CreateWorldTex(64, 256);
	context->wall[WALL_FORCAN] = CC_CreateWorldTex(128, 128);
	context->wall[WALL_CASWAL] = CC_CreateWorldTex(64, 256);
	context->wall[WALL_CASCAN] = CC_CreateWorldTex(128, 128);
	context->worldIndex = 0;
	return Card_InitTimerThread();
}

void Card_SetAlphaType(int mode)
{
	RenderContext *context = g_DDapi.context;

	if (mode == ALPHATYPE_BLEND) {
		RENDER_STATE(D3DRENDERSTATE_SHADEMODE, D3DSHADE_GOURAUD);
		RENDER_STATE(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
		RENDER_STATE(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
	} else if (mode == ALPHATYPE_MODULATE) {
		RENDER_STATE(D3DRENDERSTATE_SHADEMODE, D3DSHADE_GOURAUD);
		RENDER_STATE(D3DRENDERSTATE_SRCBLEND, D3DBLEND_ZERO);
		RENDER_STATE(D3DRENDERSTATE_DESTBLEND, D3DBLEND_SRCCOLOR);
	}
}

void Card_SetFogColor(int color)
{
	RenderContext *context = g_DDapi.context;
	int red, green, blue;

	red = RGBA_GETRED(color);
	green = RGBA_GETGREEN(color);
	blue = RGBA_GETBLUE(color);
	g_CardSettings.fogColor = RGB_MAKE(red, green, blue);
	g_CardFogBase = 255 - (gSkyColorPerc & 255);
	RENDER_STATE(D3DRENDERSTATE_FOGCOLOR, g_CardSettings.fogColor);
}

void Card_EnableFog(int enable)
{
	RenderContext *context;

	if (g_CardFlag) {
		context = g_DDapi.context;
		if (enable != g_CardSettings.fog) {
			RENDER_STATE(D3DRENDERSTATE_FOGENABLE, g_CardSettings.fog);
			g_CardSettings.fog = enable;
		}
	}
}

void Card_StateDefaults(void)
{
	RenderContext *context = g_DDapi.context;
	CardSettings *settings = &g_CardSettings;

	settings->alphaTest = FALSE;
	settings->alphaFunc = D3DCMP_GREATEREQUAL;
	settings->alphaRef = 128;
	settings->zWrite = TRUE;
	settings->zFunc = D3DCMP_ALWAYS;
	settings->alphaBlend = FALSE;
	settings->perspective = TRUE;
	settings->colorKey = FALSE;
	settings->magFilter = D3DFILTER_LINEAR;
	settings->minFilter = D3DFILTER_LINEAR;
	settings->cull = D3DCULL_CCW;
	settings->fog = TRUE;
	settings->fogMode = D3DFOG_LINEAR;
	settings->fogStart = 1.0f;
	settings->fogEnd = 1.0f;
	RENDER_STATE(D3DRENDERSTATE_FOGENABLE, settings->fog);
	RENDER_STATE(D3DRENDERSTATE_FOGCOLOR, settings->fogColor);
	context->lpD3DDevice->lpVtbl->SetLightState(context->lpD3DDevice, D3DLIGHTSTATE_FOGMODE, settings->fogMode);
	context->lpD3DDevice->lpVtbl->SetLightState(context->lpD3DDevice, D3DLIGHTSTATE_FOGSTART, (u32)settings->fogStart);
	context->lpD3DDevice->lpVtbl->SetLightState(context->lpD3DDevice, D3DLIGHTSTATE_FOGEND, (u32)settings->fogEnd);
	RENDER_STATE(D3DRENDERSTATE_CULLMODE, settings->cull);
	RENDER_STATE(D3DRENDERSTATE_ZWRITEENABLE, settings->zWrite);
	RENDER_STATE(D3DRENDERSTATE_ZFUNC, settings->zFunc);
	RENDER_STATE(D3DRENDERSTATE_TEXTUREPERSPECTIVE, settings->perspective);
	RENDER_STATE(D3DRENDERSTATE_TEXTUREMAG, settings->magFilter);
	RENDER_STATE(D3DRENDERSTATE_TEXTUREMIN, settings->minFilter);
	RENDER_STATE(D3DRENDERSTATE_ALPHABLENDENABLE, settings->alphaBlend);
	RENDER_STATE(D3DRENDERSTATE_COLORKEYENABLE, settings->colorKey);
	RENDER_STATE(D3DRENDERSTATE_SRCBLEND, D3DBLEND_ZERO);
	RENDER_STATE(D3DRENDERSTATE_DESTBLEND, D3DBLEND_SRCCOLOR);
	RENDER_STATE(D3DRENDERSTATE_TEXTUREMAPBLEND, D3DTBLEND_MODULATE);
	RENDER_STATE(D3DRENDERSTATE_FILLMODE, D3DFILL_SOLID);
	RENDER_STATE(D3DRENDERSTATE_DITHERENABLE, FALSE);
	RENDER_STATE(D3DRENDERSTATE_SPECULARENABLE, FALSE);
	RENDER_STATE(D3DRENDERSTATE_ANTIALIAS, FALSE);
	RENDER_STATE(D3DRENDERSTATE_WRAPU, FALSE);
	RENDER_STATE(D3DRENDERSTATE_WRAPV, FALSE);
	RENDER_STATE(D3DRENDERSTATE_ALPHATESTENABLE, settings->alphaTest);
	RENDER_STATE(D3DRENDERSTATE_ALPHAREF, settings->alphaRef);
	RENDER_STATE(D3DRENDERSTATE_ALPHAFUNC, settings->alphaFunc);
	context->lpD3DDevice->lpVtbl->SetTextureStageState(context->lpD3DDevice, 0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
	context->lpD3DDevice->lpVtbl->SetTextureStageState(context->lpD3DDevice, 0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
}

void Card_LoadBSPLightMaps(BSPFile *bsp)
{
}

void Card_FreeBSPLightMaps(BSPFile *bsp)
{
}

void Card_LoadPartTextures(Model *model, Part *part)
{
	int i, size[2];
	Bitmap *bitmap;

	part->cardTextures = D6calloc(part->nTextures, sizeof(CardTexture *));
	for (i = 0; i < part->nTextures; i++) {
		bitmap = part->textures[i];
		if (bitmap->size.width && bitmap->size.height) {
			CC_GetVidSize(bitmap->size.width, bitmap->size.height, size, model->textureScale);
			part->cardTextures[i] = D6calloc(1, sizeof(CardTexture));
			CC_CreatePartTexture(part->textures[i], size, part->cardTextures[i]);
		}
	}
}

void Card_UpdatePartTextures(Model *model, Part *part)
{
	int i;

	if (part->cardTextures) {
		for (i = 0; i < part->nTextures; i++) {
			if (part->cardTextures[i])
				CC_UpdatePartTexture(part->textures[i], part->cardTextures[i]);
		}
	}
}

void Card_FreePartTextures(Part *part)
{
	int i;

	if (part->cardTextures) {
		for (i = 0; i < part->nTextures; i++) {
			if (part->cardTextures[i]) {
				RELEASE(part->cardTextures[i]->surface);
				RELEASE(part->cardTextures[i]->texture);
				RELEASE(part->cardTextures[i]->material);
				free(part->cardTextures[i]);
				part->cardTextures[i] = 0;
			}
		}
		free(part->cardTextures);
		part->cardTextures = 0;
	}
}

void Card_FreePartTexture(CardTexture *item)
{
	if (item) {
		RELEASE(item->surface);
		RELEASE(item->texture);
		RELEASE(item->material);
		free(item);
	}
}

void Card_FreeCardTexItems(CardTexture *item)
{
	if (item) {
		RELEASE(item->surface);
		RELEASE(item->texture);
		RELEASE(item->material);
	}
}

int Card_FlushLCache(void)
{
	return CC_ClearLMapCache();
}

u16 *Card_FetchZBufAdr(int x, int y)
{
	DDSURFACEDESC2 ddsd;
	u16 *depth;

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	if (g_DDapi.lpZBuffer->lpVtbl->Lock(g_DDapi.lpZBuffer, NULL, &ddsd, DDLOCK_WAIT, NULL) != DD_OK)
		return 0;
	depth = (u16 *)((u8 *)ddsd.lpSurface + y * ddsd.lPitch) + x;
	g_DDapi.lpZBuffer->lpVtbl->Unlock(g_DDapi.lpZBuffer, NULL);
	return depth;
}

void Card_SetZBufferUpdate(int enable)
{
	RenderContext *context = g_DDapi.context;
	CardSettings *settings = &g_CardSettings;

	if (settings->zWrite && !enable)
		settings->zWrite = FALSE;
	else if (!settings->zWrite && enable)
		settings->zWrite = TRUE;
	RENDER_STATE(D3DRENDERSTATE_ZWRITEENABLE, settings->zWrite);
}

void Card_InitWaterDraw(void)
{
	RenderContext *context = g_DDapi.context;
	CardSettings *settings = &g_CardSettings;

	if (settings->cull != D3DCULL_CCW) {
		settings->cull = D3DCULL_CCW;
		RENDER_STATE(D3DRENDERSTATE_CULLMODE, settings->cull);
	}
	if (settings->zWrite) {
		settings->zWrite = FALSE;
		RENDER_STATE(D3DRENDERSTATE_ZWRITEENABLE, settings->zWrite);
	}
	if (settings->zFunc != D3DCMP_GREATEREQUAL) {
		settings->zFunc = D3DCMP_GREATEREQUAL;
		RENDER_STATE(D3DRENDERSTATE_ZFUNC, settings->zFunc);
	}
	if (!settings->perspective) {
		settings->perspective = TRUE;
		RENDER_STATE(D3DRENDERSTATE_TEXTUREPERSPECTIVE, settings->perspective);
	}
	if (settings->magFilter != D3DFILTER_LINEAR) {
		settings->magFilter = D3DFILTER_LINEAR;
		RENDER_STATE(D3DRENDERSTATE_TEXTUREMAG, settings->magFilter);
	}
	if (settings->minFilter != D3DFILTER_LINEAR) {
		settings->minFilter = D3DFILTER_LINEAR;
		RENDER_STATE(D3DRENDERSTATE_TEXTUREMAG, settings->minFilter);
	}
	if (settings->colorKey) {
		settings->colorKey = FALSE;
		RENDER_STATE(D3DRENDERSTATE_COLORKEYENABLE, settings->colorKey);
	}
	if (!settings->alphaBlend) {
		settings->alphaBlend = TRUE;
		RENDER_STATE(D3DRENDERSTATE_ALPHABLENDENABLE, settings->alphaBlend);
	}
	if (settings->alphaTest) {
		settings->alphaTest = FALSE;
		RENDER_STATE(D3DRENDERSTATE_ALPHATESTENABLE, settings->alphaTest);
	}
	RENDER_STATE(D3DRENDERSTATE_SHADEMODE, D3DSHADE_GOURAUD);
	RENDER_STATE(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
	RENDER_STATE(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
}

void Card_InitAlphaTex(Alpha *map)
{
	int size[2], count, i;
	CardTexture *texture;
	DDSURFACEDESC2 ddsd;
	u16 *pixel;

	CC_GetVidSize(map->width, map->height, size, 0.5f);
	map->texture = D6calloc(1, sizeof(CardTexture));
	if (!CC_InitAlphaTex(map, size)) {
		free(map->texture);
		map->texture = 0;
		return;
	}
	texture = map->texture;
	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	if (texture->surface->lpVtbl->Lock(texture->surface, NULL, &ddsd, DDLOCK_WAIT, NULL) == DD_OK) {
		count = size[0] * size[1];
		pixel = ddsd.lpSurface;
		for (i = 0; i < count; i++) {
			*pixel++ = 0;
		}
		CC_ScaleCopyTexture2Alpha444(ddsd.lpSurface, size, map);
		texture->surface->lpVtbl->Unlock(texture->surface, NULL);
	}
}

void Card_FreeAlphaTex(Alpha *map)
{
	if (map->texture) {
		RELEASE(map->texture->surface);
		RELEASE(map->texture->texture);
		RELEASE(map->texture->material);
		free(map->texture);
		map->texture = 0;
	}
}

static void Card_NewAlphaDraw(void)
{
	RenderContext *context = g_DDapi.context;
	CardSettings *settings = &g_CardSettings;

	if (settings->cull != D3DCULL_NONE) {
		RENDER_STATE(D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
		settings->cull = D3DCULL_NONE;
	}
	if (!settings->alphaBlend) {
		RENDER_STATE(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
		settings->alphaBlend = TRUE;
	}
	if (settings->alphaTest) {
		RENDER_STATE(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
		settings->alphaTest = FALSE;
	}
	if (settings->zWrite) {
		RENDER_STATE(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
		settings->zWrite = FALSE;
	}
	if (settings->zFunc != D3DCMP_GREATEREQUAL) {
		RENDER_STATE(D3DRENDERSTATE_ZFUNC, D3DCMP_GREATEREQUAL);
		settings->zFunc = D3DCMP_GREATEREQUAL;
	}
	if (!settings->perspective) {
		RENDER_STATE(D3DRENDERSTATE_TEXTUREPERSPECTIVE, TRUE);
		settings->perspective = TRUE;
	}
	if (settings->colorKey) {
		RENDER_STATE(D3DRENDERSTATE_COLORKEYENABLE, FALSE);
		settings->colorKey = FALSE;
	}
	if (settings->magFilter != D3DFILTER_LINEAR) {
		RENDER_STATE(D3DRENDERSTATE_TEXTUREMAG, D3DFILTER_LINEAR);
		settings->magFilter = D3DFILTER_LINEAR;
	}
	if (settings->minFilter != D3DFILTER_LINEAR) {
		RENDER_STATE(D3DRENDERSTATE_TEXTUREMIN, D3DFILTER_LINEAR);
		settings->minFilter = D3DFILTER_LINEAR;
	}
	s_lastMTex = 0;
}

void Card_DrawAlphaTex(Alpha *bitmap, Camera *unused, int left, int top, int right, int bottom, float z)
{
	int tex_height, width, tex_width, height, i;
	D3DTLVERTEX tri[3];
	RenderContext *context;
	vec3_t corners[4];
	vec2_t uv[4];
	CardTexture *texture;

	if (left >= g_CardClipRect.right || right < g_CardClipRect.left ||
	    top >= g_CardClipRect.bottom || bottom < g_CardClipRect.top || !bitmap->texture)
		return;

	if (z < 16)
		z = 16;
	z /= 16.0;

	uv[0][0] = 0;
	uv[0][1] = 0;
	corners[0][0] = left;
	corners[0][1] = top;
	corners[0][2] = z;
	uv[1][0] = 0;
	uv[1][1] = bitmap->height - 1.0f;
	corners[1][0] = left;
	corners[1][1] = bottom;
	corners[1][2] = z;
	uv[2][0] = bitmap->width - 1.0f;
	uv[2][1] = bitmap->height - 1.0f;
	corners[2][0] = right;
	corners[2][1] = bottom;
	corners[2][2] = z;
	uv[3][0] = bitmap->width - 1.0f;
	uv[3][1] = 0;
	corners[3][0] = right;
	corners[3][1] = top;
	corners[3][2] = z;

	tex_height = bitmap->height;
	height = bottom - top;
	if (!height)
		return;
	tex_width = bitmap->width;
	width = right - left;
	if (!width)
		return;

	if (top < g_CardClipRect.top) {
		uv[0][1] = (g_CardClipRect.top - top) * tex_height / height;
		uv[3][1] = uv[0][1];
		corners[0][1] = g_CardClipRect.top;
		corners[3][1] = corners[0][1];
	}
	if (left < g_CardClipRect.left) {
		uv[0][0] = (g_CardClipRect.left - left) * tex_width / width;
		uv[1][0] = uv[0][0];
		corners[0][0] = g_CardClipRect.left;
		corners[1][0] = corners[0][0];
	}
	if (bottom > g_CardClipRect.bottom) {
		uv[1][1] -= (bottom - g_CardClipRect.bottom) * tex_height / height;
		uv[2][1] = uv[1][1];
		corners[1][1] = g_CardClipRect.bottom - 1;
		corners[2][1] = corners[1][1];
	}
	if (right > g_CardClipRect.right) {
		uv[2][0] -= (right - g_CardClipRect.right) * tex_width / width;
		uv[3][0] = uv[2][0];
		corners[2][0] = g_CardClipRect.right - 1;
		corners[3][0] = corners[2][0];
	}
	if (corners[0][0] >= corners[3][0] || corners[0][1] >= corners[1][1])
		return;

	context = g_DDapi.context;
	Card_NewAlphaDraw();
	texture = bitmap->texture;
	context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture);

	for (i = 0; i < 3; i++) {
		tri[i].sx = corners[i][0];
		tri[i].sy = corners[i][1];
		if (tri[i].sx < 0.0f)
			tri[i].sx = 0.0f;
		if (tri[i].sx > g_CardClip[0])
			tri[i].sx = g_CardClip[0];
		if (tri[i].sy < 0.0f)
			tri[i].sy = 0.0f;
		if (tri[i].sy > g_CardClip[1])
			tri[i].sy = g_CardClip[1];
		tri[i].rhw = tri[i].sz = 1.0f / corners[i][2];
		tri[i].tu = texture->uScale * uv[i][0] / texture->width;
		tri[i].tv = texture->vScale * uv[i][1] / texture->height;
		tri[i].color = RGBA_MAKE(255, 255, 255, 255);
		tri[i].specular = RGBA_MAKE(255, 255, 255, FOG_ALPHA(tri[i].rhw));
	}
	context->lpD3DDevice->lpVtbl->DrawPrimitive(context->lpD3DDevice, D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, tri, 3,
	    D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT);

	memcpy(&tri[1], &tri[2], sizeof(D3DTLVERTEX));
	tri[2].sx = corners[3][0];
	tri[2].sy = corners[3][1];
	tri[2].rhw = tri[2].sz = 1.0f / corners[3][2];
	tri[2].tu = texture->uScale * uv[3][0] / texture->width;
	tri[2].tv = texture->vScale * uv[3][1] / texture->height;
	tri[2].color = RGBA_MAKE(255, 255, 255, 255);
	tri[2].specular = RGBA_MAKE(255, 255, 255, FOG_ALPHA(tri[2].rhw));
	context->lpD3DDevice->lpVtbl->DrawPrimitive(context->lpD3DDevice, D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, tri, 3,
	    D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT);
}

void Card_SpriteAlphaDraw(vec4_t *verts, vec2_t *uv, CardTexture *texture, u32 alpha)
{
	RenderContext *context = g_DDapi.context;
	CardSettings *settings = &g_CardSettings;
	D3DTLVERTEX tri[3];
	int i;

	alpha <<= 24;
	alpha |= RGB_MAKE(255, 255, 255);
	Card_NewModelDraw(1);
	Card_NewAlphaDraw();
	settings->alphaTest = TRUE;
	RENDER_STATE(D3DRENDERSTATE_ALPHATESTENABLE, settings->alphaTest);
	settings->alphaRef = 1;
	RENDER_STATE(D3DRENDERSTATE_ALPHAREF, settings->alphaRef);
	context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture);
	for (i = 0; i < 3; i++) {
		tri[i].sx = verts[i][0];
		tri[i].sy = verts[i][1];
		tri[i].rhw = tri[i].sz = 1.0 / (verts[i][2] / 16.0);
		tri[i].tu = uv[i][0];
		tri[i].tv = uv[i][1];
		tri[i].color = alpha;
		tri[i].specular = RGBA_MAKE(255, 255, 255, FOG_ALPHA(tri[i].rhw));
	}
	context->lpD3DDevice->lpVtbl->DrawPrimitive(context->lpD3DDevice, D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, tri, 3,
	    D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT);
	settings->alphaTest = FALSE;
	RENDER_STATE(D3DRENDERSTATE_ALPHATESTENABLE, settings->alphaTest);
	settings->alphaRef = 128;
	RENDER_STATE(D3DRENDERSTATE_ALPHAREF, settings->alphaRef);
}

void Card_UnderwaterDraw(Camera *camera)
{
	D3DTLVERTEX quad[4];
	RenderContext *context;
	CardSettings *settings = &g_CardSettings;
	int i;

	if (gPCStatusFlag != 1 || g_CardFreezeFix || g_CardNoUnderwater)
		return;
	context = g_DDapi.context;
	Card_NewAlphaDraw();
	if (settings->zFunc != D3DCMP_ALWAYS) {
		RENDER_STATE(D3DRENDERSTATE_ZFUNC, D3DCMP_ALWAYS);
		settings->zFunc = D3DCMP_ALWAYS;
	}
	context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, NULL);
	for (i = 0; i < 4; i++) {
		quad[i].color = RGBA_MAKE(0, 100, 255, 12);
		quad[i].specular = RGBA_MAKE(0, 100, 255, 255);
		quad[0].sz = 0.5f;
		quad[i].rhw = 0.5f;
		quad[i].tu = 0.0f;
		quad[i].tv = 0.0f;
	}
	if (g_CardResScale == 1.0f) {
		quad[0].sx = WORLDVIEW_X;
		quad[0].sy = WORLDVIEW_Y;
		quad[1].sx = WORLDVIEW_RIGHT;
		quad[1].sy = WORLDVIEW_Y;
		quad[2].sx = WORLDVIEW_RIGHT;
		quad[2].sy = WORLDVIEW_BOTTOM;
		quad[3].sx = WORLDVIEW_X;
		quad[3].sy = WORLDVIEW_BOTTOM;
	} else {
		quad[0].sx = SCALED(WORLDVIEW_X);
		quad[0].sy = SCALED(WORLDVIEW_Y);
		quad[1].sx = SCALED(WORLDVIEW_RIGHT);
		quad[1].sy = SCALED(WORLDVIEW_Y);
		quad[2].sx = SCALED(WORLDVIEW_RIGHT);
		quad[2].sy = SCALED(WORLDVIEW_BOTTOM);
		quad[3].sx = SCALED(WORLDVIEW_X);
		quad[3].sy = SCALED(WORLDVIEW_BOTTOM);
	}
	context->lpD3DDevice->lpVtbl->DrawPrimitive(context->lpD3DDevice, D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, quad, 3,
	    D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT);
	memcpy(&quad[1], &quad[0], sizeof(D3DTLVERTEX));
	context->lpD3DDevice->lpVtbl->DrawPrimitive(context->lpD3DDevice, D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, quad + 1, 3,
	    D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT);
}

static void Card_UnderwaterDrawSmall(Camera *camera)
{
	D3DTLVERTEX quad[4];
	RenderContext *context;
	CardSettings *settings = &g_CardSettings;
	int i;

	if (gPCStatusFlag != 1 || g_CardFreezeFix || g_CardNoUnderwater)
		return;
	context = g_DDapi.context;
	Card_NewAlphaDraw();
	if (settings->zFunc != D3DCMP_ALWAYS) {
		RENDER_STATE(D3DRENDERSTATE_ZFUNC, D3DCMP_ALWAYS);
		settings->zFunc = D3DCMP_ALWAYS;
	}
	context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, NULL);
	for (i = 0; i < 4; i++) {
		quad[i].color = RGBA_MAKE(0, 100, 255, 12);
		quad[i].specular = RGBA_MAKE(0, 100, 255, 255);
		quad[0].sz = 0.5f;
		quad[i].rhw = 0.5f;
		quad[i].tu = 0.0f;
		quad[i].tv = 0.0f;
	}
	if (g_CardResScale == 1.0f) {
		quad[0].sx = SMALLVIEW_X;
		quad[0].sy = SMALLVIEW_Y;
		quad[1].sx = SMALLVIEW_RIGHT;
		quad[1].sy = SMALLVIEW_Y;
		quad[2].sx = SMALLVIEW_RIGHT;
		quad[2].sy = SMALLVIEW_BOTTOM;
		quad[3].sx = SMALLVIEW_X;
		quad[3].sy = SMALLVIEW_BOTTOM;
	} else {
		quad[0].sx = SCALED(SMALLVIEW_X);
		quad[0].sy = SCALED(SMALLVIEW_Y);
		quad[1].sx = SCALED(SMALLVIEW_RIGHT);
		quad[1].sy = SCALED(SMALLVIEW_Y);
		quad[2].sx = SCALED(SMALLVIEW_RIGHT);
		quad[2].sy = SCALED(SMALLVIEW_BOTTOM);
		quad[3].sx = SCALED(SMALLVIEW_X);
		quad[3].sy = SCALED(SMALLVIEW_BOTTOM);
	}
	context->lpD3DDevice->lpVtbl->DrawPrimitive(context->lpD3DDevice, D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, quad, 3,
	    D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT);
	memcpy(&quad[1], &quad[0], sizeof(D3DTLVERTEX));
	context->lpD3DDevice->lpVtbl->DrawPrimitive(context->lpD3DDevice, D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, quad + 1, 3,
	    D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT);
}

static void Card_BlitRect(CardRect *area)
{
	RECT src, dest;

	src.left = area->x;
	src.top = area->y;
	src.right = area->x + area->width;
	src.bottom = area->y + area->height;
	if (g_CardResScale != 1.0f) {
		dest.left = SCALED(area->x);
		dest.top = SCALED(area->y);
		dest.right = SCALED(src.right);
		dest.bottom = SCALED(src.bottom);
	} else {
		dest.left = src.left;
		dest.top = src.top;
		dest.right = src.right;
		dest.bottom = src.bottom;
	}
	g_DDapi.lpBackBuffer->lpVtbl->Blt(g_DDapi.lpBackBuffer, &dest, s_DDCanvas, &src, DDBLT_WAIT, NULL);
}

static HRESULT Card_BlitOverlay(CardRect *area)
{
	RECT dest, src;

	src.left = area->x;
	src.top = area->y;
	src.right = area->x + area->width;
	src.bottom = area->y + area->height;
	if (g_CardResScale != 1.0f) {
		dest.left = SCALED(area->x);
		dest.top = SCALED(area->y);
		dest.right = SCALED(src.right);
		dest.bottom = SCALED(src.bottom);
	} else {
		dest.left = src.left;
		dest.top = src.top;
		dest.right = src.right;
		dest.bottom = src.bottom;
	}
	return g_DDapi.lpBackBuffer->lpVtbl->Blt(g_DDapi.lpBackBuffer, &dest, s_DDCanvas, &src,
	    DDBLT_WAIT | DDBLT_KEYSRC, NULL);
}

void Card_BlitSnapshot(Snapshot *snapshot)
{
	float bottom;
	RECT src, dest;
	int top;

	if (snapshot && snapshot->surface && !g_bPCModelDrawing) {
		src.left = 0;
		src.top = 0;
		src.right = SCALED(snapshot->image.size.width);
		src.bottom = SCALED(snapshot->image.size.height);
		top = (int)floor(18.0 * g_CardResScale + 0.5);
		bottom = (float)top + src.bottom;
		dest.left = 0;
		dest.top = top;
		dest.right = src.right;
		dest.bottom = bottom;
		g_DDapi.lpBackBuffer->lpVtbl->Blt(g_DDapi.lpBackBuffer, &dest, snapshot->surface, &src,
		    DDBLT_WAIT | DDBLT_KEYSRC, NULL);
	}
}

void Card_UpdateRects(void)
{
	CardRect *r;

	Card_ConvertPanels();
	if (g_CRList) {
		for (r = g_CRList; r; r = r->next) {
			if (!r->overlay && r->remaining > 0) {
				Card_BlitRect(r);
				r->remaining--;
			}
		}
	}
}

void Card_UpdateOverlays(void)
{
	CardRect *r;

	if (g_CRList) {
		for (r = g_CRList; r; r = r->next) {
			if (r->overlay == 1 && r->remaining > 0) {
				Card_BlitOverlay(r);
				r->remaining--;
			}
		}
	}
}

CardRect *Card_NewCardRect(void)
{
	int i;
	CardRect *r, *scan;

	for (i = 0; i < MAX_CARDRECTS; i++) {
		if (g_CardRects[i].remaining > 0)
			continue;
		r = &g_CardRects[i];
		r->remaining = 0;
		if (!g_CRList) {
			r->next = r->prev = 0;
			g_CRListEND = g_CRList = r;
			return r;
		} else {
			for (scan = g_CRList; scan; scan = scan->next) {
				if (scan == r)
					return r;
			}
			r->next = 0;
			r->prev = g_CRListEND;
			g_CRListEND->next = r;
			g_CRListEND = r;
		}
		return r;
	}
	return 0;
}

void Card_PurgeCardRects(void)
{
	CardRect *r;

	for (r = g_CRList; r; r = r->next) {
		if (r->remaining <= 0) {
			if (r->prev)
				r->prev->next = r->next;
			else
				g_CRList = r->next;
			if (r->next)
				r->next->prev = r->prev;
			else
				g_CRListEND = r->prev;
		}
	}
}

static RECT rBigPanels[NUM_BIGPANELS];
static RECT rSmallPanels[NUM_SMALLPANELS];

static void Card_InitPanels(void)
{
	rBigPanels[0].left = 0;
	rBigPanels[0].top = 0;
	rBigPanels[0].right = WORLDVIEW_X;
	rBigPanels[0].bottom = SCREEN_HEIGHT;
	iBigPanelsUsed[0] = 0;
	rBigPanels[1].left = WORLDVIEW_X;
	rBigPanels[1].top = WORLDVIEW_BOTTOM;
	rBigPanels[1].right = WORLDVIEW_RIGHT;
	rBigPanels[1].bottom = SCREEN_HEIGHT;
	iBigPanelsUsed[1] = 0;
	rBigPanels[2].left = WORLDVIEW_RIGHT;
	rBigPanels[2].top = 0;
	rBigPanels[2].right = SCREEN_WIDTH;
	rBigPanels[2].bottom = SCREEN_HEIGHT;
	iBigPanelsUsed[2] = 0;
	rBigPanels[3].left = WORLDVIEW_X;
	rBigPanels[3].top = WORLDVIEW_Y;
	rBigPanels[3].right = WORLDVIEW_RIGHT;
	rBigPanels[3].bottom = WORLDVIEW_BOTTOM;
	iBigPanelsUsed[3] = 0;
	rSmallPanels[0].left = WORLDVIEW_X;
	rSmallPanels[0].top = WORLDVIEW_Y;
	rSmallPanels[0].right = WORLDVIEW_RIGHT;
	rSmallPanels[0].bottom = SMALLVIEW_Y;
	iSmallPanelsUsed[0] = 0;
	rSmallPanels[1].left = WORLDVIEW_X;
	rSmallPanels[1].top = SMALLVIEW_Y;
	rSmallPanels[1].right = SMALLVIEW_X;
	rSmallPanels[1].bottom = SMALLVIEW_BOTTOM;
	iSmallPanelsUsed[1] = 0;
	rSmallPanels[2].left = WORLDVIEW_X;
	rSmallPanels[2].top = SMALLVIEW_BOTTOM;
	rSmallPanels[2].right = WORLDVIEW_RIGHT;
	rSmallPanels[2].bottom = WORLDVIEW_BOTTOM;
	iSmallPanelsUsed[2] = 0;
	rSmallPanels[3].left = SMALLVIEW_RIGHT;
	rSmallPanels[3].top = SMALLVIEW_Y;
	rSmallPanels[3].right = WORLDVIEW_RIGHT;
	rSmallPanels[3].bottom = SMALLVIEW_BOTTOM;
	iSmallPanelsUsed[3] = 0;
	rSmallPanels[4].left = SMALLVIEW_X;
	rSmallPanels[4].top = SMALLVIEW_Y;
	rSmallPanels[4].right = SMALLVIEW_RIGHT;
	rSmallPanels[4].bottom = SMALLVIEW_BOTTOM;
	iSmallPanelsUsed[4] = 0;
}

static void Card_CheckPanels(Point pos, Size size, int mode)
{
	int right, bottom, top, left;
	int i;

	left = pos.x;
	top = pos.y;
	right = pos.x + size.width;
	bottom = pos.y + size.height;
	if (mode == PANELS_SCREEN || mode == PANELS_WORLDVIEW) {
		for (i = 0; i < NUM_BIGPANELS; i++) {
			if (left < rBigPanels[i].right && top < rBigPanels[i].bottom &&
			    right > rBigPanels[i].left && bottom > rBigPanels[i].top)
				iBigPanelsUsed[i] = 1;
		}
	} else {
		for (i = 0; i < NUM_BIGPANELS - 1; i++) {
			if (left < rBigPanels[i].right && top < rBigPanels[i].bottom &&
			    right > rBigPanels[i].left && bottom > rBigPanels[i].top)
				iBigPanelsUsed[i] = 1;
		}
		for (i = 0; i < NUM_SMALLPANELS; i++) {
			if (left < rSmallPanels[i].right && top < rSmallPanels[i].bottom &&
			    right > rSmallPanels[i].left && bottom > rSmallPanels[i].top)
				iSmallPanelsUsed[i] = 1;
		}
	}
}

static void Card_ConvertPanels(void)
{
	int i;
	CardRect *r;

	for (i = 0; i < NUM_BIGPANELS; i++) {
		if (iBigPanelsUsed[i]) {
			r = Card_NewCardRect();
			if (!r)
				return;
			r->remaining = 2;
			r->x = rBigPanels[i].left;
			r->y = rBigPanels[i].top;
			r->width = rBigPanels[i].right - r->x;
			r->height = rBigPanels[i].bottom - r->y;
			r->overlay = 0;
			iBigPanelsUsed[i] = 0;
		}
	}
	for (i = 0; i < NUM_SMALLPANELS; i++) {
		if (iSmallPanelsUsed[i]) {
			r = Card_NewCardRect();
			if (!r)
				return;
			r->remaining = 2;
			r->x = rSmallPanels[i].left;
			r->y = rSmallPanels[i].top;
			r->width = rSmallPanels[i].right - r->x;
			r->height = rSmallPanels[i].bottom - r->y;
			r->overlay = 0;
			iSmallPanelsUsed[i] = 0;
		}
	}
}

CardRect *Card_MakeCardRects(Point pos, Size size, int mode)
{
	static CardRect result;

	Card_CheckPanels(pos, size, mode);
	return &result;
}

CardRect *Card_MakeCardOverlayRects(Point pos, Size size)
{
	CardRect *r = Card_NewCardRect();

	if (!r)
		return 0;
	if (g_CardForceOverlay)
		r->remaining = 2;
	else
		r->remaining = 1;
	r->x = pos.x, r->y = pos.y;
	r->width = size.width, r->height = size.height;
	r->overlay = 1;
	return r;
}

CardRect *Card_OverlayArea(Point pos, Size size)
{
	return Card_MakeCardOverlayRects(pos, size);
}

void Card_FindSelectedModel(int x, int y)
{
	ModSelect *r;
	u16 *depth;
	int i, index, kind;
	float z;

	x = SCALED(x);
	y = SCALED(y);
	depth = Card_FetchZBufAdr(x, y);
	if (depth) {
		z = (1.0f / (*depth / 65536.0f)) * 16.0f;
		r = g_ModSelList;
		g_ModSelType = MODSEL_NONE;
		for (i = 0; i < g_NumModSel; i++, r++) {
			if (r->low[0] <= x && r->high[0] >= x &&
			    r->low[1] <= y && r->high[1] >= y &&
			    r->low[2] <= z && r->high[2] >= z) {
				if (r->model) {
					if (r->model->objID & OBJID_ITEM)
						kind = MODSEL_ITEM;
					else if (r->model->objID & OBJID_PROP)
						kind = MODSEL_PROP;
					else if (r->model->objID & OBJID_MONSTER) {
						index = r->model->objID & OBJID_INDEX;
						if (gMonster[index].active && gMonster[index].status < STATUS_DEAD)
							kind = MODSEL_MONSTER;
						else
							kind = MODSEL_NONE;
					} else
						kind = MODSEL_NONE;
				} else
					kind = MODSEL_NONE;
				if (kind >= g_ModSelType) {
					if (r->model)
						gTargetId = r->model->objID;
					else
						gTargetId = TARGET_BSPENTITY + ((r->bsp & 255) << 16) + r->entity;
					g_ModSelType = kind;
				}
			}
		}
	}
	g_NumModSel = 0;
}

void Card_CreateAnimTextures(Anim *anim, float scale)
{
	int i;
	CardTexture *textures;

	textures = anim->textures = D6calloc(anim->nFrames, sizeof(CardTexture));
	for (i = 0; i < anim->nFrames; i++) {
		CC_CreateAnimTexture(&anim->bmps[i], textures, scale);
		textures++;
	}
}

void Card_Create_CA_AnimTextures(Anim *anim, float scale)
{
	int i;
	CardTexture *textures;

	textures = anim->textures = D6calloc(anim->nFrames, sizeof(CardTexture));
	for (i = 0; i < anim->nFrames; i++) {
		CC_Create_CA_AnimTexture(&anim->bmps[i], textures, scale);
		textures++;
	}
}

HRESULT Card_BackBufferToCanvas(void)
{
	return s_DDCanvas->lpVtbl->Blt(s_DDCanvas, NULL, g_DDapi.lpBackBuffer, NULL, DDBLT_WAIT, NULL);
}

HRESULT Card_BackBufferToFrontBuffer(void)
{
	return g_DDapi.lpFrontBuffer->lpVtbl->Blt(g_DDapi.lpFrontBuffer, NULL, g_DDapi.lpBackBuffer,
	    NULL, DDBLT_WAIT, NULL);
}

void Card_BackBufferToCanvas_Area(int left, int top, int right, int bottom)
{
	RECT src, dest;

	dest.left = left;
	dest.top = top;
	dest.right = right;
	dest.bottom = bottom;
	if (g_CardResScale != 1.0) {
		src.left = (int)floor(left * g_CardResScale + 0.5);
		src.top = (int)floor(dest.top * g_CardResScale + 0.5);
		src.right = (int)floor(dest.right * g_CardResScale + 0.5);
		src.bottom = (int)floor(dest.bottom * g_CardResScale + 0.5);
	} else {
		src.left = left;
		src.top = top;
		src.right = right;
		src.bottom = bottom;
	}
	s_DDCanvas->lpVtbl->Blt(s_DDCanvas, &dest, g_DDapi.lpBackBuffer, &src, DDBLT_WAIT, NULL);
}

void Card_CanvasToBackBuffer_Area(int x, int y, int width, int height)
{
	RECT src, dest;

	src.left = x;
	src.top = y;
	src.right = x + width;
	src.bottom = y + height;
	if (g_CardResScale != 1.0) {
		dest.left = (int)floor(x * g_CardResScale + 0.5);
		dest.top = (int)floor(src.top * g_CardResScale + 0.5);
		dest.right = (int)floor(src.right * g_CardResScale + 0.5);
		dest.bottom = (int)floor(src.bottom * g_CardResScale + 0.5);
	} else {
		dest.left = src.left;
		dest.top = src.top;
		dest.right = src.right;
		dest.bottom = src.bottom;
	}
	g_DDapi.lpBackBuffer->lpVtbl->Blt(g_DDapi.lpBackBuffer, &dest, s_DDCanvas, &src, DDBLT_WAIT, NULL);
}

void Card_CompleteScene(int mode)
{
	if (Card_GetTimerState()) {
		Card_SetTimerThread(CARDTIMER_OFF);
		g_bTimerCanRestart = 1;
		g_bTimerTryRestart = 1;
	}
	if (g_CardSceneActive) {
		BSP_D3DWaterDraw();
		Card_TWaterDraw();
		if (gUnderwater && mode == SCENE_WORLDVIEW)
			Card_UnderwaterDraw(gCamera);
		else if (gUnderwater && mode == SCENE_SMALLVIEW)
			Card_UnderwaterDrawSmall(gCamera);
		Card_EndScene();
		if (g_CardOrderFlag >= 0)
			Card_UpdateRects();
		Card_UpdateOverlays();
		Card_BlitSnapshot(g_PCSnapPTR);
		Card_PurgeCardRects();
		if (g_CardDupBackBuffer) {
			Card_BackBufferToFrontBuffer();
			g_CardDupBackBuffer = 0;
		}
		Card_RenderScene();
	}
	if (g_CardScreenShot) {
		Card_BackBufferToCanvas();
		DumpScreenToFile(g_iScreenCaps++);
		g_CardScreenShot = 0;
	}
	g_CardSceneActive = 0;
	if (g_bTimerTryRestart) {
		g_bTimerTryRestart = 0;
		if (g_bTimerCanRestart)
			Card_SetTimerThread(CARDTIMER_START);
	}
}

void Card_CompleteScene_Copy(int mode, int x, int y, int width, int height)
{
	RECT dest, src;

	if (Card_GetTimerState()) {
		Card_SetTimerThread(CARDTIMER_OFF);
		g_bTimerCanRestart = 1;
		g_bTimerTryRestart = 1;
	}
	if (g_CardSceneActive) {
		BSP_D3DWaterDraw();
		Card_TWaterDraw();
		if (gUnderwater && mode == SCENE_WORLDVIEW)
			Card_UnderwaterDraw(gCamera);
		else if (gUnderwater && mode == SCENE_SMALLVIEW)
			Card_UnderwaterDrawSmall(gCamera);
		Card_EndScene();
		if (g_CardOrderFlag >= 0)
			Card_UpdateRects();
		Card_UpdateOverlays();
		Card_BlitSnapshot(g_PCSnapPTR);
		Card_PurgeCardRects();
		dest.left = x;
		dest.top = y;
		dest.right = x + width;
		dest.bottom = y + height;
		src.left = SCALED(dest.left);
		src.top = SCALED(dest.top);
		src.right = SCALED(dest.right);
		src.bottom = SCALED(dest.bottom);
		s_DDCanvas->lpVtbl->Blt(s_DDCanvas, &dest, g_DDapi.lpBackBuffer, &src, DDBLT_WAIT, NULL);
	}
	if (g_bTimerTryRestart) {
		g_bTimerTryRestart = 0;
		if (g_bTimerCanRestart)
			Card_SetTimerThread(CARDTIMER_START);
	}
}

void Card_CompleteScene_SnapCopy(int mode, int x, int y, int width, int height, Snapshot *snapshot)
{
	RECT src, dest;

	if (Card_GetTimerState()) {
		Card_SetTimerThread(CARDTIMER_OFF);
		g_bTimerCanRestart = 1;
		g_bTimerTryRestart = 1;
	}
	if (g_CardSceneActive) {
		BSP_D3DWaterDraw();
		Card_TWaterDraw();
		if (gUnderwater && mode == SCENE_WORLDVIEW)
			Card_UnderwaterDraw(gCamera);
		else if (gUnderwater && mode == SCENE_SMALLVIEW)
			Card_UnderwaterDrawSmall(gCamera);
		Card_EndScene();
		if (g_CardOrderFlag >= 0)
			Card_UpdateRects();
		Card_UpdateOverlays();
		Card_PurgeCardRects();
		if (snapshot && snapshot->surface) {
			src.left = SCALED(x);
			src.top = SCALED(y);
			src.right = SCALED(x + width);
			src.bottom = SCALED(y + height);
			dest.left = 0;
			dest.top = 0;
			dest.right = src.right - src.left;
			dest.bottom = src.bottom - src.top;
			snapshot->surface->lpVtbl->Blt(snapshot->surface, &dest, g_DDapi.lpBackBuffer, &src, DDBLT_WAIT, NULL);
		}
	}
	if (g_bTimerTryRestart) {
		g_bTimerTryRestart = 0;
		if (g_bTimerCanRestart)
			Card_SetTimerThread(CARDTIMER_START);
	}
}

HRESULT Card_FrontToBackBuffer(int mode)
{
	RECT area;

	switch (mode) {
	case SCENE_SMALLVIEW:
		area.left = SMALLVIEW_X;
		area.top = SMALLVIEW_Y;
		area.right = SMALLVIEW_RIGHT;
		area.bottom = SMALLVIEW_BOTTOM;
		break;
	case SCENE_WORLDVIEW:
		area.left = WORLDVIEW_X;
		area.top = WORLDVIEW_Y;
		area.right = WORLDVIEW_RIGHT;
		area.bottom = WORLDVIEW_BOTTOM;
		break;
	default:
		area.left = 0;
		area.top = 0;
		area.right = SCREEN_WIDTH;
		area.bottom = SCREEN_HEIGHT;
		break;
	}
	Card_CompleteScene(mode);
	return g_DDapi.lpFrontBuffer->lpVtbl->Blt(g_DDapi.lpFrontBuffer, &area, g_DDapi.lpBackBuffer,
	    &area, DDBLT_WAIT, NULL);
}

void Card_ExpendUpdateRects(void)
{
	if (!g_CardSceneActive)
		Card_InitScene();
}

void Card_FlushWCache(void)
{
	CC_ClearWCache();
}

void Card_RenderTPoly(TerMip *terrain, u8 kind, TerrainVertex *a, TerrainVertex *b,
	TerrainVertex *c, int level)
{
	RenderContext *context = g_DDapi.context;
	CardTexture *texture;
	D3DTLVERTEX tri[3];
	int i, rgb[3];

	if (kind)
		return;
	texture = CC_SetWorldCache_Terrain(terrain, level);
	if (!texture)
		return;
	context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture);

	tri[0].sx = a->pos[0];
	tri[0].sy = a->pos[1];
	tri[0].rhw = tri[0].sz = 1.0f / ((1.0f / a->pos[2]) / 16.0f);
	tri[0].tu = a->u * (float)(1.0 / (TERMIP_SIZE >> level));
	tri[0].tv = a->v * (float)(1.0 / (TERMIP_SIZE >> level));
	for (i = 0; i < 3; i++) {
		rgb[i] = (int)(a->color)[i];
		if (rgb[i] > 255)
			rgb[i] = 255;
		if (rgb[i] < 0)
			rgb[i] = 0;
	}
	tri[0].color = RGBA_MAKE(rgb[0], rgb[1], rgb[2], 255);
	tri[0].specular = RGBA_MAKE(rgb[0], rgb[1], rgb[2], FOG_ALPHA(tri[0].rhw));

	tri[1].sx = b->pos[0];
	tri[1].sy = b->pos[1];
	tri[1].rhw = tri[1].sz = 1.0f / ((1.0f / b->pos[2]) / 16.0f);
	tri[1].tu = b->u * (float)(1.0 / (TERMIP_SIZE >> level));
	tri[1].tv = b->v * (float)(1.0 / (TERMIP_SIZE >> level));
	for (i = 0; i < 3; i++) {
		rgb[i] = (int)(b->color)[i];
		if (rgb[i] > 255)
			rgb[i] = 255;
		if (rgb[i] < 0)
			rgb[i] = 0;
	}
	tri[1].color = RGBA_MAKE(rgb[0], rgb[1], rgb[2], 255);
	tri[1].specular = RGBA_MAKE(rgb[0], rgb[1], rgb[2], FOG_ALPHA(tri[1].rhw));

	tri[2].sx = c->pos[0];
	tri[2].sy = c->pos[1];
	tri[2].rhw = tri[2].sz = 1.0f / ((1.0f / c->pos[2]) / 16.0f);
	tri[2].tu = c->u * (float)(1.0 / (TERMIP_SIZE >> level));
	tri[2].tv = c->v * (float)(1.0 / (TERMIP_SIZE >> level));
	for (i = 0; i < 3; i++) {
		rgb[i] = (int)(c->color)[i];
		if (rgb[i] > 255)
			rgb[i] = 255;
		if (rgb[i] < 0)
			rgb[i] = 0;
	}
	tri[2].color = RGBA_MAKE(rgb[0], rgb[1], rgb[2], 255);
	tri[2].specular = RGBA_MAKE(rgb[0], rgb[1], rgb[2], FOG_ALPHA(tri[2].rhw));

	context->lpD3DDevice->lpVtbl->DrawPrimitive(context->lpD3DDevice, D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, tri, 3,
	    D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT);
}

static void Card_RenderTWallPoly(int wall, TerrainVertex *a, TerrainVertex *b, TerrainVertex *c, int level)
{
	CardTexture *texture;
	RenderContext *context = g_DDapi.context;
	D3DTLVERTEX tri[3];
	int i, rgb[3];
	int fog;

	texture = context->wall[wall];
	if (!texture)
		return;
	context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture);

	tri[0].sx = a->pos[0];
	tri[0].sy = a->pos[1];
	tri[0].rhw = tri[0].sz = 1.0f / ((1.0f / a->pos[2]) / 16.0f);
	tri[0].tu = a->u / texture->width;
	tri[0].tv = a->v / texture->height;
	for (i = 0; i < 3; i++) {
		rgb[i] = (int)(a->color)[i];
		if (rgb[i] > 255)
			rgb[i] = 255;
		if (rgb[i] < 0)
			rgb[i] = 0;
	}
	tri[0].color = RGBA_MAKE(rgb[0], rgb[1], rgb[2], 255);
	fog = (int)(GetFogPercent(tri[0].rhw) * gSkyColorPerc) + g_CardFogBase;
	tri[0].specular = RGBA_MAKE(rgb[0], rgb[1], rgb[2], fog);

	tri[1].sx = b->pos[0];
	tri[1].sy = b->pos[1];
	tri[1].rhw = tri[1].sz = 1.0f / ((1.0f / b->pos[2]) / 16.0f);
	tri[1].tu = b->u / texture->width;
	tri[1].tv = b->v / texture->height;
	for (i = 0; i < 3; i++) {
		rgb[i] = (int)(b->color)[i];
		if (rgb[i] > 255)
			rgb[i] = 255;
		if (rgb[i] < 0)
			rgb[i] = 0;
	}
	tri[1].color = RGBA_MAKE(rgb[0], rgb[1], rgb[2], 255);
	fog = (int)(GetFogPercent(tri[1].rhw) * gSkyColorPerc) + g_CardFogBase;
	tri[1].specular = RGBA_MAKE(rgb[0], rgb[1], rgb[2], fog);

	tri[2].sx = c->pos[0];
	tri[2].sy = c->pos[1];
	tri[2].rhw = tri[2].sz = 1.0f / ((1.0f / c->pos[2]) / 16.0f);
	tri[2].tu = c->u / texture->width;
	tri[2].tv = c->v / texture->height;
	for (i = 0; i < 3; i++) {
		rgb[i] = (int)(c->color)[i];
		if (rgb[i] > 255)
			rgb[i] = 255;
		if (rgb[i] < 0)
			rgb[i] = 0;
	}
	tri[2].color = RGBA_MAKE(rgb[0], rgb[1], rgb[2], 255);
	fog = (int)(GetFogPercent(tri[2].rhw) * gSkyColorPerc) + g_CardFogBase;
	tri[2].specular = RGBA_MAKE(rgb[0], rgb[1], rgb[2], fog);

	context->lpD3DDevice->lpVtbl->DrawPrimitive(context->lpD3DDevice, D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, tri, 3,
	    D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT);
}

void Card_DrawTerrainPoly(TerrainPoly *poly)
{
	int i, wall;
	float scale;

	if (poly->kind == TERPOLY_SPRITE || poly->kind == TERPOLY_WATER || poly->kind == TERPOLY_BEHINDWATER)
		return;
	if (!poly->mip_source || poly->mip_source->height != TERMIP_SIZE) {
		for (i = 0; i < MAX_TREEWALLS; i++)
			if (poly->texture == gTerrain->images[i]) {
				wall = i;
				break;
			}
		if (i >= MAX_TREEWALLS)
			return;
		switch (wall) {
		case WALL_FORCAN:
		case WALL_CASCAN:
			scale = 1.0f;
			break;
		default:
			scale = 0.5f;
			break;
		}
		for (i = 0; i < poly->count; i++) {
			poly->verts[i].u *= scale;
			poly->verts[i].v *= scale;
		}
		for (i = 0; i < poly->count - 2; i++)
			Card_RenderTWallPoly(wall, poly->verts, poly->verts + i + 1, poly->verts + i + 2, poly->mip);
	} else {
		switch (poly->mip) {
		case 0: scale = 1.0f; break;
		case 1: scale = 0.5f; break;
		case 2: scale = 0.25f; break;
		case 3: scale = 0.125f; break;
		}
		for (i = 0; i < poly->count; i++) {
			poly->verts[i].u *= scale;
			poly->verts[i].v *= scale;
		}
		for (i = 0; i < poly->count - 2; i++)
			Card_RenderTPoly(poly->mip_source, poly->kind, poly->verts,
			    poly->verts + i + 1, poly->verts + i + 2, poly->mip);
	}
}

void Card_LoadTreeWall(Bitmap *bitmap, int index)
{
	DDSURFACEDESC2 ddsd;
	HRESULT result;
	int x, y;
	u8 *src;
	u16 *dest, *palette;
	RenderContext *context = g_DDapi.context;
	LPDIRECTDRAWSURFACE4 surface;

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	do {
		surface = context->wall[index]->surface;
		result = surface->lpVtbl->Lock(surface, NULL, &ddsd, DDLOCK_WAIT, NULL);
	} while (result == DDERR_WASSTILLDRAWING);
	if (result == DD_OK) {
		dest = ddsd.lpSurface;
		palette = bitmap->palette->shade[MAX_SHADE];
		src = bitmap->surface;
		if (bitmap->size.height == 512 && bitmap->size.width == 128) {
			for (y = 0; y < 256; y++) {
				for (x = 0; x < 64; x++) {
					*dest++ = palette[*src];
					src += 2;
				}
				src += 128;
			}
		} else if (bitmap->size.height == 128 && bitmap->size.width == 128) {
			for (y = 0; y < 128; y++)
				for (x = 0; x < 128; x++)
					*dest++ = palette[*src++];
		}
		context->wall[index]->surface->lpVtbl->Unlock(context->wall[index]->surface, NULL);
	}
}

static void Card_TreeDrawON(void)
{
	RenderContext *context = g_DDapi.context;
	CardSettings *s = &g_CardSettings;

	s->cull = D3DCULL_NONE;
	s->colorKey = FALSE;
	s->magFilter = D3DFILTER_LINEAR;
	s->minFilter = D3DFILTER_LINEAR;
	s_bZWriteEnabled = s->zWrite;
	s_ZCompare = s->zFunc;
	s_AlphaRefValue = s->alphaRef;
	s->zWrite = TRUE;
	s->zFunc = D3DCMP_GREATEREQUAL;
	s->alphaRef = 208;
	s->alphaBlend = TRUE;
	s->alphaTest = TRUE;
	RENDER_STATE(D3DRENDERSTATE_ALPHAREF, s->alphaRef);
	RENDER_STATE(D3DRENDERSTATE_ALPHABLENDENABLE, s->alphaBlend);
	RENDER_STATE(D3DRENDERSTATE_ALPHATESTENABLE, TRUE);
	RENDER_STATE(D3DRENDERSTATE_CULLMODE, s->cull);
	RENDER_STATE(D3DRENDERSTATE_COLORKEYENABLE, s->colorKey);
	RENDER_STATE(D3DRENDERSTATE_TEXTUREMAG, s->magFilter);
	RENDER_STATE(D3DRENDERSTATE_TEXTUREMIN, s->minFilter);
	RENDER_STATE(D3DRENDERSTATE_ZWRITEENABLE, s->zWrite);
	RENDER_STATE(D3DRENDERSTATE_ZFUNC, s->zFunc);
}

static void Card_TreeDrawOFF(void)
{
	RenderContext *context = g_DDapi.context;
	CardSettings *s = &g_CardSettings;

	s->zWrite = s_bZWriteEnabled;
	s->zFunc = s_ZCompare;
	s->alphaRef = s_AlphaRefValue;
	s->cull = D3DCULL_CCW;
	s->colorKey = FALSE;
	s->magFilter = D3DFILTER_LINEAR;
	s->minFilter = D3DFILTER_LINEAR;
	s->alphaBlend = FALSE;
	s->alphaTest = FALSE;
	RENDER_STATE(D3DRENDERSTATE_ALPHAREF, s->alphaRef);
	RENDER_STATE(D3DRENDERSTATE_ALPHABLENDENABLE, s->alphaBlend);
	RENDER_STATE(D3DRENDERSTATE_ALPHATESTENABLE, FALSE);
	RENDER_STATE(D3DRENDERSTATE_CULLMODE, s->cull);
	RENDER_STATE(D3DRENDERSTATE_COLORKEYENABLE, s->colorKey);
	RENDER_STATE(D3DRENDERSTATE_TEXTUREMAG, s->magFilter);
	RENDER_STATE(D3DRENDERSTATE_TEXTUREMIN, s->minFilter);
	RENDER_STATE(D3DRENDERSTATE_ZWRITEENABLE, s->zWrite);
	RENDER_STATE(D3DRENDERSTATE_ZFUNC, s->zFunc);
}

void Card_DrawTreeSprite(CardTexture *texture, Trans *optional_bitmap, Canvas *optional_canvas,
	int x, int y, int width, int height, u8 shade, float depth)
{
	D3DTLVERTEX tri[3];
	vec3_t corners[4];
	int i, left, top, right, bottom;
	RenderContext *context;
	float dest_height, uv[4][2], tex_width, z, dest_width, tex_height;
	u32 last_specular, specular;

	left = x;
	right = left + width;
	top = y;
	bottom = top + height;
	shade <<= 3;

	if (left >= g_CardClipRect.right || right < g_CardClipRect.left || top >= g_CardClipRect.bottom ||
	    bottom < g_CardClipRect.top)
		return;
	if (!texture)
		return;

	z = 1.0f / depth;
	if (z < 16)
		z = 16;
	z /= 16.0;

	uv[0][0] = 0;
	uv[0][1] = 0;
	corners[0][0] = left;
	corners[0][1] = top;
	corners[0][2] = z;
	uv[1][0] = 0;
	uv[1][1] = texture->height;
	corners[1][0] = left;
	corners[1][1] = bottom;
	corners[1][2] = z;
	uv[2][0] = texture->width;
	uv[2][1] = texture->height;
	corners[2][0] = right;
	corners[2][1] = bottom;
	corners[2][2] = z;
	uv[3][0] = texture->width;
	uv[3][1] = 0;
	corners[3][0] = right;
	corners[3][1] = top;
	corners[3][2] = z;

	tex_height = texture->height;
	dest_height = bottom - top;
	if (dest_height == 0)
		return;
	tex_width = texture->width;
	dest_width = right - left;
	if (dest_width == 0)
		return;

	if (top < g_CardClipRect.top) {
		uv[0][1] = (g_CardClipRect.top - top) * tex_height / dest_height;
		uv[3][1] = uv[0][1];
		corners[0][1] = g_CardClipRect.top;
		corners[3][1] = corners[0][1];
	}
	if (left < g_CardClipRect.left) {
		uv[0][0] = (g_CardClipRect.left - left) * tex_width / dest_width;
		uv[1][0] = uv[0][0];
		corners[0][0] = g_CardClipRect.left;
		corners[1][0] = corners[0][0];
	}
	if (bottom > g_CardClipRect.bottom) {
		uv[1][1] -= (bottom - g_CardClipRect.bottom) * tex_height / dest_height;
		uv[2][1] = uv[1][1];
		corners[1][1] = g_CardClipRect.bottom;
		corners[2][1] = corners[1][1];
	}
	if (right > g_CardClipRect.right) {
		uv[2][0] -= (right - g_CardClipRect.right) * tex_width / dest_width;
		uv[3][0] = uv[2][0];
		corners[2][0] = g_CardClipRect.right;
		corners[3][0] = corners[2][0];
	}
	if (corners[0][0] >= corners[3][0] || corners[0][1] >= corners[1][1])
		return;

	context = g_DDapi.context;
	Card_TreeDrawON();
	context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture);
	for (i = 0; i < 3; i++) {
		tri[i].sx = corners[i][0];
		tri[i].sy = corners[i][1];
		if (tri[i].sx < 0.0f)
			tri[i].sx = 0.0f;
		if (tri[i].sx > g_CardClip[0])
			tri[i].sx = g_CardClip[0];
		if (tri[i].sy < 0.0f)
			tri[i].sy = 0.0f;
		if (tri[i].sy > g_CardClip[1])
			tri[i].sy = g_CardClip[1];
		tri[i].sz = 1.0f / corners[i][2];
		tri[i].rhw = tri[i].sz;
		tri[i].tu = uv[i][0] / texture->width;
		tri[i].tv = uv[i][1] / texture->height;
		tri[i].color = RGBA_MAKE(shade, shade, shade, 255);
		specular = RGBA_MAKE(shade, shade, shade, FOG_ALPHA(tri[i].rhw));
		tri[i].specular = specular;
	}
	context->lpD3DDevice->lpVtbl->DrawPrimitive(context->lpD3DDevice, D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, tri, 3,
	    D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT);

	memcpy(&tri[1], &tri[2], sizeof(D3DTLVERTEX));
	tri[2].sx = corners[3][0];
	tri[2].sy = corners[3][1];
	tri[2].sz = 1.0f / corners[3][2];
	tri[2].rhw = tri[2].sz;
	tri[2].tu = uv[3][0] / texture->width;
	tri[2].tv = uv[3][1] / texture->height;
	tri[2].color = RGBA_MAKE(shade, shade, shade, 255);
	last_specular = RGBA_MAKE(shade, shade, shade, FOG_ALPHA(tri[2].rhw));
	tri[2].specular = last_specular;
	context->lpD3DDevice->lpVtbl->DrawPrimitive(context->lpD3DDevice, D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, tri, 3,
	    D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT);
	Card_TreeDrawOFF();
}

void Card_FreeWCacheSlot_BSP(Texture *texture)
{
	if (texture->slot)
		texture->slot->bsp = 0;
}

void Card_StoreTWaterPoly(TerrainPoly *poly, u32 alpha)
{
	u32 color;
	D3DTLVERTEX *triangle;
	TerrainVertex *first, *c, *b;
	int index, i;

	if (s_NumTWater >= MAX_TWATER)
		return;
	color = RGBA_MAKE(192, 192, 128, alpha);
	first = poly->verts;
	for (i = 0; i < poly->count - 2; i++) {
		b = poly->verts + i + 1;
		c = poly->verts + i + 2;
		index = s_NumTWater;
		if (index >= MAX_TWATER)
			return;
		triangle = s_TWater[index];
		s_NumTWater = index + 1;

		triangle[0].sx = first->pos[0];
		triangle[0].sy = first->pos[1];
		triangle[0].rhw = triangle[0].sz = 1.0f / ((1.0f / first->pos[2]) / 16.0f);
		triangle[0].tu = first->u / 128.0f;
		triangle[0].tv = first->v / 128.0f;
		triangle[0].color = color;
		triangle[0].specular = RGBA_MAKE(192, 192, 128, FOG_ALPHA(triangle[0].rhw));

		triangle[1].sx = b->pos[0];
		triangle[1].sy = b->pos[1];
		triangle[1].rhw = triangle[1].sz = 1.0f / ((1.0f / b->pos[2]) / 16.0f);
		triangle[1].tu = b->u / 128.0f;
		triangle[1].tv = b->v / 128.0f;
		triangle[1].color = color;
		triangle[1].specular = RGBA_MAKE(192, 192, 128, FOG_ALPHA(triangle[1].rhw));

		triangle[2].sx = c->pos[0];
		triangle[2].sy = c->pos[1];
		triangle[2].rhw = triangle[2].sz = 1.0f / ((1.0f / c->pos[2]) / 16.0f);
		triangle[2].tu = c->u / 128.0f;
		triangle[2].tv = c->v / 128.0f;
		triangle[2].color = color;
		triangle[2].specular = RGBA_MAKE(192, 192, 128, FOG_ALPHA(triangle[2].rhw));
	}
}

void Card_TWaterDraw(void)
{
	int i;
	RenderContext *context;
	CardTexture *texture;

	if (s_NumTWater) {
		context = g_DDapi.context;
		Card_InitWaterDraw();
		texture = context->liquid[CARDLIQUID_WATER];
		if (texture) {
			context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture);
			for (i = 0; i < s_NumTWater; i++)
				context->lpD3DDevice->lpVtbl->DrawPrimitive(context->lpD3DDevice, D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX,
				    s_TWater[i], 3, D3DDP_DONOTCLIP | D3DDP_DONOTLIGHT);
			s_NumTWater = 0;
		} else {
			s_NumTWater = 0;
		}
	}
}

void Card_MaxFPS(float rate)
{
	float target = 1000.0f / rate;
	float elapsed = g_frameMS;
	float total;

	if (elapsed < target) {
		total = elapsed;
		while (total < target) {
			CheckW95Msg();
			total += g_frameMS;
		}
		g_frameMS = (int)total;
	}
}

void Card_CreateShadowMap(int index, Bitmap *bitmap)
{
	RenderContext *context = g_DDapi.context;

	if (!context->shadow[index])
		context->shadow[index] = CC_CreateTextureFromBMP(bitmap, 1);
}

void Card_FreeShadowMaps(void)
{
	RenderContext *context = g_DDapi.context;
	int i;

	for (i = 0; i < MAX_SHADOWMAPS; i++) {
		if (context->shadow[i]) {
			RELEASE(context->shadow[i]->surface);
			RELEASE(context->shadow[i]->texture);
			RELEASE(context->shadow[i]->material);
			free(context->shadow[i]);
			context->shadow[i] = 0;
		}
	}
}

void __stdcall Card_TimerProc(u32 id, u32 msg, u32 user, u32 time1, u32 time2)
{
	if (!g_CardTimer_iId || g_CardTimer_Working) {
		sprintf(zStr, "Bad iId -OR- Timer_Working");
		D6Warn(zStr);
		return;
	}
	g_CardTimer_Working = 1;
	if (g_CardTimer_REQUEST) {
		if (g_CardTimer_REQUEST == CARDTIMER_START)
			g_CardTimer_STATE = 1;
		else if (g_CardTimer_REQUEST == CARDTIMER_STOP)
			g_CardTimer_STATE = 0;
		g_CardTimer_REQUEST = 0;
	}
	if (g_CardTimer_STATE == 1) {
		Card_InitScene();
		Card_CompleteScene(SCENE_NOVIEW);
	}
	g_CardTimer_Working = 0;
}

int Card_GetTimerState(void)
{
	return D3DTimer_GetState() == 1;
}

void Card_SetTimerThread(int state)
{
	D3DTimer_SetState(state == CARDTIMER_START);
}

int Card_InitTimerThread(void)
{
	if (!D3DTimer_Create()) {
		LogFile("D3DTimer_Create(): FAIL");
		return 0;
	}
	LogFile("D3DTimer_Create(): Done");
	return 1;
}

void Card_KillTimerThread(void)
{
	LogFile("Card_KillTimerThread(): Begin");
	D3DTimer_Destroy();
	LogFile("D3DTimer_Destroy(): Done");
}

void *Card_FetchBackBufferSurfacePointer(void)
{
	DDSURFACEDESC2 ddsd;

	if (g_DDapi.lpBackBuffer->lpVtbl->Lock(g_DDapi.lpBackBuffer, NULL, &ddsd, DDLOCK_WAIT, NULL) != DD_OK)
		return 0;
	g_DDapi.lpBackBuffer->lpVtbl->Unlock(g_DDapi.lpBackBuffer, NULL);
	return ddsd.lpSurface;
}

void Card_RPal_Init(void)
{
	memset(s_CCRPal, 0, sizeof(s_CCRPal));
	s_numCCRPal = 0;
}

void Card_RPal_Add(Pal16 *palette)
{
	if (s_numCCRPal < MAX_CCRPAL)
		s_CCRPal[s_numCCRPal++] = palette;
}

void Card_RPal_Update(int color, int amount)
{
	int i;

	for (i = 0; i < s_numCCRPal; i++)
		RPal__RemapTo(s_CCRPal[i], color, amount);
}

void Card_LMapCache_Remove(LightMap *map)
{
	if (map->slot) {
		map->slot->owner = 0;
		map->slot = 0;
	}
}

void Card_SetClipRect(Rect *rect)
{
	if (g_CardFlag) {
		g_CardClipRect.left = SCALED(rect->left);
		g_CardClipRect.top = SCALED(rect->top);
		g_CardClipRect.right = SCALED(rect->right);
		g_CardClipRect.bottom = SCALED(rect->bottom);
	}
}

void Card_UpdateCycle(int count)
{
	if (!g_CardFlag || count <= 0)
		return;
	do {
		Card_CompleteScene(SCENE_NOVIEW);
		Card_InitScene();
	} while (--count);
}

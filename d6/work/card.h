#ifndef WW_CARD_H
#define WW_CARD_H

#include "d6types.h"
#include <d3d.h>
#include "bitmap.h"
#include "d6const.h"

#define ATTEMPT(x) if (!(x)) goto exit_with_error
#define RELEASE(x) if (x != NULL) {x->lpVtbl->Release(x); x = NULL;}

#define D3DAPP_WINDOWED (-24)
#define D3DAPP_YOUDECIDE (-25)
#define D3DAPP_BOGUS (-100)
#define D3DAPP_MAXD3DDRIVERS (32)
#define D3DAPP_MAXTEXTUREFORMATS (64)
#define D3DAPP_MAXMODES (64)
#define MAX_DDDEVICES (8)

#define CARDRES_640 (0)
#define CARDRES_800 (1)
#define CARDRES_1024 (2)

#define MAX_LMAPCACHE (512)
#define MAX_WCACHE (40)
#define MAX_SHADOWMAPS (127)
#define MAX_TREEWALLS (7)

#define WORLDTEX_SIZE (128)
#define LIQUIDTEX_SIZE (128)
#define LMAPTEX_SIZE (16)

#define CARDCLEAR_ALL (0)
#define CARDCLEAR_ZBUFFER (1)
#define CARDCLEAR_TARGET (2)

#define ALPHATYPE_BLEND (0)
#define ALPHATYPE_MODULATE (1)

#define CARDLIQUID_WATER (0)
#define CARDLIQUID_LAVA (1)

#define CARDTEX_CA (2)
#define CARDTEX_COMPRESSED (4)

struct CardTexture {
	LPDIRECT3DMATERIAL3 material;
	D3DMATERIALHANDLE materialHandle;
	LPDIRECT3DTEXTURE2 texture;
	LPDIRECTDRAWSURFACE4 surface;
	int width;
	int height;
	float uScale;
	float vScale;
	int format;
};

typedef struct {
	int mode;
	int physicalWidth;
	int physicalHeight;
	LPDIRECTDRAWSURFACE4 surface;
	Bmp16 image;
} Snapshot;

struct DisplayMode {
	int w;
	int h;
	int bpp;
	BOOL bThisDriverCanDo;
};

struct DDDevice {
	char Name[32];
	DDCAPS Caps;
	GUID Guid;
	BOOL bIsPrimary;
};

struct DrawAPI {
	DDDevice Device[MAX_DDDEVICES];
	int NumDevices;
	int CurrDevice;
	LPGUID lpGuid;
	LPDIRECTDRAW lpDD1;
	LPDIRECTDRAW4 lpDD4;
	BOOL bIsPrimary;
	BOOL bFullscreen;
	SIZE szClient;
	POINT pClientOnPrimary;
	DisplayMode WindowsDisplay;
	int NumModes;
	int CurrMode;
	DisplayMode Mode[D3DAPP_MAXMODES];
	DisplayMode ThisMode;
	RenderContext *context;
	BOOL bBackBufferInVideo;
	BOOL bZBufferInVideo;
	LPDIRECTDRAWSURFACE4 lpFrontBuffer;
	LPDIRECTDRAWSURFACE4 lpBackBuffer;
	LPDIRECTDRAWSURFACE4 lpZBuffer;
	int CurrBackBuffer;
};

struct D3DDriver {
	char Name[30];
	char About[50];
	D3DDEVICEDESC Desc;
	GUID Guid;
	BOOL bIsHardware;
	BOOL bDoesTextures;
	BOOL bDoesZBuffer;
	BOOL bCanDoWindow;
	DWORD dwMaxVertexCount;
	DWORD dwMaxBufferSize;
};

struct LMapSlot {
	CardTexture *texture;
	LightMap *owner;
};

struct TexFormat {
	DDPIXELFORMAT ddpf;
	BOOL bPalettized;
	int RedBPP;
	int BlueBPP;
	int GreenBPP;
	int AlphaBPP;
	int IndexBPP;
};

struct WorldSlot {
	CardTexture *mip[MIPLEVELS];
	TerMip *terrain;
	Texture *bsp;
};

struct RenderContext {
	LPDIRECT3D3 lpD3D;
	LPDIRECT3DDEVICE3 lpD3DDevice;
	LPDIRECT3DVIEWPORT3 lpD3DViewport;
	int NumDrivers;
	int CurrDriver;
	D3DDriver Driver[D3DAPP_MAXD3DDRIVERS];
	D3DDriver ThisDriver;
	int NumTextureFormats;
	int CurrTextureFormat;
	int CurrAlphaFormat;
	TexFormat TextureFormat[D3DAPP_MAXTEXTUREFORMATS];
	TexFormat ThisTextureFormat;
	TexFormat ThisAlphaFormat;
	TexFormat ThisAlpha1Format;
	DWORD textureMemory;
	DWORD freeTextureMemory;
	LPDIRECTDRAWSURFACE4 staging[MIPLEVELS];
	int lightMapIndex;
	LMapSlot lightCache[MAX_LMAPCACHE];
	CardTexture *liquid[2];
	CardTexture *shadow[MAX_SHADOWMAPS];
	int worldIndex;
	WorldSlot worldCache[MAX_WCACHE];
	CardTexture *wall[MAX_TREEWALLS];
};

#define IDALPHA ('ALF ')

struct Alpha {
	int width;
	int height;
	u16 *color;
	u8 *alpha;
	CardTexture *texture;
};

#endif

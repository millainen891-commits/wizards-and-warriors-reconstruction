#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "terrain.h"
#include "cardctrl.h"
#include "d6alloc.h"
#include "globals.h"
#include "logfile.h"
#include "screen.h"
#include "palette.h"
#include "rgb16.h"
#include "cardutil.h"

typedef struct {
	DDDevice *Device;
	int NumDevices;
} DeviceEnumeration;

int cc_TexMemBytes = 0, cc_MTexMem = 0;
static RenderContext *s_3dapi = 0;
static int s_ZBufferFound = 0;
static LPDIRECTDRAWCLIPPER cc_lpClipper = 0;
Size cc_szBuffers;
DrawAPI g_DDapi;
extern BOOL CALLBACK CC_DDEnumCallback(GUID FAR *, LPSTR, LPSTR, LPVOID);
static HRESULT CALLBACK CC_enumDeviceFunc(LPGUID, LPSTR, LPSTR, LPD3DDEVICEDESC, LPD3DDEVICEDESC, LPVOID);
extern HWND gHWnd;
static HRESULT CALLBACK CC_EnumTextureFormatsCallback(LPDDPIXELFORMAT, LPVOID);

void CC_AvailVidMem(void)
{
	RenderContext *context = g_DDapi.context;
	DDSCAPS2 ddscaps;

	memset(&ddscaps, 0, sizeof(ddscaps));
	ddscaps.dwCaps = DDSCAPS_TEXTURE;
	g_DDapi.lpDD4->lpVtbl->GetAvailableVidMem(g_DDapi.lpDD4, &ddscaps,
	    &context->textureMemory, &context->freeTextureMemory);
}

void CC_AvailVidMemEx(const char *description)
{
	RenderContext *context = g_DDapi.context;
	DDSCAPS2 ddscaps;

	memset(&ddscaps, 0, sizeof(ddscaps));
	ddscaps.dwCaps = DDSCAPS_TEXTURE;
	g_DDapi.lpDD4->lpVtbl->GetAvailableVidMem(g_DDapi.lpDD4, &ddscaps,
	    &context->textureMemory, &context->freeTextureMemory);
}

BOOL CALLBACK CC_DDEnumCallback(GUID FAR *lpGuid, LPSTR lpDriverDesc, LPSTR lpDriverName, LPVOID lpContext)
{
	DeviceEnumeration *enumeration = lpContext;
	DDDevice *device = &enumeration->Device[enumeration->NumDevices];
	DDCAPS helCaps, ddCaps;
	LPDIRECTDRAW lpDD;

	if (DirectDrawCreate(lpGuid, &lpDD, NULL) < 0)
		return DDENUMRET_OK;
	memset(&ddCaps, 0, sizeof(ddCaps));
	ddCaps.dwSize = sizeof(ddCaps);
	memset(&helCaps, 0, sizeof(helCaps));
	helCaps.dwSize = sizeof(helCaps);
	if (lpDD->lpVtbl->GetCaps(lpDD, &ddCaps, &helCaps) < 0) {
		lpDD->lpVtbl->Release(lpDD);
		return DDENUMRET_OK;
	}
	if (!(ddCaps.ddsCaps.dwCaps & DDSCAPS_3DDEVICE)) {
		lpDD->lpVtbl->Release(lpDD);
		return DDENUMRET_OK;
	}
	if (!(ddCaps.dwCaps & DDCAPS_3D)) {
		lpDD->lpVtbl->Release(lpDD);
		return DDENUMRET_OK;
	}
	if (lpGuid && (ddCaps.dwCaps & DDCAPS_3D)) {
		LogFile("SECONDARY VidMemTotal: %d", ddCaps.dwVidMemTotal);
		if (ddCaps.dwVidMemTotal < 16000000) {
			lpDD->lpVtbl->Release(lpDD);
			return DDENUMRET_OK;
		}
		memcpy(&device->Guid, lpGuid, sizeof(GUID));
		memcpy(&device->Caps, &ddCaps, sizeof(DDCAPS));
		lstrcpy(device->Name, lpDriverName);
		device->bIsPrimary = FALSE;
		enumeration->NumDevices++;
	} else {
		LogFile("PRIMARY VidMemTotal: %d", ddCaps.dwVidMemTotal);
		memset(&device->Guid, 0, sizeof(GUID));
		memcpy(&device->Caps, &ddCaps, sizeof(DDCAPS));
		lstrcpy(device->Name, "Primary Device");
		device->bIsPrimary = TRUE;
		enumeration->NumDevices++;
	}
	lpDD->lpVtbl->Release(lpDD);
	if (enumeration->NumDevices >= MAX_DDDEVICES)
		return DDENUMRET_CANCEL;
	return DDENUMRET_OK;
}

int CC_Enum_DirectDrawDevices(int *NumDevices, DDDevice *Device)
{
	DeviceEnumeration enumeration;

	enumeration.NumDevices = 0;
	enumeration.Device = Device;
	if (DirectDrawEnumerate(CC_DDEnumCallback, &enumeration))
		return 0;
	*NumDevices = enumeration.NumDevices;
	return 1;
}

int CC_Create_DirectDrawObject(DrawAPI *api)
{
	api->bIsPrimary = api->lpGuid == NULL;
	if (DirectDrawCreate(api->lpGuid, &api->lpDD1, NULL))
		return 0;
	if (api->lpDD1->lpVtbl->QueryInterface(api->lpDD1, &IID_IDirectDraw4, (LPVOID *)&api->lpDD4))
		return 0;
	return 1;
}

int CC_Remember_WindowsMode(DrawAPI *api)
{
	DDSURFACEDESC2 ddsd;

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	if (api->lpDD4->lpVtbl->GetDisplayMode(api->lpDD4, &ddsd))
		return 0;
	api->WindowsDisplay.w = ddsd.dwWidth;
	api->WindowsDisplay.h = ddsd.dwHeight;
	api->WindowsDisplay.bpp = ddsd.ddpfPixelFormat.dwRGBBitCount;
	return 1;
}

static HRESULT CALLBACK CC_EnumDisplayModesCallback(LPDDSURFACEDESC2 pddsd, LPVOID lpContext)
{
	if (pddsd->dwWidth > 1024 || pddsd->dwHeight > 768)
		return DDENUMRET_OK;
	g_DDapi.Mode[g_DDapi.NumModes].w = pddsd->dwWidth;
	g_DDapi.Mode[g_DDapi.NumModes].h = pddsd->dwHeight;
	g_DDapi.Mode[g_DDapi.NumModes].bpp = pddsd->ddpfPixelFormat.dwRGBBitCount;
	g_DDapi.Mode[g_DDapi.NumModes].bThisDriverCanDo = FALSE;
	g_DDapi.NumModes++;
	if (g_DDapi.NumModes == D3DAPP_MAXMODES)
		return DDENUMRET_CANCEL;
	else
		return DDENUMRET_OK;
}

static int CC_CompareModes(const void *arg1, const void *arg2)
{
	const DisplayMode *lpMode1 = arg1, *lpMode2 = arg2;

	if (lpMode1->bpp > lpMode2->bpp)
		return -1;
	else if (lpMode2->bpp > lpMode1->bpp)
		return 1;
	else if (lpMode1->w > lpMode2->w)
		return -1;
	else if (lpMode2->w > lpMode1->w)
		return 1;
	else if (lpMode1->h > lpMode2->h)
		return -1;
	else if (lpMode2->h > lpMode1->h)
		return 1;
	else
		return 0;
}

int CC_Enum_DirectDrawModes(DrawAPI *api)
{
	int i, w, h;

	switch (g_CardResolution) {
	case CARDRES_640:
		w = 640;
		h = 480;
		break;
	case CARDRES_800:
		w = 800;
		h = 600;
		break;
	case CARDRES_1024:
		w = 1024;
		h = 768;
		break;
	default:
		return FALSE;
	}
	api->NumModes = 0;
	if (api->lpDD4->lpVtbl->EnumDisplayModes(api->lpDD4, 0, NULL, 0, CC_EnumDisplayModesCallback) != DD_OK)
		goto exit_with_error;
	qsort(api->Mode, api->NumModes, sizeof(DisplayMode), CC_CompareModes);
	api->CurrMode = 0;
	for (i = 0; i < api->NumModes; i++) {
		if (api->Mode[i].w == w && api->Mode[i].h == h && api->Mode[i].bpp == SCREEN_BPP) {
			api->CurrMode = i;
			memcpy(&api->ThisMode, &api->Mode[i], sizeof(DisplayMode));
			return TRUE;
		}
	}

exit_with_error:
	api->NumModes = 0;
	return FALSE;
}

int CC_BPPToDDBD(u32 bpp)
{
	switch (bpp) {
	case 1: return DDBD_1;
	case 2: return DDBD_2;
	case 4: return DDBD_4;
	case 8: return DDBD_8;
	case 16: return DDBD_16;
	case 24: return DDBD_24;
	case 32: return DDBD_32;
	default: return -1;
	}
}

int CC_SetDisplayMode(DrawAPI *api, int width, int height, int bits)
{
	api->ThisMode.w = width;
	api->ThisMode.h = height;
	api->ThisMode.bpp = bits;
	return !api->lpDD4->lpVtbl->SetDisplayMode(api->lpDD4, width, height, bits, 0, 0);
}

int CC_SetCoopLevel(DrawAPI *api, HWND hwnd, BOOL bFullscreen)
{
	if (bFullscreen) {
		if (api->lpDD4->lpVtbl->SetCooperativeLevel(api->lpDD4, hwnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN))
			return 0;
		api->bFullscreen = 1;
	} else {
		if (api->lpDD4->lpVtbl->SetCooperativeLevel(api->lpDD4, hwnd, DDSCL_NORMAL))
			return 0;
		api->bFullscreen = 0;
	}
	return 1;
}

HRESULT CC_GetSurfDesc(LPDDSURFACEDESC2 lpDDSurfDesc, LPDIRECTDRAWSURFACE4 lpDDSurf)
{
	memset(lpDDSurfDesc, 0, sizeof(DDSURFACEDESC2));
	lpDDSurfDesc->dwSize = sizeof(DDSURFACEDESC2);
	return lpDDSurf->lpVtbl->GetSurfaceDesc(lpDDSurf, lpDDSurfDesc);
}

int CC_ClearBuffers(DrawAPI *api)
{
	DDSURFACEDESC2 ddsd;
	DDBLTFX ddbltfx;
	RECT dst;

	if (api->lpFrontBuffer) {
		if (CC_GetSurfDesc(&ddsd, api->lpFrontBuffer) != DD_OK)
			return FALSE;
		memset(&ddbltfx, 0, sizeof(ddbltfx));
		ddbltfx.dwSize = sizeof(ddbltfx);
		SetRect(&dst, 0, 0, ddsd.dwWidth, ddsd.dwHeight);
		if (api->lpFrontBuffer->lpVtbl->Blt(api->lpFrontBuffer, &dst, NULL, NULL,
		    DDBLT_COLORFILL | DDBLT_WAIT, &ddbltfx) != DD_OK)
			return FALSE;
	}
	if (api->lpBackBuffer) {
		if (CC_GetSurfDesc(&ddsd, api->lpBackBuffer) != DD_OK)
			return FALSE;
		memset(&ddbltfx, 0, sizeof(ddbltfx));
		ddbltfx.dwSize = sizeof(ddbltfx);
		SetRect(&dst, 0, 0, ddsd.dwWidth, ddsd.dwHeight);
		if (api->lpBackBuffer->lpVtbl->Blt(api->lpBackBuffer, &dst, NULL, NULL,
		    DDBLT_COLORFILL | DDBLT_WAIT, &ddbltfx) != DD_OK)
			return FALSE;
	}
	return TRUE;
}

HRESULT CC_CreateSurface(DrawAPI *api, LPDDSURFACEDESC2 lpDDSurfDesc, LPDIRECTDRAWSURFACE4 FAR *lpDDSurface)
{
	HRESULT result;

	result = api->lpDD4->lpVtbl->CreateSurface(api->lpDD4, lpDDSurfDesc, lpDDSurface, NULL);
	CC_AvailVidMem();
	return result;
}

int CC_ScreenGetPixelDepth(DrawAPI *api)
{
	DDPIXELFORMAT ddpf;
	int r = 0, g = 0, b = 0;
	int i, m;

	if (!api->lpFrontBuffer)
		return 0;
	ddpf.dwSize = sizeof(ddpf);
	if (api->lpFrontBuffer->lpVtbl->GetPixelFormat(api->lpFrontBuffer, &ddpf) != DD_OK)
		return 565;
	for (i = 0, m = ddpf.dwRBitMask; i < 32; i++, m >>= 1) {
		if (m & 1)
			r++;
	}
	for (i = 0, m = ddpf.dwGBitMask; i < 32; i++, m >>= 1) {
		if (m & 1)
			g++;
	}
	for (i = 0, m = ddpf.dwBBitMask; i < 32; i++, m >>= 1) {
		if (m & 1)
			b++;
	}
	return r * 100 + g * 10 + b;
}

int CC_CreateBuffers(DrawAPI *api, HWND hwnd, int w, int h, int bpp, BOOL bFullscreen, BOOL bIsHardware)
{
	DDSURFACEDESC2 ddsd;
	DDSCAPS2 ddscaps;

	RELEASE(cc_lpClipper);
	RELEASE(api->lpBackBuffer);
	RELEASE(api->lpFrontBuffer);

	if (w < 64)
		w = 64;
	if (h < 64)
		h = 64;
	cc_szBuffers.width = w;
	cc_szBuffers.height = h;

	if (bFullscreen) {
		memset(&ddsd, 0, sizeof(ddsd));
		ddsd.dwSize = sizeof(ddsd);
		ddsd.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
		ddsd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_3DDEVICE | DDSCAPS_COMPLEX;
		ddsd.dwBackBufferCount = 1;
		if (bIsHardware)
			ddsd.ddsCaps.dwCaps |= DDSCAPS_VIDEOMEMORY;
		if (CC_CreateSurface(api, &ddsd, &api->lpFrontBuffer) != DD_OK)
			goto exit_with_error;
		ddscaps.dwCaps = DDSCAPS_BACKBUFFER;
		if (api->lpFrontBuffer->lpVtbl->GetAttachedSurface(api->lpFrontBuffer, &ddscaps, &api->lpBackBuffer) != DD_OK)
			goto exit_with_error;
		if (CC_GetSurfDesc(&ddsd, api->lpBackBuffer) != DD_OK)
			goto exit_with_error;
		api->bBackBufferInVideo = (ddsd.ddsCaps.dwCaps & DDSCAPS_VIDEOMEMORY) ? TRUE : FALSE;
	} else {
		memset(&ddsd, 0, sizeof(ddsd));
		ddsd.dwSize = sizeof(ddsd);
		ddsd.dwFlags = DDSD_CAPS;
		ddsd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
		if (api->lpDD4->lpVtbl->CreateSurface(api->lpDD4, &ddsd, &api->lpFrontBuffer, NULL) != DD_OK)
			goto exit_with_error;

		ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
		ddsd.dwWidth = w;
		ddsd.dwHeight = h;
		ddsd.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | DDSCAPS_3DDEVICE;
		if (bIsHardware)
			ddsd.ddsCaps.dwCaps |= DDSCAPS_VIDEOMEMORY;
		else
			ddsd.ddsCaps.dwCaps |= DDSCAPS_SYSTEMMEMORY;
		if (CC_CreateSurface(api, &ddsd, &api->lpBackBuffer) != DD_OK)
			goto exit_with_error;
		if (CC_GetSurfDesc(&ddsd, api->lpBackBuffer) != DD_OK)
			goto exit_with_error;
		api->bBackBufferInVideo = (ddsd.ddsCaps.dwCaps & DDSCAPS_VIDEOMEMORY) ? TRUE : FALSE;

		if (api->lpDD4->lpVtbl->CreateClipper(api->lpDD4, 0, &cc_lpClipper, NULL) != DD_OK)
			goto exit_with_error;
		if (cc_lpClipper->lpVtbl->SetHWnd(cc_lpClipper, 0, hwnd) != DD_OK)
			goto exit_with_error;
		if (api->lpFrontBuffer->lpVtbl->SetClipper(api->lpFrontBuffer, cc_lpClipper) != DD_OK)
			goto exit_with_error;
	}

	CC_ClearBuffers(api);
	gRGBBitsType = CC_ScreenGetPixelDepth(api);
	gTLSwitch = gRGBBitsType != RGB_565;
	CC_AvailVidMem();
	return TRUE;

exit_with_error:
	RELEASE(api->lpFrontBuffer);
	RELEASE(api->lpBackBuffer);
	RELEASE(cc_lpClipper);
	return FALSE;
}

static HRESULT CALLBACK CC_EnumZBufferCallback(LPDDPIXELFORMAT lpDDPixFmt, LPVOID lpContext)
{
	if (lpDDPixFmt->dwFlags == DDPF_ZBUFFER && lpDDPixFmt->dwZBufferBitDepth == SCREEN_BPP) {
		memcpy(lpContext, lpDDPixFmt, sizeof(DDPIXELFORMAT));
		s_ZBufferFound = 1;
		return D3DENUMRET_CANCEL;
	}
	return D3DENUMRET_OK;
}

int CC_CreateZBuffer(DrawAPI *api, int driver)
{
	RenderContext *context;
	DDPIXELFORMAT ddpfZBuffer;
	DDSURFACEDESC2 ddsd;

	s_ZBufferFound = 0;
	context = api->context;
	context->lpD3D->lpVtbl->EnumZBufferFormats(context->lpD3D, &context->Driver[driver].Guid,
	    CC_EnumZBufferCallback, &ddpfZBuffer);
	if (!s_ZBufferFound)
		return FALSE;
	if (ddpfZBuffer.dwSize != sizeof(DDPIXELFORMAT))
		return FALSE;

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
	ddsd.ddsCaps.dwCaps = DDSCAPS_ZBUFFER;
	ddsd.dwWidth = api->szClient.cx;
	ddsd.dwHeight = api->szClient.cy;
	memcpy(&ddsd.ddpfPixelFormat, &ddpfZBuffer, sizeof(DDPIXELFORMAT));
	if (context->Driver[driver].bIsHardware)
		ddsd.ddsCaps.dwCaps |= DDSCAPS_VIDEOMEMORY;
	else
		ddsd.ddsCaps.dwCaps |= DDSCAPS_SYSTEMMEMORY;
	if (api->lpDD4->lpVtbl->CreateSurface(api->lpDD4, &ddsd, &api->lpZBuffer, NULL) != DD_OK)
		return FALSE;
	if (api->lpBackBuffer->lpVtbl->AddAttachedSurface(api->lpBackBuffer, api->lpZBuffer) != DD_OK)
		goto exit_with_error;
	CC_AvailVidMem();
	return TRUE;

exit_with_error:
	RELEASE(api->lpZBuffer);
	return FALSE;
}

int CC_Create_Direct3D(DrawAPI *api)
{
	if (!api->context) {
		api->context = malloc(sizeof(RenderContext));
		memset(api->context, 0, sizeof(RenderContext));
	}
	if (api->lpDD4->lpVtbl->QueryInterface(api->lpDD4, &IID_IDirect3D3, (LPVOID *)&api->context->lpD3D) != DD_OK)
		return FALSE;
	return TRUE;
}

static HRESULT CALLBACK CC_enumDeviceFunc(LPGUID lpGuid, LPSTR lpDeviceDescription, LPSTR lpDeviceName,
	LPD3DDEVICEDESC lpHWDesc, LPD3DDEVICEDESC lpHELDesc, LPVOID lpContext)
{
	memcpy(&s_3dapi->Driver[s_3dapi->NumDrivers].Guid, lpGuid, sizeof(GUID));
	lstrcpy(s_3dapi->Driver[s_3dapi->NumDrivers].About, lpDeviceDescription);
	lstrcpy(s_3dapi->Driver[s_3dapi->NumDrivers].Name, lpDeviceName);

	if (lpHWDesc->dcmColorModel) {
		bDirect3DCapable = TRUE;
		s_3dapi->Driver[s_3dapi->NumDrivers].bIsHardware = TRUE;
		memcpy(&s_3dapi->Driver[s_3dapi->NumDrivers].Desc, lpHWDesc, sizeof(D3DDEVICEDESC));
	} else {
		s_3dapi->Driver[s_3dapi->NumDrivers].bIsHardware = FALSE;
		memcpy(&s_3dapi->Driver[s_3dapi->NumDrivers].Desc, lpHELDesc, sizeof(D3DDEVICEDESC));
	}

	s_3dapi->Driver[s_3dapi->NumDrivers].bDoesTextures =
	    (s_3dapi->Driver[s_3dapi->NumDrivers].Desc.dpcTriCaps.dwTextureCaps & D3DPTEXTURECAPS_PERSPECTIVE)
	    ? TRUE : FALSE;
	s_3dapi->Driver[s_3dapi->NumDrivers].bDoesZBuffer =
	    s_3dapi->Driver[s_3dapi->NumDrivers].Desc.dwDeviceZBufferBitDepth ? TRUE : FALSE;

	s_3dapi->Driver[s_3dapi->NumDrivers].dwMaxVertexCount = 0;
	s_3dapi->Driver[s_3dapi->NumDrivers].dwMaxBufferSize = 0;
	if (s_3dapi->Driver[s_3dapi->NumDrivers].Desc.dwFlags & D3DDD_MAXBUFFERSIZE)
		s_3dapi->Driver[s_3dapi->NumDrivers].dwMaxBufferSize =
		    s_3dapi->Driver[s_3dapi->NumDrivers].Desc.dwMaxBufferSize;
	if (s_3dapi->Driver[s_3dapi->NumDrivers].Desc.dwFlags & D3DDD_MAXVERTEXCOUNT)
		s_3dapi->Driver[s_3dapi->NumDrivers].dwMaxVertexCount =
		    s_3dapi->Driver[s_3dapi->NumDrivers].Desc.dwMaxVertexCount;

	s_3dapi->Driver[s_3dapi->NumDrivers].bCanDoWindow =
	    (s_3dapi->Driver[s_3dapi->NumDrivers].Desc.dwDeviceRenderBitDepth & CC_BPPToDDBD(g_DDapi.WindowsDisplay.bpp))
	    ? TRUE : FALSE;
	if (!g_DDapi.bIsPrimary)
		s_3dapi->Driver[s_3dapi->NumDrivers].bCanDoWindow = FALSE;

	s_3dapi->NumDrivers++;
	if (s_3dapi->NumDrivers == D3DAPP_MAXD3DDRIVERS)
		return D3DENUMRET_CANCEL;
	else
		return D3DENUMRET_OK;
}

int CC_Enum_Direct3DDevices(DrawAPI *api)
{
	s_3dapi = api->context;
	s_3dapi->NumDrivers = 0;
	if (s_3dapi->lpD3D->lpVtbl->EnumDevices(s_3dapi->lpD3D, CC_enumDeviceFunc, NULL) != D3D_OK)
		return FALSE;
	s_3dapi->CurrDriver = 0;
	return TRUE;
}

int CC_PickDriver(DrawAPI *api, int *driver, DWORD depths)
{
	int i, j;

	for (i = 0; i < api->context->NumDrivers; i++)
		if (api->context->Driver[i].Desc.dwDeviceRenderBitDepth & depths)
			break;
	if (i >= api->context->NumDrivers) {
		*driver = D3DAPP_BOGUS;
		return TRUE;
	}

	j = i;
	for (i = 0; i < api->context->NumDrivers; i++) {
		if (api->context->Driver[i].Desc.dwDeviceRenderBitDepth & depths) {
			if (api->context->Driver[i].bIsHardware && !api->context->Driver[j].bIsHardware)
				j = i;
			else if (api->context->Driver[i].bIsHardware == api->context->Driver[j].bIsHardware)
				if (api->context->Driver[i].Desc.dcmColorModel & D3DCOLOR_MONO &&
				    !(api->context->Driver[j].Desc.dcmColorModel & D3DCOLOR_MONO))
					j = i;
		}
	}
	if (j >= api->context->NumDrivers)
		*driver = D3DAPP_BOGUS;
	else
		*driver = j;
	return TRUE;
}

int CC_FilterDisplayModes(DrawAPI *api, int driver)
{
	int i;
	DWORD depths = api->context->Driver[driver].Desc.dwDeviceRenderBitDepth;

	for (i = 0; i < api->NumModes; i++) {
		api->Mode[i].bThisDriverCanDo = FALSE;
		if (!(CC_BPPToDDBD(api->Mode[i].bpp) & depths))
			continue;
		api->Mode[i].bThisDriverCanDo = TRUE;
	}
	api->ThisMode.bThisDriverCanDo = api->Mode[api->CurrMode].bThisDriverCanDo;
	return TRUE;
}

int CC_PickDisplayMode(DrawAPI *api, int *mode, DWORD depths)
{
	int i, j;

	for (i = 0; i < api->NumModes; i++)
		if (CC_BPPToDDBD(api->Mode[i].bpp) & depths)
			break;
	for (j = i; i < api->NumModes; i++) {
		if (!(CC_BPPToDDBD(api->Mode[i].bpp) & depths))
			continue;
		if (api->Mode[i].w == g_CardWidth && api->Mode[i].h == g_CardHeight && api->Mode[i].bpp == SCREEN_BPP) {
			j = i;
			break;
		}
	}
	if (j >= api->NumModes)
		*mode = D3DAPP_BOGUS;
	else
		*mode = j;
	return TRUE;
}

int CC_VerifyDriverAndMode(DrawAPI *api, int *lpdriver, int *lpmode)
{
	DWORD depths;
	int driver, i, mode;

	driver = *lpdriver;
	mode = *lpmode;

	if (mode == D3DAPP_WINDOWED && !api->bIsPrimary)
		goto exit_with_error;

	if (driver == D3DAPP_YOUDECIDE) {
		if (mode == D3DAPP_WINDOWED) {
			depths = CC_BPPToDDBD(api->WindowsDisplay.bpp);
			ATTEMPT(CC_PickDriver(api, &driver, depths));
			if (driver == D3DAPP_BOGUS)
				goto exit_with_error;
			goto ret_ok;
		} else if (mode == D3DAPP_YOUDECIDE) {
			if (api->bIsPrimary)
				depths = CC_BPPToDDBD(api->WindowsDisplay.bpp);
			else
				depths = 0;
			for (i = 0; i < api->NumModes; i++)
				depths |= CC_BPPToDDBD(api->Mode[i].bpp);
			ATTEMPT(CC_PickDriver(api, &driver, depths));
			if (driver == D3DAPP_BOGUS)
				goto exit_with_error;
		} else {
			depths = CC_BPPToDDBD(api->Mode[mode].bpp);
			ATTEMPT(CC_PickDriver(api, &driver, depths));
			if (driver == D3DAPP_BOGUS)
				goto exit_with_error;
			goto ret_ok;
		}
	}

	if (mode == D3DAPP_YOUDECIDE) {
		if (api->bIsPrimary &&
		    api->context->Driver[driver].Desc.dwDeviceRenderBitDepth & CC_BPPToDDBD(api->WindowsDisplay.bpp)) {
			mode = D3DAPP_WINDOWED;
			goto ret_ok;
		} else {
			ATTEMPT(CC_PickDisplayMode(api, &mode, api->context->Driver[driver].Desc.dwDeviceRenderBitDepth));
			if (mode == D3DAPP_BOGUS)
				goto exit_with_error;
			goto ret_ok;
		}
	}

	if (mode == D3DAPP_WINDOWED) {
		if (api->context->Driver[driver].Desc.dwDeviceRenderBitDepth & CC_BPPToDDBD(api->WindowsDisplay.bpp)) {
			goto ret_ok;
		} else {
			mode = D3DAPP_YOUDECIDE;
			ATTEMPT(CC_VerifyDriverAndMode(api, &driver, &mode));
			if (driver == D3DAPP_BOGUS)
				goto exit_with_error;
			goto ret_ok;
		}
	} else {
		if (api->context->Driver[driver].Desc.dwDeviceRenderBitDepth & CC_BPPToDDBD(api->Mode[mode].bpp)) {
			goto ret_ok;
		} else {
			mode = D3DAPP_YOUDECIDE;
			ATTEMPT(CC_VerifyDriverAndMode(api, &driver, &mode));
			if (driver == D3DAPP_BOGUS)
				goto exit_with_error;
			goto ret_ok;
		}
	}

ret_ok:
	*lpdriver = driver;
	*lpmode = mode;
	return TRUE;

exit_with_error:
	return FALSE;
}

void CC_GetClientWin(DrawAPI *api, HWND hwnd)
{
	RECT rc;

	if (!api->bFullscreen) {
		api->pClientOnPrimary.x = api->pClientOnPrimary.y = 0;
		ClientToScreen(hwnd, &api->pClientOnPrimary);
		GetClientRect(hwnd, &rc);
		api->szClient.cx = rc.right;
		api->szClient.cy = rc.bottom;
	} else {
		api->pClientOnPrimary.x = api->pClientOnPrimary.y = 0;
		api->szClient.cx = api->ThisMode.w;
		api->szClient.cy = api->ThisMode.h;
	}
}

static HRESULT CALLBACK CC_EnumTextureFormatsCallback(LPDDPIXELFORMAT lpddpfPixelFormat, LPVOID lpContext)
{
	RenderContext *context = g_DDapi.context;
	int *lpStartFormat = lpContext;
	DWORD m;
	int b, r, g, a, bits;

	if (!lpddpfPixelFormat)
		return DDENUMRET_OK;

	memset(&context->TextureFormat[context->NumTextureFormats], 0, sizeof(TexFormat));
	memcpy(&context->TextureFormat[context->NumTextureFormats].ddpf, lpddpfPixelFormat, sizeof(DDPIXELFORMAT));

	if (lpddpfPixelFormat->dwFlags & (DDPF_BUMPLUMINANCE | DDPF_BUMPDUDV))
		return DDENUMRET_OK;
	if (lpddpfPixelFormat->dwFlags & (DDPF_LUMINANCE | DDPF_ALPHA))
		return DDENUMRET_OK;
	if (lpddpfPixelFormat->dwFlags & (DDPF_FOURCC | DDPF_YUV))
		return DDENUMRET_OK;
	if (lpddpfPixelFormat->dwFlags & DDPF_PALETTEINDEXED8)
		return DDENUMRET_OK;
	if (lpddpfPixelFormat->dwFlags & DDPF_PALETTEINDEXED4)
		return DDENUMRET_OK;
	if (!(lpddpfPixelFormat->dwFlags & DDPF_RGB))
		return DDENUMRET_OK;

	context->TextureFormat[context->NumTextureFormats].bPalettized = FALSE;
	context->TextureFormat[context->NumTextureFormats].IndexBPP = 0;
	for (r = 0, m = lpddpfPixelFormat->dwRBitMask; !(m & 1); r++, m >>= 1)
		;
	for (r = 0; m & 1; r++, m >>= 1)
		;
	for (g = 0, m = lpddpfPixelFormat->dwGBitMask; !(m & 1); g++, m >>= 1)
		;
	for (g = 0; m & 1; g++, m >>= 1)
		;
	for (b = 0, m = lpddpfPixelFormat->dwBBitMask; !(m & 1); b++, m >>= 1)
		;
	for (b = 0; m & 1; b++, m >>= 1)
		;
	if (lpddpfPixelFormat->dwFlags & DDPF_ALPHAPIXELS) {
		for (a = 0, m = lpddpfPixelFormat->dwRGBAlphaBitMask; !(m & 1); a++, m >>= 1)
		;
		for (a = 0; m & 1; a++, m >>= 1)
			;
	} else
		a = 0;
	context->TextureFormat[context->NumTextureFormats].RedBPP = r;
	context->TextureFormat[context->NumTextureFormats].GreenBPP = g;
	context->TextureFormat[context->NumTextureFormats].BlueBPP = b;
	context->TextureFormat[context->NumTextureFormats].AlphaBPP = a;

	if (*lpStartFormat == -1)
		*lpStartFormat = context->NumTextureFormats;
	if (!context->TextureFormat[context->NumTextureFormats].bPalettized &&
	    !context->TextureFormat[context->NumTextureFormats].AlphaBPP) {
		bits = context->TextureFormat[context->NumTextureFormats].RedBPP * 100;
		bits += context->TextureFormat[context->NumTextureFormats].GreenBPP * 10;
		bits += context->TextureFormat[context->NumTextureFormats].BlueBPP;
		if (bits == gRGBBitsType)
			*lpStartFormat = context->NumTextureFormats;
	}
	context->NumTextureFormats++;
	return DDENUMRET_OK;
}

static int CC_FindAlphaFormat(RenderContext *context)
{
	int i;
	TexFormat *format;

	context->CurrAlphaFormat = -1;
	format = context->TextureFormat;
	for (i = 0; i < context->NumTextureFormats; i++, format++) {
		if (format->AlphaBPP) {
		if (format->AlphaBPP == 4 || context->CurrAlphaFormat == -1) {
			memcpy(&context->ThisAlphaFormat, format, sizeof(TexFormat));
			context->CurrAlphaFormat = i;
		}
		if (format->AlphaBPP == 1 || context->CurrAlphaFormat == -1)
			memcpy(&context->ThisAlpha1Format, format, sizeof(TexFormat));
	}
	}
	return TRUE;
}

int CC_EnumTextureFormats(DrawAPI *api)
{
	int StartFormat = -1;
	RenderContext *context = api->context;

	context->NumTextureFormats = 0;
	if (context->lpD3DDevice->lpVtbl->EnumTextureFormats(context->lpD3DDevice, CC_EnumTextureFormatsCallback,
	    &StartFormat) != D3D_OK)
		return FALSE;
	memcpy(&context->ThisTextureFormat, &context->TextureFormat[StartFormat], sizeof(TexFormat));
	context->CurrTextureFormat = StartFormat;
	CC_FindAlphaFormat(context);
	return TRUE;
}

int CC_CreateDevice(DrawAPI *api, int driver)
{
	RenderContext *context = api->context;

	RELEASE(context->lpD3DDevice);

	if (context->Driver[driver].bIsHardware && !api->bBackBufferInVideo)
		goto exit_with_error;

	context->CurrDriver = driver;
	memcpy(&context->ThisDriver, &context->Driver[driver], sizeof(D3DDriver));
	if (context->lpD3D->lpVtbl->CreateDevice(context->lpD3D, &context->Driver[driver].Guid, api->lpBackBuffer,
	    &context->lpD3DDevice, NULL) != D3D_OK)
		goto exit_with_error;
	context->CurrDriver = driver;
	context->NumTextureFormats = 0;
	if (context->Driver[driver].bDoesTextures) {
		ATTEMPT(CC_EnumTextureFormats(api));
	}
	return TRUE;

exit_with_error:
	RELEASE(context->lpD3DDevice);
	return FALSE;
}

int CC_CreateViewport(DrawAPI *api)
{
	RenderContext *context;
	D3DVIEWPORT2 vdData;

	if (!api->context)
		return FALSE;
	if (!api->context->lpD3D)
		return FALSE;
	if (!api->context->lpD3DDevice)
		return FALSE;

	context = api->context;
	memset(&vdData, 0, sizeof(vdData));
	vdData.dwSize = sizeof(vdData);
	vdData.dwWidth = api->szClient.cx;
	vdData.dwHeight = api->szClient.cy;
	vdData.dvClipX = -1.0f;
	vdData.dvClipWidth = 2.0f;
	vdData.dvClipY = 1.0f;
	vdData.dvClipHeight = 2.0f;
	vdData.dvMaxZ = 1.0f;
	if (context->lpD3D->lpVtbl->CreateViewport(context->lpD3D, &context->lpD3DViewport, NULL) != D3D_OK)
		return FALSE;
	if (context->lpD3DDevice->lpVtbl->AddViewport(context->lpD3DDevice, context->lpD3DViewport) != D3D_OK)
		return FALSE;
	if (context->lpD3DViewport->lpVtbl->SetViewport2(context->lpD3DViewport, &vdData) != D3D_OK)
		return FALSE;
	if (context->lpD3DDevice->lpVtbl->SetCurrentViewport(context->lpD3DDevice, context->lpD3DViewport) != D3D_OK)
		return FALSE;
	return TRUE;
}

int CC_Init_DirectDraw(DrawAPI *api)
{
	int driver, mode, w, h, i;

	LogFile("CC_Init_DirectDraw(): Begin");
	ATTEMPT(CC_Enum_DirectDrawDevices(&api->NumDevices, api->Device));

	api->CurrDevice = -1;
	if (!gScreenType) {
		for (i = 0; i < api->NumDevices; i++)
			if (api->Device[i].bIsPrimary)
				api->CurrDevice = i;
	} else
		api->CurrDevice = api->NumDevices - 1;
	if (api->CurrDevice < 0)
		goto exit_with_error;

	api->lpGuid = api->Device[api->CurrDevice].bIsPrimary ? NULL : &api->Device[api->CurrDevice].Guid;

	ATTEMPT(CC_Create_DirectDrawObject(api));
	ATTEMPT(CC_Remember_WindowsMode(api));
	ATTEMPT(CC_Enum_DirectDrawModes(api));
	ATTEMPT(CC_Create_Direct3D(api));
	ATTEMPT(CC_Enum_Direct3DDevices(api));

	switch (gScreenType) {
	case 0:
		driver = D3DAPP_YOUDECIDE;
		mode = D3DAPP_WINDOWED;
		break;
	default:
		driver = D3DAPP_YOUDECIDE;
		mode = api->CurrMode;
		break;
	}
	ATTEMPT(CC_VerifyDriverAndMode(api, &driver, &mode));

	CC_GetClientWin(api, gHWnd);
	if (mode == D3DAPP_WINDOWED) {
		w = api->szClient.cx;
		h = api->szClient.cy;
		ATTEMPT(CC_SetCoopLevel(api, gHWnd, FALSE));
		ATTEMPT(CC_CreateBuffers(api, gHWnd, w, h, D3DAPP_BOGUS, FALSE, api->context->Driver[driver].bIsHardware));
		if (!(api->context->Driver[driver].Desc.dwDeviceRenderBitDepth & CC_BPPToDDBD(api->Mode[api->CurrMode].bpp)))
			ATTEMPT(CC_PickDisplayMode(api, &api->CurrMode, api->context->Driver[driver].Desc.dwDeviceRenderBitDepth));
	} else {
		w = api->Mode[mode].w;
		h = api->Mode[mode].h;
		api->szClient.cx = w;
		api->szClient.cy = h;
		ATTEMPT(CC_SetCoopLevel(api, gHWnd, TRUE));
		ATTEMPT(CC_SetDisplayMode(api, w, h, api->Mode[mode].bpp));
		api->CurrMode = mode;
		ATTEMPT(CC_CreateBuffers(api, gHWnd, w, h, api->Mode[mode].bpp, TRUE,
		    api->context->Driver[driver].bIsHardware));
	}
	ATTEMPT(CC_CreateZBuffer(api, driver));
	ATTEMPT(CC_CreateDevice(api, driver));
	CC_CreateViewport(api);
	return TRUE;

exit_with_error:
	return FALSE;
}

int CC_CheckForD3D(void)
{
	DrawAPI *api = calloc(1, sizeof(DrawAPI));
	int i;

	ATTEMPT(CC_Enum_DirectDrawDevices(&api->NumDevices, api->Device));

	api->CurrDevice = -1;
	if (!gScreenType) {
		for (i = 0; i < api->NumDevices; i++)
			if (api->Device[i].bIsPrimary)
				api->CurrDevice = i;
	} else
		api->CurrDevice = api->NumDevices - 1;
	if (api->CurrDevice < 0)
		goto exit_with_error;

	api->lpGuid = api->Device[api->CurrDevice].bIsPrimary ? NULL : &api->Device[api->CurrDevice].Guid;

	ATTEMPT(CC_Create_DirectDrawObject(api));
	ATTEMPT(CC_Create_Direct3D(api));
	bDirect3DCapable = FALSE;
	ATTEMPT(CC_Enum_Direct3DDevices(api));
	if (!bDirect3DCapable)
		goto exit_with_error;

	if (api->context)
		RELEASE(api->context->lpD3D);
	RELEASE(api->lpDD4);
	RELEASE(api->lpDD1);
	free(api->context);
	free(api);
	return TRUE;

exit_with_error:
	if (api->context)
		RELEASE(api->context->lpD3D);
	RELEASE(api->lpDD4);
	RELEASE(api->lpDD1);
	free(api->context);
	free(api);
	return FALSE;
}

int CC_SetForMovie(DrawAPI *api)
{
	DDSURFACEDESC2 ddsd;
	int w, h;

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	if (api->lpFrontBuffer->lpVtbl->Lock(api->lpFrontBuffer, NULL, &ddsd, DDLOCK_WAIT, NULL) == DD_OK) {
		memset(ddsd.lpSurface, 0, ddsd.lPitch * ddsd.dwHeight);
		api->lpFrontBuffer->lpVtbl->Unlock(api->lpFrontBuffer, NULL);
	}
	RELEASE(cc_lpClipper);
	RELEASE(api->context->lpD3DViewport);
	RELEASE(api->context->lpD3DDevice);
	RELEASE(api->lpZBuffer);
	RELEASE(api->lpBackBuffer);
	RELEASE(api->lpFrontBuffer);

	w = api->Mode[api->CurrMode].w;
	h = api->Mode[api->CurrMode].h;
	api->szClient.cx = w;
	api->szClient.cy = h;
	ATTEMPT(CC_SetDisplayMode(api, w, h, api->Mode[api->CurrMode].bpp));

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	ddsd.dwFlags = DDSD_CAPS;
	ddsd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
	if (CC_CreateSurface(api, &ddsd, &api->lpFrontBuffer) != DD_OK)
		goto exit_with_error;
	return TRUE;

exit_with_error:
	RELEASE(api->lpFrontBuffer);
	RELEASE(cc_lpClipper);
	return FALSE;
}

int CC_SetForGame(DrawAPI *api)
{
	DDSURFACEDESC2 ddsd;
	int h, w;

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	if (api->lpFrontBuffer->lpVtbl->Lock(api->lpFrontBuffer, NULL, &ddsd, DDLOCK_WAIT, NULL) == DD_OK) {
		memset(ddsd.lpSurface, 0, ddsd.lPitch * ddsd.dwHeight);
		api->lpFrontBuffer->lpVtbl->Unlock(api->lpFrontBuffer, NULL);
	}
	RELEASE(cc_lpClipper);
	RELEASE(api->lpFrontBuffer);

	w = api->Mode[api->CurrMode].w;
	h = api->Mode[api->CurrMode].h;
	api->szClient.cx = w;
	api->szClient.cy = h;
	ATTEMPT(CC_SetDisplayMode(api, w, h, api->Mode[api->CurrMode].bpp));
	ATTEMPT(CC_CreateBuffers(api, gHWnd, w, h, api->Mode[api->CurrMode].bpp, TRUE,
	    api->context->ThisDriver.bIsHardware));
	ATTEMPT(CC_CreateZBuffer(api, api->context->CurrDriver));
	ATTEMPT(CC_CreateDevice(api, api->context->CurrDriver));
	CC_CreateViewport(api);
	return TRUE;

exit_with_error:
	return FALSE;
}

void CC_Release_DirectDraw(DrawAPI *api)
{
	HRESULT hr;
	RenderContext *context = api->context;

	if (api->lpDD4)
		api->lpDD4->lpVtbl->SetCooperativeLevel(api->lpDD4, gHWnd, DDSCL_NORMAL);
	if (context && context->lpD3DDevice)
		if (0 < (hr = context->lpD3DDevice->lpVtbl->Release(context->lpD3DDevice)))
			LogFile("\t\t***ERROR*** D3DDevice is still referenced.");
	LogFile("\t\t D3DDevice Released");
	RELEASE(api->lpBackBuffer);
	RELEASE(api->lpZBuffer);
	RELEASE(api->lpFrontBuffer);
	RELEASE(context->lpD3DViewport);
	RELEASE(context->lpD3D);
	if (api->lpDD4)
		if (0 < (hr = api->lpDD4->lpVtbl->Release(api->lpDD4)))
			LogFile("\t\t***ERROR*** DD4 is still referenced.");
	LogFile("\t\t DD4 Released");
	if (api->lpDD1)
		if (0 < (hr = api->lpDD1->lpVtbl->Release(api->lpDD1)))
			LogFile("\t\t***ERROR*** DD1 is still referenced.");
	LogFile("\t\t DD1 Released");
	RELEASE(cc_lpClipper);
}

static u16 *CC_TexToVRAM(Texture *texture, Pal16 *palette, u16 *dest, int level)
{
	int i, width, height;
	int count;
	u16 *colors;
	u8 *src;

	height = texture->size.height >> level;
	width = texture->size.width >> level;
	count = width * height;
	colors = palette->shade[MAX_SHADE];
	src = texture->mips[level];
	for (i = 0; i < count; i++)
		*dest++ = colors[*src++];
	return dest;
}

static LPDIRECTDRAWSURFACE4 CC_LoadTempSurface(LPDIRECTDRAW4 lpDD, LPDDPIXELFORMAT lpDDPixFmt,
	DWORD memoryflag, Texture *texture,
	Pal16 *palette, int level)
{
	LPDIRECTDRAWSURFACE4 surface;
	DDSURFACEDESC2 ddsd;

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
	ddsd.ddsCaps.dwCaps = memoryflag | DDSCAPS_TEXTURE;
	ddsd.dwHeight = texture->size.width >> level;
	ddsd.dwWidth = texture->size.height >> level;
	memcpy(&ddsd.ddpfPixelFormat, lpDDPixFmt, sizeof(DDPIXELFORMAT));
	if (g_DDapi.lpDD4->lpVtbl->CreateSurface(g_DDapi.lpDD4, &ddsd, &surface, NULL) != DD_OK)
		return NULL;
	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	if (surface->lpVtbl->Lock(surface, NULL, &ddsd, DDLOCK_WAIT, NULL) != DD_OK)
		return NULL;
	CC_TexToVRAM(texture, palette, ddsd.lpSurface, level);
	surface->lpVtbl->Unlock(surface, NULL);
	CC_AvailVidMem();
	return surface;
}

int CC_LoadD3DMipMap(Texture *bitmap, Pal16 *palette, int level)
{
	RenderContext *context;
	CardTexture *texture;
	DDSURFACEDESC2 ddsd;
	D3DMATERIAL material;
	LPDIRECTDRAWSURFACE4 lpSrcTextureSurf;
	LPDIRECT3DTEXTURE2 lpSrcTexture;

	lpSrcTexture = NULL;
	context = g_DDapi.context;
	texture = bitmap->mipmap[level];
	RELEASE(texture->surface);
	RELEASE(texture->texture);
	RELEASE(texture->material);
	memset(texture, 0, sizeof(*texture));
	lpSrcTextureSurf = CC_LoadTempSurface(g_DDapi.lpDD4, &context->ThisTextureFormat.ddpf, DDSCAPS_SYSTEMMEMORY,
	    bitmap, palette, level);
	if (!lpSrcTextureSurf)
		goto exit_with_error;
	if (lpSrcTextureSurf->lpVtbl->QueryInterface(lpSrcTextureSurf, &IID_IDirect3DTexture2,
	    (LPVOID *)&lpSrcTexture) != DD_OK)
		goto exit_with_error;
	if (CC_GetSurfDesc(&ddsd, lpSrcTextureSurf) != DD_OK)
		goto exit_with_error;
	ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
	ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_ALLOCONLOAD;
	if (g_DDapi.lpDD4->lpVtbl->CreateSurface(g_DDapi.lpDD4, &ddsd, &texture->surface, NULL) != DD_OK)
		goto exit_with_error;
	if (texture->surface->lpVtbl->QueryInterface(texture->surface, &IID_IDirect3DTexture2,
	    (LPVOID *)&texture->texture) != DD_OK)
		goto exit_with_error;
	if (texture->texture->lpVtbl->Load(texture->texture, lpSrcTexture) != DD_OK)
		goto exit_with_error;
	RELEASE(lpSrcTexture);
	RELEASE(lpSrcTextureSurf);
	if (context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3D->lpVtbl->CreateMaterial(context->lpD3D, &texture->material, NULL) != DD_OK)
		goto exit_with_error;
	memset(&material, 0, sizeof(material));
	material.dwSize = sizeof(material);
	material.diffuse.r = 0.5f;
	material.diffuse.g = 0.5f;
	material.diffuse.b = 0.5f;
	material.diffuse.a = 1.0f;
	material.ambient.r = 0.5f;
	material.ambient.g = 0.5f;
	material.ambient.b = 0.5f;
	material.ambient.a = 1.0f;
	material.specular.r = 1.0f;
	material.specular.g = 1.0f;
	material.specular.b = 1.0f;
	material.power = 0.0f;
	material.dwRampSize = 1;
	if (texture->material->lpVtbl->SetMaterial(texture->material, &material) != DD_OK)
		goto exit_with_error;
	if (texture->material->lpVtbl->GetHandle(texture->material, context->lpD3DDevice,
	    &texture->materialHandle) != DD_OK)
		goto exit_with_error;
	CC_AvailVidMem();
	return TRUE;
exit_with_error:
	RELEASE(texture->surface);
	RELEASE(texture->texture);
	RELEASE(texture->material);
	memset(texture, 0, sizeof(*texture));
	return FALSE;
}

CardTexture *CC_CreateLiquidVTex(void)
{
	RenderContext *context;
	D3DMATERIAL material;
	DDSURFACEDESC2 ddsd;
	CardTexture *texture;

	context = g_DDapi.context;
	texture = D6calloc(1, sizeof(CardTexture));

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
	ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_VIDEOMEMORY;
	ddsd.dwHeight = LIQUIDTEX_SIZE;
	ddsd.dwWidth = LIQUIDTEX_SIZE;
	memcpy(&ddsd.ddpfPixelFormat, &context->ThisTextureFormat.ddpf, sizeof(DDPIXELFORMAT));
	if (g_DDapi.lpDD4->lpVtbl->CreateSurface(g_DDapi.lpDD4, &ddsd, &texture->surface, NULL) != DD_OK)
		goto exit_with_error;
	cc_TexMemBytes += (LIQUIDTEX_SIZE * LIQUIDTEX_SIZE) * 2;
	if (texture->surface->lpVtbl->QueryInterface(texture->surface, &IID_IDirect3DTexture2,
	    (LPVOID *)&texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3D->lpVtbl->CreateMaterial(context->lpD3D, &texture->material, NULL) != DD_OK)
		goto exit_with_error;
	memset(&material, 0, sizeof(material));
	material.dwSize = sizeof(material);
	material.diffuse.r = 0.5f;
	material.diffuse.g = 0.5f;
	material.diffuse.b = 0.5f;
	material.diffuse.a = 1.0f;
	material.ambient.r = 0.5f;
	material.ambient.g = 0.5f;
	material.ambient.b = 0.5f;
	material.ambient.a = 1.0f;
	material.specular.r = 1.0f;
	material.specular.g = 1.0f;
	material.specular.b = 1.0f;
	material.power = 0.0f;
	material.dwRampSize = 1;
	if (texture->material->lpVtbl->SetMaterial(texture->material, &material) != DD_OK)
		goto exit_with_error;
	if (texture->material->lpVtbl->GetHandle(texture->material, context->lpD3DDevice,
	    &texture->materialHandle) != DD_OK)
		goto exit_with_error;
	CC_AvailVidMem();
	return texture;

exit_with_error:
	RELEASE(texture->surface);
	RELEASE(texture->texture);
	RELEASE(texture->material);
	free(texture);
	return NULL;
}

int CC_CreateD3DMipMap(Texture *bitmap, int level)
{
	RenderContext *context;
	CardTexture *texture;
	int side;
	D3DMATERIAL material;
	DDSURFACEDESC2 ddsd;

	context = g_DDapi.context;
	texture = bitmap->mipmap[level];
	RELEASE(texture->surface);
	RELEASE(texture->texture);
	RELEASE(texture->material);
	memset(texture, 0, sizeof(*texture));

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
	ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_VIDEOMEMORY;
	ddsd.dwHeight = WORLDTEX_SIZE >> level;
	ddsd.dwWidth = side = ddsd.dwHeight;
	memcpy(&ddsd.ddpfPixelFormat, &context->ThisTextureFormat.ddpf, sizeof(DDPIXELFORMAT));
	if (g_DDapi.lpDD4->lpVtbl->CreateSurface(g_DDapi.lpDD4, &ddsd, &texture->surface, NULL) != DD_OK)
		goto exit_with_error;
	cc_TexMemBytes += (side * side) * 2;
	if (texture->surface->lpVtbl->QueryInterface(texture->surface, &IID_IDirect3DTexture2,
	    (LPVOID *)&texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3D->lpVtbl->CreateMaterial(context->lpD3D, &texture->material, NULL) != DD_OK)
		goto exit_with_error;
	memset(&material, 0, sizeof(material));
	material.dwSize = sizeof(material);
	material.diffuse.r = 0.5f;
	material.diffuse.g = 0.5f;
	material.diffuse.b = 0.5f;
	material.diffuse.a = 1.0f;
	material.ambient.r = 0.5f;
	material.ambient.g = 0.5f;
	material.ambient.b = 0.5f;
	material.ambient.a = 1.0f;
	material.specular.r = 1.0f;
	material.specular.g = 1.0f;
	material.specular.b = 1.0f;
	material.power = 0.0f;
	material.dwRampSize = 1;
	if (texture->material->lpVtbl->SetMaterial(texture->material, &material) != DD_OK)
		goto exit_with_error;
	if (texture->material->lpVtbl->GetHandle(texture->material, context->lpD3DDevice,
	    &texture->materialHandle) != DD_OK)
		goto exit_with_error;
	CC_AvailVidMem();
	return TRUE;

exit_with_error:
	RELEASE(texture->surface);
	RELEASE(texture->texture);
	RELEASE(texture->material);
	memset(texture, 0, sizeof(*texture));
	return FALSE;
}

static int CC_NewLMapCacheItem(CardTexture *texture)
{
	RenderContext *context = g_DDapi.context;
	D3DMATERIAL material;
	DDSURFACEDESC2 ddsd;

	memset(texture, 0, sizeof(*texture));

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
	ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_VIDEOMEMORY;
	ddsd.dwHeight = LMAPTEX_SIZE;
	ddsd.dwWidth = LMAPTEX_SIZE;
	memcpy(&ddsd.ddpfPixelFormat, &context->ThisTextureFormat.ddpf, sizeof(DDPIXELFORMAT));
	if (g_DDapi.lpDD4->lpVtbl->CreateSurface(g_DDapi.lpDD4, &ddsd, &texture->surface, NULL) != DD_OK)
		goto exit_with_error;
	cc_TexMemBytes += (LMAPTEX_SIZE * LMAPTEX_SIZE) * 2;
	if (texture->surface->lpVtbl->QueryInterface(texture->surface, &IID_IDirect3DTexture2,
	    (LPVOID *)&texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3D->lpVtbl->CreateMaterial(context->lpD3D, &texture->material, NULL) != DD_OK)
		goto exit_with_error;
	memset(&material, 0, sizeof(material));
	material.dwSize = sizeof(material);
	material.diffuse.r = 0.5f;
	material.diffuse.g = 0.5f;
	material.diffuse.b = 0.5f;
	material.diffuse.a = 1.0f;
	material.ambient.r = 0.5f;
	material.ambient.g = 0.5f;
	material.ambient.b = 0.5f;
	material.ambient.a = 1.0f;
	material.specular.r = 1.0f;
	material.specular.g = 1.0f;
	material.specular.b = 1.0f;
	material.power = 0.0f;
	material.dwRampSize = 1;
	if (texture->material->lpVtbl->SetMaterial(texture->material, &material) != DD_OK)
		goto exit_with_error;
	if (texture->material->lpVtbl->GetHandle(texture->material, context->lpD3DDevice,
	    &texture->materialHandle) != DD_OK)
		goto exit_with_error;
	CC_AvailVidMem();
	return TRUE;

exit_with_error:
	RELEASE(texture->surface);
	RELEASE(texture->texture);
	RELEASE(texture->material);
	memset(texture, 0, sizeof(*texture));
	return FALSE;
}

int CC_CreateLMapCache(void)
{
	RenderContext *context = g_DDapi.context;
	LMapSlot *slots = context->lightCache;
	LMapSlot *slot;
	int i;

	for (i = 0; i < MAX_LMAPCACHE; i++) {
		slot = &slots[i];
		slot->owner = 0;
		slot->texture = malloc(sizeof(CardTexture));
		CC_NewLMapCacheItem(slot->texture);
	}
	context->lightMapIndex = 0;
	return TRUE;
}

int CC_ClearLMapCache(void)
{
	RenderContext *context = g_DDapi.context;
	LMapSlot *slots = context->lightCache;
	LMapSlot *slot;
	int i;

	for (i = 0; i < MAX_LMAPCACHE; i++) {
		slot = &slots[i];
		if (slot->owner) {
			slot->owner->slot = 0;
			slot->owner = 0;
		}
	}
	context->lightMapIndex = 0;
	return TRUE;
}

int CC_FreeLMapCache(void)
{
	RenderContext *context = g_DDapi.context;
	int i;
	LMapSlot *slot;

	for (i = 0; i < MAX_LMAPCACHE; i++) {
		slot = &context->lightCache[i];
		RELEASE(slot->texture->surface);
		RELEASE(slot->texture->texture);
		RELEASE(slot->texture->material);
		free(slot->texture);
		slot->texture = 0;
		slot->owner = 0;
	}
	context->lightMapIndex = 0;
	return TRUE;
}

CardTexture *CC_SetLMapCache(LightMap *map)
{
	RenderContext *context;
	u16 *pixels, *dest, *src;
	LMapSlot *slot;
	int y, x;
	DDSURFACEDESC2 ddsd;
	CardTexture *texture;

	if (map->slot)
		return map->slot->texture;
	if (map->height > LMAPTEX_SIZE || map->width > LMAPTEX_SIZE)
		return NULL;
	context = g_DDapi.context;
	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	if (context->staging[3]->lpVtbl->Lock(context->staging[3], NULL, &ddsd, DDLOCK_WAIT, NULL) != DD_OK)
		return NULL;
	pixels = ddsd.lpSurface;
	src = map->samples;
	for (y = 0; y < map->height; y++) {
		dest = &pixels[y * LMAPTEX_SIZE];
		for (x = 0; x < map->width; x++)
			*dest++ = *src++;
	}
	context->staging[3]->lpVtbl->Unlock(context->staging[3], NULL);
	slot = &context->lightCache[context->lightMapIndex++];
	if (context->lightMapIndex >= MAX_LMAPCACHE)
		context->lightMapIndex = 0;
	if (slot->owner)
		slot->owner->slot = 0;
	slot->owner = map;
	map->slot = slot;
	texture = slot->texture;
	if (texture->surface->lpVtbl->Blt(texture->surface, NULL, context->staging[3], NULL, DDBLT_ASYNC, NULL) != DD_OK)
		return NULL;
	return texture;
}

void CC_FreeMipStagingSurfaces(void)
{
	RenderContext *context = g_DDapi.context;
	int i;

	for (i = 0; i < MAX_LMAPCACHE; i++)
		RELEASE(context->staging[i]);
}

int CC_CreateMipStagingSurfaces(void)
{
	RenderContext *context = g_DDapi.context;
	DDSURFACEDESC2 ddsd;
	int i;

	for (i = 0; i < MIPLEVELS; i++) {
		memset(&ddsd, 0, sizeof(ddsd));
		ddsd.dwSize = sizeof(ddsd);
		ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
		ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_SYSTEMMEMORY;
		ddsd.dwWidth = ddsd.dwHeight = WORLDTEX_SIZE >> i;
		memcpy(&ddsd.ddpfPixelFormat, &context->ThisTextureFormat, sizeof(DDPIXELFORMAT));
		if (g_DDapi.lpDD4->lpVtbl->CreateSurface(g_DDapi.lpDD4, &ddsd, &context->staging[i], NULL) != DD_OK)
			return FALSE;
	}
	cc_TexMemBytes += (128 * 128 + 64 * 64 + 32 * 32 + 16 * 16) * 2;
	CC_AvailVidMem();
	return TRUE;
}

int CC_LoadMipStagingSurface(Texture *texture, Pal16 *palette, int level)
{
	DDSURFACEDESC2 ddsd;
	const u8 *src;
	RenderContext *context = g_DDapi.context;
	const u16 *colors;
	u16 *dest;
	int i, height, width, count;
	LPDIRECTDRAWSURFACE4 surface;

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	surface = context->staging[level];
	if (surface->lpVtbl->Lock(surface, NULL, &ddsd, DDLOCK_WAIT, NULL) != DD_OK)
		return FALSE;
	height = texture->size.height >> level;
	width = texture->size.width >> level;
	count = width * height;
	colors = palette->shade[MAX_SHADE];
	dest = ddsd.lpSurface;
	src = texture->mips[level];
	i = 0;
	for (; i < count; i++)
		*dest++ = colors[*src++];
	context->staging[level]->lpVtbl->Unlock(context->staging[level], NULL);
	return TRUE;
}

int CC_CopyMipMap(Texture *texture, Pal16 *palette, int level)
{
	RenderContext *context = g_DDapi.context;
	CardTexture *target = texture->mipmap[level];

	CC_LoadMipStagingSurface(texture, palette, level);
	if (target->surface->lpVtbl->Blt(target->surface, NULL, context->staging[level], NULL, DDBLT_ASYNC, NULL) != DD_OK)
		return FALSE;
	return TRUE;
}

int CC_LoadLMapStagingSurface(LightMap *map)
{
	RenderContext *context;
	DDSURFACEDESC2 ddsd;
	u16 *src, *pixels, *dest;
	int x, y;

	if (map->height > LMAPTEX_SIZE || map->width > LMAPTEX_SIZE)
		return TRUE;
	context = g_DDapi.context;
	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	if (context->staging[3]->lpVtbl->Lock(context->staging[3], NULL, &ddsd, DDLOCK_WAIT, NULL) != DD_OK)
		return FALSE;
	pixels = ddsd.lpSurface;
	src = map->samples;
	for (y = 0; y < map->height; y++) {
		dest = &pixels[y * LMAPTEX_SIZE];
		for (x = 0; x < map->width; x++)
			*dest++ = *src++;
	}
	context->staging[3]->lpVtbl->Unlock(context->staging[3], NULL);
	return TRUE;
}

void CC_LoadBSPLightMap(void)
{
}

void CC_ScaleCopyTexture2Alpha_CA(u16 *dest, int *size, u16 *palette, Bitmap *bitmap)
{
	int y, x, sy, sx;
	float scaledGreen, average, scaledBlue, scaledRed, fy, stepY, intensity;
	float fx, stepX;
	u8 *source;
	u16 green, alpha, color, blue, red;

	stepX = (float)bitmap->size.width / size[0];
	stepY = (float)bitmap->size.height / size[1];
	fy = 0.0f;
	for (y = 0; y < size[1]; fy += stepY, y++) {
		sy = (int)floor(fy + 0.5f);
		fx = 0.0f;
		for (x = 0; x < size[0]; x++, fx += stepX) {
			sx = (int)floor(fx + 0.5f);
			source = bitmap->surface + sy * bitmap->size.width + sx;
			color = palette[*source];
			if (gRGBBitsType == RGB_565) {
				blue = (color & BLUE565_MASK) >> 1;
				green = (color & GREEN565_MASK) >> 7;
				red = (color & RED565_MASK) >> 12;
			} else {
				blue = (color & BLUE555_MASK) >> 1;
				green = (color & GREEN555_MASK) >> 6;
				red = (color & RED555_MASK) >> 11;
			}
			if (*source) {
				intensity = *source;
				scaledRed = intensity * red / 256.0f;
				scaledGreen = intensity * green / 256.0f;
				scaledBlue = intensity * blue / 256.0f;
				average = (scaledRed + scaledGreen + scaledBlue) / 3.0f;
				alpha = (u16)average;
				color = (alpha << 12) | (red << 8) | (green << 4) | blue;
			} else {
				color = 0;
			}
			*dest++ = color;
		}
	}
}

void CC_ScaleCopyTexture2Alpha_CA2(u16 *dest, int *size, u16 *palette, Bitmap *bitmap, int brightness)
{
	int sy, y, sx, x;
	u8 *source;
	u16 alpha, red, color, blue, green;
	float stepY, scaledRed, intensity, stepX, scaledGreen, average;
	float scaledBlue, fy, fx;

	stepX = (float)bitmap->size.width / size[0];
	stepY = (float)bitmap->size.height / size[1];
	fy = 0.0f;
	for (y = 0; y < size[1]; fy += stepY, y++) {
		sy = (int)floor(fy + 0.5f);
		fx = 0.0f;
		for (x = 0; x < size[0]; x++, fx += stepX) {
			sx = (int)floor(fx + 0.5f);
			source = bitmap->surface + sy * bitmap->size.width + sx;
			color = palette[*source];
			if (gRGBBitsType == RGB_565) {
				blue = (color & BLUE565_MASK) >> 1;
				green = (color & GREEN565_MASK) >> 7;
				red = (color & RED565_MASK) >> 12;
			} else {
				blue = (color & BLUE555_MASK) >> 1;
				green = (color & GREEN555_MASK) >> 6;
				red = (color & RED555_MASK) >> 11;
			}
			if (*source) {
				intensity = brightness;
				scaledRed = intensity * red / 256.0f;
				scaledGreen = intensity * green / 256.0f;
				scaledBlue = intensity * blue / 256.0f;
				average = (scaledRed + scaledGreen + scaledBlue) / 3.0f;
				alpha = (u16)average;
				color = (alpha << 12) | (red << 8) | (green << 4) | blue;
			} else {
				color = 0;
			}
			*dest++ = color;
		}
	}
}

void CC_ScaleCopyTexture2Alpha(u16 *dest, int *size, u16 *palette, Bitmap *bitmap)
{
	float stepY, fy, stepX, fx;
	u8 *source;
	int x, y, sy, sx;
	u16 color;

	stepX = (float)bitmap->size.width / size[0];
	stepY = (float)bitmap->size.height / size[1];
	fy = 0.0f;
	for (y = 0; y < size[1]; fy += stepY, y++) {
		sy = (int)floor(fy + 0.5f);
		fx = 0.0f;
		for (x = 0; x < size[0]; x++, fx += stepX) {
			sx = (int)floor(fx + 0.5f);
			source = bitmap->surface + sy * bitmap->size.width + sx;
			color = palette[*source];
			if (gRGBBitsType == RGB_565) {
				color = (color & BLUE565_MASK) |
				    (((color & GREEN565_MASK) >> 6) << 5) |
				    ((color & RED565_MASK) >> 1);
			}
			if (*source)
				color |= 0x8000;
			else
				color = 0;
			*dest++ = color;
		}
	}
}

void CC_ScaleCopyTexture2Alpha444(u16 *dest, int *size, Alpha *bitmap)
{
	u8 *opacity;
	int x, sy, y, sx;
	u16 *pixel, red, green, alpha, blue;
	float stepX, stepY, fx, fy;

	stepX = (float)bitmap->width / size[0];
	stepY = (float)bitmap->height / size[1];
	fy = 0.0f;
	for (y = 0; y < size[1]; fy += stepY, y++) {
		sy = (int)floor(fy + 0.5f);
		fx = 0.0f;
		for (x = 0; x < size[0]; x++, fx += stepX) {
			sx = (int)floor(fx + 0.5f);
			pixel = bitmap->color + sy * bitmap->width + sx;
			opacity = bitmap->alpha + sy * bitmap->width + sx;
			alpha = *opacity >> 1;
			alpha = 15 - alpha;
			red = *pixel >> 12;
			green = (*pixel & GREEN565_MASK) >> 7;
			blue = (*pixel & BLUE565_MASK) >> 1;
			*dest++ = (alpha << 12) | (red << 8) | (green << 4) | blue;
		}
	}
}

void CC_ScaleCopyTexture(u16 *dest, int *size, u16 *palette, Bitmap *bitmap)
{
	float stepY;
	float fy;
	float stepX;
	float fx;
	int x, y, sy, sx;

	stepX = (float)bitmap->size.width / size[0];
	stepY = (float)bitmap->size.height / size[1];
	fy = 0.0f;
	for (y = 0; y < size[1]; y++, fy += stepY) {
		sy = (int)floor(fy + 0.5f);
		fx = 0.0f;
		for (x = 0; x < size[0]; x++, fx += stepX) {
			sx = (int)floor(fx + 0.5f);
			*dest++ = palette[*(bitmap->surface + sy * bitmap->size.width + sx)];
		}
	}
}

int CC_CreateAnimTexture(Bitmap *bitmap, CardTexture *texture, float scale)
{
	u16 *palette, *pixels;
	DDSURFACEDESC2 ddsd;
	RenderContext *context;
	DDCOLORKEY ddck;
	D3DMATERIAL material;
	int i, size[2], count;

	context = g_DDapi.context;
	memset(texture, 0, sizeof(*texture));
	palette = bitmap->palette->shade[MAX_SHADE];
	CC_GetVidSize(bitmap->size.width, bitmap->size.height, size, scale);

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT | DDSD_CKSRCBLT;
	ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_VIDEOMEMORY;
	ddsd.dwWidth = size[0];
	ddsd.dwHeight = size[1];
	memcpy(&ddsd.ddpfPixelFormat, &context->ThisAlpha1Format.ddpf, sizeof(DDPIXELFORMAT));
	ddsd.ddckCKSrcBlt.dwColorSpaceLowValue = palette[0];
	ddsd.ddckCKSrcBlt.dwColorSpaceHighValue = palette[0];
	if (g_DDapi.lpDD4->lpVtbl->CreateSurface(g_DDapi.lpDD4, &ddsd, &texture->surface, NULL) != DD_OK)
		goto exit_with_error;
	cc_TexMemBytes += (size[0] * size[1]) * 2;
	texture->width = size[0];
	texture->height = size[1];
	texture->uScale = (float)texture->width / bitmap->size.width;
	texture->vScale = (float)texture->height / bitmap->size.height;
	if (texture->surface->lpVtbl->QueryInterface(texture->surface, &IID_IDirect3DTexture2,
	    (LPVOID *)&texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3D->lpVtbl->CreateMaterial(context->lpD3D, &texture->material, NULL) != DD_OK)
		goto exit_with_error;
	memset(&material, 0, sizeof(material));
	material.dwSize = sizeof(material);
	material.diffuse.r = 0.5f;
	material.diffuse.g = 0.5f;
	material.diffuse.b = 0.5f;
	material.diffuse.a = 1.0f;
	material.ambient.r = 0.5f;
	material.ambient.g = 0.5f;
	material.ambient.b = 0.5f;
	material.ambient.a = 1.0f;
	material.specular.r = 1.0f;
	material.specular.g = 1.0f;
	material.specular.b = 1.0f;
	material.power = 0.0f;
	material.dwRampSize = 1;
	if (texture->material->lpVtbl->SetMaterial(texture->material, &material) != DD_OK)
		goto exit_with_error;
	if (texture->material->lpVtbl->GetHandle(texture->material, context->lpD3DDevice,
	    &texture->materialHandle) != DD_OK)
		goto exit_with_error;
	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	if (texture->surface->lpVtbl->Lock(texture->surface, NULL, &ddsd, DDLOCK_WAIT, NULL) != DD_OK)
		goto exit_with_error;
	count = size[0] * size[1];
	pixels = ddsd.lpSurface;
	for (i = 0; i < count; i++)
		*pixels++ = 0;
	CC_ScaleCopyTexture2Alpha(ddsd.lpSurface, size, palette, bitmap);
	texture->surface->lpVtbl->Unlock(texture->surface, NULL);
	ddck.dwColorSpaceLowValue = palette[0];
	ddck.dwColorSpaceHighValue = palette[0];
	texture->surface->lpVtbl->SetColorKey(texture->surface, DDCKEY_SRCBLT, &ddck);
	CC_AvailVidMem();
	return TRUE;

exit_with_error:
	RELEASE(texture->surface);
	RELEASE(texture->texture);
	RELEASE(texture->material);
	memset(texture, 0, sizeof(*texture));
	return FALSE;
}

int CC_Create_CA_AnimTexture(Bitmap *bitmap, CardTexture *texture, float scale)
{
	DDSURFACEDESC2 ddsd;
	RenderContext *context;
	u16 *pixels, *palette;
	D3DMATERIAL material;
	int i, size[2], count;

	context = g_DDapi.context;
	memset(texture, 0, sizeof(*texture));
	palette = bitmap->palette->shade[MAX_SHADE];
	CC_GetVidSize(bitmap->size.width, bitmap->size.height, size, scale);

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
	ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_VIDEOMEMORY;
	ddsd.dwWidth = size[0];
	ddsd.dwHeight = size[1];
	memcpy(&ddsd.ddpfPixelFormat, &context->ThisAlphaFormat.ddpf, sizeof(DDPIXELFORMAT));
	if (g_DDapi.lpDD4->lpVtbl->CreateSurface(g_DDapi.lpDD4, &ddsd, &texture->surface, NULL) != DD_OK)
		goto exit_with_error;
	cc_TexMemBytes += (size[0] * size[1]) * 2;
	texture->width = size[0];
	texture->height = size[1];
	texture->uScale = (float)texture->width / bitmap->size.width;
	texture->vScale = (float)texture->height / bitmap->size.height;
	texture->format = CARDTEX_CA;
	if (texture->surface->lpVtbl->QueryInterface(texture->surface, &IID_IDirect3DTexture2,
	    (LPVOID *)&texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3D->lpVtbl->CreateMaterial(context->lpD3D, &texture->material, NULL) != DD_OK)
		goto exit_with_error;
	memset(&material, 0, sizeof(material));
	material.dwSize = sizeof(material);
	material.diffuse.r = 0.5f;
	material.diffuse.g = 0.5f;
	material.diffuse.b = 0.5f;
	material.diffuse.a = 1.0f;
	material.ambient.r = 0.5f;
	material.ambient.g = 0.5f;
	material.ambient.b = 0.5f;
	material.ambient.a = 1.0f;
	material.specular.r = 1.0f;
	material.specular.g = 1.0f;
	material.specular.b = 1.0f;
	material.power = 0.0f;
	material.dwRampSize = 1;
	if (texture->material->lpVtbl->SetMaterial(texture->material, &material) != DD_OK)
		goto exit_with_error;
	if (texture->material->lpVtbl->GetHandle(texture->material, context->lpD3DDevice,
	    &texture->materialHandle) != DD_OK)
		goto exit_with_error;
	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	if (texture->surface->lpVtbl->Lock(texture->surface, NULL, &ddsd, DDLOCK_WAIT, NULL) != DD_OK)
		goto exit_with_error;
	pixels = ddsd.lpSurface;
	count = size[0] * size[1];
	for (i = 0; i < count; i++)
		*pixels++ = 0;
	CC_ScaleCopyTexture2Alpha_CA(ddsd.lpSurface, size, palette, bitmap);
	texture->surface->lpVtbl->Unlock(texture->surface, NULL);
	CC_AvailVidMem();
	return TRUE;

exit_with_error:
	RELEASE(texture->surface);
	RELEASE(texture->texture);
	RELEASE(texture->material);
	memset(texture, 0, sizeof(*texture));
	return FALSE;
}

int CC_CreatePartTexture(Bitmap *bitmap, int *size, CardTexture *texture)
{
	DDCOLORKEY ddck;
	DDSURFACEDESC2 ddsd;
	RenderContext *context;
	int i, count;
	u16 *palette, *pixels;
	D3DMATERIAL material;

	context = g_DDapi.context;
	memset(texture, 0, sizeof(*texture));
	palette = bitmap->palette->shade[MAX_SHADE];

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT | DDSD_CKSRCBLT;
	ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_VIDEOMEMORY;
	ddsd.dwWidth = size[0];
	ddsd.dwHeight = size[1];
	memcpy(&ddsd.ddpfPixelFormat, &context->ThisAlpha1Format.ddpf, sizeof(DDPIXELFORMAT));
	ddsd.ddckCKSrcBlt.dwColorSpaceLowValue = palette[0];
	ddsd.ddckCKSrcBlt.dwColorSpaceHighValue = palette[0];
	if (g_DDapi.lpDD4->lpVtbl->CreateSurface(g_DDapi.lpDD4, &ddsd, &texture->surface, NULL) != DD_OK)
		goto exit_with_error;
	cc_TexMemBytes += (size[0] * size[1]) * 2;
	texture->width = size[0];
	texture->height = size[1];
	texture->uScale = (float)texture->width / bitmap->size.width;
	texture->vScale = (float)texture->height / bitmap->size.height;
	if (texture->surface->lpVtbl->QueryInterface(texture->surface, &IID_IDirect3DTexture2,
	    (LPVOID *)&texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3D->lpVtbl->CreateMaterial(context->lpD3D, &texture->material, NULL) != DD_OK)
		goto exit_with_error;
	memset(&material, 0, sizeof(material));
	material.dwSize = sizeof(material);
	material.diffuse.r = 0.5f;
	material.diffuse.g = 0.5f;
	material.diffuse.b = 0.5f;
	material.diffuse.a = 1.0f;
	material.ambient.r = 0.5f;
	material.ambient.g = 0.5f;
	material.ambient.b = 0.5f;
	material.ambient.a = 1.0f;
	material.specular.r = 1.0f;
	material.specular.g = 1.0f;
	material.specular.b = 1.0f;
	material.power = 0.0f;
	material.dwRampSize = 1;
	if (texture->material->lpVtbl->SetMaterial(texture->material, &material) != DD_OK)
		goto exit_with_error;
	if (texture->material->lpVtbl->GetHandle(texture->material, context->lpD3DDevice,
	    &texture->materialHandle) != DD_OK)
		goto exit_with_error;
	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	if (texture->surface->lpVtbl->Lock(texture->surface, NULL, &ddsd, DDLOCK_WAIT, NULL) != DD_OK)
		goto exit_with_error;
	count = size[0] * size[1];
	pixels = ddsd.lpSurface;
	for (i = 0; i < count; i++)
		*pixels++ = 0;
	CC_ScaleCopyTexture2Alpha(ddsd.lpSurface, size, palette, bitmap);
	texture->surface->lpVtbl->Unlock(texture->surface, NULL);
	ddck.dwColorSpaceLowValue = palette[0];
	ddck.dwColorSpaceHighValue = palette[0];
	texture->surface->lpVtbl->SetColorKey(texture->surface, DDCKEY_SRCBLT, &ddck);
	CC_AvailVidMem();
	return TRUE;

exit_with_error:
	RELEASE(texture->surface);
	RELEASE(texture->texture);
	RELEASE(texture->material);
	memset(texture, 0, sizeof(*texture));
	return FALSE;
}

int CC_UpdatePartTexture(Bitmap *bitmap, CardTexture *texture)
{
	DDSURFACEDESC2 ddsd;
	int size[2];

	if (!texture->surface || !texture->texture)
		goto exit_with_error;
	size[0] = texture->width;
	size[1] = texture->height;
	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	if (texture->surface->lpVtbl->Lock(texture->surface, NULL, &ddsd, DDLOCK_WAIT, NULL) != DD_OK)
		goto exit_with_error;
	CC_ScaleCopyTexture2Alpha(ddsd.lpSurface, size, bitmap->palette->shade[MAX_SHADE], bitmap);
	texture->surface->lpVtbl->Unlock(texture->surface, NULL);
	return TRUE;
exit_with_error:
	return FALSE;
}

int CC_InitAlphaTex(Alpha *bitmap, int *size)
{
	CardTexture *texture;
	DDSURFACEDESC2 ddsd;
	RenderContext *context;
	D3DMATERIAL material;

	context = g_DDapi.context;
	texture = bitmap->texture;
	memset(texture, 0, sizeof(*texture));

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
	ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_VIDEOMEMORY;
	ddsd.dwWidth = size[0];
	ddsd.dwHeight = size[1];
	memcpy(&ddsd.ddpfPixelFormat, &context->ThisAlphaFormat.ddpf, sizeof(DDPIXELFORMAT));
	if (g_DDapi.lpDD4->lpVtbl->CreateSurface(g_DDapi.lpDD4, &ddsd, &texture->surface, NULL) != DD_OK)
		goto exit_with_error;
	cc_TexMemBytes += (size[0] * size[1]) * 2;
	texture->width = size[0];
	texture->height = size[1];
	texture->uScale = (float)texture->width / bitmap->width;
	texture->vScale = (float)texture->height / bitmap->height;
	if (texture->surface->lpVtbl->QueryInterface(texture->surface, &IID_IDirect3DTexture2,
	    (LPVOID *)&texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3D->lpVtbl->CreateMaterial(context->lpD3D, &texture->material, NULL) != DD_OK)
		goto exit_with_error;
	memset(&material, 0, sizeof(material));
	material.dwSize = sizeof(material);
	material.diffuse.r = 0.5f;
	material.diffuse.g = 0.5f;
	material.diffuse.b = 0.5f;
	material.diffuse.a = 1.0f;
	material.ambient.r = 0.5f;
	material.ambient.g = 0.5f;
	material.ambient.b = 0.5f;
	material.ambient.a = 1.0f;
	material.specular.r = 1.0f;
	material.specular.g = 1.0f;
	material.specular.b = 1.0f;
	material.power = 0.0f;
	material.dwRampSize = 1;
	if (texture->material->lpVtbl->SetMaterial(texture->material, &material) != DD_OK)
		goto exit_with_error;
	if (texture->material->lpVtbl->GetHandle(texture->material, context->lpD3DDevice,
	    &texture->materialHandle) != DD_OK)
		goto exit_with_error;
	CC_AvailVidMem();
	return TRUE;

exit_with_error:
	RELEASE(texture->surface);
	RELEASE(texture->texture);
	RELEASE(texture->material);
	memset(texture, 0, sizeof(*texture));
	return FALSE;
}

void CC_CopyBMP2VTEX(Bitmap *bitmap, CardTexture *texture, int brightness)
{
	int size[2], i, count;
	DDSURFACEDESC2 ddsd;
	u16 *pixels, *palette;

	if (!texture || !texture->surface)
		return;
	palette = bitmap->palette->shade[MAX_SHADE];
	size[0] = texture->width;
	size[1] = texture->height;
	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	if (texture->surface->lpVtbl->Lock(texture->surface, NULL, &ddsd, DDLOCK_WAIT, NULL) != DD_OK)
		return;
	count = size[0] * size[1];
	pixels = ddsd.lpSurface;
	for (i = 0; i < count; i++)
		*pixels++ = 0;
	CC_ScaleCopyTexture2Alpha_CA2(ddsd.lpSurface, size, palette, bitmap, brightness);
	texture->surface->lpVtbl->Unlock(texture->surface, NULL);
}

int CC_CreateBlankTexture(int width, int height, CardTexture *texture)
{
	RenderContext *context = g_DDapi.context;
	D3DMATERIAL material;
	DDSURFACEDESC2 ddsd;

	memset(texture, 0, sizeof(*texture));

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
	ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_VIDEOMEMORY;
	ddsd.dwWidth = width;
	ddsd.dwHeight = height;
	memcpy(&ddsd.ddpfPixelFormat, &context->ThisAlphaFormat.ddpf, sizeof(DDPIXELFORMAT));
	if (g_DDapi.lpDD4->lpVtbl->CreateSurface(g_DDapi.lpDD4, &ddsd, &texture->surface, NULL) != DD_OK)
		goto exit_with_error;
	cc_TexMemBytes += (width * height) * 2;
	texture->width = width;
	texture->height = height;
	texture->uScale = 1.0f;
	texture->vScale = 1.0f;
	texture->format = CARDTEX_CA;
	if (texture->surface->lpVtbl->QueryInterface(texture->surface, &IID_IDirect3DTexture2,
	    (LPVOID *)&texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3D->lpVtbl->CreateMaterial(context->lpD3D, &texture->material, NULL) != DD_OK)
		goto exit_with_error;
	memset(&material, 0, sizeof(material));
	material.dwSize = sizeof(material);
	material.diffuse.r = 0.5f;
	material.diffuse.g = 0.5f;
	material.diffuse.b = 0.5f;
	material.diffuse.a = 1.0f;
	material.ambient.r = 0.5f;
	material.ambient.g = 0.5f;
	material.ambient.b = 0.5f;
	material.ambient.a = 1.0f;
	material.specular.r = 1.0f;
	material.specular.g = 1.0f;
	material.specular.b = 1.0f;
	material.power = 0.0f;
	material.dwRampSize = 1;
	if (texture->material->lpVtbl->SetMaterial(texture->material, &material) != DD_OK)
		goto exit_with_error;
	if (texture->material->lpVtbl->GetHandle(texture->material, context->lpD3DDevice,
	    &texture->materialHandle) != DD_OK)
		goto exit_with_error;
	CC_AvailVidMem();
	return TRUE;

exit_with_error:
	RELEASE(texture->surface);
	RELEASE(texture->texture);
	RELEASE(texture->material);
	memset(texture, 0, sizeof(*texture));
	return FALSE;
}

CardTexture *CC_CreateTextureFromBMP(Bitmap *bitmap, int level)
{
	D3DMATERIAL material;
	DDCOLORKEY ddck;
	u16 *pixels, *palette;
	RenderContext *context;
	int count, size[2], i;
	CardTexture *texture;
	DDSURFACEDESC2 ddsd;

	texture = D6calloc(1, sizeof(CardTexture));
	context = g_DDapi.context;
	memset(texture, 0, sizeof(*texture));
	palette = bitmap->palette->shade[MAX_SHADE];
	size[0] = bitmap->size.width >> level;
	if (size[0] < 24)
		size[0] = 16;
	else if (size[0] < 48)
		size[0] = 32;
	else if (size[0] < 96)
		size[0] = 64;
	else if (size[0] < 192)
		size[0] = 128;
	else
		size[0] = 256;
	size[1] = bitmap->size.height >> level;
	if (size[1] < 24)
		size[1] = 16;
	else if (size[1] < 48)
		size[1] = 32;
	else if (size[1] < 96)
		size[1] = 64;
	else if (size[1] < 192)
		size[1] = 128;
	else
		size[1] = 256;

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT | DDSD_CKSRCBLT;
	ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_VIDEOMEMORY;
	ddsd.dwWidth = size[0];
	ddsd.dwHeight = size[1];
	memcpy(&ddsd.ddpfPixelFormat, &context->ThisAlpha1Format.ddpf, sizeof(DDPIXELFORMAT));
	ddsd.ddckCKSrcBlt.dwColorSpaceLowValue = palette[0];
	ddsd.ddckCKSrcBlt.dwColorSpaceHighValue = palette[0];
	if (g_DDapi.lpDD4->lpVtbl->CreateSurface(g_DDapi.lpDD4, &ddsd, &texture->surface, NULL) != DD_OK)
		goto exit_with_error;
	cc_TexMemBytes += (size[0] * size[1]) * 2;
	texture->width = size[0];
	texture->height = size[1];
	texture->uScale = (float)texture->width / bitmap->size.width;
	texture->vScale = (float)texture->height / bitmap->size.height;
	if (texture->surface->lpVtbl->QueryInterface(texture->surface, &IID_IDirect3DTexture2,
	    (LPVOID *)&texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3D->lpVtbl->CreateMaterial(context->lpD3D, &texture->material, NULL) != DD_OK)
		goto exit_with_error;
	memset(&material, 0, sizeof(material));
	material.dwSize = sizeof(material);
	material.diffuse.r = 0.5f;
	material.diffuse.g = 0.5f;
	material.diffuse.b = 0.5f;
	material.diffuse.a = 1.0f;
	material.ambient.r = 0.5f;
	material.ambient.g = 0.5f;
	material.ambient.b = 0.5f;
	material.ambient.a = 1.0f;
	material.specular.r = 1.0f;
	material.specular.g = 1.0f;
	material.specular.b = 1.0f;
	material.power = 0.0f;
	material.dwRampSize = 1;
	if (texture->material->lpVtbl->SetMaterial(texture->material, &material) != DD_OK)
		goto exit_with_error;
	if (texture->material->lpVtbl->GetHandle(texture->material, context->lpD3DDevice,
	    &texture->materialHandle) != DD_OK)
		goto exit_with_error;
	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	if (texture->surface->lpVtbl->Lock(texture->surface, NULL, &ddsd, DDLOCK_WAIT, NULL) != DD_OK)
		goto exit_with_error;
	count = size[0] * size[1];
	pixels = ddsd.lpSurface;
	for (i = 0; i < count; i++)
		*pixels++ = 0;
	CC_ScaleCopyTexture2Alpha(ddsd.lpSurface, size, palette, bitmap);
	texture->surface->lpVtbl->Unlock(texture->surface, NULL);
	ddck.dwColorSpaceLowValue = palette[0];
	ddck.dwColorSpaceHighValue = palette[0];
	texture->surface->lpVtbl->SetColorKey(texture->surface, DDCKEY_SRCBLT, &ddck);
	CC_AvailVidMem();
	return texture;

exit_with_error:
	RELEASE(texture->surface);
	RELEASE(texture->texture);
	RELEASE(texture->material);
	free(texture);
	return NULL;
}

void CC_GetVidSize(int width, int height, int *size, float scale)
{
	float sourceWidth, sourceHeight;
	int dimensions[2], i, power, *larger, *smaller;

	if (width <= 32 && height <= 32) {
		dimensions[0] = width;
		dimensions[1] = height;
		size[0] = size[1] = 0;
		for (i = 0; i < 2; i++) {
			if (dimensions[i] < 2)
				dimensions[i] = 2;
			for (power = 0; power < 10; power++) {
				if ((1 << power) >= dimensions[i]) {
					size[i] = 1 << power;
					if (size[i] < 2)
						size[i] = 2;
					if (size[i] > 32)
						size[i] = 32;
					break;
				}
			}
			if (power == 10)
				size[i] = 32;
		}
	} else {
		sourceWidth = width;
		dimensions[0] = (int)floor(sourceWidth * scale + 0.5f);
		sourceHeight = height;
		dimensions[1] = (int)floor(sourceHeight * scale + 0.5f);
		size[0] = size[1] = 0;
		for (i = 0; i < 2; i++) {
			if (dimensions[i] < 2)
				dimensions[i] = 2;
			if (dimensions[i] > 256)
				dimensions[i] = 256;
			for (power = 0; power < 10; power++) {
				if ((1 << power) > dimensions[i]) {
					size[i] = (1 << power) >> 1;
					if (size[i] < 2)
						size[i] = 2;
					if (size[i] > 256)
						size[i] = 256;
					break;
				}
			}
			if (power == 10)
				size[i] = 256;
		}
	}
	if (size[0] > size[1]) { larger = &size[0]; smaller = &size[1]; }
	else { larger = &size[1]; smaller = &size[0]; }
	while (*larger / *smaller > 8)
		*smaller *= 2;
}

CardTexture *CC_CreateWorldTex(int width, int height)
{
	CardTexture *texture;
	D3DMATERIAL material;
	RenderContext *context;
	DDSURFACEDESC2 ddsd;

	context = g_DDapi.context;
	texture = D6calloc(1, sizeof(CardTexture));

	memset(&ddsd, 0, sizeof(ddsd));
	ddsd.dwSize = sizeof(ddsd);
	ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
	ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE | DDSCAPS_VIDEOMEMORY;
	ddsd.dwWidth = width;
	ddsd.dwHeight = height;
	memcpy(&ddsd.ddpfPixelFormat, &context->ThisTextureFormat.ddpf, sizeof(DDPIXELFORMAT));
	if (g_DDapi.lpDD4->lpVtbl->CreateSurface(g_DDapi.lpDD4, &ddsd, &texture->surface, NULL) != DD_OK)
		goto exit_with_error;
	cc_TexMemBytes += (width * height) * 2;
	texture->width = width;
	texture->height = height;
	if (texture->surface->lpVtbl->QueryInterface(texture->surface, &IID_IDirect3DTexture2,
	    (LPVOID *)&texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3DDevice->lpVtbl->SetTexture(context->lpD3DDevice, 0, texture->texture) != DD_OK)
		goto exit_with_error;
	if (context->lpD3D->lpVtbl->CreateMaterial(context->lpD3D, &texture->material, NULL) != DD_OK)
		goto exit_with_error;
	memset(&material, 0, sizeof(material));
	material.dwSize = sizeof(material);
	material.diffuse.r = 0.5f;
	material.diffuse.g = 0.5f;
	material.diffuse.b = 0.5f;
	material.diffuse.a = 1.0f;
	material.ambient.r = 0.5f;
	material.ambient.g = 0.5f;
	material.ambient.b = 0.5f;
	material.ambient.a = 1.0f;
	material.specular.r = 1.0f;
	material.specular.g = 1.0f;
	material.specular.b = 1.0f;
	material.power = 0.0f;
	material.dwRampSize = 1;
	if (texture->material->lpVtbl->SetMaterial(texture->material, &material) != DD_OK)
		goto exit_with_error;
	if (texture->material->lpVtbl->GetHandle(texture->material, context->lpD3DDevice,
	    &texture->materialHandle) != DD_OK)
		goto exit_with_error;
	CC_AvailVidMem();
	return texture;

exit_with_error:
	RELEASE(texture->surface);
	RELEASE(texture->texture);
	RELEASE(texture->material);
	free(texture);
	return NULL;
}

void CC_ClearWCache(void)
{
	RenderContext *context = g_DDapi.context;
	int i;
	WorldSlot *slot;

	for (i = 0; i < MAX_WCACHE; i++) {
		slot = &context->worldCache[i];
		if (slot->bsp || slot->terrain) {
			if (slot->terrain)
				slot->terrain->slot = 0;
			slot->terrain = 0;
			if (slot->bsp)
				slot->bsp->slot = 0;
			slot->bsp = 0;
		}
	}
	context->worldIndex = 0;
}

CardTexture *CC_SetWorldCache_Terrain(TerMip *texture, int requested)
{
	WorldSlot *slot;
	DDSURFACEDESC2 ddsd;
	int i, level, side;
	u16 *dest;
	RenderContext *context;
	u8 *src;

	if (texture->slot)
		return texture->slot->mip[requested];
	context = g_DDapi.context;
	for (level = 0; level < MIPLEVELS; level++) {
		memset(&ddsd, 0, sizeof(ddsd));
		ddsd.dwSize = sizeof(ddsd);
		if (context->staging[level]->lpVtbl->Lock(context->staging[level], NULL, &ddsd, DDLOCK_WAIT, NULL) != DD_OK)
			return NULL;
		side = WORLDTEX_SIZE >> level;
		for (i = 0, src = texture->levels[level], dest = ddsd.lpSurface; i < side * side; i++)
			*dest++ = texture->palette->shade[MAX_SHADE][*src++];
		context->staging[level]->lpVtbl->Unlock(context->staging[level], NULL);
	}
	slot = &context->worldCache[context->worldIndex++];
	if (context->worldIndex >= MAX_WCACHE)
		context->worldIndex = 0;
	if (slot->bsp)
		slot->bsp->slot = 0;
	slot->bsp = 0;
	if (slot->terrain)
		slot->terrain->slot = 0;
	slot->terrain = texture;
	texture->slot = slot;
	for (level = 0; level < MIPLEVELS; level++) {
		if (slot->mip[level]->surface->lpVtbl->Blt(slot->mip[level]->surface, NULL, context->staging[level], NULL,
		    DDBLT_ASYNC, NULL) != DD_OK)
			return NULL;
	}
	return slot->mip[requested];
}

CardTexture *CC_SetWorldCache_BSP(Texture *texture, Pal16 *palette, int requested)
{
	u8 *src;
	RenderContext *context;
	int level, side, count, i;
	DDSURFACEDESC2 ddsd;
	WorldSlot *slot;
	u16 *dest;

	if (texture->size.width != WORLDTEX_SIZE || texture->size.height != WORLDTEX_SIZE)
		return NULL;
	if (texture->slot)
		return texture->slot->mip[requested];
	context = g_DDapi.context;
	for (level = 0; level < MIPLEVELS; level++) {
		memset(&ddsd, 0, sizeof(ddsd));
		ddsd.dwSize = sizeof(ddsd);
		if (context->staging[level]->lpVtbl->Lock(context->staging[level], NULL, &ddsd, DDLOCK_WAIT, NULL) != DD_OK)
			return NULL;
		side = WORLDTEX_SIZE >> level;
		count = side * side;
		src = texture->mips[level];
		dest = ddsd.lpSurface;
		for (i = 0; i < count; i++)
			*dest++ = palette->shade[MAX_SHADE][*src++];
		context->staging[level]->lpVtbl->Unlock(context->staging[level], NULL);
	}
	slot = &context->worldCache[context->worldIndex++];
	if (context->worldIndex >= MAX_WCACHE)
		context->worldIndex = 0;
	if (slot->terrain)
		slot->terrain->slot = 0;
	slot->terrain = 0;
	if (slot->bsp)
		slot->bsp->slot = 0;
	slot->bsp = texture;
	texture->slot = slot;
	for (level = 0; level < MIPLEVELS; level++) {
		if (slot->mip[level]->surface->lpVtbl->Blt(slot->mip[level]->surface, NULL, context->staging[level], NULL,
		    DDBLT_ASYNC, NULL) != DD_OK)
			return NULL;
	}
	return slot->mip[requested];
}

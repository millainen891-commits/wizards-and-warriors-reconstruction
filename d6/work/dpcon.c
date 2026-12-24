#include <stdio.h>
#include <string.h>
#include <dplobby.h>
#include "netmsg.h"
#include "window.h"
#include "soundfx.h"
#include "palette.h"
#include "audioc.h"
#include "d6glob.h"
#include "d6string.h"
#include "globals.h"
#include "msgreq.h"
#include "soundefx.h"
#include "winmain.h"
#include "dpcon.h"

extern LPDIRECTPLAY4A gDP;
extern LPDIRECTPLAYLOBBY2A gDPLobby;
extern GUID gGuid, gDPDriverGUID[], gSessionAvail[];
extern char *gDPDriverDesc[], gSessionName[][16];
extern DPSESSIONDESC2 gDPDesc;
extern BOOL CALLBACK EnumerateTransportCallback3(LPCGUID, LPVOID, DWORD, LPCDPNAME, DWORD, LPVOID);
void ERR_EnumSessions(HRESULT), ERR_Open(HRESULT), ERR_InitializeConnection(HRESULT);
char *gModemStrings[MAX_MODEMS];
int g_iModemStringCount = 0, bInsideEnumSessions = 0;
extern int gMDPackIdx, gPCPackIdx, gGTERPackIdx, gGOXTPackIdx;
extern int gGMONPackIdx, gGENTPackIdx, gSWITCHPackIdx, gPUSHPackIdx;

int IsEqualGuid(LPCGUID lpguid1, LPCGUID lpguid2)
{
	return ((PLONG)lpguid1)[0] == ((PLONG)lpguid2)[0] &&
	       ((PLONG)lpguid1)[1] == ((PLONG)lpguid2)[1] &&
	       ((PLONG)lpguid1)[2] == ((PLONG)lpguid2)[2] &&
	       ((PLONG)lpguid1)[3] == ((PLONG)lpguid2)[3];
}

void DPCleanup(void)
{
	if (gDP)
		gDP->lpVtbl->Release(gDP);
	gDP = NULL;
	if (gDPLobby)
		gDPLobby->lpVtbl->Release(gDPLobby);
	gDPLobby = NULL;
}

void DoModalTextDialog(const char *title, char *out)
{
	int x, y, half, height, width, center;
	char text[80];
	Window *window;

	width = gMsgReqBack->size.width;
	height = gMsgReqBack->size.height;
	half = width / 2;
	x = 320 - half;
	y = 374 - height - 28;
	window = MsgReqWindow(x, y, 1);
	DrawMsgReq(x, y, 0);
	strcpy(text, title);
	width = Font_StrWidth(3, text);
	center = half - width / 2;
	Text_FGSTR(3, text, x + center, y + 22, COLOR_WHITE);
	Audio__WavePlay(sfxHandle[SFX_RQREADY], 0);
	MsgReqWindow_Update(window);
	do {
		MsgReqInputStr(out, x, y, 20);
		delay(200);
	} while (!*out);
	FreeMsgReqWindow(window);
}

BOOL CALLBACK EnumAddressCallback(REFGUID guidDataType, DWORD dwDataSize, LPCVOID lpData, LPVOID lpContext)
{
	const char *modem = lpData;

	if (IsEqualGuid(guidDataType, &DPAID_Modem)) {
		while (lstrlen(modem)) {
			gModemStrings[g_iModemStringCount] = malloc(dwDataSize + 1);
			strcpy(gModemStrings[g_iModemStringCount], modem);
			g_iModemStringCount++;
			modem += lstrlen(modem) + 1;
		}
	}
	return TRUE;
}

int GetModemStrings(void)
{
	GUID guidSP;
	LPDIRECTPLAY4A lpDP4A;
	DWORD dwAddressSize;
	LPDIRECTPLAY lpDP;
	LPVOID lpAddress;
	int result;
	HRESULT hr;

	guidSP = DPSPGUID_MODEM;
	lpDP = NULL;
	lpDP4A = NULL;
	dwAddressSize = 0;
	lpAddress = NULL;
	result = 0;
	g_iModemStringCount = 0;
	if (DirectPlayCreate(&guidSP, &lpDP, NULL)) {
		D6Debug("DPCON: DirectPlayCreate failed", 1);
		result = 0;
	} else if (lpDP->lpVtbl->QueryInterface(lpDP, &IID_IDirectPlay4A, &lpDP4A)) {
		D6Debug("DPCON: QueryInterface failed", 1);
		result = 0;
	} else {
		lpDP4A->lpVtbl->GetPlayerAddress(lpDP4A, DPID_ALLPLAYERS, NULL, &dwAddressSize);
		lpAddress = malloc(dwAddressSize);
		if (!lpAddress)
			D6Debug("DPCON: Out of memory with lpAddress!", 1);
		hr = lpDP4A->lpVtbl->GetPlayerAddress(lpDP4A, DPID_ALLPLAYERS, lpAddress, &dwAddressSize);
		if (!hr) {
			hr = gDPLobby->lpVtbl->EnumAddress(gDPLobby, EnumAddressCallback, lpAddress, dwAddressSize, NULL);
			if (hr) {
				D6Debug("EnumAddress failed!", 1);
				result = 0;
			}
		} else
			result = 0;
	}
	if (lpDP)
		lpDP->lpVtbl->Release(lpDP);
	if (lpDP4A)
		lpDP4A->lpVtbl->Release(lpDP4A);
	if (lpAddress)
		free(lpAddress);
	return result;
}

int DPInitConnection(char *address, char *phone)
{
	char modem[256], internet[80], number[80];
	DPCOMPOUNDADDRESSELEMENT elements[3];
	DPCOMPORTADDRESS comPort;
	LPVOID lpAddress;
	DWORD dwAddressSize, count;
	LPDIRECTPLAY4A lpDP4A;
	HRESULT hr;

	dwAddressSize = 0;
	lpDP4A = NULL;
	count = 0;
	if (IsEqualGuid(&gGuid, &DPSPGUID_TCPIP)) {
		lstrcpy(internet, address);
		elements[count].guidDataType = DPAID_ServiceProvider;
		elements[count].dwDataSize = sizeof(GUID);
		elements[count].lpData = (LPVOID)&DPSPGUID_TCPIP;
		count++;
		elements[count].guidDataType = DPAID_INet;
		elements[count].dwDataSize = lstrlen(internet);
		elements[count].lpData = internet;
		count++;
	} else if (IsEqualGuid(&gGuid, &DPSPGUID_MODEM)) {
		lstrcpy(modem, address);
		lstrcpy(number, phone);
		elements[count].guidDataType = DPAID_ServiceProvider;
		elements[count].dwDataSize = sizeof(GUID);
		elements[count].lpData = (LPVOID)&DPSPGUID_MODEM;
		count++;
		elements[count].guidDataType = DPAID_Modem;
		elements[count].dwDataSize = lstrlen(modem);
		elements[count].lpData = modem;
		count++;
		if (!gController) {
			elements[count].guidDataType = DPAID_Phone;
			elements[count].dwDataSize = lstrlen(number);
			elements[count].lpData = number;
			count++;
		}
	} else if (IsEqualGuid(&gGuid, &DPSPGUID_IPX)) {
		elements[count].guidDataType = DPAID_ServiceProvider;
		elements[count].dwDataSize = sizeof(GUID);
		elements[count].lpData = (LPVOID)&DPSPGUID_IPX;
		count++;
	} else if (IsEqualGuid(&gGuid, &DPSPGUID_SERIAL)) {
		elements[count].guidDataType = DPAID_ServiceProvider;
		elements[count].dwDataSize = sizeof(GUID);
		elements[count].lpData = (LPVOID)&DPSPGUID_SERIAL;
		count++;
		comPort.dwBaudRate = CBR_115200;
		comPort.dwStopBits = ONESTOPBIT;
		comPort.dwParity = ODDPARITY;
		comPort.dwFlowControl = DPCPA_RTSFLOW;
		comPort.dwComPort = address[0] - '0';
		elements[count].guidDataType = DPAID_ComPort;
		elements[count].dwDataSize = sizeof(comPort);
		elements[count].lpData = &comPort;
		count++;
	} else {
		elements[count].guidDataType = DPAID_ServiceProvider;
		elements[count].dwDataSize = sizeof(GUID);
		elements[count].lpData = &gGuid;
		count++;
	}
	if (gDPLobby->lpVtbl->CreateCompoundAddress(gDPLobby, elements, count, NULL,
	    &dwAddressSize) != DPERR_BUFFERTOOSMALL) {
		D6Err("Couldn't get size of Compound Address!");
		return 0;
	}
	lpAddress = malloc(dwAddressSize);
	if (!lpAddress) {
		D6Err("DPCON: Out of memory allocating lpAddress");
		return 0;
	}
	if (gDPLobby->lpVtbl->CreateCompoundAddress(gDPLobby, elements, count, lpAddress, &dwAddressSize)) {
		D6Err("DPCON: Couldn't Create Compound Address!");
		return 0;
	}
	if (gDP) {
		gDP->lpVtbl->Release(gDP);
		gDP = NULL;
	}
	hr = CoCreateInstance(&CLSID_DirectPlay, NULL, CLSCTX_INPROC_SERVER, &IID_IDirectPlay4A, (LPVOID *)&lpDP4A);
	gDP = lpDP4A;
	if (hr) {
		D6Err("DPCON: Error ReCreating Instance");
		return 0;
	}
	hr = gDP->lpVtbl->InitializeConnection(gDP, lpAddress, 0);
	if (hr) {
		ERR_InitializeConnection(hr);
		return 0;
	}
	if (lpAddress)
		free(lpAddress);
	if (!hr)
		return 1;
	return 0;
}

int Network_InitConnection(char *address, char *phone)
{
	return DPInitConnection(address, phone);
}

int DPCreateObject(void)
{
	LPDIRECTPLAY4A lpDP4A = NULL;

	if (FAILED(CoCreateInstance(&CLSID_DirectPlay, NULL, CLSCTX_INPROC_SERVER, &IID_IDirectPlay4A,
		    (LPVOID *)&lpDP4A))) {
		D6Err("DPCON: Unable To Create a DirectPlayObject4A");
		if (lpDP4A)
			lpDP4A->lpVtbl->Release(lpDP4A);
		return 0;
	}
	gDP = lpDP4A;
	return 1;
}

BOOL CALLBACK EnumerateTransportCallback3(LPCGUID lpguidSP, LPVOID lpConnection, DWORD dwConnectionSize,
	LPCDPNAME lpName, DWORD dwFlags, LPVOID lpContext)
{
	DPCAPS dpCaps;

	memset(&dpCaps, 0, sizeof(dpCaps));
	if (gDP->lpVtbl->InitializeConnection(gDP, lpConnection, 0) != DPERR_UNAVAILABLE) {
		gDPDriverGUID[gDPDriverCount] = *lpguidSP;
		gDPDriverDesc[gDPDriverCount] = malloc(strlen(lpName->lpszShortNameA) + 2);
		if (IsEqualGuid(lpguidSP, &DPSPGUID_TCPIP))
			strcpy(gDPDriverDesc[gDPDriverCount], dpconstr[0]);
		else if (IsEqualGuid(lpguidSP, &DPSPGUID_MODEM))
			strcpy(gDPDriverDesc[gDPDriverCount], dpconstr[1]);
		else if (IsEqualGuid(lpguidSP, &DPSPGUID_SERIAL))
			strcpy(gDPDriverDesc[gDPDriverCount], dpconstr[2]);
		else if (IsEqualGuid(lpguidSP, &DPSPGUID_IPX))
			strcpy(gDPDriverDesc[gDPDriverCount], dpconstr[3]);
		else
			strcpy(gDPDriverDesc[gDPDriverCount], lpName->lpszShortNameA);
		gDPDriverCount++;
		return TRUE;
	}
	return TRUE;
}

void Network_GetGUIDS(void)
{
	gDPDriverCount = 0;
	if (gDP->lpVtbl->EnumConnections(gDP, &DEEP6GUID, EnumerateTransportCallback3, NULL, DPCONNECTION_DIRECTPLAY))
		D6Err("DPCON: Enum Connections Failure!");
}

void Network_SetGUIDS(int index)
{
	int i;

	if (index != -1)
		gGuid = gDPDriverGUID[index];
	for (i = 0; i < gDPDriverCount; i++)
		free(gDPDriverDesc[i]);
	gDPDriverCount = 0;
}

void Network_FreeSessionList(void)
{
	int i;

	for (i = 0; i < MAX_SESSIONS; i++)
		;
	gSessionCount = 0;
}

BOOL CALLBACK EnumConCallback(LPCDPSESSIONDESC2 lpThisSD, LPDWORD lpdwTimeOut, DWORD dwFlags, LPVOID lpContext)
{
	int n;

	if (dwFlags & DPESC_TIMEDOUT)
		return FALSE;
	gSessionAvail[gSessionCount] = lpThisSD->guidInstance;
	strncpy(gSessionName[gSessionCount], lpThisSD->lpszSessionNameA, MAX_SESSIONNAME);
	n = strlen(lpThisSD->lpszSessionNameA);
	if (n > MAX_SESSIONNAME - 1)
		n = MAX_SESSIONNAME - 1;
	gSessionName[gSessionCount][n] = 0;
	gSessionCount++;
	return TRUE;
}

u8 Network_GetSessions(void)
{
	HRESULT hr;

	gSessionCount = 0;
	if (!bInsideEnumSessions) {
		memset(&gDPDesc, 0, sizeof(gDPDesc));
		gDPDesc.dwSize = sizeof(gDPDesc);
		gDPDesc.guidApplication = DEEP6GUID;
		bInsideEnumSessions = 1;
		hr = gDP->lpVtbl->EnumSessions(gDP, &gDPDesc, 0, EnumConCallback, NULL,
		    DPENUMSESSIONS_AVAILABLE | DPENUMSESSIONS_ASYNC | DPENUMSESSIONS_RETURNSTATUS);
		bInsideEnumSessions = 0;
		if (hr != DP_OK && hr != DPERR_CONNECTING) {
			ERR_EnumSessions(hr);
			return 0;
		}
	}
	return 1;
}

int DPCreateSession(char *name)
{
	HRESULT hr;

	memset(&gDPDesc, 0, sizeof(gDPDesc));
	gDPDesc.dwSize = sizeof(gDPDesc);
	gDPDesc.dwMaxPlayers = MAX_PLAYERS;
	gDPDesc.dwFlags = DPSESSION_MIGRATEHOST | DPSESSION_KEEPALIVE | DPSESSION_DIRECTPLAYPROTOCOL;
	gDPDesc.guidApplication = DEEP6GUID;
	gDPDesc.lpszSessionNameA = name;
	do {
		hr = gDP->lpVtbl->Open(gDP, &gDPDesc, DPOPEN_CREATE);
		if (GetAsyncKeyState(VK_ESCAPE))
			hr = DPERR_USERCANCEL;
	} while (hr == DPERR_CONNECTING);
	if (hr) {
		ERR_Open(hr);
		return 0;
	}
	return 1;
}

int DPConnectSession(int index)
{
	HRESULT hr;

	memset(&gDPDesc, 0, sizeof(gDPDesc));
	gDPDesc.dwSize = sizeof(gDPDesc);
	gDPDesc.guidInstance = gSessionAvail[index];
	do {
		hr = gDP->lpVtbl->Open(gDP, &gDPDesc, DPOPEN_JOIN | DPOPEN_RETURNSTATUS);
		if (GetAsyncKeyState(VK_ESCAPE))
			hr = DPERR_USERCANCEL;
	} while (hr == DPERR_CONNECTING);
	if (hr) {
		ERR_Open(hr);
		return 0;
	}
	return 1;
}

u8 DPCreateLocalPlayer(void)
{
	DPNAME dpName;
	HRESULT hr;
	char *error;

	memset(&dpName, 0, sizeof(dpName));
	dpName.dwSize = sizeof(dpName);
	dpName.lpszShortNameA = gLocalName;
	dpName.lpszLongNameA = gLocalName;
	hr = gDP->lpVtbl->CreatePlayer(gDP, (LPDPID)&gLocalPlayer, &dpName, NULL, NULL, 0, 0);
	if (hr) {
		error = hr == DPERR_NOCONNECTION ? "NOCONNECTION" :
		        hr == DPERR_INVALIDOBJECT ? "INVALIDOBJECT" :
		        hr == DPERR_GENERIC ? "GENERIC" :
		        hr == DPERR_CANTCREATEPLAYER ? "CANTCREATEPLAYER" :
		        hr == DPERR_CANTADDPLAYER ? "CANTADDPLAYER" :
		        hr == DPERR_INVALIDPARAMS ? "INVALIDPARAMS" :
		        "UNKNOWN ERROR";
		sprintf(zStr, "CREATEPLAYER ERROR: DP = %s", error);
		D6Debug(zStr, 1);
		return 0;
	}
	return 1;
}

u8 DPCreateQueryPlayer(void)
{
	DPNAME dpName;
	char data[8], name[32], *error;
	HRESULT hr;

	strcpy(data, "INFO");
	strcpy(name, "@@@@@@@");
	memset(&dpName, 0, sizeof(dpName));
	dpName.dwSize = sizeof(dpName);
	dpName.lpszShortNameA = name;
	dpName.lpszLongNameA = name;
	hr = gDP->lpVtbl->CreatePlayer(gDP, (LPDPID)&gLocalPlayer, &dpName, NULL, data, strlen(data) + 1, 0);
	if (hr) {
		error = hr == DPERR_NOCONNECTION ? "NOCONNECTION" :
		        hr == DPERR_INVALIDOBJECT ? "INVALIDOBJECT" :
		        hr == DPERR_GENERIC ? "GENERIC" :
		        hr == DPERR_CANTCREATEPLAYER ? "CANTCREATEPLAYER" :
		        hr == DPERR_CANTADDPLAYER ? "CANTADDPLAYER" :
		        hr == DPERR_INVALIDPARAMS ? "INVALIDPARAMS" :
		        "UNKNOWN ERROR";
		sprintf(zStr, "CREATEPLAYER ERROR: DP = %s", error);
		D6Debug(zStr, 1);
		return 0;
	}
	return 1;
}

int Network_Close(void)
{
	gDP->lpVtbl->Close(gDP);
	return 1;
}

int InitLobbyConnection(DWORD dwSize)
{
	LPDIRECTPLAY2 lpDP = NULL;
	LPDIRECTPLAY4A lpDP4A = NULL;
	LPDPLCONNECTION lpConnection = malloc(dwSize);

	if (!lpConnection) {
		D6Debug("DPCON: Out of memory!", 1);
		return NETINIT_FAILED;
	}
	if (gDPLobby->lpVtbl->GetConnectionSettings(gDPLobby, 0, lpConnection, &dwSize)) {
		D6Debug("Couldn't get connection settings!", 1);
		return NETINIT_FAILED;
	}
	if (IsEqualGuid(&lpConnection->guidSP, &DPSPGUID_IPX)) {
		D6Debug("IPX Protocol is not supported.", 1);
		return NETINIT_FAILED;
	}
	lpConnection->lpSessionDesc->dwFlags = DPSESSION_MIGRATEHOST | DPSESSION_KEEPALIVE;
	lpConnection->lpSessionDesc->dwMaxPlayers = MAX_PLAYERS;
	if (gDPLobby->lpVtbl->SetConnectionSettings(gDPLobby, 0, 0, lpConnection)) {
		D6Debug("Couldn't set Connection Settings!", 1);
		return NETINIT_FAILED;
	}
	if (gDPLobby->lpVtbl->Connect(gDPLobby, 0, &lpDP, NULL)) {
		D6Debug("Couldn't connect to lobby!", 1);
		return NETINIT_FAILED;
	}
	if (lpDP->lpVtbl->QueryInterface(lpDP, &IID_IDirectPlay4A, &lpDP4A)) {
		D6Debug("DPCON: Query Interface failed!", 1);
		return NETINIT_FAILED;
	}
	gDP = lpDP4A;
	memcpy(&gDPDesc, lpConnection->lpSessionDesc, sizeof(gDPDesc));
	strcpy(gLocalName, lpConnection->lpPlayerName->lpszShortNameA);
	if (!DPCreateLocalPlayer()) {
		D6Debug("Couldn't create lobby player!", 1);
		return NETINIT_FAILED;
	}
	gPlayerIds[0] = gLocalPlayer;
	strcpy(gPlayerName[0], gLocalName);
	gPlayerLoc[0] = PLOC_TOWN;
	gGuid = lpConnection->guidSP;
	if (lpConnection->dwFlags & DPLCONNECTION_CREATESESSION) {
		free(lpConnection);
		return NETINIT_HOST;
	}
	free(lpConnection);
	return NETINIT_JOIN;
}

int Network_InitNetwork(void)
{
	LPDIRECTPLAYLOBBYA lpDPLobbyA = NULL;
	LPDIRECTPLAYLOBBY2A lpDPLobby2A = NULL;
	DWORD dwSize = 0;
	HRESULT hr;
	int i, result = NETINIT_NOLOBBY;

	gDP = NULL;
	gPUSHPackIdx = gSWITCHPackIdx = gGENTPackIdx = gGMONPackIdx =
	gGOXTPackIdx = gGTERPackIdx = gPCPackIdx = gMDPackIdx = 0;
	for (i = 0; i < MAX_MODEMS; i++)
		gModemStrings[i] = NULL;
	DirectPlayLobbyCreateA(NULL, &lpDPLobbyA, NULL, NULL, 0);
	lpDPLobbyA->lpVtbl->QueryInterface(lpDPLobbyA, &IID_IDirectPlayLobby2A, &lpDPLobby2A);
	lpDPLobbyA->lpVtbl->Release(lpDPLobbyA);
	lpDPLobbyA = NULL;
	gDPLobby = lpDPLobby2A;
	hr = gDPLobby->lpVtbl->GetConnectionSettings(gDPLobby, 0, NULL, &dwSize);
	if (hr != DPERR_BUFFERTOOSMALL) {
		if (hr == DP_OK) {
			D6Debug("DPCON: DP_OK when shouldn't be!", 1);
			return NETINIT_FAILED;
		}
		if (hr == DPERR_GENERIC) {
			D6Debug("DPCON: Generic error:GetCon Setting Size!", 1);
			return NETINIT_FAILED;
		}
		if (hr == DPERR_INVALIDINTERFACE) {
			D6Debug("DPCON: GetConSettings Invalid Interface!", 1);
			return NETINIT_FAILED;
		}
		if (hr == DPERR_INVALIDOBJECT) {
			D6Debug("DPCON: GetConSet InvalidObject!", 1);
			return NETINIT_FAILED;
		}
		if (hr == DPERR_INVALIDPARAMS) {
			D6Debug("DPCON: GetConSet: Invalid Params!", 1);
			return NETINIT_FAILED;
		}
		if (hr == DPERR_OUTOFMEMORY) {
			D6Debug("DPCON: GetConSet: Out of memory!", 1);
			return NETINIT_FAILED;
		}
	}
	if (hr != DPERR_NOTLOBBIED)
		result = InitLobbyConnection(dwSize);
	else if (!DPCreateObject())
		result = NETINIT_FAILED;
	return result;
}

void Network_DoneNetwork(void)
{
	DPCleanup();
}

u8 Network_InitServer(char *name)
{
	if (!DPCreateSession(name))
		return 0;
	if (!DPCreateLocalPlayer())
		return 0;
	gPlayerIds[0] = gLocalPlayer;
	strcpy(gPlayerName[0], gLocalName);
	gPlayerLoc[0] = PLOC_TOWN;
	return 1;
}

u8 Network_InitQuerySession(int index)
{
	if (!DPConnectSession(index))
		return 0;
	if (!DPCreateQueryPlayer())
		return 0;
	return 1;
}

u8 Network_InitClient(int index)
{
	if (!DPConnectSession(index))
		return 0;
	if (!DPCreateLocalPlayer())
		return 0;
	gPlayerIds[0] = gLocalPlayer;
	strcpy(gPlayerName[0], gLocalName);
	gPlayerLoc[0] = PLOC_TOWN;
	return 1;
}

void ERR_InitializeConnection(HRESULT hr)
{
	if (hr == DP_OK)
		return;
	if (hr == DPERR_ALREADYINITIALIZED) {
		D6Debug("DPCON: DPErr_InitializeConn: Already Initialized", 1);
		return;
	}
	if (hr == DPERR_INVALIDFLAGS) {
		D6Debug("DPCON: DPErr_InitializeConn: Invalid Flags", 1);
		return;
	}
	if (hr == DPERR_INVALIDPARAMS) {
		D6Debug("DPCON: DPErr_InitializeConn: Invalid Params", 1);
		return;
	}
	if (hr == DPERR_UNAVAILABLE) {
		D6Debug("DPCON: DPErr_InitializeConn: Unavailable", 1);
		return;
	}
}

void ERR_EnumSessions(HRESULT hr)
{
	if (hr == DP_OK)
		return;
	if (hr == DPERR_EXCEPTION) {
		D6Debug("DPCON: EnumSessions: Exception error", 1);
		return;
	}
	if (hr == DPERR_GENERIC) {
		D6Debug("DPCON: EnumSessions: Generic error", 1);
		return;
	}
	if (hr == DPERR_INVALIDOBJECT) {
		D6Debug("DPCON: EnumSessions: Invalid Object error", 1);
		return;
	}
	if (hr == DPERR_INVALIDPARAMS) {
		D6Debug("DPCON: EnumSessions: Invalid Params error", 1);
		return;
	}
	if (hr == DPERR_UNINITIALIZED) {
		D6Debug("DPCON: EnumSessions: Uninitialized error", 1);
		return;
	}
	if (hr == DPERR_USERCANCEL) {
		D6Debug("DPCON: EnumSessions: User Cancel error", 1);
		return;
	}
}

void ERR_Open(HRESULT hr)
{
	if (hr == DP_OK)
		return;
	if (hr == DPERR_ALREADYINITIALIZED) {
		D6Debug("DPCON: Open: Already Initialized", 1);
		return;
	}
	if (hr == DPERR_CANTLOADCAPI) {
		D6Debug("DPCON: Open: Can't Load CAPI", 1);
		return;
	}
	if (hr == DPERR_NOCONNECTION) {
		D6Debug("DPCON: Open: No Connection", 1);
		return;
	}
	if (hr == DPERR_INVALIDFLAGS) {
		D6Debug("DPCON: Open: Invalid Flags", 1);
		return;
	}
	if (hr == DPERR_ACCESSDENIED) {
		D6Debug("DPCON: Open: Acess Denied", 1);
		return;
	}
	if (hr == DPERR_AUTHENTICATIONFAILED) {
		D6Debug("DPCON: Open: Authentication Failed", 1);
		return;
	}
	if (hr == DPERR_CANTLOADSECURITYPACKAGE) {
		D6Debug("DPCON: Open: Can't load Security Package", 1);
		return;
	}
	if (hr == DPERR_CONNECTING) {
		D6Debug("DPCON: Open: Connecting", 1);
		return;
	}
	if (hr == DPERR_ENCRYPTIONFAILED) {
		D6Debug("DPCON: Open: Encryption Failed", 1);
		return;
	}
	if (hr == DPERR_INVALIDPARAMS) {
		D6Debug("DPCON: Open: Invalid Parameters", 1);
		return;
	}
	if (hr == DPERR_INVALIDPASSWORD) {
		D6Debug("DPCON: Open: Invalid Password", 1);
		return;
	}
	if (hr == DPERR_LOGONDENIED) {
		D6Debug("DPCON: Open: Logon Denied", 1);
		return;
	}
	if (hr == DPERR_NONEWPLAYERS) {
		D6Debug("DPCON: Open: No New Players", 1);
		return;
	}
	if (hr == DPERR_SIGNFAILED) {
		D6Debug("DPCON: Open: SignFailed", 1);
		return;
	}
	if (hr == DPERR_TIMEOUT) {
		D6Debug("DPCON: Open: Time Out", 1);
		return;
	}
	if (hr == DPERR_UNINITIALIZED) {
		D6Debug("DPCON: Open: Unitialized", 1);
		return;
	}
	if (hr == DPERR_USERCANCEL) {
		D6Debug("DPCON: Open: User Cancel", 1);
		return;
	}
}

void ERR_All(HRESULT hr)
{
	if (hr == DP_OK) {
		D6Debug("DPCON: DP_OK", 1);
		return;
	}
	if (hr == DPERR_ALREADYINITIALIZED) {
		D6Debug("DPCON: ALREADYINITIALIZED", 1);
		return;
	}
	if (hr == DPERR_ACCESSDENIED) {
		D6Debug("DPCON: ACCESSDENIED", 1);
		return;
	}
	if (hr == DPERR_ACTIVEPLAYERS) {
		D6Debug("DPCON: ACTIVEPLAYERS", 1);
		return;
	}
	if (hr == DPERR_BUFFERTOOSMALL) {
		D6Debug("DPCON: BUFFERTOOSMALL", 1);
		return;
	}
	if (hr == DPERR_CANTADDPLAYER) {
		D6Debug("DPCON: CANTADDPLAYER", 1);
		return;
	}
	if (hr == DPERR_CANTCREATEGROUP) {
		D6Debug("DPCON: CANTCREATEGROUP", 1);
		return;
	}
	if (hr == DPERR_CANTCREATEPLAYER) {
		D6Debug("DPCON: CANTCREATEPLAYER", 1);
		return;
	}
	if (hr == DPERR_CANTCREATESESSION) {
		D6Debug("DPCON: CANTCREATESESSION", 1);
		return;
	}
	if (hr == DPERR_CAPSNOTAVAILABLEYET) {
		D6Debug("DPCON: CAPSNOTAVAILABLEYET", 1);
		return;
	}
	if (hr == DPERR_EXCEPTION)
		return;
	if (hr == DPERR_GENERIC)
		return;
	if (hr == DPERR_INVALIDFLAGS)
		return;
	if (hr == DPERR_INVALIDOBJECT)
		return;
	if (hr == DPERR_INVALIDPARAMS)
		return;
	if (hr == DPERR_INVALIDPLAYER)
		return;
	if (hr == DPERR_INVALIDGROUP)
		return;
	if (hr == DPERR_NOCAPS)
		return;
	if (hr == DPERR_NOCONNECTION)
		return;
	if (hr == DPERR_NOMEMORY)
		return;
	if (hr == DPERR_OUTOFMEMORY)
		return;
	if (hr == DPERR_NOMESSAGES)
		return;
	if (hr == DPERR_NONAMESERVERFOUND)
		return;
	if (hr == DPERR_NOPLAYERS)
		return;
	if (hr == DPERR_NOSESSIONS) {
		D6Debug("DPCON: NOSESSIONS", 1);
		return;
	}
	if (hr == DPERR_SENDTOOBIG) {
		D6Debug("DPCON: SENDTOOBIG", 1);
		return;
	}
	if (hr == DPERR_TIMEOUT) {
		D6Debug("DPCON: TIMEOUT", 1);
		return;
	}
	if (hr == DPERR_UNAVAILABLE) {
		D6Debug("DPCON: UNAVAILBLE", 1);
		return;
	}
	if (hr == DPERR_UNSUPPORTED) {
		D6Debug("DPCON: UNSUPPORTED", 1);
		return;
	}
	if (hr == DPERR_BUSY) {
		D6Debug("DPCON: BUSY", 1);
		return;
	}
	if (hr == DPERR_USERCANCEL) {
		D6Debug("DPCON: USERCANCEL", 1);
		return;
	}
	if (hr == DPERR_NOINTERFACE) {
		D6Debug("DPCON: NOINTERFACE", 1);
		return;
	}
	if (hr == DPERR_CANNOTCREATESERVER) {
		D6Debug("DPCON: CANNOTCREATESERVER", 1);
		return;
	}
	if (hr == DPERR_PLAYERLOST) {
		D6Debug("DPCON: PLAYERLOST", 1);
		return;
	}
	if (hr == DPERR_SESSIONLOST) {
		D6Debug("DPCON: SESSIONLOST", 1);
		return;
	}
	if (hr == DPERR_UNINITIALIZED) {
		D6Debug("DPCON: UNINITIALIZED", 1);
		return;
	}
	if (hr == DPERR_NONEWPLAYERS) {
		D6Debug("DPCON: NONEWPLAYERS", 1);
		return;
	}
	if (hr == DPERR_INVALIDPASSWORD) {
		D6Debug("DPCON: INVALIDPASSWORD", 1);
		return;
	}
	if (hr == DPERR_CONNECTING) {
		D6Debug("DPCON: CONNECTING", 1);
		return;
	}
	if (hr == DPERR_BUFFERTOOLARGE) {
		D6Debug("DPCON: BUFFERTOOLARGE", 1);
		return;
	}
	if (hr == DPERR_CANTCREATEPROCESS) {
		D6Debug("DPCON: CANTCREATEPROCESS", 1);
		return;
	}
	if (hr == DPERR_APPNOTSTARTED) {
		D6Debug("DPCON: APPNOTSTARTED", 1);
		return;
	}
	if (hr == DPERR_INVALIDINTERFACE) {
		D6Debug("DPCON: INVALIDINTERFACE", 1);
		return;
	}
	if (hr == DPERR_NOSERVICEPROVIDER) {
		D6Debug("DPCON: NOSERVICEPROVIDER", 1);
		return;
	}
	if (hr == DPERR_UNKNOWNAPPLICATION) {
		D6Debug("DPCON: UNKNOWNAPPLICATION", 1);
		return;
	}
	if (hr == DPERR_NOTLOBBIED) {
		D6Debug("DPCON: NOTLOBBIED", 1);
		return;
	}
	if (hr == DPERR_SERVICEPROVIDERLOADED) {
		D6Debug("DPCON: SERVICEPROVIDERLOADED", 1);
		return;
	}
	if (hr == DPERR_ALREADYREGISTERED) {
		D6Debug("DPCON: ALREADYREGISTERED", 1);
		return;
	}
	if (hr == DPERR_NOTREGISTERED) {
		D6Debug("DPCON: NOTREGISTERED", 1);
		return;
	}
}

#ifndef WW_DPCON_H
#define WW_DPCON_H

#include "d6types.h"
#include <dplay.h>
#include "network.h"

DEFINE_GUID(DEEP6GUID, 0x89bd97a0, 0x7cf1, 0x11cf, 0xa2, 0x99, 0x00, 0x40, 0x05, 0x14, 0x94, 0x80);

extern char *gModemStrings[MAX_MODEMS];
extern int g_iModemStringCount;

int GetModemStrings(void);
int DPInitConnection(char *address, char *phone);
void Network_GetGUIDS(void);
void Network_SetGUIDS(int index);
void Network_FreeSessionList(void);
u8 Network_GetSessions(void);
int Network_Close(void);
int Network_InitNetwork(void);
void Network_DoneNetwork(void);
u8 Network_InitServer(char *name);
u8 Network_InitQuerySession(int index);
u8 Network_InitClient(int index);

#endif

#ifndef WW_GUILD_H
#define WW_GUILD_H

#include "d6types.h"
#include <stdio.h>
#include "gm.h"
#include "npc.h"

extern char gGMaster[GM_NUMOF][26];
extern GmPakHeader GmPakHead;

int ShopMsgTalker(int index);
void ShopMsgTerminate(int index);
int ShopMsgStartDialog(int index);
void CheckShopMsgQueue(void);
void GMMessage(const char *text);
void GMDrawReplyWord(int base, int selection, int pc);
void GMProcessButton(int pc, int button);
void GMProcessItemButton(int pc, int button, int item);
void GMProcessReply(int pc, int input);
int GMReplyReq(int field, int pc);
void GMGreet(int pc);
void GMInitGM(int index);
void GMDoneGM(void);
void GMUpdate(void);
void ReadGmPakFile(void *buffer, int section, int index, FILE *file);
void DoneGM(void);
void GMDoneInterp(void);
void GMInitSpoke(void);
void GMInitInterp(void);

#endif

#ifndef WW_TEXTMSG_H
#define WW_TEXTMSG_H

#include "d6types.h"

#define MAX_QUEUEMSG (32)
#define NUM_SCRIBELINES (12)
#define NUM_SCTEXTLINES (5)
#define MAX_TEXTLINE (128)

extern char iMsg0[256];
extern char iMsg1[256];
extern char iMsg2[128];
extern char iMsg3[128];
extern int gTextMsgOpenFlag;
extern int gScribeFlag;

void ClearTextWindow(int present);
void DisplayTextAlign3(const char *a, const char *b, const char *c, int present);
void FixFormatTextWindow(char *a, char *b, char *c, char *d, int present);
void ClearInfoBarLine(int present);
void DisplayInfoBarLine(const char *text, int present);
void GMDisplayInfoBarLine(const char *text, int refresh);
void DisplayScribe(int force);
char *GetTextMsg(int id);
void CopyTextMsg(char *to, int id);
void QueueCombatMsg(const char *message, int duration, int color);
void CheckTextQueue(void);
void InitMessageQueue(void);
void InitTextMessages(void);
void DoneTextMessages(void);
void QueueTextMsg(int id, int value, int color);
void CheckTextQuTxt(void);

#endif

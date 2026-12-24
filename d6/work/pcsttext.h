#ifndef WW_PCSTTEXT_H
#define WW_PCSTTEXT_H

#include "d6types.h"

extern int gParchButtI;
extern int gParchButtN;
extern int gParchPress;
extern int stattextFlag;

void DisplayStatText(void);
void QueueStatTextMsg(int id, u8 color);
int CheckTextQuStatTxt(void);
void InitStatText(void);

#endif

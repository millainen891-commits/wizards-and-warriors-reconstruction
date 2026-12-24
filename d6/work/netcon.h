#ifndef WW_NETCON_H
#define WW_NETCON_H

#include "d6types.h"

#define NUM_NETCONLINES (24)
#define MAX_NETCONTEXT (128)

extern int netconEnable;
extern int netconInhibit;
extern int netconFlag;
extern int netconIdx;
extern int netconW;
extern int netconH;
extern int netconX;
extern int netconY;
extern char netconText[NUM_NETCONLINES][MAX_NETCONTEXT];

#endif

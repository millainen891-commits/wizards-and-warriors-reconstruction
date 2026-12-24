#ifndef BREAKPOINT_H
#define BREAKPOINT_H

void debugBreak(void);
#pragma aux debugBreak = "int 3";

#endif

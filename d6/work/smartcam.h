#ifndef WW_SMARTCAM_H
#define WW_SMARTCAM_H

#include "d6types.h"

void scam_SetBehavior(int kind);
void scam_Init(Camera *view, GraphObj *target);
void scam_Process(void);
int scam_ObjTooClose(GraphObj *obj);

#endif

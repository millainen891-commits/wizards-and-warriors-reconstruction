#ifndef WW_MONANT_H
#define WW_MONANT_H

#include "d6types.h"

void LoadMonMDLExtend(int type, int slot);
void SetMonMDLExtend(int monster, int type, int slot);
void UpdateMonAnt(void);
void RemoveMonAnt(GraphObj *object);
void InitMonAnt(void);

#endif

#ifndef WW_PCMOUNTS_H
#define WW_PCMOUNTS_H

#include "d6types.h"

void InitPCMounts(void);
int AddPCToMount(int rider, int mount);
void RemovePCFromMount(int rider, int mount);

#endif

#ifndef WW_D6ALLOC_H
#define WW_D6ALLOC_H

#include "d6types.h"

void D6ClearAlloc(void);
void D6free(void *area);
void *D6malloc(u32 bytes);
void *D6calloc(u32 count, u32 size);

#endif

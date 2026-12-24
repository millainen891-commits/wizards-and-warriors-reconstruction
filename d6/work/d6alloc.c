#include <stdio.h>
#include <stdlib.h>
#include "msgreq.h"
#include "winmain.h"
#include "d6alloc.h"

u32 allocTotal = 0;

void D6ClearAlloc(void)
{
	allocTotal = 0;
}

u32 D6TotalAlloc(void)
{
	return allocTotal;
}

void D6DebugAlloc(const char *label)
{
	char text[256];

	sprintf(text, "%s ALLOC = %d 0x%x %dK  ", label, allocTotal,
		allocTotal, allocTotal >> 10);
	D6Debug(text, 1);
}

void D6free(void *area)
{
	free(area);
}

void *D6malloc(u32 bytes)
{
	void *area;
	char text[256];

	if (bytes <= 0)
		return 0;
	allocTotal += bytes;
	area = malloc(bytes);
	if (!area) {
		sprintf(text, "DEEP6: MALLOC ERROR (Size=%d Bytes)", bytes);
		D6Err(text);
	}
	return area;
}

void *D6calloc(u32 count, u32 size)
{
	void *area;
	char text[256];
	u32 bytes;

	bytes = count * size;
	if (bytes <= 0)
		return 0;
	allocTotal += bytes;
	area = calloc(count, size);
	if (!area) {
		sprintf(text, "DEEP6: CALLOC ERROR (Size=%d Bytes)", bytes);
		D6Err(text);
	}
	return area;
}

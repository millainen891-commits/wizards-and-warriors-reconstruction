#ifndef WW_PAKFILE_H
#define WW_PAKFILE_H

#include "d6types.h"
#include <stdio.h>

FILE *OpenPakFile(const char *name);
int ClosePakFile(FILE *file);
void ReadPakFile(FILE *file, long offset, size_t size, void *buffer);

#endif

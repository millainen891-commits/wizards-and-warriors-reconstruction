#include <stdio.h>
#include "d6glob.h"
#include "winmain.h"
#include "pakfile.h"

FILE *OpenPakFile(const char *name)
{
	FILE *file = fopen(name, "rb");

	if (!file) {
		sprintf(zStr, "W&W: Open Error On %s", name);
		D6Err(zStr);
	}
	return file;
}

int ClosePakFile(FILE *file)
{
	return fclose(file);
}

void ReadPakFile(FILE *file, long offset, size_t size, void *buffer)
{
	fseek(file, offset, SEEK_SET);
	fread(buffer, size, 1, file);
}

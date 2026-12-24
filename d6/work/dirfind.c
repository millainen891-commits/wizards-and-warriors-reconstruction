#include <direct.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "d6glob.h"
#include "winmain.h"
#include "dirfind.h"

int dirListN = 0;
char *dirList[1024];
i16 dirListDir[1024];

void InitDirList(void)
{
	dirListN = 0;
}

void DoneDirList(void)
{
	int i;

	for (i = 0; i < dirListN; i++)
		free(dirList[i]);
	dirListN = 0;
}

int TileDir(const char *key)
{
	int i;

	for (i = 0; i < dirListN; i++)
		if (!strcmp(key, dirList[i]))
			return dirListDir[i];
	return -1;
}

void LoadTilesFromDir(int number, const char *suffix)
{
	char pattern[256];
	DIR *stream;
	struct dirent *entry;

	sprintf(pattern, "./tiles/%d/%s", number, suffix);
	stream = opendir(pattern);
	if (!stream) {
		sprintf(zStr, "Can't Find Directory: %s", pattern);
		D6Err(zStr);
		return;
	}
	do {
		entry = readdir(stream);
		if (entry) {
			dirList[dirListN] = malloc(5);
			strncpy(dirList[dirListN], entry->d_name, 4);
			dirList[dirListN][4] = 0;
			strupr(dirList[dirListN]);
			dirListDir[dirListN] = number;
			dirListN++;
		}
	} while (entry);
	closedir(stream);
}

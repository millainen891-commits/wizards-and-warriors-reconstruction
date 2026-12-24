#ifndef WW_DIRFIND_H
#define WW_DIRFIND_H

#include "d6types.h"

void InitDirList(void);
void DoneDirList(void);
int TileDir(const char *key);
void LoadTilesFromDir(int number, const char *suffix);

#endif

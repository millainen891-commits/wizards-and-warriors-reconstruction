#ifndef WW_SNDREAD_H
#define WW_SNDREAD_H

#include "d6types.h"

#define MAX_MSOUND (1024)

extern int gMonSoundNumMax;
extern char *gMonSoundName[MAX_MSOUND];
extern u8 gMonSoundStatus[MAX_MSOUND];

void DoneMSoundBuff(void);
void LoadMSoundFilenames(void);

#endif

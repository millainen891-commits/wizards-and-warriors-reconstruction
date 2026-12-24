#ifndef WW_SOUNDEFX_H
#define WW_SOUNDEFX_H

#include "d6types.h"
#include "audio.h"
#include "soundfx.h"

#define MAX_SFXQUEUE (32)

#define SFXOP_START (0)
#define SFXOP_PLAYONCE (1)
#define SFXOP_NEXT (2)
#define SFXOP_PLAY (3)

#define TALK_NEXT (-2)
#define TALK_NOSOUND (-1)
#define TALK_DONE (0)
#define TALK_PLAYING (1)

extern int sfxHandle[MAX_SFX];
extern int gRestartCDROMTime;
extern int gNarratorPageSeg;
extern i8 gTalkBit[TALKER_NARRATOR + 1];

void InitSFXQueue(void);
void ClearSFXQueue(void);
void PlayPCTalk(int pc, int line, int type);
void CheckSFXQueue(void);
void LoadSounds(void);
void UnloadSounds(void);
void LoadNonResidentSound(int i);
void UnloadNonResidentSounds(void);

#endif

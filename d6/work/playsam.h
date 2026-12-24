#ifndef WW_PLAYSAM_H
#define WW_PLAYSAM_H

#define CDROM_NODISC (-2)
#define CDROM_NODRIVE (-3)

extern int gMusicStarted;

int StartCDMusic(void);
void StopCDMusic(void);
int CDROMMediaCheck(void);
void TerminateMusic(void);
void CheckMP3Music(void);

#endif

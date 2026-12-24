#ifndef WW_MP3PLAY_H
#define WW_MP3PLAY_H

int MP3Play_Init(void);
void MP3Play_Free(void);
void MP3Play_Handle(void);
int MP3Play_Play(const char *filename);
void MP3Play_Stop(void);
int MP3Play_Status(void);

#endif

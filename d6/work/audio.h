#ifndef WW_AUDIO_H
#define WW_AUDIO_H

#define VOLUME_MASTER (0)
#define VOLUME_MUSIC (1)
#define VOLUME_SPEECH (2)
#define VOLUME_EFFECTS (3)
#define VOLUME_AMBIENT (4)
#define NUM_VOLUMES (5)

#define QUIET_MUSIC (0x01)
#define QUIET_SOUND (0x02)

#define MP3_STOPPED (0)
#define MP3_PLAYING (1)
#define MP3_DONE (2)

#define MUSIC_DAYTIME (0)
#define MUSIC_INTENSE (1)
#define MUSIC_SUSPENSE1 (2)
#define MUSIC_SUSPENSE2 (3)
#define MUSIC_EERIE (4)
#define MUSIC_CAUTION (5)
#define MUSIC_THEME (6)
#define MUSIC_GAMENEW (7)
#define NUM_MUSICTRACKS (8)

#define TALKER_NARRATOR (240)

#define SFXKIND_NONE (0)
#define SFXKIND_MONSTER (1)
#define SFXKIND_EFFECT (2)
#define SFXKIND_MISSILE (3)
#define SFXKIND_POINT (4)
#define SFXKIND_FULLVOLUME (5)
#define SFXKIND_BELL (6)
#define SFXKIND_SPEECH (7)
#define SFXKIND_NARRATOR (8)
#define SFXKIND_AMBIENT (9)
#define SFXKIND_PROP (10)
#define SFXKIND_BSPENTITY (11)

#endif

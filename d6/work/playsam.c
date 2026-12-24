#include <string.h>
#include "audio.h"
#include "filepath.h"
#include "spoke.h"
#include "mp3play.h"
#include "playsam.h"

#define DRIVE_CDROM (5)

extern __declspec(dllimport) unsigned __stdcall GetDriveTypeA(const char *);
extern __declspec(dllimport) int __stdcall GetVolumeInformationA(const char *, char *, unsigned,
	unsigned *, unsigned *, unsigned *, char *, unsigned);

extern char gFilePath[NUM_PATHS][MAX_PATHNAME];
extern int gMusicFlag;
extern int gPCStatusFlag;
extern int gSpokeNumber;
extern int gRestartCDROMTime;
extern int g_frameMS;

int gMusicStarted = 0, gMusicTrack = MUSIC_DAYTIME, gMusicSilenceFlag = 0;
char *musicName[NUM_MUSICTRACKS] = {
	"daytime1.mp3", "intense1.mp3", "suspense1.mp3", "suspense2.mp3",
	"eerie1.mp3", "caution1.mp3", "theme1.mp3", "game_new.mp3"
};

int gCDTrackNumber = 2, gCDNumberOfTracks = 1, gCDLastTrack = 2;
int gCDCurrentPosition = 2, gCDPausedFlag = 0, gCDStopped = 0;

int StartCDMusic(void)
{
	char name[256];

	gMusicSilenceFlag = 0;
	gMusicStarted = 1;
	strcpy(name, gFilePath[PATH_MUSIC]);
	strcat(name, musicName[MUSIC_DAYTIME]);
	return MP3Play_Play(name);
}

void StopCDMusic(void)
{
	if (gMusicStarted)
		MP3Play_Stop();
	gMusicStarted = 0;
	gMusicSilenceFlag = 0;
}

int GetDeep6CDRomRoot(void)
{
	char root[6] = "?:\\";
	char name[16];
	int drive;

	for (drive = 'A'; drive <= 'Z'; drive++) {
		root[0] = drive;
		root[3] = 0;
		if (GetDriveTypeA(root) == DRIVE_CDROM && GetVolumeInformationA(root, name, sizeof(name), 0, 0, 0, 0, 0) &&
		    !strcmp(name, "WWKEY0C"))
			return root[0];
	}
	return -1;
}

int CDROMMediaCheck(void)
{
	if (GetDeep6CDRomRoot() < 0)
		return CDROM_NODISC;
	return 0;
}

int PlayMusicTrack(int track)
{
	char name[256];

	gMusicStarted = 1;
	strcpy(name, gFilePath[PATH_MUSIC]);
	strcat(name, musicName[track]);
	return MP3Play_Play(name);
}

void TerminateMusic(void)
{
	gMusicStarted = 0;
	gMusicSilenceFlag = 0;
}

void CheckMP3Music(void)
{
	if (!gMusicFlag || !gMusicStarted || gRestartCDROMTime || MP3Play_Status() != MP3_DONE)
		return;
	if (!gPCStatusFlag) {
		gMusicTrack = MUSIC_DAYTIME;
		if (!gMusicSilenceFlag)
			gMusicSilenceFlag = 5000;
		if (gMusicSilenceFlag > g_frameMS) {
			gMusicSilenceFlag -= g_frameMS;
			return;
		}
		gMusicSilenceFlag = 0;
	} else {
		if (!gMusicSilenceFlag)
			gMusicSilenceFlag = 120000;
		if (gMusicSilenceFlag > g_frameMS) {
			gMusicSilenceFlag -= g_frameMS;
			return;
		}
		gMusicSilenceFlag = 0;
		switch (gSpokeNumber) {
		case SPOKE_OUTDOOR0:
		case SPOKE_OUTDOOR1:
		case SPOKE_OUTDOOR2:
			if (gMusicTrack == MUSIC_DAYTIME)
				gMusicTrack = MUSIC_THEME;
			else
				gMusicTrack = MUSIC_DAYTIME;
			break;
		case SPOKE_CRYPT:
		case SPOKE_LICH:
			if (gMusicTrack == MUSIC_EERIE)
				gMusicTrack = MUSIC_INTENSE;
			else
				gMusicTrack = MUSIC_EERIE;
			break;
		case SPOKE_TEMPLE:
		case SPOKE_CAVES:
			if (gMusicTrack == MUSIC_SUSPENSE1)
				gMusicTrack = MUSIC_INTENSE;
			else
				gMusicTrack = MUSIC_SUSPENSE1;
			break;
		case SPOKE_SHURU:
		case SPOKE_SUNKEN:
			if (gMusicTrack == MUSIC_SUSPENSE2)
				gMusicTrack = MUSIC_INTENSE;
			else
				gMusicTrack = MUSIC_SUSPENSE2;
			break;
		case SPOKE_MINES:
		case SPOKE_SHRINE:
			if (gMusicTrack == MUSIC_CAUTION)
				gMusicTrack = MUSIC_INTENSE;
			else
				gMusicTrack = MUSIC_CAUTION;
			break;
		case SPOKE_PRISON:
		case SPOKE_PYRAMID:
			if (gMusicTrack == MUSIC_GAMENEW)
				gMusicTrack = MUSIC_INTENSE;
			else
				gMusicTrack = MUSIC_GAMENEW;
			break;
		}
	}
	if (gMusicTrack >= NUM_MUSICTRACKS)
		gMusicTrack = MUSIC_DAYTIME;
	PlayMusicTrack(gMusicTrack);
}

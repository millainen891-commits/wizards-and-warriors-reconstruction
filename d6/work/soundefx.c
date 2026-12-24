#include <ctype.h>
#include <stdio.h>
#include <io.h>
#include <string.h>
#include "audioc.h"
#include "d6glob.h"
#include "frate.h"
#include "mp3play.h"
#include "sndread.h"
#include "winmain.h"
#include "soundfx.h"
#include "filepath.h"
#include "audio.h"
#include "soundefx.h"

int sfxHandle[MAX_SFX];

int gRestartCDROMTime = 0, gNarratorPageSeg = -1, SFXQueueIDX = 0;
u8 LanguagePrefix = 'E';

short SFXQueueSEG[MAX_SFXQUEUE], SFXQueueTYPE[MAX_SFXQUEUE], SFXQueuePC[MAX_SFXQUEUE];
int SFXQueueDup[MAX_SFXQUEUE];
short SFXQueueOp[MAX_SFXQUEUE];
int SFXQueueHandle[MAX_SFXQUEUE];
short SFXQueueLINE[MAX_SFXQUEUE];
i8 gTalkBit[TALKER_NARRATOR + 1];

void InitSFXQueue(void)
{
	SFXQueueIDX = 0;
	memset(gTalkBit, 0, sizeof gTalkBit);
	gRestartCDROMTime = 0;
}

void ClearSFXQueue(void)
{
	int i;

	for (i = 0; i < SFXQueueIDX; i++)
		if (SFXQueueOp[i] == SFXOP_PLAYONCE)
			Audio__WaveFini(SFXQueueHandle[i]);
	InitSFXQueue();
}

void PlayPCTalk(int pc, int line, int type)
{
	if (pc != -1 && SFXQueueIDX < MAX_SFXQUEUE) {
		SFXQueuePC[SFXQueueIDX] = pc;
		SFXQueueOp[SFXQueueIDX] = SFXOP_START;
		SFXQueueTYPE[SFXQueueIDX] = type;
		SFXQueueLINE[SFXQueueIDX] = line;
		SFXQueueSEG[SFXQueueIDX] = 0;
		SFXQueueHandle[SFXQueueIDX] = -1;
		SFXQueueDup[SFXQueueIDX] = 0;
		SFXQueueIDX++;
	}
}

void CheckSFXQueue(void)
{
	char path[256];
	vec3_t offset;
	u32 status;
	int main_drive, other_drive, speech_drive;
	int i, j, remove, narrator;
	int shared_drive = 0;
	int next_op, result, pc, speaker;

	main_drive = toupper(gFilePath[PATH_MUSIC][0]);
	if (main_drive < 'A' || main_drive > 'Z' || gFilePath[PATH_MUSIC][1] != ':')
		main_drive = -3;
	other_drive = toupper(gFilePath[PATH_CDROM][0]);
	if (other_drive < 'A' || other_drive > 'Z' || gFilePath[PATH_CDROM][1] != ':')
		other_drive = -1;
	speech_drive = gFilePath[PATH_SPEECH][0];
	speech_drive = toupper(speech_drive);
	if (speech_drive < 'A' || speech_drive > 'Z' || gFilePath[PATH_SPEECH][1] != ':')
		speech_drive = -2;
	if (speech_drive == other_drive && speech_drive == main_drive)
		shared_drive = 1;
	for (i = 0; i < SFXQueueIDX;) {
		remove = 0;
		narrator = 0;
		if (SFXQueuePC[i] < 0)
			remove = 1;
		else switch (SFXQueueOp[i]) {
		case SFXOP_START:
		case SFXOP_NEXT:
			pc = SFXQueuePC[i];
			if (gTalkBit[pc] > TALK_DONE)
				break;
			switch (SFXQueueTYPE[i]) {
			case 'N':
				sprintf(zStr, "000-1611wav/%c%c%06d%_%03d.wav",
				    LanguagePrefix, 'N', SFXQueueLINE[i], SFXQueueSEG[i]);
				strcpy(path, gFilePath[PATH_NARRATOR]);
				strcat(path, zStr);
				narrator = 1;
				gNarratorPageSeg = SFXQueueSEG[i];
				next_op = SFXOP_PLAY;
				break;
			case 'P':
				sprintf(path, "pctalk/wav/pct%05d.wav", SFXQueueLINE[i]);
				next_op = SFXOP_PLAYONCE;
				break;
			case 'C':
				speaker = gMonster[pc].npcId;
				sprintf(zStr, "%03d-1611wav/%c%c%04d%02d_%03d.wav",
				    speaker, LanguagePrefix, 'C', SFXQueueLINE[i],
				    SFXQueueSEG[i], speaker);
				strcpy(path, gFilePath[PATH_SPEECH]);
				strcat(path, zStr);
				next_op = SFXOP_PLAY;
				break;
			case 'K':
				speaker = pc - MAX_PC;
				sprintf(zStr, "K%02d-1611wav/%c%c%04d%02d_%03d.wav",
				    speaker, LanguagePrefix, 'K', SFXQueueLINE[i],
				    SFXQueueSEG[i], speaker);
				strcpy(path, gFilePath[PATH_SPEECH]);
				strcat(path, zStr);
				next_op = SFXOP_PLAY;
				break;
			}
			if (access(path, 0) == 0) {
				if (gMusicFlag && shared_drive && !narrator) {
					MP3Play_Stop();
					gRestartCDROMTime = 60000;
				}
				SFXQueueHandle[i] = Audio__WaveInit(path);
			} else
				SFXQueueHandle[i] = -1;
			if (SFXQueueHandle[i] < 0) {
				remove = 1;
				if (SFXQueueOp[i] == SFXOP_START)
					gTalkBit[SFXQueuePC[i]] = TALK_NOSOUND;
				else {
					gTalkBit[SFXQueuePC[i]] = TALK_DONE;
					if (SFXQueueTYPE[i] == 'N')
						gNarratorPageSeg = -1;
				}
				break;
			}
			SFXQueueOp[i] = next_op;
			gTalkBit[SFXQueuePC[i]] = TALK_PLAYING;
			switch (SFXQueueTYPE[i]) {
			case 'K':
			case 'N':
				offset[0] = 0;
				offset[1] = 0;
				offset[2] = 0;
				SFXQueueDup[i] = Audio__WavePlay_Ex(SFXQueueHandle[i],
				    0, SFXKIND_NARRATOR, 0, offset);
				break;
			case 'C':
			case 'P':
				pc = SFXQueuePC[i];
				offset[1] = gMonster[pc].height;
				offset[0] = 0;
				offset[2] = 0;
				SFXQueueDup[i] = Audio__WavePlay_Ex(SFXQueueHandle[i],
				    0, SFXKIND_SPEECH, pc, offset);
				break;
			}
			break;
		case SFXOP_PLAY:
			result = Audio__WaveStatus(SFXQueueHandle[i], SFXQueueDup[i], &status);
			if (status == 'STOP' || status == 'LOST' || result < 0) {
				Audio__WaveFini(SFXQueueHandle[i]);
				SFXQueueHandle[i] = -1;
				SFXQueueDup[i] = 0;
				gTalkBit[SFXQueuePC[i]] = TALK_NEXT;
				SFXQueueSEG[i]++;
				SFXQueueOp[i] = SFXOP_NEXT;
				if (SFXQueueTYPE[i] == 'N')
					gNarratorPageSeg = SFXQueueSEG[i];
			}
			break;
		case SFXOP_PLAYONCE:
			result = Audio__WaveStatus(SFXQueueHandle[i], SFXQueueDup[i], &status);
			if (status == 'STOP' || status == 'LOST' || result < 0) {
				Audio__WaveFini(SFXQueueHandle[i]);
				SFXQueueHandle[i] = -1;
				pc = SFXQueuePC[i];
				gTalkBit[pc] = TALK_DONE;
				remove = 1;
			}
			break;
		}
		if (remove) {
			SFXQueueIDX--;
			for (j = i; j < SFXQueueIDX; j++) {
				SFXQueueOp[j] = SFXQueueOp[j + 1];
				SFXQueuePC[j] = SFXQueuePC[j + 1];
				SFXQueueTYPE[j] = SFXQueueTYPE[j + 1];
				SFXQueueLINE[j] = SFXQueueLINE[j + 1];
				SFXQueueSEG[j] = SFXQueueSEG[j + 1];
				SFXQueueHandle[j] = SFXQueueHandle[j + 1];
				SFXQueueDup[j] = SFXQueueDup[j + 1];
			}
		} else
			i++;
	}
	if (gRestartCDROMTime) {
		if (gRestartCDROMTime > g_frameMS)
			gRestartCDROMTime -= g_frameMS;
		else
			gRestartCDROMTime = 0;
	}
}

void LoadSounds(void)
{
	char name[256];
	long i;

	LoadMSoundFilenames();
	for (i = 0; i < MAX_SFX; i++)
		sfxHandle[i] = -1;
	for (i = 0; i < gMonSoundNumMax; i++) {
		if (gMonSoundName[i] && gMonSoundStatus[i] == 1) {
			sprintf(name, "sounds/%s.wav", gMonSoundName[i]);
			sfxHandle[i] = Audio__WaveInit(name);
			if (sfxHandle[i] < 0) {
				sprintf(zStr, "DEEP6: Unable To Load SFX: %s (%d)",
				    name, sfxHandle[i]);
				D6Err(zStr);
			}
		}
	}
}

void UnloadSounds(void)
{
	long i;

	for (i = 0; i < MAX_SFX; i++) {
		if (sfxHandle[i] >= 0)
			Audio__WaveFini(sfxHandle[i]);
		sfxHandle[i] = -1;
	}
	DoneMSoundBuff();
}

void LoadNonResidentSound(int i)
{
	char name[256];

	if (i < 0 || i >= gMonSoundNumMax || sfxHandle[i] != -1 ||
	    gMonSoundStatus[i] == 1)
		return;
	sprintf(name, "sounds/%s.wav", gMonSoundName[i]);
	sfxHandle[i] = Audio__WaveInit(name);
	if (sfxHandle[i] < 0) {
		sprintf(zStr, "DEEP6: Unable To Load SFX: %s (%d)", name, sfxHandle[i]);
		D6Err(zStr);
	}
}

void UnloadNonResidentSounds(void)
{
	int i;

	for (i = 0; i < MAX_SFX; i++)
		if (sfxHandle[i] >= 0 && gMonSoundStatus[i] != 1) {
			Audio__WaveFini(sfxHandle[i]);
			sfxHandle[i] = -1;
		}
}

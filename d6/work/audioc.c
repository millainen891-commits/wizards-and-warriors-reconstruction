#include <windows.h>
#include <mmsystem.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include "effect.h"
#include "graphobj.h"
#include "missile.h"
#include "d6glob.h"
#include "efx.h"
#include "globals.h"
#include "mp3play.h"
#include "msgreq.h"
#include "playsam.h"
#include "scenload.h"
#include "sfxcache.h"
#include "virtualc.h"
#include "terrain.h"
#include "trig.h"
#include "audioc.h"

#define MAX_WAVES (500)
#define MAX_WAVEDUPS (8)

#define VALID_WAVE(handle) ((handle) >= 0 && (handle) < MAX_WAVES)

typedef struct {
	u8 tracked;
	int kind;
	int index;
	vec3_t offset;
	float nearDistance;
	float range;
} SFXData;

SFXData g_SFX_Data[MAX_WAVES][MAX_WAVEDUPS];
static DWORD Audio__CDAuxDevSystemVolume;
static u32 Audio__CDAuxDevID;
static HWND Audio__hwnd;
static u32 Audio__CDwDeviceID;
static LPDIRECTSOUNDBUFFER Audio__DSPrimary;

static LPDIRECTSOUNDBUFFER Audio__DSSecondary[MAX_WAVES][MAX_WAVEDUPS];
LPDIRECTSOUND Audio__DS;

static vec3_t aud_Base = { 0, 0, 0 };
static vec3_t aud_Right = { 0, 0, 1 };
static vec3_t aud_Front = { 0, 0, 1 };
static int Audio__CDAuxDevValid = 0;
static int Audio__CDNotifyFlag = 0;
extern int VirtualFile__open(const char *name, void **view, DWORD *size);
extern struct SoundItem *SFXCache_GetItem(int handle, int d);
int Audio__DSInit(void);
int Audio__DSFini(void);
int Audio__DSPrimaryInit(void);
int Audio__WaveSetVolPan(int, int, int, int);

LPDIRECTSOUND Audio__DSGet(void)
{
	return Audio__DS;
}

int Audio__Init(HWND window)
{
	Audio__hwnd = window;
	if (Audio__DSInit() < 0)
		return -1;
	memset(g_SFX_Data, 0, sizeof g_SFX_Data);
	if (!(gQuietFlag & QUIET_MUSIC))
		MP3Play_Init();
	return 0;
}

int Audio__Fini(void)
{
	TerminateMusic();
	if (!(gQuietFlag & QUIET_MUSIC))
		MP3Play_Free();
	if (Audio__DSFini() < 0)
		return -1;
	Audio__hwnd = 0;
	return 0;
}

int Audio__DSInit(void)
{
	if (DirectSoundCreate(NULL, &Audio__DS, NULL) != DS_OK)
		return -1;
	if (Audio__DS->lpVtbl->SetCooperativeLevel(Audio__DS, Audio__hwnd, DSSCL_PRIORITY) != DS_OK)
		return -2;
	if (Audio__DSPrimaryInit() < 0)
		return -3;
	return 0;
}

int Audio__DSFini(void)
{
	int h;

	for (h = 0; h < MAX_WAVES; h++)
		Audio__WaveFini(h);
	Audio__DSPrimary->lpVtbl->Release(Audio__DSPrimary);
	if (Audio__DS) {
		if (Audio__DS->lpVtbl->Release(Audio__DS))
			return -(MAX_WAVES + 1);
		Audio__DS = 0;
	}
	return 0;
}

int Audio__DSWaveSetFormat(WAVEFORMATEX *format, int bits, int rate, int channels)
{
	format->wFormatTag = WAVE_FORMAT_PCM;
	format->nChannels = channels;
	format->nSamplesPerSec = rate;
	format->nAvgBytesPerSec = channels * rate * bits / 8;
	format->nBlockAlign = channels * bits / 8;
	format->wBitsPerSample = bits;
	format->cbSize = 0;
	return 0;
}

int Audio__DSPrimaryInit(void)
{
	DSBUFFERDESC desc;
	WAVEFORMATEX format;

	memset(&desc, 0, sizeof desc);
	memset(&format, 0, sizeof format);
	desc.dwSize = sizeof desc;
	desc.dwFlags = DSBCAPS_PRIMARYBUFFER;
	if (Audio__DS->lpVtbl->CreateSoundBuffer(Audio__DS, &desc, &Audio__DSPrimary, 0))
		return -1;
	Audio__DSWaveSetFormat(&format, 16, 11025, 2);
	if (Audio__DSPrimary->lpVtbl->SetFormat(Audio__DSPrimary, &format))
		return -2;
	return 0;
}

int Audio__Wave2DFini(int h, int d)
{
	SFXCache_DeleteInstance(h);
	return 0;
}

int Audio__WaveFiniDup(int h, int d)
{
	return Audio__Wave2DFini(h, d);
}

int Audio__StreamFini(int h)
{
	return Audio__Wave2DFini(h, 0);
}

int Audio__WaveFini(int handle)
{
	int d;

	for (d = 0; d < MAX_WAVEDUPS; d++)
		Audio__WaveFiniDup(handle, d);
	return 0;
}

int Audio__WaveRelease(void)
{
	int h, d;

	for (h = 0; h < MAX_WAVES; h++)
		for (d = 1; d < MAX_WAVEDUPS; d++)
			Audio__WaveFiniDup(h, d);
	return 0;
}

int Audio__WaveFileOpen(const char *filename, WAVEFORMATEX **format, u8 **samples, DWORD *size)
{
	int handle;
	WAVEFORMATEX *fmt;
	u8 *data, *cursor;
	DWORD length, sample_bytes, i;

	handle = VirtualFile__open(filename, &data, &length);
	if (handle < 0)
		return -1;
	fmt = (WAVEFORMATEX *)(data + 20);
	cursor = data;
	for (i = 0; i < length - 4; i++, cursor++)
		if (*(u32 *)cursor == mmioFOURCC('d', 'a', 't', 'a'))
			break;
	cursor += 4;
	sample_bytes = *(u32 *)cursor;
	cursor += 4;
	*format = fmt;
	*samples = cursor;
	*size = sample_bytes;
	return handle;
}

int Audio__WaveFileClose(int handle)
{
	if (VirtualFile__close(handle))
		return -1;
	return 0;
}

int Audio__WaveHandleFind(void)
{
	int h, slot = -1;

	for (h = 0; h < MAX_WAVES; h++)
		if (!Audio__DSSecondary[h][0]) {
			slot = h;
			break;
		}
	return slot;
}

int Audio__WaveDuplicateFind(int handle)
{
	int d;

	if (!VALID_WAVE(handle))
		return -1;
	if (!Audio__DSSecondary[handle][0])
		return -2;
	for (d = 1; d < MAX_WAVEDUPS; d++)
		if (!Audio__DSSecondary[handle][d])
			return d;
	return -3;
}

int Audio__WaveFindStopped(int handle)
{
	int d;
	u32 status;

	if (!VALID_WAVE(handle))
		return -1;
	for (d = 1; d < MAX_WAVEDUPS; d++) {
		if (Audio__DSSecondary[handle][d]) {
			SFXCache_GetStatus(handle, d, &status);
			if (status == 'STOP')
				return d;
		}
	}
	return -2;
}

int Audio__Wave2DDuplicate(int handle)
{
	int d = Audio__WaveDuplicateFind(handle);

	if (d < 0)
		return -1;
	if (Audio__DS->lpVtbl->DuplicateSoundBuffer(Audio__DS,
	    Audio__DSSecondary[handle][0], &Audio__DSSecondary[handle][d]))
		return -2;
	return d;
}

int Audio__StreamInit(WAVEFORMATEX *format, u32 bytes)
{
	DSBUFFERDESC desc;
	int h, error;
	LPDIRECTSOUNDBUFFER b;
	void *p1, *p2;
	DWORD n1, n2;

	h = Audio__WaveHandleFind();
	if (h == -1)
		return -1;
	memset(&desc, 0, sizeof desc);
	desc.dwSize = sizeof desc;
	desc.dwFlags = DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN | DSBCAPS_LOCSOFTWARE | DSBCAPS_STATIC;
	desc.dwBufferBytes = bytes;
	desc.lpwfxFormat = format;
	if (Audio__DS->lpVtbl->CreateSoundBuffer(Audio__DS, &desc,
	                                       &Audio__DSSecondary[h][0], 0))
		return -2;
	b = Audio__DSSecondary[h][0];
	if (b->lpVtbl->Lock(b, 0, desc.dwBufferBytes, &p1, &n1, &p2, &n2, 0)) {
		error = -3;
		goto release_buffer;
	}
	if (p2) {
		error = -4;
		goto release_buffer;
	}
	b = Audio__DSSecondary[h][0];
	if (b->lpVtbl->Unlock(b, p1, n1, p2, n2)) {
		error = -5;
		goto release_buffer;
	}
	return h;
release_buffer:
	b = Audio__DSSecondary[h][0];
	b->lpVtbl->Release(b);
	Audio__DSSecondary[h][0] = 0;
	return error;
}

int Audio__StreamPlay(int h)
{
	LPDIRECTSOUNDBUFFER b = Audio__DSSecondary[h][0];

	if (b->lpVtbl->Play(b, 0, 0, DSBPLAY_LOOPING) != DS_OK)
		return -1;
	return 0;
}

int Audio__StreamStop(int h)
{
	if (Audio__DSSecondary[h][0]->lpVtbl->Stop(Audio__DSSecondary[h][0]) != DS_OK)
		return -1;
	return 0;
}

int Audio__StreamData(int h, const u8 *source, u32 block_size, u32 block_index)
{
	LPDIRECTSOUNDBUFFER b;
	void *p1 = 0, *p2 = 0;
	DWORD n1 = 0, n2 = 0;

	b = Audio__DSSecondary[h][0];
	if (b->lpVtbl->Lock(b, block_size * block_index, block_size,
	                   &p1, &n1, &p2, &n2, 0))
		return -1;
	memcpy(p1, source, n1);
	if (p2)
		memcpy(p2, source + n1, n2);
	b = Audio__DSSecondary[h][0];
	if (b->lpVtbl->Unlock(b, p1, n1, p2, n2))
		return -2;
	return 0;
}

int Audio__Wave2DInit(const char *name)
{
	LPDIRECTSOUNDBUFFER b;
	DWORD n1;
	WAVEFORMATEX *fmt;
	u8 *sample_data;
	DSBUFFERDESC desc;
	void *p1, *p2;
	DWORD size, n2;
	int file, h, hr, error;

	h = Audio__WaveHandleFind();
	if (h == -1)
		return -1;
	file = Audio__WaveFileOpen(name, &fmt, &sample_data, &size);
	if (file < 0)
		return -2;
	memset(&desc, 0, sizeof desc);
	desc.dwSize = sizeof desc;
	desc.dwFlags = DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN | DSBCAPS_LOCSOFTWARE | DSBCAPS_STATIC;
	desc.dwBufferBytes = size;
	desc.lpwfxFormat = fmt;
	hr = Audio__DS->lpVtbl->CreateSoundBuffer(Audio__DS, &desc,
	                                         &Audio__DSSecondary[h][0], 0);
	if (hr) {
		sprintf(zStr, "HR BAD @WAVE2DINIT = 0x%X", hr);
		D6Debug(zStr, 1);
		error = -3;
		goto close_error;
	}
	b = Audio__DSSecondary[h][0];
	if (b->lpVtbl->Lock(b, 0, desc.dwBufferBytes, &p1, &n1, &p2, &n2, 0)) {
		error = -4;
		goto close_error;
	}
	if (p2) {
		error = -5;
		goto close_error;
	}
	memcpy(p1, sample_data, desc.dwBufferBytes);
	if (Audio__WaveFileClose(file) != 0)
		return -6;
	return h;
close_error:
	Audio__WaveFileClose(file);
	return error;
}

int Audio__WaveInit(const char *name)
{
	return SFXCache_CreateInstance(name);
}

int Audio__WaveBufferStatus(LPDIRECTSOUNDBUFFER b, u32 *result)
{
	DWORD flags;

	if (b->lpVtbl->GetStatus(b, &flags))
		return -1;
	*result = 'STOP';
	if (flags & DSBSTATUS_PLAYING)
		*result = 'PLAY';
	if (flags & DSBSTATUS_LOOPING)
		*result = 'LOOP';
	if (flags & DSBSTATUS_BUFFERLOST)
		*result = 'LOST';
	return 0;
}

int Audio__WaveStatus(int h, int d, u32 *status)
{
	if (SFXCache_GetStatus(h, d, status) < 0)
		return -1;
	return 0;
}

int Audio__Wave2DPlay(int h, int d, int flags)
{
	return SFXCache_Play(h, d, flags);
}

int Audio__Wave2DStart(int h, int flags)
{
	int d;

	if (!VALID_WAVE(h))
		return -1;
	d = Audio__WaveFindStopped(h);
	if (d < 0) {
		d = Audio__Wave2DDuplicate(h);
		if (d < 0)
			return -2;
	}
	if (Audio__Wave2DPlay(h, d, flags) < 0)
		return -3;
	return d;
}

static int Audio__VecAngle(float x1, float z1, float x2, float z2)
{
	double z = z2 - z1;
	double x = x2 - x1;
	int angle;

	if (x == 0 && z == 0)
		return 0;
	angle = (int)(atan2(z, x) * 10430.37835047045) / 64;
	angle = ANGLE_360 - angle;
	return (angle + ANGLE_90) & ANGLE_MASK;
}

void Audio__SetDistanceVolume(int h, int d, const vec3_t pos, int kind)
{
	vec3_t delta;
	float distance, range = g_SFX_Data[h][d].range;
	int volume;

	if (range <= 0)
		volume = 0;
	else {
		VectorSubtract(pos, aud_Base, delta);
		distance = VectorMagnitude(delta) - g_SFX_Data[h][d].nearDistance;
		if (distance < 0)
			distance = 0;
		else if (distance > range)
			distance = range;
		volume = DSBVOLUME_MIN * distance / range;
	}
	volume += gSoundVolumeControl[VOLUME_MASTER];
	switch (kind) {
	case SFXKIND_NONE: break;
	case SFXKIND_SPEECH: case SFXKIND_NARRATOR: volume += gSoundVolumeControl[VOLUME_SPEECH]; break;
	case SFXKIND_AMBIENT: volume += gSoundVolumeControl[VOLUME_AMBIENT]; break;
	case SFXKIND_PROP: volume += gSoundVolumeControl[VOLUME_EFFECTS]; break;
	case SFXKIND_BSPENTITY: volume += gSoundVolumeControl[VOLUME_EFFECTS]; break;
	default: volume += gSoundVolumeControl[VOLUME_EFFECTS];
	}
	if (volume < DSBVOLUME_MIN)
		volume = DSBVOLUME_MIN;
	SFXCache_WaveSetVol(h, d, volume);
}

void Audio__SetPanANDVolume(int h, int d, const vec3_t pos, int kind)
{
	int heading, angle, pan, volume, behind = 0;
	float range, distance, rear;
	vec3_t vector;

	if (g_SFX_Data[h][d].range == 0) {
		SFXCache_WaveSetPan(h, d, 0);
		volume = 0;
	} else {
		VectorAdd(aud_Base, aud_Front, vector);
		heading = Audio__VecAngle(aud_Base[0], aud_Base[2], vector[0], vector[2]);
		angle = (Audio__VecAngle(aud_Base[0], aud_Base[2], pos[0], pos[2]) - heading) & ANGLE_MASK;
		if (angle > ANGLE_180)
			angle -= ANGLE_360;
		if (angle > ANGLE_90) {
			rear = (angle - ANGLE_90) / 256.0f;
			angle = ANGLE_90 - (angle - ANGLE_90);
			behind = 1;
		} else if (angle < -ANGLE_90) {
			rear = (-angle - ANGLE_90) / 256.0f;
			angle = -ANGLE_90 - (angle + ANGLE_90);
			behind = 1;
		}
		pan = angle * (1200.0f / 256.0f);
		SFXCache_WaveSetPan(h, d, pan);
		range = g_SFX_Data[h][d].range;
		if (range <= 0)
			volume = 0;
		else {
			VectorSubtract(pos, aud_Base, vector);
			distance = VectorMagnitude(vector) - g_SFX_Data[h][d].nearDistance;
			if (distance < 0)
				distance = 0;
			else if (distance > range)
				distance = range;
			volume = DSBVOLUME_MIN * distance / range;
			if (behind)
				volume -= (int)(rear * 1200);
		}
	}
	volume += gSoundVolumeControl[VOLUME_MASTER];
	switch (kind) {
	case SFXKIND_NONE: break;
	case SFXKIND_SPEECH: case SFXKIND_NARRATOR: volume += gSoundVolumeControl[VOLUME_SPEECH]; break;
	case SFXKIND_BELL: case SFXKIND_AMBIENT: volume += gSoundVolumeControl[VOLUME_AMBIENT]; break;
	case SFXKIND_MONSTER: case SFXKIND_EFFECT: case SFXKIND_MISSILE: case SFXKIND_POINT: case SFXKIND_FULLVOLUME:
	case SFXKIND_PROP: case SFXKIND_BSPENTITY: volume += gSoundVolumeControl[VOLUME_EFFECTS]; break;
	default: volume += gSoundVolumeControl[VOLUME_EFFECTS];
	}
	if (volume < DSBVOLUME_MIN)
		volume = DSBVOLUME_MIN;
	SFXCache_WaveSetVol(h, d, volume);
}

void Audio__SetLocationPan(int h, int d, const vec3_t pos)
{
	vec3_t front;
	int angle, heading, pan;

	if (g_SFX_Data[h][d].range == 0) {
		SFXCache_WaveSetPan(h, d, 0);
		return;
	}
	VectorAdd(aud_Base, aud_Front, front);
	heading = Audio__VecAngle(aud_Base[0], aud_Base[2], front[0], front[2]);
	angle = Audio__VecAngle(aud_Base[0], aud_Base[2], pos[0], pos[2]);
	angle = (angle - heading) & ANGLE_MASK;
	if (angle > ANGLE_180)
		angle -= ANGLE_360;
	if (angle > ANGLE_90)
		angle = ANGLE_90 - (angle - ANGLE_90);
	if (angle < -ANGLE_90)
		angle = -ANGLE_90 - (angle + ANGLE_90);
	pan = angle * (3500.0f / 256.0f);
	SFXCache_WaveSetPan(h, d, pan);
}

int Audio__Wave2DStart_Ex(int h, int play, const vec3_t pos, int kind, float range)
{
	int d;

	if (!VALID_WAVE(h))
		return -1;
	d = SFXCache_FetchReference(h);
	if (d >= 0) {
		if (kind != SFXKIND_BELL) {
			g_SFX_Data[h][d].nearDistance = 2 * TILE_SIZE;
			g_SFX_Data[h][d].range = 32 * TILE_SIZE;
		}
		switch (kind) {
		case SFXKIND_AMBIENT:
			g_SFX_Data[h][d].range = 64 * TILE_SIZE;
			break;
		case SFXKIND_SPEECH:
			if (range != 0)
				g_SFX_Data[h][d].range = range;
			break;
		case SFXKIND_NONE:
		case SFXKIND_NARRATOR:
			g_SFX_Data[h][d].range = 0;
			break;
		case SFXKIND_FULLVOLUME:
			g_SFX_Data[h][d].range = 0;
			break;
		case SFXKIND_BELL:
			g_SFX_Data[h][d].nearDistance = 7 * TILE_SIZE;
			g_SFX_Data[h][d].range = 256 * TILE_SIZE;
			break;
		case SFXKIND_PROP:
			g_SFX_Data[h][d].nearDistance = TILE_SIZE;
			g_SFX_Data[h][d].range = range;
			break;
		case SFXKIND_BSPENTITY:
			g_SFX_Data[h][d].nearDistance = 2 * TILE_SIZE;
			g_SFX_Data[h][d].range = 32 * TILE_SIZE;
			break;
		}
	} else {
		return -3;
	}
	Audio__SetPanANDVolume(h, d, pos, kind);
	if (Audio__Wave2DPlay(h, d, play) < 0)
		return -4;
	return d;
}

int Audio__WavePlay(int h, int play)
{
	vec3_t origin;
	int d;

	origin[0] = 0;
	origin[1] = 0;
	origin[2] = 0;
	d = Audio__Wave2DStart_Ex(h, play, origin, SFXKIND_NONE, 0);

	if (d >= 0)
		g_SFX_Data[h][d].tracked = 0;
	return d;
}

int Audio__WavePlay_Ex(int h, int play, int kind, int index, vec3_t offset)
{
	vec3_t pos;
	int d, track;
	float range;

	track = 0;
	range = 0;
	switch (kind) {
	case SFXKIND_NONE:
		pos[0] = 0;
		pos[1] = 0;
		pos[2] = 0;
		break;
	case SFXKIND_MONSTER:
		if (gMonster[index].active) {
			VectorCopy(gMonster[index].position, pos);
			VectorAdd(pos, offset, pos);
			track = 1;
		} else {
			return 0;
		}
		break;
	case SFXKIND_SPEECH:
		if (gMonster[index].active) {
			VectorCopy(gMonster[index].position, pos);
			VectorAdd(pos, offset, pos);
			track = 1;
			if (gMonster[index].npcId == NPC_CETUDE1 || gMonster[index].npcId == NPC_SARELLIA || gMonster[index].npcId == NPC_ALASHAKAHN ||
			    gMonster[index].npcId == NPC_VEMOURA || gMonster[index].npcId == NPC_CETUDE2 || gMonster[index].npcId == NPC_CETUDE3 ||
			    gMonster[index].npcId == NPC_ORACLE || gMonster[index].npcId == NPC_OLDKNIGHT1 || gMonster[index].npcId == NPC_OLDKNIGHT2 ||
			    gMonster[index].npcId == NPC_OLDKNIGHT3 || gMonster[index].npcId == NPC_HALEABUS1 || gMonster[index].npcId == NPC_HALEABUS2 ||
			    gMonster[index].npcId == NPC_ANEPHAS1 || gMonster[index].npcId == NPC_ANEPHAS2 || gMonster[index].npcId == NPC_OAKENMIR ||
			    gMonster[index].npcId == NPC_URTHDALA)
				range = -1.0f;
		} else {
			return 0;
		}
		break;
	case SFXKIND_EFFECT:
		VectorCopy(gEffect[index]->position, pos);
		VectorAdd(pos, offset, pos);
		track = 1;
		break;
	case SFXKIND_MISSILE:
		VectorCopy(gMissile[index].gObj->position, pos);
		VectorAdd(pos, offset, pos);
		track = 1;
		break;
	case SFXKIND_POINT:
		VectorCopy(offset, pos);
		break;
	case SFXKIND_FULLVOLUME:
		VectorCopy(offset, pos);
		break;
	case SFXKIND_BELL:
		VectorCopy(offset, pos);
		track = 1;
		break;
	case SFXKIND_NARRATOR:
		pos[0] = 0;
		pos[1] = 0;
		pos[2] = 0;
		break;
	case SFXKIND_AMBIENT:
		VectorCopy(offset, pos);
		break;
	case SFXKIND_PROP:
		if (gTerrObj[index]) {
			VectorCopy(gTerrObj[index]->position, pos);
			track = 1;
			offset[0] = 0;
			range = offset[2];
			offset[2] = 0;
			VectorAdd(pos, offset, pos);
		} else {
			return 0;
		}
		break;
	case SFXKIND_BSPENTITY:
		VectorCopy(offset, pos);
		track = 1;
		break;
	default:
		pos[0] = 0;
		pos[1] = 0;
		pos[2] = 0;
		break;
	}
	d = Audio__Wave2DStart_Ex(h, play, pos, kind, range);
	if (track && d >= 0) {
		g_SFX_Data[h][d].tracked = 1;
		g_SFX_Data[h][d].kind = kind;
		g_SFX_Data[h][d].index = index;
		VectorCopy(offset, g_SFX_Data[h][d].offset);
	}
	return d;
}

int Audio__Update(const vec3_t pos, mat3_t orientation)
{
	vec3_t source;
	u32 status;
	int h, d, result;

	VectorCopy(pos, source);
	VectorCopy(pos, aud_Base);
	VectorCopy(orientation[2], aud_Front);
	VectorCopy(orientation[0], aud_Right);
	for (h = 0; h < MAX_WAVES; h++) {
		for (d = 0; d < MAX_WAVEDUPS; d++) {
			if (SFXCache_GetItem(h, d) && g_SFX_Data[h][d].tracked) {
				result = Audio__WaveStatus(h, d, &status);
				if (status != 'STOP' && status != 'LOST' && result >= 0) {
					switch (g_SFX_Data[h][d].kind) {
					case SFXKIND_EFFECT:
						VectorCopy(gEffect[g_SFX_Data[h][d].index]->position, source);
						VectorAdd(source, g_SFX_Data[h][d].offset, source);
						Audio__SetPanANDVolume(h, d, source, g_SFX_Data[h][d].kind);
						break;
					case SFXKIND_MONSTER:
					case SFXKIND_SPEECH:
						if (gMonster[g_SFX_Data[h][d].index].active) {
							VectorCopy(gMonster[g_SFX_Data[h][d].index].position, source);
							VectorAdd(source, g_SFX_Data[h][d].offset, source);
							Audio__SetPanANDVolume(h, d, source, g_SFX_Data[h][d].kind);
						}
						break;
					case SFXKIND_PROP:
						if (gTerrObj[g_SFX_Data[h][d].index]) {
							VectorCopy(gTerrObj[g_SFX_Data[h][d].index]->position, source);
							VectorAdd(source, g_SFX_Data[h][d].offset, source);
							Audio__SetPanANDVolume(h, d, source, g_SFX_Data[h][d].kind);
						}
						break;
					case SFXKIND_BSPENTITY:
						VectorCopy(g_SFX_Data[h][d].offset, source);
						Audio__SetPanANDVolume(h, d, source, g_SFX_Data[h][d].kind);
						break;
					}
				} else {
					g_SFX_Data[h][d].tracked = 0;
				}
			}
		}
	}
	SFXCache_PurgeToSize(0x200000);
	return 0;
}

int Audio__WavePlayVolPan(int h, int d, int vol, int pan, int flags)
{
	if (Audio__WaveSetVolPan(h, d, vol, pan) < 0)
		return -1;
	if (Audio__Wave2DPlay(h, d, flags) < 0)
		return -2;
	return 0;
}

int Audio__WaveStopDup(int h, int d)
{
	return SFXCache_WaveStop(h, d);
}

int Audio__WaveStop(int h)
{
	int d;

	for (d = 0; d < MAX_WAVEDUPS; d++)
		Audio__WaveStopDup(h, d);
	return 0;
}

int Audio__WaveStopRewind(int h, int d)
{
	return SFXCache_WaveStopRewind(h, d);
}

int Audio__WaveRewind(int h, int d)
{
	return SFXCache_WaveRewind(h, d);
}

int Audio__WaveSetVol(int h, int d, int volume)
{
	return SFXCache_WaveSetVol(h, d, volume);
}

int Audio__WaveSetPan(int h, int d, int pan)
{
	return SFXCache_WaveSetPan(h, d, pan);
}

int Audio__WaveSetVolPan(int h, int d, int vol, int pan)
{
	int error;

	error = Audio__WaveSetVol(h, d, vol);
	if (error < 0)
		return -1;
	error = Audio__WaveSetPan(h, d, pan);
	if (error < 0)
		return -2;
	return 0;
}

int Audio__CDFormat(void);

int Audio__CDInit(void)
{
	MCI_OPEN_PARMS open;
	AUXCAPS caps;
	u32 i, count;

	open.lpstrDeviceType = "cdaudio";
	if (mciSendCommandA(0, MCI_OPEN, MCI_OPEN_TYPE, (DWORD)&open))
		return -1;
	Audio__CDwDeviceID = open.wDeviceID;
	if (Audio__CDFormat() < 0)
		return -2;
	Audio__CDAuxDevValid = 0;
	count = auxGetNumDevs();
	if (count) {
		for (i = 0; i < count; i++) {
			if (auxGetDevCapsA(i, &caps, sizeof caps))
				return 0;
			if (caps.wTechnology & AUXCAPS_CDAUDIO) {
				if (!(caps.dwSupport & AUXCAPS_VOLUME))
					return 0;
				Audio__CDAuxDevID = i;
				break;
			}
		}
		if (i == count)
			return 0;
		if (auxGetVolume(Audio__CDAuxDevID, &Audio__CDAuxDevSystemVolume))
			return 0;
		Audio__CDAuxDevValid = 1;
	}
	return 0;
}

int Audio__CDFini(void)
{
	if (Audio__CDwDeviceID) {
		if (mciSendCommandA(Audio__CDwDeviceID, MCI_CLOSE, 0, 0))
			return -1;
		Audio__CDwDeviceID = 0;
	}
	if (Audio__CDAuxDevValid &&
	    auxSetVolume(Audio__CDAuxDevID, Audio__CDAuxDevSystemVolume))
		return -2;
	return 0;
}

int Audio__CDFormat(void)
{
	MCI_SET_PARMS set;
	DWORD flags = MCI_SET_TIME_FORMAT | Audio__CDNotifyFlag;

	set.dwTimeFormat = MCI_FORMAT_TMSF;
	if (mciSendCommandA(Audio__CDwDeviceID, MCI_SET, flags, (DWORD)&set))
		return -1;
	return 0;
}

int Audio__CDSeek(u32 position)
{
	MCI_SEEK_PARMS seek;
	DWORD flags = MCI_TO | Audio__CDNotifyFlag;

	seek.dwTo = position;
	seek.dwCallback = (DWORD)Audio__hwnd;
	if (mciSendCommandA(Audio__CDwDeviceID, MCI_SEEK, flags, (DWORD)&seek))
		return -1;
	return 0;
}

int Audio__CDPlay(void)
{
	MCI_PLAY_PARMS play;
	DWORD flags = Audio__CDNotifyFlag;

	play.dwCallback = (DWORD)Audio__hwnd;
	if (mciSendCommandA(Audio__CDwDeviceID, MCI_PLAY, flags, (DWORD)&play))
		return -1;
	return 0;
}

int Audio__CDSetVolume(int percent)
{
	u32 volume;

	if (Audio__CDAuxDevValid) {
		volume = percent * 655.35;
		if (volume > 0xffff)
			volume = 0xffff;
		if (auxSetVolume(Audio__CDAuxDevID, volume | (volume << 16)))
			return -1;
	}
	return 0;
}

int Audio__CDPlayFrom(u32 from)
{
	MCI_PLAY_PARMS play;
	DWORD flags = MCI_FROM | Audio__CDNotifyFlag;

	play.dwFrom = from;
	play.dwCallback = (DWORD)Audio__hwnd;
	if (mciSendCommandA(Audio__CDwDeviceID, MCI_PLAY, flags, (DWORD)&play))
		return -1;
	return 0;
}

int Audio__CDPlayTo(u32 to)
{
	MCI_PLAY_PARMS play;
	DWORD flags = MCI_TO | Audio__CDNotifyFlag;

	play.dwTo = to;
	play.dwCallback = (DWORD)Audio__hwnd;
	if (mciSendCommandA(Audio__CDwDeviceID, MCI_PLAY, flags, (DWORD)&play))
		return -1;
	return 0;
}

int Audio__CDPlayFromTo(u32 from, u32 to)
{
	MCI_PLAY_PARMS play;
	DWORD flags = MCI_FROM | MCI_TO | Audio__CDNotifyFlag;

	play.dwFrom = from;
	play.dwTo = to;
	play.dwCallback = (DWORD)Audio__hwnd;
	if (mciSendCommandA(Audio__CDwDeviceID, MCI_PLAY, flags, (DWORD)&play))
		return -1;
	return 0;
}

int Audio__CDPlayTracks(int start, int tracks)
{
	DWORD from, to;

	from = MCI_MAKE_TMSF(start, 0, 0, 0);
	to = MCI_MAKE_TMSF(start + tracks, 0, 0, 0);
	if (Audio__CDPlayFromTo(from, to) < 0)
		return -1;
	return 0;
}

int Audio__CDPlayTrack(int track)
{
	if (Audio__CDPlayTracks(track, 1) < 0)
		return -1;
	return 0;
}

int Audio__CDTracks(u32 *tracks)
{
	MCI_STATUS_PARMS status;
	DWORD flags = MCI_STATUS_ITEM | Audio__CDNotifyFlag;

	status.dwCallback = (DWORD)Audio__hwnd;
	status.dwItem = MCI_STATUS_NUMBER_OF_TRACKS;
	if (mciSendCommandA(Audio__CDwDeviceID, MCI_STATUS, flags, (DWORD)&status))
		return -1;
	*tracks = status.dwReturn;
	return 0;
}

int Audio__CDMode(u32 *mode)
{
	MCI_STATUS_PARMS status;
	DWORD flags = MCI_STATUS_ITEM | Audio__CDNotifyFlag;

	status.dwCallback = (DWORD)Audio__hwnd;
	status.dwItem = MCI_STATUS_MODE;
	status.dwReturn = 0;
	if (mciSendCommandA(Audio__CDwDeviceID, MCI_STATUS, flags, (DWORD)&status))
		return -1;
	*mode = status.dwReturn;
	switch (*mode) {
	case MCI_MODE_NOT_READY: *mode = 'NOTR'; break;
	case MCI_MODE_PAUSE: *mode = 'PAUS'; break;
	case MCI_MODE_PLAY: *mode = 'PLAY'; break;
	case MCI_MODE_STOP: *mode = 'STOP'; break;
	case MCI_MODE_OPEN: *mode = 'OPEN'; break;
	case MCI_MODE_RECORD: *mode = 'RECO'; break;
	case MCI_MODE_SEEK: *mode = 'SEEK'; break;
	default: *mode = '    ';
	}
	return 0;
}

int Audio__CDPresent(u32 *present)
{
	MCI_STATUS_PARMS status;
	DWORD flags = MCI_STATUS_ITEM | Audio__CDNotifyFlag;

	status.dwCallback = (DWORD)Audio__hwnd;
	status.dwItem = MCI_STATUS_MEDIA_PRESENT;
	status.dwReturn = 0;
	if (mciSendCommandA(Audio__CDwDeviceID, MCI_STATUS, flags, (DWORD)&status))
		return -1;
	*present = status.dwReturn;
	return 0;
}

int Audio__CDTrackType(u32 track, u32 *type)
{
	MCI_STATUS_PARMS status;
	DWORD flags = MCI_STATUS_ITEM | MCI_TRACK | Audio__CDNotifyFlag;

	status.dwCallback = (DWORD)Audio__hwnd;
	status.dwTrack = track;
	status.dwItem = MCI_CDA_STATUS_TYPE_TRACK;
	status.dwReturn = 0;
	if (mciSendCommandA(Audio__CDwDeviceID, MCI_STATUS, flags, (DWORD)&status))
		return -1;
	*type = status.dwReturn;
	switch (*type) {
	case MCI_CDA_TRACK_AUDIO: *type = 'CDAU'; break;
	case MCI_CDA_TRACK_OTHER: *type = 'OTHE'; break;
	}
	return 0;
}

int Audio__CDTrackLength(u32 track, u32 *length)
{
	MCI_STATUS_PARMS status;
	DWORD flags = MCI_STATUS_ITEM | MCI_TRACK | Audio__CDNotifyFlag;

	status.dwCallback = (DWORD)Audio__hwnd;
	status.dwTrack = track;
	status.dwItem = MCI_STATUS_LENGTH;
	status.dwReturn = 0;
	if (mciSendCommandA(Audio__CDwDeviceID, MCI_STATUS, flags, (DWORD)&status))
		return -1;
	*length = status.dwReturn;
	return 0;
}

int Audio__CDPosition(u32 *position)
{
	MCI_STATUS_PARMS status;
	DWORD flags = MCI_STATUS_ITEM | Audio__CDNotifyFlag;

	status.dwCallback = (DWORD)Audio__hwnd;
	status.dwItem = MCI_STATUS_POSITION;
	if (mciSendCommandA(Audio__CDwDeviceID, MCI_STATUS, flags, (DWORD)&status))
		return -1;
	*position = status.dwReturn;
	return 0;
}

int Audio__CDPause(void)
{
	MCI_GENERIC_PARMS parms;
	DWORD flags = Audio__CDNotifyFlag;

	parms.dwCallback = (DWORD)Audio__hwnd;
	if (mciSendCommandA(Audio__CDwDeviceID, MCI_PAUSE, flags, (DWORD)&parms))
		return -1;
	return 0;
}

int Audio__CDStop(void)
{
	MCI_GENERIC_PARMS parms;
	DWORD flags = Audio__CDNotifyFlag;

	parms.dwCallback = (DWORD)Audio__hwnd;
	if (mciSendCommandA(Audio__CDwDeviceID, MCI_STOP, flags, (DWORD)&parms))
		return -1;
	return 0;
}

int Audio__CDSetNotify(int enable)
{
	return Audio__CDNotifyFlag = enable != 0;
}

void Audio__CDNotify(u32 notification, u32 device, void (*callback)(void))
{
	if (callback)
		callback();
}

int Audio__WaveGetPosition(int h, int d, DWORD *play, DWORD *write)
{
	LPDIRECTSOUNDBUFFER b = Audio__DSSecondary[h][d];

	if (b->lpVtbl->GetCurrentPosition(b, play, write) != DS_OK)
		return -1;
	return 0;
}

void Audio__StreamTest(void)
{
	int file, stream;
	DWORD block_size, play_position, write_position;
	WAVEFORMATEX *format;
	u8 *samples;
	DWORD current, previous, cursor, bytes, sample_bytes, buffer_size;

	file = Audio__WaveFileOpen("music/intense1.wav", &format, &samples, &sample_bytes);
	cursor = 0;
	previous = 0;
	current = 0;
	buffer_size = format->nAvgBytesPerSec;
	block_size = buffer_size / 15;
	buffer_size *= 2;
	stream = Audio__StreamInit(format, buffer_size);
	bytes = buffer_size;
	if (bytes > sample_bytes)
		bytes = sample_bytes;
	Audio__StreamData(stream, samples + cursor, bytes, 0);
	cursor += bytes;
	if (cursor >= sample_bytes)
		cursor = 0;
	Audio__StreamPlay(stream);
	do {
		while (previous == current) {
			Audio__WaveGetPosition(stream, 0, &play_position, &write_position);
			current = play_position / block_size;
		}
		bytes = block_size;
		if (cursor + bytes > sample_bytes)
			bytes = sample_bytes - cursor;
		if (Audio__StreamData(stream, samples + cursor, bytes, previous) < 0)
			break;
		cursor += bytes;
		previous = current;
		if (cursor >= sample_bytes)
			cursor = 0;
	} while (!GetAsyncKeyState(VK_SPACE));
	Audio__StreamStop(stream);
	Audio__StreamFini(stream);
	Audio__WaveFileClose(file);
}

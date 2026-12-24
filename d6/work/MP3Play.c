#include <stddef.h>
#include <string.h>
#include <mss.h>
#include "d6glob.h"
#include "frate.h"
#include "mp3play.h"

#define STREAM_FREE (0x01)
#define STREAM_OPEN (0x02)
#define STREAM_FADEIN (0x04)
#define STREAM_FADEOUT (0x08)

#define MIN_DIGITALRATE (11025)
#define MAX_DIGITALRATE (22050)
#define MAX_AILVOLUME (127)

typedef struct MusicStream {
	u32 state;
	u32 status;
	int volume;
	float fraction;
	HSTREAM handle;
	char filename[256];
} MusicStream;

static HDIGDRIVER demoDIG = NULL;
static int digitalRate = MAX_DIGITALRATE;
static int digitalBits = 16;
static int digitalChans = 1;
static int bMP3Active = 0;
static MusicStream s_MP3Stream;

#define RESET_STREAM(s) ((s)->handle = NULL, (s)->status = SMP_DONE, \
	(s)->volume = 0, (s)->state = STREAM_FREE, (s)->filename[0] = 0)

#define STOP_STREAM(s) do { \
	(s)->status = AIL_stream_status((s)->handle); \
	if ((s)->status != SMP_DONE) \
		AIL_pause_stream((s)->handle, 1); \
	AIL_close_stream((s)->handle); \
	RESET_STREAM(s); \
} while (0)

static HDIGDRIVER WAVE_init_driver(void)
{
	static PCMWAVEFORMAT mp3WaveFormat;
	char device[128];
	HDIGDRIVER driver;
	unsigned rate;
	u16 channelCount;

	AIL_set_preference(DIG_USE_WAVEOUT, 0);
	while (digitalRate >= MIN_DIGITALRATE) {
		channelCount = digitalChans;
		mp3WaveFormat.wf.wFormatTag = WAVE_FORMAT_PCM;
		mp3WaveFormat.wf.nChannels = channelCount;
		mp3WaveFormat.wf.nAvgBytesPerSec = digitalRate * (digitalBits / 8) * digitalChans;
		rate = digitalRate;
		mp3WaveFormat.wf.nBlockAlign = (digitalBits / 8) * digitalChans;
		mp3WaveFormat.wBitsPerSample = digitalBits;
		mp3WaveFormat.wf.nSamplesPerSec = rate;

		if (!AIL_waveOutOpen(&driver, NULL, WAVE_MAPPER, (LPWAVEFORMAT)&mp3WaveFormat)) {
			strcpy(device, "Device: ");
			AIL_digital_configuration(driver, NULL, NULL,
				device + strlen(device));
			if (!AIL_get_preference(DIG_USE_WAVEOUT) && strstr(device, "Emulated")) {
				AIL_waveOutClose(driver);
				AIL_set_preference(DIG_USE_WAVEOUT, 1);
				goto waveMapper;
			} else {
				return driver;
			}
		} else if (!AIL_get_preference(DIG_USE_WAVEOUT)) {
waveMapper:
			AIL_set_preference(DIG_USE_WAVEOUT, 1);
		} else {
			digitalRate /= 2;
			if (digitalRate < MIN_DIGITALRATE && digitalBits == 8)
				digitalRate = MAX_DIGITALRATE;
		}
	}
	driver = NULL;
	return driver;
}

static int MP3Play_NewStream(const char *filename, int volume)
{
	MusicStream *s;

	if (!bMP3Active)
		return 0;
	s = &s_MP3Stream;
	if (s->state != STREAM_FREE) {
		AIL_pause_stream(s->handle, 1);
		AIL_close_stream(s->handle);
		RESET_STREAM(s);
	}
	if (!s)
		return 0;
	s->handle = AIL_open_stream(demoDIG, filename, 0);
	if (!s->handle)
		return 0;
	AIL_set_stream_loop_count(s->handle, 1);
	AIL_set_stream_volume(s->handle, volume);
	AIL_auto_service_stream(s->handle, 1);
	AIL_start_stream(s->handle);
	s->state = STREAM_OPEN;
	s->volume = volume;
	strcpy(s->filename, filename);
	return 1;
}

int MP3Play_Init(void)
{
	AIL_set_redist_directory("./MilesRD");
	AIL_startup();
	demoDIG = WAVE_init_driver();
	if (demoDIG) {
		s_MP3Stream.state = STREAM_FREE;
		s_MP3Stream.status = SMP_DONE;
		s_MP3Stream.handle = NULL;
		s_MP3Stream.filename[0] = 0;
		bMP3Active = 1;
		return 1;
	}
	AIL_shutdown();
	return 0;
}

void MP3Play_Free(void)
{
	MusicStream *s;

	if (bMP3Active) {
		s = &s_MP3Stream;
		if (s->state == STREAM_OPEN)
			STOP_STREAM(s);
		bMP3Active = 0;
		AIL_shutdown();
	}
}

void MP3Play_Handle(void)
{
	int target, whole;
	float step;
	MusicStream *s;

	if (!bMP3Active)
		return;
	s = &s_MP3Stream;
	if (s->state != STREAM_OPEN)
		return;
	s->status = AIL_stream_status(s->handle);
	target = 127.0f * (gSoundVolumeControl[VOLUME_MUSIC] * 0.01f);
	if (target > MAX_AILVOLUME)
		target = MAX_AILVOLUME;
	else if (target < 0)
		target = 0;
	step = g_sysframetime * 64.0f;
	if (s->state & STREAM_FADEIN) {
		s->state &= ~STREAM_FADEOUT;
		whole = (int)(s->fraction += step);
		if (whole) {
			s->fraction -= whole;
			s->volume += whole;
		}
		if (s->volume >= target) {
			s->volume = target;
			s->state &= ~STREAM_FADEIN;
		}
		AIL_set_stream_volume(s->handle, target);
	} else if (s->state & STREAM_FADEOUT) {
		s->state &= ~STREAM_FADEIN;
		whole = (int)(s->fraction += step);
		if (whole) {
			s->fraction -= whole;
			s->volume -= whole;
		}
		if (s->volume <= 0) {
			s->volume = 0;
			s->state &= ~STREAM_FADEOUT;
			AIL_pause_stream(s->handle, 1);
		}
		AIL_set_stream_volume(s->handle, target);
	} else if (s->volume != target) {
		s->volume = target;
		AIL_set_stream_volume(s->handle, target);
	}
	if (s->status == SMP_DONE) {
		AIL_close_stream(s->handle);
		s->handle = NULL;
		s->state = STREAM_FREE;
		s->filename[0] = 0;
	}
}

int MP3Play_Play(const char *filename)
{
	int volume;

	if (!bMP3Active)
		return 0;
	volume = 127.0f * (gSoundVolumeControl[VOLUME_MUSIC] * 0.01f);
	if (volume > MAX_AILVOLUME)
		volume = MAX_AILVOLUME;
	else if (volume < 0)
		volume = 0;
	if (MP3Play_NewStream(filename, volume))
		return 1;
	return 0;
}

void MP3Play_Stop(void)
{
	MusicStream *s;

	if (bMP3Active) {
		s = &s_MP3Stream;
		if (s->state == STREAM_OPEN)
			STOP_STREAM(s);
	}
}

void MP3Play_FadeIn(void)
{
	if (bMP3Active && s_MP3Stream.state == STREAM_OPEN) {
		AIL_set_stream_volume(s_MP3Stream.handle, 0);
		AIL_pause_stream(s_MP3Stream.handle, 0);
		s_MP3Stream.fraction = 0.0f;
		s_MP3Stream.volume = 0;
		s_MP3Stream.state &= STREAM_FADEOUT;
		s_MP3Stream.state |= STREAM_FADEIN;
	}
}

void MP3Play_FadeOut(void)
{
	if (bMP3Active && s_MP3Stream.state == STREAM_OPEN) {
		s_MP3Stream.fraction = 0.0f;
		s_MP3Stream.state &= STREAM_FADEIN;
		s_MP3Stream.state |= STREAM_FADEOUT;
	}
}

void MP3Play_Pause(int pause)
{
	if (bMP3Active && s_MP3Stream.state == STREAM_OPEN) {
		AIL_pause_stream(s_MP3Stream.handle, pause);
		s_MP3Stream.status = AIL_stream_status(s_MP3Stream.handle);
	}
}

int MP3Play_Status(void)
{
	if (bMP3Active && s_MP3Stream.state == STREAM_OPEN) {
		s_MP3Stream.status = AIL_stream_status(s_MP3Stream.handle);
		switch (s_MP3Stream.status) {
		case SMP_PLAYING:
			return MP3_PLAYING;
		case SMP_STOPPED:
			return MP3_STOPPED;
		case SMP_DONE:
			break;
		case SMP_PLAYINGBUTRELEASED:
			break;
		default:
			return MP3_DONE;
		}
	}
	return MP3_DONE;
}

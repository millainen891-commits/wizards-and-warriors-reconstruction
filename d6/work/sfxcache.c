#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "audioc.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "msgreq.h"
#include "sfxcache.h"

#define MAX_SNDREFS (700)
#define MAX_SNDITEMS (64)
#define MAX_SNDDUPS (8)

#define SNDREF_EMPTY (0x01)
#define SNDREF_LOADED (0x02)
#define SNDITEM_LOOPING (0x40000)

typedef struct SoundItem {
	struct SoundItem *next;
	struct SoundItem *prev;
	u32 flags;
	u32 size;
	LPDIRECTSOUNDBUFFER primary;
	LPDIRECTSOUNDBUFFER duplicates[MAX_SNDDUPS];
	struct SoundRef *ref;
} SoundItem;

typedef struct SoundRef {
	u32 flags;
	char *filename;
	SoundItem *item;
} SoundRef;

SoundItem *pSndItems = NULL;
SoundItem *pFreeHEAD = NULL;
SoundItem *pUsedHEAD = NULL;
SoundItem *pUsedTAIL = NULL;
SoundRef pSndRefs[MAX_SNDREFS];
extern int Audio__WaveFileOpen(const char *, WAVEFORMATEX **, u8 **, DWORD *);

#define VALID_REF(handle) ((handle) >= 0 && (handle) < MAX_SNDREFS)
#define VALID_DUP(handle, d) (VALID_REF(handle) && (d) >= 0 && (d) < MAX_SNDDUPS)

#define UNLINK_USED(item) do { \
	SoundItem *previous = (item)->prev, *following; \
	if (previous) \
		previous->next = (item)->next; \
	following = (item)->next; \
	if (following) \
		following->prev = (item)->prev; \
	if ((item) == pUsedHEAD) \
		pUsedHEAD = pUsedHEAD->next; \
	if ((item) == pUsedTAIL) \
		pUsedTAIL = pUsedTAIL->prev; \
} while (0)

#define APPEND_USED(item) do { \
	(item)->next = NULL; \
	(item)->prev = pUsedTAIL; \
	if (pUsedTAIL) \
		pUsedTAIL->next = (item); \
	pUsedTAIL = (item); \
	if (!pUsedHEAD) \
		pUsedHEAD = (item); \
} while (0)

#define PREPEND_FREE(item) do { \
	(item)->prev = NULL; \
	(item)->next = pFreeHEAD; \
	if (pFreeHEAD) \
		pFreeHEAD->prev = (item); \
	pFreeHEAD = (item); \
} while (0)

#define STOP_RELEASE(buffer) do { \
	if (buffer) { \
		(buffer)->lpVtbl->Stop(buffer); \
		(buffer)->lpVtbl->Release(buffer); \
		(buffer) = NULL; \
	} \
} while (0)

static void SFXCache_ReSortItem(SoundItem *item)
{
	if (item != pUsedTAIL) {
		UNLINK_USED(item);
		APPEND_USED(item);
	}
}

static int SFXCache_IsActive(SoundItem *item)
{
	int i;
	u32 status;

	if (item && item->primary) {
		for (i = 0; i < MAX_SNDDUPS; i++) {
			if (item->duplicates[i]) {
				Audio__WaveBufferStatus(item->duplicates[i], &status);
				if (status != 'STOP' && status != 'LOST')
					return 1;
			}
		}
	}
	return 0;
}

static SoundItem *SFXCache_NewItem(SoundRef *ref)
{
	SoundItem *item;
	int index, result;
	void *first, *second;
	u8 *samples;
	WAVEFORMATEX *format;
	DWORD status, size, firstSize, secondSize;
	DSBUFFERDESC desc;

	if (pFreeHEAD) {
		item = pFreeHEAD;
		pFreeHEAD = pFreeHEAD->next;
		if (pFreeHEAD)
			pFreeHEAD->prev = NULL;
		item->prev = item->next = NULL;
	} else {
		for (item = pUsedHEAD; item; item = item->next) {
			for (index = 0; index < MAX_SNDDUPS; index++) {
				if (item->duplicates[index]) {
					result = item->duplicates[index]->lpVtbl->GetStatus(item->duplicates[index], &status);
					if (!result && ((status & DSBSTATUS_PLAYING) || (status & DSBSTATUS_LOOPING) ||
					    (status & DSBSTATUS_BUFFERLOST)))
						break;
				}
			}
			if (index == MAX_SNDDUPS) {
				for (index = 0; index < MAX_SNDDUPS; index++) {
					if (item->duplicates[index]) {
						item->duplicates[index]->lpVtbl->Release(item->duplicates[index]);
						item->duplicates[index] = NULL;
					}
				}
				item->primary->lpVtbl->Release(item->primary);
				item->primary = NULL;
				item->size = 0;
				UNLINK_USED(item);
				item->prev = item->next = NULL;
				break;
			}
		}
		if (!item)
			return NULL;
	}
	if (item->ref) {
		item->ref->flags = SNDREF_EMPTY;
		item->ref->item = NULL;
	}

	index = Audio__WaveFileOpen(ref->filename, &format, &samples, &size);
	if (index < 0)
		goto fail;
	memset(&desc, 0, sizeof desc);
	desc.dwSize = sizeof desc;
	desc.dwFlags = DSBCAPS_CTRLVOLUME | DSBCAPS_CTRLPAN | DSBCAPS_LOCSOFTWARE | DSBCAPS_STATIC;
	desc.dwBufferBytes = size;
	desc.lpwfxFormat = format;
	result = Audio__DS->lpVtbl->CreateSoundBuffer(Audio__DS, &desc, &item->primary, NULL);
	if (result) {
		sprintf(zStr, "HR BAD @WAVE2DINIT = 0x%X", result);
		D6Debug(zStr, 1);
		goto fail;
	}
	if (item->primary->lpVtbl->Lock(item->primary, 0, desc.dwBufferBytes,
	    &first, &firstSize, &second, &secondSize, 0) || second)
		goto fail;
	memcpy(first, samples, desc.dwBufferBytes);
	item->primary->lpVtbl->Unlock(item->primary, first, firstSize, second, secondSize);
	item->primary->lpVtbl->SetCurrentPosition(item->primary, 0);
	Audio__WaveFileClose(index);
	item->size = desc.dwBufferBytes;
	APPEND_USED(item);
	ref->flags = SNDREF_LOADED;
	item->ref = ref;
	ref->item = item;
	return item;

fail:
	if (item->primary) {
		item->primary->lpVtbl->Release(item->primary);
		item->primary = NULL;
	}
	item->size = 0;
	PREPEND_FREE(item);
	Audio__WaveFileClose(index);
	return NULL;
}

static int SFXCache_GetInstanceRef(const char *filename)
{
	SoundRef *ref;
	int i, slot = -1;

	for (ref = pSndRefs, i = 0; i < MAX_SNDREFS; ref++, i++) {
		if (ref->filename)
			continue;
		if (ref->item) {
			D6Debug("SFXCache_GetInstanceRef(): FAIL", 1);
			return -1;
		}
		slot = i;
		ref->filename = D6calloc(strlen(filename) + 1, 1);
		strcpy(ref->filename, filename);
		break;
	}
	return slot;
}

int SFXCache_CreateInstance(const char *filename)
{
	return SFXCache_GetInstanceRef(filename);
}

static int SFXCache_NewDuplicate(SoundItem *item)
{
	int i;

	if (!item)
		return -1;
	for (i = 0; i < MAX_SNDDUPS; i++) {
		if (!item->duplicates[i]) {
			if (Audio__DS->lpVtbl->DuplicateSoundBuffer(Audio__DS, item->primary,
			    &item->duplicates[i]))
				return -2;
			item->duplicates[i]->lpVtbl->SetCurrentPosition(item->duplicates[i], 0);
			return i;
		}
	}
	return -3;
}

static int SFXCache_WaveFindStopped(SoundItem *item)
{
	int i;
	DWORD status;

	if (!item)
		return -1;
	for (i = 0; i < MAX_SNDDUPS; i++) {
		if (item->duplicates[i]) {
			item->duplicates[i]->lpVtbl->GetStatus(item->duplicates[i], &status);
			if (!(status & DSBSTATUS_PLAYING) && !(status & DSBSTATUS_LOOPING) && !(status & DSBSTATUS_BUFFERLOST))
				return i;
		}
	}
	return -2;
}

int SFXCache_FetchReference(int handle)
{
	SoundRef *ref;
	SoundItem *item;
	int slot;

	if (!VALID_REF(handle))
		return -1;
	ref = &pSndRefs[handle];
	if (ref->flags & SNDREF_LOADED) {
		item = ref->item;
	} else {
		if (ref->item) {
			D6Debug("SFXCache_GetInstanceRef(): FAIL", 1);
			return -2;
		}
		item = SFXCache_NewItem(ref);
	}
	if (!item)
		return -3;
	slot = SFXCache_WaveFindStopped(item);
	if (slot < 0) {
		slot = SFXCache_NewDuplicate(item);
		if (slot < 0)
			return -2;
	}
	return slot;
}

void SFXCache_Create(void)
{
	SoundItem *item;
	SoundRef *ref;
	int i, d;

	pSndItems = D6malloc(MAX_SNDITEMS * sizeof *item);
	for (i = 0, ref = pSndRefs; i < MAX_SNDREFS; i++, ref++) {
		ref->flags = SNDREF_EMPTY;
		ref->filename = NULL;
		ref->item = NULL;
	}
	pFreeHEAD = NULL;
	pUsedHEAD = NULL;
	pUsedTAIL = NULL;
	for (item = pSndItems, i = 0; i < MAX_SNDITEMS; item++, i++) {
		item->flags = SNDREF_EMPTY;
		item->size = 0;
		item->primary = NULL;
		item->ref = NULL;
		for (d = 0; d < MAX_SNDDUPS; d++)
			item->duplicates[d] = NULL;
		if (!pFreeHEAD) {
			item->prev = item->next = NULL;
		} else {
			pFreeHEAD->prev = item;
			item->prev = NULL;
			item->next = pFreeHEAD;
		}
		pFreeHEAD = item;
	}
}

void SFXCache_Free(void)
{
	int i, d;
	SoundItem *item;
	SoundRef *ref;

	for (i = 0, ref = pSndRefs; i < MAX_SNDREFS; i++, ref++) {
		if (ref->filename) {
			free(ref->filename);
			ref->filename = NULL;
		}
		ref->flags = SNDREF_EMPTY;
		ref->item = NULL;
	}
	for (item = pSndItems, i = 0; i < MAX_SNDITEMS; item++, i++) {
		for (d = 0; d < MAX_SNDDUPS; d++)
			STOP_RELEASE(item->duplicates[d]);
		STOP_RELEASE(item->primary);
		item->ref = NULL;
	}
	free(pSndItems);
	pSndItems = NULL;
}

void SFXCache_DeleteInstance(int handle)
{
	int d;
	SoundRef *ref;
	SoundItem *item;

	if (!VALID_REF(handle))
		return;
	ref = &pSndRefs[handle];
	if (!ref->filename)
		return;
	if (ref->flags & SNDREF_LOADED) {
		item = ref->item;
		if (!item) {
			sprintf(zStr, "DeleteInstance: FAIL");
			D6Debug(zStr, 1);
			return;
		}
		item->ref = NULL;
		for (d = 0; d < MAX_SNDDUPS; d++)
			STOP_RELEASE(item->duplicates[d]);
		item->primary->lpVtbl->Release(item->primary);
		item->primary = NULL;
		item->size = 0;
		UNLINK_USED(item);
		PREPEND_FREE(item);
		ref->flags = SNDREF_EMPTY;
		ref->item = NULL;
	}
	free(ref->filename);
	ref->filename = NULL;
}

int SFXCache_GetStatus(int handle, int d, u32 *status)
{
	SoundRef *ref;
	SoundItem *item;

	if (!VALID_DUP(handle, d))
		return -1;
	ref = &pSndRefs[handle];
	if (!(ref->flags & SNDREF_LOADED))
		return -2;
	item = ref->item;
	if (!item || !item->duplicates[d])
		return -3;
	if (Audio__WaveBufferStatus(item->duplicates[d], status) < 0)
		return -4;
	return 0;
}

int SFXCache_Play(int handle, int d, int loop)
{
	SoundRef *ref;
	SoundItem *item;
	HRESULT result;

	if (!VALID_DUP(handle, d))
		return -1;
	ref = &pSndRefs[handle];
	if (!(ref->flags & SNDREF_LOADED))
		return -2;
	item = ref->item;
	if (!item || !item->duplicates[d])
		return -3;
	result = item->duplicates[d]->lpVtbl->Play(item->duplicates[d], 0, 0, loop ? DSBPLAY_LOOPING : 0);
	if (loop)
		item->flags |= SNDITEM_LOOPING;
	SFXCache_ReSortItem(item);
	if (result)
		return -4;
	return 0;
}

int SFXCache_WaveStop(int handle, int d)
{
	SoundRef *ref;
	SoundItem *item;

	if (!VALID_DUP(handle, d))
		return -1;
	ref = &pSndRefs[handle];
	if (!(ref->flags & SNDREF_LOADED))
		return -2;
	item = ref->item;
	if (!item || !item->duplicates[d])
		return -3;
	if (item->duplicates[d]->lpVtbl->Stop(item->duplicates[d]))
		return -4;
	item->flags &= ~SNDITEM_LOOPING;
	return 0;
}

int SFXCache_WaveStopRewind(int handle, int d)
{
	SoundRef *ref;
	SoundItem *item;

	if (!VALID_DUP(handle, d))
		return -1;
	ref = &pSndRefs[handle];
	if (!(ref->flags & SNDREF_LOADED))
		return -2;
	item = ref->item;
	if (!item || !item->duplicates[d])
		return -3;
	if (item->duplicates[d]->lpVtbl->Stop(item->duplicates[d]))
		return -4;
	if (item->duplicates[d]->lpVtbl->SetCurrentPosition(item->duplicates[d], 0))
		return -5;
	item->flags &= ~SNDITEM_LOOPING;
	return 0;
}

int SFXCache_WaveRewind(int handle, int d)
{
	SoundRef *ref;
	SoundItem *item;

	if (!VALID_DUP(handle, d))
		return -1;
	ref = &pSndRefs[handle];
	if (!(ref->flags & SNDREF_LOADED))
		return -2;
	item = ref->item;
	if (!item || !item->duplicates[d])
		return -3;
	if (item->duplicates[d]->lpVtbl->SetCurrentPosition(item->duplicates[d], 0))
		return -4;
	return 0;
}

int SFXCache_WaveSetVol(int handle, int d, int volume)
{
	SoundRef *ref;
	SoundItem *item;

	if (!VALID_DUP(handle, d))
		return -1;
	ref = &pSndRefs[handle];
	if (!(ref->flags & SNDREF_LOADED))
		return -2;
	item = ref->item;
	if (!item || !item->duplicates[d])
		return -3;
	if (item->duplicates[d]->lpVtbl->SetVolume(item->duplicates[d], volume))
		return -4;
	return 0;
}

int SFXCache_WaveSetPan(int handle, int d, int pan)
{
	SoundRef *ref;
	SoundItem *item;

	if (!VALID_DUP(handle, d))
		return -1;
	ref = &pSndRefs[handle];
	if (!(ref->flags & SNDREF_LOADED))
		return -2;
	item = ref->item;
	if (!item || !item->duplicates[d])
		return -3;
	if (item->duplicates[d]->lpVtbl->SetPan(item->duplicates[d], pan))
		return -4;
	return 0;
}

SoundItem *SFXCache_GetItem(int handle, int d)
{
	SoundRef *ref;
	SoundItem *item;

	if (!VALID_DUP(handle, d))
		return NULL;
	ref = &pSndRefs[handle];
	if (!(ref->flags & SNDREF_LOADED))
		return NULL;
	item = ref->item;
	if (!item || !item->duplicates[d])
		return NULL;
	return item;
}

void SFXCache_PurgeAll(void)
{
	SoundItem *item;
	SoundRef *ref;
	int i, d;

	pFreeHEAD = NULL;
	pUsedHEAD = NULL;
	pUsedTAIL = NULL;
	for (item = pSndItems, i = 0; i < MAX_SNDITEMS; item++, i++) {
		for (d = 0; d < MAX_SNDDUPS; d++)
			STOP_RELEASE(item->duplicates[d]);
		STOP_RELEASE(item->primary);
		item->ref = NULL;
		item->flags = SNDREF_EMPTY;
		item->size = 0;
		if (!pFreeHEAD) {
			item->prev = item->next = NULL;
			pFreeHEAD = item;
		} else {
			pFreeHEAD->prev = item;
			item->prev = NULL;
			item->next = pFreeHEAD;
			pFreeHEAD = item;
		}
	}
	for (i = 0, ref = pSndRefs; i < MAX_SNDREFS; i++, ref++) {
		ref->flags = SNDREF_EMPTY;
		ref->item = NULL;
	}
}

u32 SFXCache_GetSize(void)
{
	u32 total = 0;
	SoundItem *item, *prev;

	for (item = pUsedTAIL; item; item = prev) {
		prev = item->prev;
		if (item->flags & SNDITEM_LOOPING)
			SFXCache_ReSortItem(item);
		total += item->size;
	}
	return total;
}

void SFXCache_PurgeToSize(u32 limit)
{
	u32 total = SFXCache_GetSize();
	SoundItem *item, *next;
	int d;

	for (item = pUsedHEAD; item; item = next) {
		next = item->next;
		if (total < limit)
			break;
		if (!SFXCache_IsActive(item)) {
			UNLINK_USED(item);
			if (item->ref) {
				item->ref->flags = SNDREF_EMPTY;
				item->ref->item = NULL;
			}
			total -= item->size;
			for (d = 0; d < MAX_SNDDUPS; d++)
				STOP_RELEASE(item->duplicates[d]);
			STOP_RELEASE(item->primary);
			item->ref = NULL;
			item->flags = SNDREF_EMPTY;
			item->size = 0;
			PREPEND_FREE(item);
		}
	}
}

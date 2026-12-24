#include <windows.h>
#include <mmsystem.h>
#include <string.h>
#include <mbstring.h>
#include "cheatkey.h"

static DWORD s_oldAutoRunValue;

extern "C" {
void tracklen_cryptBinary(unsigned char *bytes, unsigned size)
{
	const cheatkey_t *key = cheatkey_get();

	for (unsigned i = 0; i < size; i++)
		bytes[i] ^= ((const unsigned char *)key->value)[i % sizeof key->value];
}
}

static int tracklen_GetTrackLengthsViaHandle(DWORD *tracks, MCIDEVICEID device)
{
	MCI_SET_PARMS setup;
	MCI_STATUS_PARMS status;

	memset(&setup, 0, sizeof setup);
	setup.dwTimeFormat = MCI_FORMAT_MILLISECONDS;
	if (mciSendCommandA(device, MCI_SET, MCI_SET_TIME_FORMAT, (DWORD)&setup))
		return 151;

	memset(&status, 0, sizeof status);
	status.dwItem = MCI_STATUS_NUMBER_OF_TRACKS;
	if (mciSendCommandA(device, MCI_STATUS, MCI_STATUS_ITEM, (DWORD)&status))
		return 161;
	tracks[0] = status.dwReturn;
	if (tracks[0] > 128)
		return 167;
	for (DWORD i = 1; i <= tracks[0]; i++) {
		memset(&status, 0, sizeof status);
		status.dwItem = MCI_STATUS_LENGTH;
		status.dwTrack = i;
		if (mciSendCommandA(device, MCI_STATUS, MCI_STATUS_ITEM | MCI_TRACK, (DWORD)&status))
			tracks[i] = 0;
		else
			tracks[i] = status.dwReturn;
	}
	status.dwItem = MCI_STATUS_LENGTH;
	if (mciSendCommandA(device, MCI_STATUS, MCI_STATUS_ITEM, (DWORD)&status))
		return 192;
	long duration = status.dwReturn;
	if (duration < 4470000)
		return 204;
	if (duration > 4830000)
		return 208;
	return 0;
}

extern "C" {
int tracklen_GetTrackLengths(DWORD *tracks, char drive)
{
	MCI_OPEN_PARMSA open;
	char name[16];

	memset(&open, 0, sizeof open);
	open.lpstrDeviceType = (LPCSTR)MCI_DEVTYPE_CD_AUDIO;
	open.lpstrAlias = 0;
	name[0] = drive;
	open.dwCallback = 0;
	name[1] = ':';
	open.wDeviceID = 0;
	name[2] = 0;
	open.lpstrElementName = name;
	if (mciSendCommandA(0, MCI_OPEN, MCI_OPEN_TYPE | MCI_OPEN_TYPE_ID |
	    MCI_OPEN_ELEMENT | MCI_OPEN_SHAREABLE | MCI_WAIT, (DWORD)&open))
		return 250;
	int result = tracklen_GetTrackLengthsViaHandle(tracks, open.wDeviceID);
	mciSendCommandA(open.wDeviceID, MCI_CLOSE, 0, 0);
	return result;
}
}

static int tracklen_CheckTrackLengths2(DWORD *expected)
{
	HWND player;
	int i;
	char root[MAX_PATH];
	DWORD tracks[128];

	if (!expected)
		return 277;
	for (i = 0; (player = FindWindowA("SJE_CdPlayerClass", 0)) != 0 && i < 100; i++)
		SendMessageA(player, WM_CLOSE, 0, 0);

	for (int drive = 0; drive < 26; drive++) {
		root[0] = 'A' + drive;
		root[1] = ':';
		root[2] = '\\';
		root[3] = 0;
		if (GetDriveTypeA(root) == DRIVE_CDROM &&
		    tracklen_GetTrackLengths(tracks, root[0]) == 0 && tracks[0] == expected[0]) {
			for (i = 2; i < (int)tracks[0]; i++)
				if (tracks[i] != expected[i])
					break;
			if (i == tracks[0])
				return 0;
		}
	}
	return 336;
}

static DWORD *tracklen_LoadEncryptedKey(DWORD *tracks, const char *name)
{
	char path[MAX_PATH];
	HANDLE file;

	if (!_mbschr((const unsigned char *)name, ':')) {
		GetModuleFileNameA(0, path, sizeof path);
		*_mbsrchr((unsigned char *)path, '\\') = 0;
		strcat(path, "\\");
		strcat(path, name);
	} else {
		strcpy(path, name);
	}
	file = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
	if (file == INVALID_HANDLE_VALUE)
		return 0;
	DWORD length = GetFileSize(file, 0);
	if (length < 4 || length % 4) {
		CloseHandle(file);
		return 0;
	}
	DWORD actual;
	ReadFile(file, tracks, length, &actual, 0);
	CloseHandle(file);
	if (actual < length)
		return 0;
	tracks[0] = length / sizeof *tracks;
	tracklen_cryptBinary((unsigned char *)(tracks + 1), length - sizeof *tracks);
	return tracks;
}

extern "C" {
int tracklen_CheckTrackLengths()
{
	DWORD tracks[128];

	if (!tracklen_LoadEncryptedKey(tracks, "texture.dat"))
		return 0;
	if (tracklen_CheckTrackLengths2(tracks))
		return 0;
	return 1;
}

void tracklen_AutoPlay_Disable()
{
	HKEY key = 0;
	DWORD size, mask;
	LONG status = RegOpenKeyExA(HKEY_CURRENT_USER,
	    "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", 0, KEY_ALL_ACCESS, &key);

	if (status == ERROR_SUCCESS) {
		if (!s_oldAutoRunValue) {
			size = sizeof s_oldAutoRunValue;
			status = RegQueryValueExA(key, "NoDriveTypeAutoRun", 0, 0, (BYTE *)&s_oldAutoRunValue, &size);
		}
		if (status == ERROR_SUCCESS) {
			mask = 255;
			RegSetValueExA(key, "NoDriveTypeAutoRun", 0, REG_BINARY, (BYTE *)&mask, sizeof mask);
		}
		RegFlushKey(key);
		RegCloseKey(key);
	}
}

void tracklen_AutoPlay_Restore()
{
	HKEY key = 0;

	if (s_oldAutoRunValue && RegOpenKeyExA(HKEY_CURRENT_USER,
	    "Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer", 0, KEY_ALL_ACCESS, &key) == ERROR_SUCCESS) {
		RegSetValueExA(key, "NoDriveTypeAutoRun", 0, REG_BINARY,
		    (BYTE *)&s_oldAutoRunValue, sizeof s_oldAutoRunValue);
		RegFlushKey(key);
		RegCloseKey(key);
	}
}
}

#include <windows.h>
#include <stdlib.h>
#include "virtualc.h"

#define MAX_VIRTUALFILE (8)

typedef struct VirtualFileRec {
	HANDLE file;
	HANDLE mapping;
	void *view;
	DWORD size;
} VirtualFileRec;

static VirtualFileRec VirtualFile[MAX_VIRTUALFILE];

int VirtualFile__close(int index)
{
	if (index < 0 || index >= MAX_VIRTUALFILE)
		return -1;
	if (!VirtualFile[index].view)
		return -2;
	if (!UnmapViewOfFile(VirtualFile[index].view))
		return -3;
	VirtualFile[index].view = NULL;
	VirtualFile[index].size = 0;
	if (!CloseHandle(VirtualFile[index].mapping))
		return -4;
	VirtualFile[index].mapping = NULL;
	if (!CloseHandle(VirtualFile[index].file))
		return -5;
	VirtualFile[index].file = NULL;
	return 0;
}

int VirtualFile__open(const char *name, void **view, DWORD *size)
{
	void *mapped;
	char path[4096];
	char *fileName = path;
	int i, index = -1;

	_searchenv(name, NULL, fileName);
	for (i = 0; i < MAX_VIRTUALFILE; i++) {
		if (!VirtualFile[i].view) {
			index = i;
			break;
		}
	}
	if (index == -1)
		return -1;
	VirtualFile[index].file = CreateFileA(fileName, GENERIC_READ | GENERIC_WRITE,
		FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL, NULL);
	if (VirtualFile[index].file == INVALID_HANDLE_VALUE)
		return -2;
	VirtualFile[index].size = GetFileSize(VirtualFile[index].file, NULL);
	if (VirtualFile[index].size == (DWORD)-1)
		return -3;
	VirtualFile[index].mapping = OpenFileMappingA(FILE_MAP_ALL_ACCESS, TRUE, name);
	if (!VirtualFile[index].mapping)
		VirtualFile[index].mapping = CreateFileMappingA(VirtualFile[index].file, NULL, PAGE_READWRITE, 0,
			VirtualFile[index].size, name);
	if (!VirtualFile[index].mapping)
		return -4;
	mapped = MapViewOfFile(VirtualFile[index].mapping, FILE_MAP_ALL_ACCESS, 0, 0, 0);
	VirtualFile[index].view = mapped;
	if (!mapped)
		return -5;
	*view = mapped;
	*size = VirtualFile[index].size;
	return index;
}

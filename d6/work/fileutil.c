#include <string.h>
#include "fileutil.h"

#define PATHSEPERATOR '/'

void StripExtension(char *path)
{
	int length;

	length = strlen(path) - 1;
	while (length > 0 && path[length] != '.') {
		length--;
		if (path[length] == '/')
			return;
	}
	if (length)
		path[length] = 0;
}

void DefaultExtension(char *path, const char *extension)
{
	char *src;

	src = path + strlen(path) - 1;

	while (*src != PATHSEPERATOR && src != path) {
		if (*src == '.')
			return;
		src--;
	}

	strcat(path, extension);
}

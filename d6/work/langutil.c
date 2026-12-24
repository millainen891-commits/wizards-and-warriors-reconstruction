#include <string.h>
#include "langutil.h"

extern char *prefstr[2];
extern char *lprefstr[2];

char *PrefixString(const char *name)
{
	return prefstr[strchr("AEIOUaeiou", *name) != 0];
}

char *LPrefixString(const char *name)
{
	return lprefstr[strchr("AEIOUaeiou", *name) != 0];
}

void UpperAllName(char *name)
{
	int i, n = strlen(name);

	for (i = 0; i < n; i++) {
		if (name[i] >= 'a' && name[i] <= 'z')
			name[i] -= 'a' - 'A';
	}
}

void UpperCaseName(char *name)
{
	int i, n = strlen(name), start = 1;

	for (i = 0; i < n; i++) {
		if (start) {
			start = 0;
			if (name[i] >= 'a' && name[i] <= 'z')
				name[i] -= 'a' - 'A';
		} else if ((name[i] < 'A' || name[i] > 'Z') &&
		    (name[i] < 'a' || name[i] > 'z') && name[i] != '\'') {
			start = 1;
		}
	}
}

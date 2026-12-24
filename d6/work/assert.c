#include <stdio.h>
#include <assert.h>
#include "logfile.h"
#include "d6types.h"

void __assert(int result, char *condition, char *file, int line)
{
	char message[256];

	sprintf(message, "Assertion %s Failure FILE:%s LINE:%d", condition, file, line);
	LogFile("%s", message);
}

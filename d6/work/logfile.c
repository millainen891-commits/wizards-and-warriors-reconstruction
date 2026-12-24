#include <stdarg.h>
#include <stdio.h>
#include "logfile.h"

static FILE *pLogFile;

void LogFile_Init(void)
{
	pLogFile = fopen("debug.log", "wt");
	if (pLogFile)
		fclose(pLogFile);
}

void LogFile(const char *format, ...)
{
	char text[1024];
	va_list args;

	va_start(args, format);
	vsprintf(text, format, args);
	pLogFile = fopen("debug.log", "at");
	if (pLogFile) {
		fprintf(pLogFile, "%s\n", text);
		fclose(pLogFile);
		va_end(args);
	}
}

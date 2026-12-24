#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "d6alloc.h"
#include "d6glob.h"
#include "msgreq.h"
#include "winmain.h"
#include "sndread.h"

int gMonSoundNumMax = 0;

char *gMonSoundName[MAX_MSOUND];
u8 gMonSoundStatus[MAX_MSOUND];

void InitMSoundBuff(int max)
{
	int i;

	gMonSoundNumMax = max;
	for (i = 0; i < MAX_MSOUND; i++) {
		gMonSoundName[i] = NULL;
		gMonSoundStatus[i] = 0;
	}
}

void DoneMSoundBuff(void)
{
	long i;

	gMonSoundNumMax = 0;
	for (i = 0; i < MAX_MSOUND; i++) {
		if (gMonSoundName[i])
			free(gMonSoundName[i]);
		gMonSoundName[i] = NULL;
		gMonSoundStatus[i] = 0;
	}
}

int GetNumber(const char *line, int i, int *value)
{
	int n = 0;

	while (line[i]) {
		if (line[i] >= '0' && line[i] <= '9') {
			n = n * 10 + line[i] - '0';
		} else if (line[i] == ' ' || line[i] == ',') {
			*value = n;
			return i;
		} else {
			sprintf(zStr, "MSND - Invalid Char in Digit: %s", &line[i]);
			D6Debug(zStr, 1);
		}
		i++;
	}
	*value = n;
	return i;
}

void LoadMSoundFilenames(void)
{
	int limit, i, ch, header, j, id, done, negative;
	FILE *fp;
	char line[256], name[256];

	InitMSoundBuff(0);
	fp = fopen("MONSOUND.DAT", "rt");
	if (!fp) {
		D6Err("DEEP6: MONSOUND.DAT FILE NOT FOUND!");
		return;
	}
	header = 0;
	while (fgets(line, sizeof(line), fp)) {
		negative = done = 0;
		for (i = 0; line[i]; i++)
			if (line[i] == '\r' || line[i] == '\n' || line[i] == '\t')
				line[i] = ' ';
		i = 0;
		while (line[i] && !done) {
			ch = line[i];
			if (ch >= '0' && ch <= '9') {
				if (!header) {
					i = GetNumber(line, i, &limit);
					header = 1;
					InitMSoundBuff(limit);
				} else {
					i = GetNumber(line, i, &id);
					if (negative)
						id = -id;
					if (id >= 0) {
						while (line[i] == ' ')
							i++;
						if (line[i] != ',') {
							sprintf(zStr, "MSND - Invalid Char: %s", &line[i]);
							D6Debug(zStr, 1);
						} else
							i++;
						while (line[i] == ' ')
							i++;
						if (line[i] != '"') {
							sprintf(zStr, "MSND - Invalid Delim: %s", &line[i]);
							D6Debug(zStr, 1);
						} else
							i++;
						j = 0;
						while (line[i] && line[i] != '"')
							name[j++] = line[i++];
						name[j] = 0;
						if (line[i] != '"') {
							sprintf(zStr, "MSND - Missing Delim: %s", line);
							D6Debug(zStr, 1);
						} else {
							gMonSoundName[id] = D6malloc(strlen(name) + 2);
							strcpy(gMonSoundName[id], name);
							gMonSoundStatus[id] = 0;
							i++;
							while (line[i] == ' ')
								i++;
							if (line[i] == ',') {
								i++;
								while (line[i] == ' ')
									i++;
								if (line[i] == 'R' || line[i] == 'r') {
									gMonSoundStatus[id] = 1;
									i++;
								}
							}
						}
					}
				}
				done = 1;
			} else switch (ch) {
			case ' ':
				i++;
				continue;
			case '-':
				negative = 1;
				i++;
				continue;
			case '*':
			case '\n':
			case '\r':
				done = 1;
				break;
			default:
				sprintf(zStr, "Invalid Char :%s:\n", &line[i]);
				D6Debug(zStr, 1);
				done = 1;
				break;
			}
		}
	}
	fclose(fp);
}

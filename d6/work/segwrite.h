#ifndef WW_SEGWRITE_H
#define WW_SEGWRITE_H

#include "d6types.h"
#include "d6pc.h"
#include <stdio.h>

#define SAVEGAME_VERSION (320)
#define SEGBUFF_SIZE (16384)
#define MAX_SEGMENT (16)
#define SHOPFILE_NUMOF (24)

#define SAVEPIC_W (136)
#define SAVEPIC_H (111)
#define THUMB_W (42)
#define THUMB_H (34)

typedef struct SavegameHeaderRec SavegameHeaderRec;
typedef struct ArchiveHeaderRec ArchiveHeaderRec;

struct SegHeaderRec {
	int switchOffset;
	int switchCount;
	int trapOffset;
	int trapCount;
	int entityOffset;
	int entityCount;
	int objectOffset;
	int objectCount;
	int npcOffset;
	int npcCount;
	int monsterOffset;
	int monsterCount;
	int eventOffset;
	int eventCount;
	int triggerOffset;
	int triggerCount;
	int boundOffset;
	int boundCount;
	int specialOffset;
	int specialCount;
	int switchStateOffset;
	int switchStateCount;
	int trapStateOffset;
	int trapStateCount;
	int messageOffset;
};

struct SavegameHeaderRec {
	int version;
	int warship;
	int uniqueBits;
	int previewOffset;
	int gameOffset;
	int innOffset;
	int innSize;
	int archiveOffset;
	int archiveSize;
	int pcUsed[MAX_PC];
	int pcOffset[MAX_PC];
};

struct ArchiveHeaderRec {
	int version;
	int warship;
	int uniqueBits;
	int mapOffset;
	int rosterOffset;
	int rosterSize;
	int worldOffset;
	int worldSize;
	int segmentUsed[MAX_SEGMENT];
	int segmentOffset[MAX_SEGMENT];
	int segmentSize[MAX_SEGMENT];
	int journalUsed[MAX_ROSTER];
	int journalOffset[MAX_ROSTER];
	int journalSize[MAX_ROSTER];
	int shopUsed[SHOPFILE_NUMOF];
	int shopOffset[SHOPFILE_NUMOF];
	int shopSize[SHOPFILE_NUMOF];
};

struct SaveMember {
	int occupied;
	char name[16];
	char role[16];
};

struct SaveSlot {
	int occupied;
	char description[80];
	char date[64];
	u16 picture[SAVEPIC_H][SAVEPIC_W];
	u16 thumbnail[THUMB_H][THUMB_W];
	SaveMember party[MAX_PC];
};

struct RosterHeader {
	u32 offset[MAX_ROSTER];
	int status[MAX_ROSTER];
};

extern SegHeaderRec SegHeader;
extern char *townshopDataFileName[SHOPFILE_NUMOF];

void SegWrite_EntData(FILE *file, int bsp, int entity, float position, int nav, int state);
void SegWrite_Segment(const char *name);
int SegRead_Segment(const char *name);
int SegWrite_ReadSaveGameIHDI(char *name, SaveSlot *slot);
int SaveArchive(const char *filename);
int RestoreArchive(const char *filename);
int SaveCurrentGame(char *name, char *description, char *date);
int RestoreCurrentGame(const char *name);
int SaveWorldGameData(void);
int LoadWorldGameData(void);

#endif

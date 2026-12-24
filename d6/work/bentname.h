#ifndef WW_BENTNAME_H
#define WW_BENTNAME_H

#define ENTITYNAME_NUMOF (29)

typedef struct BspEntityName {
	int spoke;
	int entity;
	char name[40];
} BspEntityName;

extern BspEntityName bspEntityName[ENTITYNAME_NUMOF];

char *GetBspEntityName(int id, char *out);

#endif

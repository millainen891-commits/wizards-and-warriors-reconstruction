#ifndef WW_BSPFILE_H
#define WW_BSPFILE_H

#include "d6types.h"
#include "mathlib.h"
#include "light.h"
#include "texture.h"

#define MAX_TERRAIN_BSPS (16)
#define MAX_MAP_HULLS (4)
#define MAX_MAP_MODELS (256)
#define MAX_MAP_NODES (10000)
#define MAX_MAP_FACES (20000)
#define MAX_MAP_VERTS (65536)

#define MAX_NAV_LOOKUP (20000)
#define MAX_ENTITY_IDS (4096)
#define MAX_LMAP_BACKUPS (1024)

#define BSP_SCALE (16.0)

#define LUMP_ENTITIES (0)
#define LUMP_PLANES (1)
#define LUMP_TEXTURES (2)
#define LUMP_VERTEXES (3)
#define LUMP_VISIBILITY (4)
#define LUMP_NODES (5)
#define LUMP_TEXINFO (6)
#define LUMP_FACES (7)
#define LUMP_LIGHTING (8)
#define LUMP_CLIPNODES (9)
#define LUMP_LEAFS (10)
#define LUMP_MARKSURFACES (11)
#define LUMP_EDGES (12)
#define LUMP_SURFEDGES (13)
#define LUMP_MODELS (14)
#define HEADER_LUMPS (15)

struct lump_t {
	int fileofs;
	int filelen;
};

struct dmodel_t {
	vec3_t mins;
	vec3_t maxs;
	vec3_t origin;
	int headnode[MAX_MAP_HULLS];
	int visleafs;
	int firstface;
	int numfaces;
	int entity;
};

struct dheader_t {
	int version;
	lump_t lumps[HEADER_LUMPS];
};

struct dvertex_t {
	vec3_t point;
};

#define PLANE_X (0)
#define PLANE_Y (1)
#define PLANE_Z (2)
#define PLANE_ANYX (3)
#define PLANE_ANYY (4)
#define PLANE_ANYZ (5)

struct dplane_t {
	vec3_t normal;
	float dist;
	int type;
};

#define CONTENTS_EMPTY (-1)
#define CONTENTS_SOLID (-2)
#define CONTENTS_WATER (-3)
#define CONTENTS_SLIME (-4)
#define CONTENTS_LAVA (-5)
#define CONTENTS_SKY (-6)

struct dnode_t {
	int planenum;
	i16 children[2];
	i16 mins[3];
	i16 maxs[3];
	u16 firstface;
	u16 numfaces;
};

struct dclipnode_t {
	int planenum;
	i16 children[2];
};

#define MIPTEX_INDEX (0xfff)
#define MIPTEX_SLIME (0x1000)
#define MIPTEX_LAVA (0x2000)
#define MIPTEX_CLIP (0x4000)
#define MIPTEX_WATER (0x8000)
#define MIPTEX_TERRAIN (0x20000)
#define MIPTEX_NONE (0xfffebfff)

struct texinfo_t {
	float vecs[2][4];
	vec3_t point;
	int miptex;
	int flags;
};

struct dedge_t {
	u16 v[2];
};

#define MAXLIGHTMAPS (4)

struct dface_t {
	i16 planenum;
	i16 side;
	int firstedge;
	i16 numedges;
	i16 texinfo;
	u8 styles[MAXLIGHTMAPS];
	int lightofs;
};

#define NUM_AMBIENTS (4)

struct dleaf_t {
	int contents;
	int visofs;
	i16 mins[3];
	i16 maxs[3];
	u16 firstmarksurface;
	u16 nummarksurfaces;
	u8 ambient_level[NUM_AMBIENTS];
};

#define MAX_NAVLINKS (6)

#define NAV_BLOCKED (0x0001)
#define NAV_LAVA (0x0002)
#define NAV_WATER (0x0004)
#define NAV_EXACT (0x0008)
#define NAV_PASSAGE (0x0010)
#define NAV_NOSTOP (0x0020)
#define NAV_QUEUED (0x0040)
#define NAV_VISITED (0x0080)

struct NavPoint {
	vec3_t xyz;
	float clearance;
	u16 neighbours[MAX_NAVLINKS];
	u16 flags;
	u16 id;
	float distance;
	float score;
	u16 parent;
	u16 next;
};

#define TARGET_BSPENTITY (0x80000000u)
#define TARGET_BSP(id) (((id) & 0xff0000) >> 16)

#define ENTTYPE_NONE (0)
#define ENTTYPE_LIFT (1)
#define ENTTYPE_ROTATE (2)
#define ENTTYPE_LIGHT (3)

#define AXIS_X (0)
#define AXIS_Y (1)
#define AXIS_Z (2)

struct BSPEntity {
	int type;
	int axis;
	float maxmove;
	int id;
	int model_index;
	int flags;
	vec3_t pivot;
	float angle;
	mat3_t rotation;
	char string[16];
};

struct LightMap {
	int size;
	void *samples;
	i16 width;
	i16 height;
	i16 texmins[2];
	CacheItem *cache[CACHELEVELS];
	int level;
	int offset;
	u32 lights;
	LMapSlot *slot;
};

union Samples {
	u8 bytes[1024];
	u16 words[512];
};

struct LightMapBackup {
	LightMap *lightmap;
	Samples samples;
};

struct BSPFile {
	int nummodels;
	dmodel_t *dmodels;
	int visdatasize;
	u8 *dvisdata;
	int lightdatasize;
	i16 *dlightdata;
	int entdatasize;
	char *dentdata;
	int numleafs;
	dleaf_t *dleafs;
	int numplanes;
	dplane_t *dplanes;
	int numvertexes;
	dvertex_t *dvertexes;
	int numnodes;
	dnode_t *dnodes;
	int numtexinfo;
	texinfo_t *texinfo;
	int numfaces;
	dface_t *dfaces;
	u32 *cornerFlags;
	int light_flag;
	int num_surface_lights;
	LightMap *surface_lights;
	int light_data_size;
	void *light_data;
	int numclipnodes;
	dclipnode_t *dclipnodes;
	int numedges;
	dedge_t *dedges;
	int nummarksurfaces;
	u16 *dmarksurfaces;
	int numsurfedges;
	int *dsurfedges;
	TexWad *wad;
	int num_entities;
	BSPEntity entities[MAX_MAP_MODELS];
	i16 entity_index[MAX_ENTITY_IDS];
	int numnavpnts;
	NavPoint *navpnts;
	u16 *leaf2nav;
	u16 navlookup[MAX_NAV_LOOKUP];
	float left;
	float top;
	float right;
	float bottom;
	vec3_t origin;
	PointLight ptlights[MAX_PTLIGHTS];
	PointLight *ptlight_head;
	GraphObj **leaf_objs;
	int mipmap;
	int num_dynlights;
	DynLight dynlights[MAX_DLIGHTS];
	ColoredLight dynrgb[MAX_DLIGHTS];
	LightObj dynrgb_objs[MAX_DLIGHTS];
	int num_backups;
	LightMapBackup backups[MAX_LMAP_BACKUPS];
	char filename[1024];
	int id;
	int transwater;
	int complete;
	int exterior;
	vec3_t center;
	float radius;
	int memsize;
	int cachesize;
	int num_colored_lights;
	ColoredLight *colored_lights;
	int yon_clip;
};

extern int gFuckLightValue;
extern BSPFile *pCurTerBSP;
extern u8 s_nodeclip[MAX_MAP_NODES];
extern u8 s_faceisvisible[MAX_MAP_FACES];
extern int s_nodesort[MAX_MAP_NODES];

TexWad *LoadTexWad(const char *name);
void FreeTexWad(TexWad *wad);
void BSP_LoadSWSurfLight(BSPFile *bsp, const char *filename);
void World2BspTrans(const BSPFile *bsp, const vec3_t in, vec3_t out);
void Bsp2WorldTrans(const BSPFile *bsp, const vec3_t in, vec3_t out);
void Free_RotObjectBSP(BSPFile *bsp);
BSPFile *Load_RotObjectBSP(char *name);
BSPFile *CreateBSPFile(char *name, int id, int bounded);
void RevertBSPFile(BSPFile *bsp);
int CompleteBSPFile(BSPFile *bsp);
void FreeBSPFile(BSPFile *bsp);

#endif

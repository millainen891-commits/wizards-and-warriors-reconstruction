#ifndef WW_MODEL_H
#define WW_MODEL_H

#include "d6types.h"
#include "mathlib.h"
#include "bitmap.h"
#include "item.h"

#define MAX_MODEL_FRAMES (4096)
#define MAX_MODEL_VERTS (1536)
#define MAX_SEQUENCES (256)
#define MAX_PART_LEVELS (4)
#define MAX_PART_SPRITES (256)
#define MAX_POLY_VERTS (32)
#define MAX_OVERLAYS (128)
#define MAX_REDUCE_PALS (16)

#define ITEMMDL_WARSHIPWHEEL (140)
#define ITEMMDL_NUMOF (240)
#define PROPMDL_NUMOF (250)

#define IDMODEL ('MDL ')
#define MODEL_VERSION (10)
#define MODEL_OLDVERSION (9)
#define MODEL_SPARSE (0x01000000)

#define MODELREAD_NORMAL (0)
#define MODELREAD_TREE (1)
#define MODELREAD_PC (2)

#define MODELPAL_SHADES (0)
#define MODELPAL_RGB (1)
#define MODELPAL_SHARED (2)
#define MODELPAL_SHADES3 (3)

#define MODELF_PC (0x01)
#define MODELF_HALFTRANS (0x02)

#define PARTF_TL50 (0x01)
#define PARTF_TL25 (0x02)
#define PARTF_MASKED (0x04)
#define PARTF_TREE (0x08)
#define PARTF_HIDDEN (0x10)
#define PARTF_YLOCKSPRITE (0x20)
#define PARTF_PERSPECTIVE (0x40)
#define PARTF_FLOAT (0x80)
#define PARTF_POSTDRAW (0x100)

#define MDLEXT_TREE (0)
#define MDLEXT_ANIMTEX (1)
#define MDLEXT_ALPHA (2)

struct Sequence {
	u16 first;
	u16 last;
	u16 event;
};

struct Model {
	char path[128];
	u16 nFrames;
	Sequence sequences[MAX_SEQUENCES];
	u32 partDirectory;
	u8 nParts;
	Part *parts;
	u8 nAttachments;
	Attachment *attachments;
	i16 *tranRotIdx;
	float radius;
	float height;
	float boundRadius;
	vec3_t boundCenter;
	vec3_t lightColor;
	vec3_t lightPosition;
	u8 paletteType;
	RefPal16 *palette;
	u8 stateBits[MAX_SEQUENCES / 8];
	ModelAlpha *alphas;
	u32 flags;
	int paletteOffset;
	float textureScale;
};

#define HAS_SEQUENCE(model, sequence) \
	((model)->stateBits[(sequence) / 8] & (1 << ((sequence) % 8)))

struct Part {
	u8 version;
	u32 unk_0004;
	u32 unk_0008;
	u32 *textureOffsets;
	u8 nOverlays;
	u32 overlayDirectory;
	u32 *overlayOffsets;
	u32 flags;
	int nPoints;
	int nLevels;
	int nCorners[MAX_PART_LEVELS];
	PartSourceCorner *sourceCorners[MAX_PART_LEVELS];
	PartCorner *corners[MAX_PART_LEVELS];
	int nPolys[MAX_PART_LEVELS];
	PartPoly *polys[MAX_PART_LEVELS];
	u8 *polyFlags[MAX_PART_LEVELS];
	u8 nGroups;
	int nFrames;
	PartFrame *frames;
	int nPaths;
	u16 *nPathPoints;
	int frameSize;
	int pathsOffset;
	int nTextures;
	Bitmap **textures;
	CardTexture **cardTextures;
	vec3_t *unk_00B0;
	u8 nSprites;
	int *spritePolys;
	int tallestSprite;
	vec3_t spritePosition;
	TextureAnim *animations;
	Part *next;
};

struct MDLExtendRec {
	char name[80];
	u8 type;
	u8 next;
	i16 slot;
};

#pragma pack(push, 1)
struct MDLExAlphaRec {
	i16 alpha;
	int size;
	vec3_t position;
	i16 next;
};
#pragma pack(pop)

#define MAX_MODSEL (512)

#define MODSEL_NONE (0)
#define MODSEL_PROP (1)
#define MODSEL_ITEM (2)
#define MODSEL_MONSTER (3)

struct ModSelect {
	GraphObj *model;
	int bsp;
	int entity;
	vec3_t low;
	vec3_t high;
};

struct Attachment {
	u16 nFrames;
	vec3_t *translations;
	mat3_t *rotations;
};

struct MDLData {
	char name[80];
	u8 extension;
};

struct ModelAlpha {
	Alpha *alpha;
	int size;
	vec3_t offset;
	ModelAlpha *next;
};

struct PartSourceCorner {
	i16 point;
	i16 u;
	i16 v;
};

struct PartCorner {
	u16 point;
	float *projected;
	i16 u;
	i16 v;
};

struct PartPoly {
	u16 firstCorner;
	u8 nVertices;
	u8 texture;
};

struct PartFrame {
	PartPath *paths;
	vec3_t rotation;
	vec3_t translation;
};

struct TextureAnim {
	int slot;
	int frame;
	Anim *anim;
	TextureAnim *next;
};

struct PartPath {
	i16 x;
	i16 y;
	i16 z;
	signed char (*delta)[3];
};

extern unsigned char gDataSetFlag[MAX_SEQUENCES];
extern unsigned char gAttachSetFlag[ATTACH_NUMOF];
extern ModSelect *s_ms;
extern int g_modtexmip;
extern int g_modmip;
extern int g_modelmip_on;
extern unsigned g_modelmip_detail;
extern int s_no3DLight;
extern int g_TLModelStoreToPostDrawList;
extern int s_TransFlag;
extern int g_bHalfTrans;
extern int g_iHalfTransType;
void Part_PerspectiveFlag(Model *model, int index, int on);
void Part_FloatFlag(Model *model, int index, int on);
void Part_YLockSprite(Model *model, int index, int on);
void Model_AlphaAttach(Model *m, Alpha *alpha, int size, const vec3_t offset);
Model *Model_Read(const char *name, int mode, int filter, const unsigned char *sets, const unsigned char
	*attachSets, float scale);
void Model_ResetTextures(Model *model, Part *part);
void Model_AddOverlay(Model *model, Part *part, unsigned char index);
void Model_DoneOverlays(Model *model);
float CalcModelHeight(Model *m, int frame);
void Model_Free(Model *m);
void clipDrawPoly(PolyVert *input, int count, Bitmap *bmp, Camera *camera, int flags, int shade, unsigned char
	skip, CardTexture *texture, Model *light);
void Part_Draw(Part *part, Camera *camera, GraphObj *obj, unsigned char mask);
void Model_Draw(Model *model, Camera *camera, GraphObj *obj);
void Model_AddAnimTex(Model *model, int index, int texture, const char *name);
void Model_AddAnimTex_CA(Model *model, int index, int texture, const char *name);
int Model_NumberOfModelAnimTextures(Model *model);
void Model_CreateNULLModel(void);
extern float s_no3DLightVal;
void Model_DestroyNULLModel(void);

#endif

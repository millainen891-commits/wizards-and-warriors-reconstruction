#include <stdlib.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "anim.h"
#include "model.h"
#include "camera.h"
#include "graphobj.h"
#include "rotobj.h"
#include "trans.h"
#include "ppdrawl.h"
#include "alpha.h"
#include "animtex.h"
#include <assert.h>
#include "cardctrl.h"
#include "cardlite.h"
#include "collide.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "globals.h"
#include "llist.h"
#include "mpoly.h"
#include "msgreq.h"
#include "mshadow.h"
#include "newcam.h"
#include "palmap.h"
#include "propefx.h"
#include "rpal.h"
#include "smartcam.h"
#include "tpoly2.h"
#include "trig.h"
#include "vector.h"
#include "winmain.h"
#include "wlight.h"
#include "palette.h"








typedef void (*ChunkFunction)(void);








unsigned char gDataSetFlag[MAX_SEQUENCES];
unsigned char gAttachSetFlag[ATTACH_NUMOF];








static Model *g_NULLModel = NULL;
int g_TransKey = 0;
ModSelect *s_ms = NULL;
int g_modtexmip = 0, g_modmip = 3, g_modelmip_on = 1;
unsigned g_modelmip_detail = 0;
int s_no3DLight = 0, g_TLModelStoreToPostDrawList = 1;
vec3_t gD3DLightPlane = { 1, 0.25f, 1 };
int s_TransFlag = 0;








int g_bHalfTrans, g_iHalfTransType;








unsigned char gMDLFBits[MAX_MODEL_FRAMES];








float s_no3DLightVal;








extern int shadowVal;
static ChunkFunction drawNormal, drawMasked;








void asm_TriChunk(void), asm_TriChunkMasked(void);
void asm_TriChunkSM(void), asm_TriChunkSM_555(void);
void asm_TriChunkAlpha(void), asm_TriChunkAlpha_555(void);
void asm_TriChunkTL12(void), asm_TriChunkTL12_555(void);
void asm_TriChunkTL25(void), asm_TriChunkTL25_555(void);
void asm_TriChunkTL37(void), asm_TriChunkTL37_555(void);
void asm_TriChunkTL50(void), asm_TriChunkTL50_555(void);
void asm_TriChunkTL62(void), asm_TriChunkTL62_555(void);
void asm_TriChunkTL75(void), asm_TriChunkTL75_555(void);
void asm_TriChunkTL87(void), asm_TriChunkTL87_555(void);
void asm_TriChunkTL12M(void), asm_TriChunkTL12M_555(void);
void asm_TriChunkTL25M(void), asm_TriChunkTL25M_555(void);
void asm_TriChunkTL37M(void), asm_TriChunkTL37M_555(void);
void asm_TriChunkTL50M(void), asm_TriChunkTL50M_555(void);
void asm_TriChunkTL62M(void), asm_TriChunkTL62M_555(void);
void asm_TriChunkTL75M(void), asm_TriChunkTL75M_555(void);
void asm_TriChunkTL87M(void), asm_TriChunkTL87M_555(void);
vec4_t gProjected[MAX_MODEL_VERTS];








static ChunkFunction drawTL50Mask, drawTL12, drawTL37, drawTL62, drawTL75;








static ChunkFunction drawSM, drawTL87, drawTL12Mask, drawTL25Mask, drawTL37Mask, drawAlpha;
static ChunkFunction drawTL50, drawTL25, drawTL62Mask, drawTL75Mask, drawTL87Mask;
static unsigned char gInside[MAX_MODEL_VERTS];








unsigned char gFrameBit[MAX_MODEL_FRAMES];
static void Part_FindSprites(Part *);
static void Model_BoundSphere(Model *);
void Model_SetGOBJAnimTextures(Model *, GraphObj *);




























vec3_t gTransformed[MAX_MODEL_VERTS];
int ovl_indices[MAX_OVERLAYS];




























void Part_PerspectiveFlag(Model *model, int index, int on)
{
	int i;
	Part *part;










	if (index == -1) {
		part = model->parts;


		for (i = 0; ; i++, part = part->next) {
			if (i >= model->nParts || !part)
				return;


			if (on)
				part->flags |= PARTF_PERSPECTIVE;
			else
				part->flags &= ~PARTF_PERSPECTIVE;
		}
	}





	if (index < 0 || index >= model->nParts) {
		D6Debug("Model.c: PartPerspective: Invalid Part Number!", 0);
		return;
	}





	part = model->parts;


	for (i = 0; i < index; i++) {
		if (!part)
			break;
		part = part->next;
	}





	if (part) {
		if (on)
			part->flags |= PARTF_PERSPECTIVE;
		else
			part->flags &= ~PARTF_PERSPECTIVE;
	} else {
		D6Debug("Model.c: PartPerspective: Invalid Model->nParts!", 0);
	}
}




























void Part_FloatFlag(Model *model, int index, int on)
{
	int i;
	Part *part;










	if (index == -1) {
		part = model->parts;


		for (i = 0; ; i++, part = part->next) {
			if (i >= model->nParts || !part)
				return;


			if (on)
				part->flags |= PARTF_FLOAT;
			else
				part->flags &= ~PARTF_FLOAT;
		}
	}





	if (index < 0 || index >= model->nParts) {
		D6Debug("Model.c: PartFloat: Invalid Part Number!", 0);
		return;
	}





	part = model->parts;


	for (i = 0; i < index; i++) {
		if (!part)
			break;
		part = part->next;
	}





	if (part) {
		if (on)
			part->flags |= PARTF_FLOAT;
		else
			part->flags &= ~PARTF_FLOAT;
	} else {
		D6Debug("Model.c: PartFloat: Invalid Model->nParts!", 0);
	}
}




























void Part_YLockSprite(Model *model, int index, int on)
{
	Part *part;
	int i;










	if (index >= model->nParts) {
		D6Debug("Model.c: PartYLockSprite: Invalid Part Number!", 0);
		return;
	}





	part = model->parts;


	for (i = 0; i < index; i++) {
		if (!part)
			break;
		part = part->next;
	}




	if (part) {
		if (on)
			part->flags |= PARTF_YLOCKSPRITE;
		else
			part->flags &= ~PARTF_YLOCKSPRITE;
	} else {
		D6Debug("Model.c: PartYLockSprite: Invalid Model->nParts!", 0);
	}
}




























void Model_AlphaAttach(Model *m, Alpha *alpha, int size, const vec3_t offset)
{
	ModelAlpha *a;










	if (m) {
		a = D6malloc(sizeof(*a));
		a->alpha = alpha;
		a->size = size;
		VectorCopy(offset, a->offset);
		a->next = m->alphas;
		m->alphas = a;
	}
}




























void Model_AlphaRemove(Model *m)
{
	ModelAlpha *a, *next = m->alphas;










	while (next) {
		a = next;
		next = a->next;


		if (a)
			free(a);
	}




	m->alphas = NULL;
}




























RGB pal_toReduce[MAX_REDUCE_PALS][256];
Part *ovl_parts[MAX_OVERLAYS];
int ovl_pals[MAX_OVERLAYS];
int ovl_nToAdd, pal_nToReduce;




























Model *Model_Read(const char *name, int mode, int filter, const unsigned char *sets,
	const unsigned char *attachSets, float scale)
{
	Part *part;
	Model *model;
	PartPath *run;
	char path[256];
	Attachment *pose;
	int a, k;
	vec3_t position;
	FILE *in;
	long i;
	int j = 0;
	int sparse = 0;
	int f;
	mat3_t matrix;
	unsigned int fileWord, version;
	int n, kept, l, firstPose;
	char paletteName[64], palettePath[256];










	model = D6calloc(1, sizeof(Model));
	model->alphas = NULL;


	if (mode == MODELREAD_PC)
		model->textureScale = 1.0f;
	else
		model->textureScale = scale;
	model->flags = 0;


	if (mode == MODELREAD_PC)
		model->flags |= MODELF_PC;


	if (!strnicmp(name, "item/", 5) &&
	    (!stricmp(name, "item/flask-blue.mdl") || !stricmp(name, "item/flask-yellow.mdl") ||
	    !stricmp(name, "item/flask-green.mdl") || !stricmp(name, "item/flask-orange.mdl") ||
	    !stricmp(name, "item/flask-purple.mdl") || !stricmp(name, "item/flask-red.mdl")))
		model->flags |= MODELF_HALFTRANS;
	sprintf(path, "models/%s", name);
	in = fopen(path, "rb");


	if (!in) {
		sprintf(zStr, "Unable to load model %s", path);
		D6Err(zStr);
		goto failed;
	}




	strcpy(model->path, path);
	fread(&fileWord, 4, 1, in);


	if (fileWord != IDMODEL) {
		sprintf(zStr, "model %s has invalid id tag", path);
		D6Err(zStr);
		fclose(in);
		goto failed;
	}




	fread(&version, 4, 1, in);
	sparse = 0;


	if (version & MODEL_SPARSE)
		sparse = 1;
	version &= ~MODEL_SPARSE;


	if (version != MODEL_VERSION && version != MODEL_OLDVERSION) {
		sprintf(zStr, "model %s is wrong version (%d)", path, version);
		D6Err(zStr);
		fclose(in);
		goto failed;
	}




	fread(&model->partDirectory, 4, 1, in);
	fread(&model->paletteType, 1, 1, in);
	model->paletteOffset = ftell(in);


	switch (model->paletteType) {
	case MODELPAL_SHADES:
	case MODELPAL_SHADES3:
		model->palette = RefPal16_Create();
		fread(model->palette, 512, 32, in);
		break;
	case MODELPAL_RGB:
		model->palette = RefPal16_Create();
		fread(pal_toReduce[pal_nToReduce], 256, 3, in);
		break;
	case MODELPAL_SHARED:
		fread(paletteName, 64, 1, in);
		sprintf(palettePath, "models\\refpal\\%s", paletteName);
		model->palette = RefPal16_LoadShared(palettePath);
		break;
	default:
		D6Err("Invalid palette type in model");
	}




	Pal16_SetRGBGamma(&model->palette->pal, g_GammaVal);
	RefPal16_ConvertRBGBits(model->palette, gRGBBitsType);
	RPal__Add(&model->palette->pal);
	fread(&model->nFrames, 2, 1, in);
	memset(gMDLFBits, 1, sizeof(gMDLFBits));


	if (sparse)
		fread(gMDLFBits, 1, model->nFrames, in);
	fread(model->sequences, sizeof(Sequence), MAX_SEQUENCES, in);
	memset(gFrameBit, 0, sizeof(gFrameBit));
	gFrameBit[0] = 1;


	if (mode == MODELREAD_PC)
		gFrameBit[0] = 2;


	for (i = 0; i < MAX_SEQUENCES; i++) {
		if (!filter || sets[i]) {
			if (model->sequences[i].last < model->sequences[i].first) {
				for (j = model->sequences[i].last; j <= model->sequences[i].first; j++) {
					if (!gFrameBit[j])
						gFrameBit[j] = 1;


					if (filter && sets[i] == 2)
						gFrameBit[j] = 2;
				}
			} else {
				for (j = model->sequences[i].first; j <= model->sequences[i].last; j++) {
					if (!gFrameBit[j])
						gFrameBit[j] = 1;


					if (filter && sets[i] == 2)
						gFrameBit[j] = 2;
				}
			}
		}
	}




	memset(model->stateBits, 0, sizeof(model->stateBits));


	for (i = 0; i < MAX_SEQUENCES; i++) {
		if (!model->sequences[i].first && !model->sequences[i].last)
			continue;
		l = 1;


		if (model->sequences[i].last < model->sequences[i].first) {
			for (j = model->sequences[i].last; j <= model->sequences[i].first; j++) {
				if (!gFrameBit[j])
					l = 0;
			}
		} else {
			for (j = model->sequences[i].first; j <= model->sequences[i].last; j++) {
				if (!gFrameBit[j])
					l = 0;
			}
		}




		if (l)
			model->stateBits[i / 8] |= 1 << (i % 8);
	}




	fread(&model->nAttachments, 1, 1, in);
	model->attachments = D6calloc(model->nAttachments, sizeof(Attachment));
	model->tranRotIdx = NULL;
	kept = 0;
	firstPose = 1;


	for (a = 0; a < model->nAttachments; a++) {
		pose = &model->attachments[a];
		fread(&pose->nFrames, 2, 1, in);


		if (pose->nFrames > 0 && firstPose) {
			model->tranRotIdx = D6malloc(2 * pose->nFrames);
			memset(model->tranRotIdx, 0, 2 * pose->nFrames);
			n = 0;


			for (l = 0; l < pose->nFrames; l++)
				if (gFrameBit[l]) {
					model->tranRotIdx[l] = n;
					n++;
				}




			kept = n;
			firstPose = 0;
		}




		if (pose->nFrames > 0 && (!filter || gAttachSetFlag[a])) {
			pose->translations = D6malloc(kept * sizeof(vec3_t));
			pose->rotations = D6malloc(kept * sizeof(mat3_t));
			n = 0;


			for (l = 0; l < pose->nFrames; l++) {
				fread(position, sizeof(position), 1, in);


				if (gFrameBit[l]) {
					if (model->tranRotIdx[l] != n)
						D6Err("DEEP6: TRANROTIDX TRANSLATION MISMATCH");
					memcpy(pose->translations[n], position, sizeof(position));
					n++;
				}
			}




			n = 0;


			for (l = 0; l < pose->nFrames; l++) {
				fread(matrix, sizeof(matrix), 1, in);


				if (gFrameBit[l]) {
					if (model->tranRotIdx[l] != n)
						D6Err("DEEP6: TRANROTIDX ROTATION MISMATCH");
					memcpy(pose->rotations[n], matrix, sizeof(matrix));
					n++;
				}
			}
		} else {
			fseek(in, pose->nFrames * sizeof(vec3_t) + pose->nFrames * sizeof(mat3_t), SEEK_CUR);
			pose->nFrames = 0;
			pose->translations = NULL;
			pose->rotations = NULL;
		}
	}




	fread(&model->nParts, 1, 1, in);
	model->parts = NULL;


	for (a = 0; a < model->nParts; a++) {
		part = D6calloc(1, sizeof(Part));
		part->version = version;
		fseek(in, model->partDirectory + a * 4, SEEK_SET);
		fread(&fileWord, 4, 1, in);
		fseek(in, fileWord, SEEK_SET);
		fread(&part->unk_0004, 4, 1, in);
		fread(&part->unk_0008, 4, 1, in);
		fread(&part->overlayDirectory, 4, 1, in);
		fread(&part->flags, 4, 1, in);
		fread(&part->nPoints, 4, 1, in);


		for (k = 0; k < MAX_PART_LEVELS; k++) {
			part->nCorners[k] = 0;
			part->nPolys[k] = 0;
			part->sourceCorners[k] = NULL;
			part->corners[k] = NULL;
			part->polys[k] = NULL;
			part->polyFlags[k] = NULL;
		}




		if (part->version == MODEL_OLDVERSION)
			part->nLevels = 1;
		else
			part->nLevels = MAX_PART_LEVELS;


		for (i = 0; i < part->nLevels; i++) {
			fread(&part->nCorners[i], 4, 1, in);
			part->sourceCorners[i] = D6malloc(part->nCorners[i] * sizeof(PartSourceCorner));
			fread(part->sourceCorners[i], sizeof(PartSourceCorner), part->nCorners[i], in);
			fread(&part->nPolys[i], 4, 1, in);
			part->polys[i] = D6malloc(part->nPolys[i] * sizeof(PartPoly));
			fread(part->polys[i], sizeof(PartPoly), part->nPolys[i], in);
			part->polyFlags[i] = D6malloc(part->nPolys[i]);
			fread(part->polyFlags[i], 1, part->nPolys[i], in);
		}




		fread(&part->nGroups, 1, 1, in);
		fread(&part->nFrames, 2, 1, in);
		part->frames = D6calloc(part->nFrames, sizeof(PartFrame));


		if (part->nFrames > MAX_MODEL_FRAMES) {
			sprintf(zStr, "DEEP6: ERROR - MAX_MODEL_FRAMES EXCEEDED (%s)", name);
			D6Err(zStr);
		}




		part->pathsOffset = ftell(in);
		fread(&part->nPaths, 4, 1, in);
		part->nPathPoints = D6malloc(2 * part->nPaths);
		fread(part->nPathPoints, 2, part->nPaths, in);
		fread(&part->frameSize, 4, 1, in);


		for (f = 0; f < part->nFrames; f++) {
			if (!sparse || gMDLFBits[f]) {
				if ((mode != MODELREAD_PC && gFrameBit[f]) || (mode == MODELREAD_PC && gFrameBit[f] == 2)) {
					part->frames[f].paths = D6calloc(part->nPaths, sizeof(PartPath));


					if (part->nPaths <= 0)
						D6Debug("DEEP6: Model_Read PART nPaths<=0!", 1);


					for (j = 0; j < part->nPaths; j++) {
						run = &part->frames[f].paths[j];
						fread(run, 6, 1, in);


						if (part->nPathPoints[j] - 1 > 0) {
							run->delta = D6calloc(part->nPathPoints[j] - 1, 3);
							fread(run->delta, 3, part->nPathPoints[j] - 1, in);
						} else {
							run->delta = NULL;
						}
					}
				} else {
					part->frames[f].paths = NULL;
					fseek(in, part->frameSize, SEEK_CUR);
				}
			} else {
				part->frames[f].paths = NULL;
			}




			fread(part->frames[f].rotation, 12, 1, in);
			fread(part->frames[f].translation, 12, 1, in);
		}




		fread(&part->nTextures, 1, 1, in);
		part->textureOffsets = D6malloc(4 * part->nTextures);
		fread(part->textureOffsets, 4, part->nTextures, in);
		part->next = model->parts;
		model->parts = part;
		part->animations = NULL;
		part->textures = NULL;
		Model_ResetTextures(model, part);
		fseek(in, part->overlayDirectory, SEEK_SET);
		fread(&part->nOverlays, 1, 1, in);


		if (part->nOverlays > 0) {
			part->overlayOffsets = D6malloc(4 * part->nOverlays);
			fread(part->overlayOffsets, 4, part->nOverlays, in);
		} else {
			part->overlayOffsets = NULL;
		}




		part->unk_00B0 = D6malloc(part->nPoints * sizeof(vec3_t));


		for (j = 0; j < part->nLevels; j++) {
			part->corners[j] = D6malloc(part->nCorners[j] * sizeof(PartCorner));


			for (k = 0; k < part->nCorners[j]; k++) {
				part->corners[j][k].point = part->sourceCorners[j][k].point;
				part->corners[j][k].projected = gProjected[part->sourceCorners[j][k].point];
				part->corners[j][k].u = part->sourceCorners[j][k].u >> g_modtexmip;
				part->corners[j][k].v = part->sourceCorners[j][k].v >> g_modtexmip;
			}
		}




		if (mode == MODELREAD_TREE)
			part->flags |= PARTF_TREE;
		Part_FindSprites(part);
	}




	Model_BoundSphere(model);
	fclose(in);
	return model;
failed:
	return NULL;
}




























void Model_ResetTextures(Model *model, Part *part)
{
	int j, k, i, sprite;
	Bitmap *saved, **slot;
	FILE *in;
	Pal16 *palette;
	unsigned char *scratch, *source, *destination;
	TextureAnim *anim;
	Size size;
	CardTexture **cardSlot;










	scratch = NULL;
	sprite = -1;


	if ((part->flags & PARTF_TREE) && !g_CardFlag)
		sprite = part->polys[0][part->tallestSprite].texture;
	in = fopen(model->path, "rb");
	assert(in != NULL);


	if (model->paletteType == MODELPAL_RGB) {
		fseek(in, model->paletteOffset, SEEK_SET);
		fread(pal_toReduce, 3, 256, in);
		pal_nToReduce = 1;
	}



	for (anim = part->animations; anim; anim = anim->next) {
		part->textures[anim->slot] = NULL;


		if (g_CardFlag)
			part->cardTextures[anim->slot] = NULL;
	}







	saved = NULL;

	if (part->textures) {
		for (i = 0; i < part->nTextures; i++) {
			if (i == sprite) {
				saved = part->textures[i];
			} else if (part->textures[i]) {
				if (part->textures[i]->surface) {
					free(part->textures[i]->surface);
					part->textures[i]->surface = NULL;
				}



				free(part->textures[i]);
				part->textures[i] = NULL;
			}
		}



		free(part->textures);
		part->textures = NULL;
	}



	if (g_CardFlag && part->cardTextures)
		Card_FreePartTextures(part);







	part->textures = D6calloc(part->nTextures, sizeof(Bitmap *));

	for (i = 0; i < part->nTextures; i++) {
		if (i == sprite) {
			part->textures[i] = saved;
		} else {
			fseek(in, part->textureOffsets[i], SEEK_SET);
			part->textures[i] = D6malloc(sizeof(Bitmap));
			fread(&part->textures[i]->size, sizeof(Size), 1, in);

			if (part->textures[i]->size.width && part->textures[i]->size.height) {
				scratch = realloc(scratch, part->textures[i]->size.width * part->textures[i]->size.height);
				fread(scratch, part->textures[i]->size.width, part->textures[i]->size.height, in);
				size.width = part->textures[i]->size.width;
				part->textures[i]->size.width = size.width >> g_modtexmip;
				size.height = part->textures[i]->size.height >> g_modtexmip;
				part->textures[i]->size.height = size.height;
				part->textures[i]->surface = D6malloc((part->textures[i]->size.width + 1) *
				    (part->textures[i]->size.height + 1));
				destination = part->textures[i]->surface;

				for (j = 0; j < part->textures[i]->size.height; j++) {
					source = scratch + (size.width << g_modtexmip) * j;

					for (k = 0; k < part->textures[i]->size.width; k++) {
						*destination++ = *source;
						source += 1 << g_modtexmip;
					}
				}
			} else {
				part->textures[i]->surface = NULL;
			}



			part->textures[i]->palette = &model->palette->pal;
			palette = part->textures[i]->palette;

			for (k = 0; k < NUM_SHADES; k++)
				palette->shade[k][0] = 0;
		}
	}



	if (scratch)
		free(scratch);

	if (g_CardFlag)
		Card_LoadPartTextures(model, part);







	for (anim = part->animations; anim; anim = anim->next) {
		slot = &part->textures[anim->slot];

		if (*slot) {
			if ((*slot)->surface)
				free((*slot)->surface);
			free(*slot);
		}



		*slot = &anim->anim->bmps[anim->frame];

		if (g_CardFlag) {
			cardSlot = &part->cardTextures[anim->slot];
			Card_FreePartTexture(*cardSlot);
			*cardSlot = &anim->anim->textures[anim->frame];
		}
	}



	ovl_nToAdd = 0;
	fclose(in);
}



















static void Model_PaintOverlay(Model *model, Part *part, unsigned char index)
{
	unsigned short offsetX, offsetY;
	int x, patch, y, width, height;
	Bitmap *bmp;
	FILE *in;
	unsigned char *pixels, *pixel, mip, texture, count;







	in = fopen(model->path, "rb");
	assert(in != NULL);
	fseek(in, part->overlayOffsets[index], SEEK_SET);
	fread(&count, sizeof(count), 1, in);

	for (patch = 0; patch < count; patch++) {
		fread(&texture, sizeof(texture), 1, in);
		fread(&offsetX, sizeof(offsetX), 1, in);
		fread(&offsetY, sizeof(offsetY), 1, in);
		fread(&width, sizeof(width), 1, in);
		fread(&height, sizeof(height), 1, in);
		pixels = malloc(width * height);
		fread(pixels, width, height, in);
		bmp = part->textures[texture];
		mip = g_modtexmip;
		offsetY = offsetY >> mip;
		offsetX = offsetX >> g_modtexmip;

		for (y = 0; y < (height >> g_modtexmip); y++) {
			for (x = 0; x < (width >> g_modtexmip); x++) {
				pixel = &pixels[(x << g_modtexmip) + y * (width << g_modtexmip)];

				if (*pixel)
					bmp->surface[(offsetY + y) * bmp->size.width + (offsetX + x)] = *pixel;
			}
		}


		free(pixels);
	}


	fclose(in);
}














void Model_AddOverlay(Model *model, Part *part, unsigned char index)
{
	FILE *in;
	unsigned char count, texture;
	int i, width, height;
	unsigned short offsetX, offsetY;





	if (index >= part->nOverlays)
		return;

	if (model->paletteType == MODELPAL_RGB) {
		in = fopen(model->path, "rb");
		assert(in != NULL);
		fseek(in, part->overlayOffsets[index], SEEK_SET);
		fread(&count, 1, 1, in);

		for (i = 0; i < count; i++) {
			fread(&texture, sizeof(texture), 1, in);
			fread(&offsetX, sizeof(offsetX), 1, in);
			fread(&offsetY, sizeof(offsetY), 1, in);
			fread(&width, sizeof(width), 1, in);
			fread(&height, sizeof(height), 1, in);
			fseek(in, width * height, SEEK_CUR);
		}



		if (index == OVERLAY_FACE) {
			ovl_pals[ovl_nToAdd] = 0;
			ovl_parts[ovl_nToAdd] = part;
			ovl_indices[ovl_nToAdd] = index;
			ovl_nToAdd++;
		} else {
			ovl_pals[ovl_nToAdd] = pal_nToReduce;
			ovl_parts[ovl_nToAdd] = part;
			ovl_indices[ovl_nToAdd] = index;
			ovl_nToAdd++;
		}



		if (ovl_nToAdd > MAX_OVERLAYS)
			D6Err("Overflowed overlay list!");

		if (index == OVERLAY_FACE) {
			fread(pal_toReduce[0], 256, 3, in);
			pal_nToReduce = 1;
		} else {
			fread(pal_toReduce[pal_nToReduce], 256, 3, in);
			pal_nToReduce++;
		}



		if (pal_nToReduce > MAX_REDUCE_PALS)
			D6Err("Overflowed palette list!");
		fclose(in);
	} else {
		Model_PaintOverlay(model, part, index);
	}
}





















void Model_DoneOverlays(Model *model)
{
	Part *part;
	FILE *in;
	Bitmap *bmp;
	int patch, j, i, overlay, level;
	unsigned char texture;
	unsigned char *buffer;








	if (model->paletteType != MODELPAL_RGB)
		return;
	Palmap_Reduce(pal_toReduce[0], pal_nToReduce, model);

	for (part = model->parts; part; part = part->next)
		for (i = 0; i < part->nTextures; i++) {
			bmp = part->textures[i];
			buffer = (unsigned char *)pal_toReduce[0];
			Palmap_RemapTexture((RGB *)buffer, bmp->size.width, bmp->size.height, bmp->surface);
		}








	in = fopen(model->path, "rb");
	assert(in != NULL);


	for (overlay = 0; overlay < ovl_nToAdd; overlay++) {
		unsigned short offsetX, offsetY;
		unsigned char count;
		int width, height;







		j = ovl_indices[overlay];
		fseek(in, ovl_parts[overlay]->overlayOffsets[j], SEEK_SET);
		fread(&count, sizeof(count), 1, in);


		for (patch = 0; patch < count; patch++) {
			fread(&texture, sizeof(texture), 1, in);
			fread(&offsetX, sizeof(offsetX), 1, in);
			fread(&offsetY, sizeof(offsetY), 1, in);
			fread(&width, sizeof(width), 1, in);
			fread(&height, sizeof(height), 1, in);
			buffer = malloc(width * height);
			fread(buffer, width, height, in);
			Palmap_RemapTexture(pal_toReduce[ovl_pals[overlay]], width, height, buffer);
			part = ovl_parts[overlay];
			bmp = part->textures[texture];
			offsetY = offsetY >> g_modtexmip;
			offsetX = offsetX >> g_modtexmip;


			for (i = 0; i < (height >> g_modtexmip); i++) {
				for (j = 0; j < (width >> g_modtexmip); j++) {
					unsigned char *pixel = &buffer[(j << g_modtexmip) + i * (width << g_modtexmip)];


					if (*pixel)
						bmp->surface[(offsetX + j) + (offsetY + i) * bmp->size.width] = *pixel;
				}
			}



			free(buffer);
		}
	}



	fclose(in);







	ovl_nToAdd = pal_nToReduce = 0;


	if (g_CardFlag)
		for (part = model->parts; part; part = part->next)
			if (part->cardTextures)
				Card_UpdatePartTextures(model, part);


	for (part = model->parts; part; part = part->next)
		for (i = 0; i < part->nTextures; i++)
			for (level = 0; level < NUM_SHADES; level++)
				part->textures[i]->palette->shade[level][0] = 0;
}


















static void Part_FindSprites(Part *p)
{
	int best, tallest, count, i, j, point;
	int wanted, height;
	PartPath *group;
	Bitmap **texture;
	Trans *encoded;
	vec3_t v;







	count = 0;
	best = -1;
	tallest = 0;
	p->spritePolys = D6malloc(MAX_PART_SPRITES * sizeof(*p->spritePolys));


	for (i = 0; i < p->nPolys[0]; i++) {
		if (p->polys[0][i].nVertices == 1) {
			p->spritePolys[count++] = i;
			height = p->corners[0][p->polys[0][i].firstCorner].u;


			if (height > tallest) {
				tallest = height;
				best = i;
			}
		}
	}



	p->nSprites = count;


	if (count)
		p->spritePolys = realloc(p->spritePolys, count * sizeof(int));
	else {
		free(p->spritePolys);
		p->spritePolys = NULL;
	}



	p->tallestSprite = best;


	if ((p->flags & PARTF_TREE) && !g_CardFlag) {
		texture = &p->textures[p->polys[0][best].texture];
		encoded = Trans_Encode(*texture);
		Bitmap_Free(*texture);
		*texture = (Bitmap *)encoded;
	}



	if (p->flags & PARTF_TREE) {
		wanted = p->corners[0][p->polys[0][best].firstCorner].point;
		point = 0;


		for (i = 0; i < p->nPaths; i++) {
			group = &p->frames[0].paths[i];
			v[0] = group->x;
			v[1] = group->y;
			v[2] = group->z;


			for (j = 0; j < p->nPathPoints[i]; j++) {
				if (point == wanted) {
					VectorCopy(v, p->spritePosition);
					return;
				}



				if (j < p->nPathPoints[i] - 1) {
					VectorAdd(v, group->delta[j], v);
					point++;
				}
			}



			point++;
		}
	} else {
		p->spritePosition[0] = 0;
		p->spritePosition[1] = 0;
		p->spritePosition[2] = 0;
	}
}


















float CalcModelHeight(Model *m, int frame)
{
	Part *p;
	int i, j;
	vec3_t v;
	float minY = 100000.0f;
	float maxY = -100000.0f;
	float height;
	PartPath *run;







	for (p = m->parts; p; p = p->next) {
		if (p->frames[frame].paths) {
			for (i = 0; i < p->nPaths; i++) {
				run = &p->frames[frame].paths[i];
				v[0] = run->x;
				v[1] = run->y;
				v[2] = run->z;


				for (j = 0; j < p->nPathPoints[i]; j++) {
					if (v[1] < minY)
						minY = v[1];


					if (v[1] > maxY)
						maxY = v[1];


					if (j < p->nPathPoints[i] - 1)
						VectorAdd(v, run->delta[j], v);
				}
			}
		} else
			D6Err("DEEP6: CalcModelHeight Frame# Not Loaded!");
	}



	height = maxY;


	if (height < 0.0f)
		height = 0.0f;
	return height;
}


















static void Model_BoundSphere(Model *m)
{
	vec3_t mins, v, maxs;
	PartPath *run;
	PartFrame *frame;
	int i, j, f;
	Part *p;







	mins[0] = mins[1] = mins[2] = 100000;
	maxs[0] = maxs[1] = maxs[2] = -100000;


	for (p = m->parts; p; p = p->next) {
		for (f = 0; f < p->nFrames; f++) {
			frame = p->frames + f;


			if (frame->paths) {
				for (i = 0; i < p->nPaths; i++) {
					run = &frame->paths[i];
					v[0] = run->x;
					v[1] = run->y;
					v[2] = run->z;


					for (j = 0; j < p->nPathPoints[i]; j++) {
						if (v[0] < mins[0])
							mins[0] = v[0];


						if (v[1] < mins[1])
							mins[1] = v[1];


						if (v[2] < mins[2])
							mins[2] = v[2];


						if (v[0] > maxs[0])
							maxs[0] = v[0];


						if (v[1] > maxs[1])
							maxs[1] = v[1];


						if (v[2] > maxs[2])
							maxs[2] = v[2];

						if (j < p->nPathPoints[i] - 1)
							VectorAdd(v, run->delta[j], v);
					}
				}
			}
		}
	}



	VectorSubtract(maxs, mins, v);
	m->boundRadius = sqrt(DotProduct(v, v)) * 0.5;
	m->boundCenter[0] = mins[0] + 0.5f * v[0];
	m->boundCenter[1] = mins[1] + 0.5f * v[1];
	m->boundCenter[2] = mins[2] + 0.5f * v[2];
	m->radius = 528.0f;
	m->height = 0.5f * CalcModelHeight(m, 0);
}


















void Model_Free(Model *m)
{
	int i, j;
	Part *p, *nextPart;
	TextureAnim *a, *nextAnim;
	Trans *sprite;







	if (!m)
		return;

	if (m->alphas)
		Model_AlphaRemove(m);
	RPal__Del(&m->palette->pal);
	RefPal16_Free(m->palette);

	for (i = 0; i < m->nAttachments; i++) {
		if (m->attachments[i].nFrames > 0) {
			if (m->attachments[i].translations)
				free(m->attachments[i].translations);

			if (m->attachments[i].rotations)
				free(m->attachments[i].rotations);
		}
	}



	if (m->tranRotIdx) {
		free(m->tranRotIdx);
		m->tranRotIdx = NULL;
	}



	free(m->attachments);

	for (p = m->parts; p; p = nextPart) {
		if ((p->flags & PARTF_TREE) && !g_CardFlag) {
			sprite = (Trans *)p->textures[p->polys[0][p->tallestSprite].texture];

			if (sprite) {
				free(sprite->offsets);
				free(sprite->surface);
				free(sprite);
			}



			p->textures[p->polys[0][p->tallestSprite].texture] = NULL;
		}



		for (a = p->animations; a; a = nextAnim) {
			p->textures[a->slot] = NULL;

			if (g_CardFlag)
				p->cardTextures[a->slot] = NULL;
			nextAnim = a->next;
			Anim_Free(a->anim);
			free(a);
		}



		p->animations = NULL;

		for (i = 0; i < p->nFrames; i++) {
			if (p->frames[i].paths) {
				for (j = 0; j < p->nPaths; j++) {
					if (p->frames[i].paths[j].delta) {
						free(p->frames[i].paths[j].delta);
						p->frames[i].paths[j].delta = NULL;
					}
				}



				free(p->frames[i].paths);
				p->frames[i].paths = NULL;
			}
		}



		if (p->frames)
			free(p->frames);

		for (i = 0; i < p->nLevels; i++) {
			if (p->corners[i])
				free(p->corners[i]);

			if (p->polys[i])
				free(p->polys[i]);

			if (p->polyFlags[i])
				free(p->polyFlags[i]);
		}



		if (p->textures) {
			for (i = 0; i < p->nTextures; i++) {
				if (p->textures[i]) {
					if (p->textures[i]->surface) {
						free(p->textures[i]->surface);
						p->textures[i]->surface = NULL;
					}



					free(p->textures[i]);
					p->textures[i] = NULL;
				}
			}



			free(p->textures);
			p->textures = NULL;

			if (g_CardFlag)
				Card_FreePartTextures(p);
		}



		if (p->unk_00B0) {
			free(p->unk_00B0);
			p->unk_00B0 = NULL;
		}



		for (i = 0; i < p->nLevels; i++) {
			if (p->sourceCorners[i]) {
				free(p->sourceCorners[i]);
				p->sourceCorners[i] = NULL;
			}
		}



		if (p->nPathPoints) {
			free(p->nPathPoints);
			p->nPathPoints = NULL;
		}



		if (p->textureOffsets) {
			free(p->textureOffsets);
			p->textureOffsets = NULL;
		}



		if (p->overlayOffsets) {
			free(p->overlayOffsets);
			p->overlayOffsets = NULL;
		}



		if (p->spritePolys) {
			free(p->spritePolys);
			p->spritePolys = NULL;
		}



		nextPart = p->next;
		free(p);
	}



	free(m);
}


















void Model_Scale(Model *model, float scale)
{
}


















void Part_DrawSpriteLocY(Part *part, Camera *camera, PartPoly *face, unsigned short frame,
	const vec3_t origin, const vec3_t axis, float bias, signed char light, Model *pass)
{
	vec3_t direction, offset, position, horizontal, center, world;
	PolyVert quad[4];
	PartCorner *corner;
	signed char shade;
	Bitmap *bmp;
	CardTexture *texture;
	int i, width, height;







	if (g_CardFlag && !pass)
		return;
	world[0] = 0.0f;
	world[1] = 0.0f;
	world[2] = 0.0f;
	bmp = part->textures[face->texture];

	if (!bmp->surface)
		return;

	if (g_CardFlag) {
		if (!part->cardTextures)
			return;

		if (!part->cardTextures[face->texture])
			return;
		texture = part->cardTextures[face->texture];
	}







	VectorCopy(gTransformed[part->corners[0][face->firstCorner].point], world);
	VectorCopy(world, position);
	Camera_UnTransformVert(camera, world, world);
	VectorSubtract(origin, camera->position, direction);

	if (direction[0] == 0 && direction[1] == 0 && direction[2] == 0)
		return;
	center[2] = gTransformed[part->corners[0][face->firstCorner].point][2];

	if (gCurGraphObj->flags & OBJF_FULLBRIGHT) {
		shade = MAX_SHADE;
	} else if (light < 0) {
		shade = -light;
	} else {
		shade = terrain_lightfade(g_tlightadj + light, center[2]);

		if (shade < 0)
			shade = 0;

		if (shade > MAX_SHADE)
			shade = MAX_SHADE;
	}







	corner = &part->corners[0][face->firstCorner];
	width = corner->u;
	height = corner->v;
	VectorNormalize(direction);
	horizontal[0] = -direction[2];
	horizontal[1] = 0;
	horizontal[2] = direction[0];
	VectorNormalize(horizontal);
	Vec3_MulScalarCopy(horizontal, (width >> 1) << g_modtexmip, offset);
	quad[0].v[0] = world[0];
	quad[0].v[1] = world[1] + ((height >> 1) << g_modtexmip);
	quad[0].v[2] = world[2];
	quad[1].v[0] = world[0];
	quad[1].v[1] = quad[0].v[1];
	quad[1].v[2] = world[2];
	quad[2].v[0] = world[0];
	quad[2].v[1] = world[1] - ((height >> 1) << g_modtexmip);
	quad[2].v[2] = world[2];
	quad[3].v[0] = world[0];
	quad[3].v[1] = quad[2].v[1];
	quad[3].v[2] = world[2];
	VectorAdd(quad[0].v, offset, quad[0].v);
	VectorSubtract(quad[1].v, offset, quad[1].v);
	quad[2].v[0] = quad[1].v[0];
	quad[2].v[1] -= offset[1];
	quad[2].v[2] = quad[1].v[2];
	quad[3].v[0] = quad[0].v[0];
	quad[3].v[1] += offset[1];
	quad[3].v[2] = quad[0].v[2];







	Vec3_MulScalar(direction, bias);

	for (i = 0; i < 4; i++) {
		Vec3_SubVec3(quad[i].v, direction);
		Camera_TransformVert(camera, quad[i].v, quad[i].v);
	}







	if (!g_CardFlag) {
		quad[0].v[3] = 0;
		quad[0].v[4] = 0;
		quad[1].v[3] = bmp->size.width - 1;
		quad[1].v[4] = 0;
		quad[2].v[3] = bmp->size.width - 1;
		quad[2].v[4] = bmp->size.height - 1;
		quad[3].v[3] = 0;
		quad[3].v[4] = bmp->size.height - 1;
	} else {
		quad[0].v[3] = 0;
		quad[0].v[4] = 0;
		quad[1].v[3] = (texture->width - 1) / texture->uScale;
		quad[1].v[4] = 0;
		quad[2].v[3] = (texture->width - 1) / texture->uScale;
		quad[2].v[4] = (texture->height - 1) / texture->vScale;
		quad[3].v[3] = 0;
		quad[3].v[4] = (texture->height - 1) / texture->vScale;
	}



	chunkPtr = drawMasked;

	if (g_CardFlag)
		TPoly_AddSpriteItem(SPRITEITEM_PART, NULL, part, face, position, quad, bmp, texture,
		    POLYF_MASKED, shade, CLIPF_FAR);
	else if (part->flags & PARTF_PERSPECTIVE)
		clipDrawPolyPerspec(quad, 4, bmp, camera, POLYF_MASKED, shade, CLIPF_FAR, 4, texture, pass);
	else
		clipDrawPoly(quad, 4, bmp, camera, POLYF_MASKED | POLYF_DOUBLESIDED, shade, CLIPF_FAR, texture, pass);
}


















static void Part_DrawSprite(Part *part, Camera *camera, PartPoly *face, unsigned short frame,
	const vec3_t origin, const vec3_t axis, float bias, signed char light, Model *pass)
{
	PartCorner *corner;
	Bitmap *bmp;
	vec3_t center;
	int i, width, height;
	CardTexture *texture;
	signed char shade;
	PolyVert quad[4];
	mat2_t rotation;







	if (g_CardFlag && !pass)
		return;
	bmp = part->textures[face->texture];

	if (!bmp->surface)
		return;

	if (g_CardFlag) {
		if (!part->cardTextures)
			return;

		if (!part->cardTextures[face->texture])
			return;
		texture = part->cardTextures[face->texture];
	}







	VectorCopy(gTransformed[part->corners[0][face->firstCorner].point], center);
	center[2] -= bias;

	if (gCurGraphObj->flags & OBJF_FULLBRIGHT) {
		shade = MAX_SHADE;
	} else if (light < 0) {
		shade = -light;
	} else {
		shade = terrain_lightfade(g_tlightadj + light, center[2]);

		if (shade < 0)
			shade = 0;

		if (shade > MAX_SHADE)
			shade = MAX_SHADE;
	}







	corner = &part->corners[0][face->firstCorner];
	width = corner->u;
	height = corner->v;
	quad[0].v[0] = -((width >> 1) << g_modtexmip);
	quad[0].v[1] = (height >> 1) << g_modtexmip;
	quad[0].v[2] = center[2];
	quad[1].v[0] = (width >> 1) << g_modtexmip;
	quad[1].v[1] = quad[0].v[1];
	quad[1].v[2] = center[2];
	quad[2].v[0] = quad[1].v[0];
	quad[2].v[1] = -((height >> 1) << g_modtexmip);
	quad[2].v[2] = center[2];
	quad[3].v[0] = quad[0].v[0];
	quad[3].v[1] = quad[2].v[1];
	quad[3].v[2] = center[2];
	rotation[0][0] = gCos[(int)camera->angle[2] & ANGLE_MASK];
	rotation[1][0] = gSin[(int)camera->angle[2] & ANGLE_MASK];
	rotation[0][1] = -gSin[(int)camera->angle[2] & ANGLE_MASK];
	rotation[1][1] = gCos[(int)camera->angle[2] & ANGLE_MASK];

	for (i = 0; i < 4; i++) {
		Vec2_MulMat2(quad[i].v, rotation);
		quad[i].v[0] += center[0];
		quad[i].v[1] += center[1];
	}







	if (!g_CardFlag) {
		quad[0].v[3] = 0;
		quad[0].v[4] = 0;
		quad[1].v[3] = bmp->size.width - 1;
		quad[1].v[4] = 0;
		quad[2].v[3] = bmp->size.width - 1;
		quad[2].v[4] = bmp->size.height - 1;
		quad[3].v[3] = 0;
		quad[3].v[4] = bmp->size.height - 1;
	} else {
		quad[0].v[3] = 0;
		quad[0].v[4] = 0;
		quad[1].v[3] = (texture->width - 1) / texture->uScale;
		quad[1].v[4] = 0;
		quad[2].v[3] = (texture->width - 1) / texture->uScale;
		quad[2].v[4] = (texture->height - 1) / texture->vScale;
		quad[3].v[3] = 0;
		quad[3].v[4] = (texture->height - 1) / texture->vScale;
	}



	chunkPtr = drawMasked;
	clipDrawPoly(quad, 4, bmp, camera, POLYF_MASKED, shade, CLIPF_FAR, texture, pass);
}


















static void insideFrustum(const vec3_t v, const FrustumPlane *planes, unsigned char *mask,
	unsigned char skip)
{
	*mask = CLIPF_ALL;

	if (!(skip & CLIPF_LEFT) && -v[2] > v[0] * planes[FRUSTUM_LEFT].slope)
		*mask &= ~CLIPF_LEFT;

	if (!(skip & CLIPF_RIGHT) && v[0] * planes[FRUSTUM_RIGHT].slope > v[2])
		*mask &= ~CLIPF_RIGHT;

	if (!(skip & CLIPF_TOP) && v[1] * planes[FRUSTUM_TOP].slope > v[2])
		*mask &= ~CLIPF_TOP;

	if (!(skip & CLIPF_BOTTOM) && -v[2] > v[1] * planes[FRUSTUM_BOTTOM].slope)
		*mask &= ~CLIPF_BOTTOM;

	if (!(skip & CLIPF_NEAR) && v[2] < 8.0f)
		*mask &= ~CLIPF_NEAR;
}


















static unsigned char quickClip(const vec3_t v, float slope, short plane)
{
	switch (plane) {
	case FRUSTUM_LEFT: return v[0] * slope > -v[2];
	case FRUSTUM_RIGHT: return v[0] * slope < v[2];
	case FRUSTUM_TOP: return v[1] * slope < v[2];
	case FRUSTUM_BOTTOM: return v[1] * slope > -v[2];
	case FRUSTUM_NEAR: return v[2] > 8.0f;
	}



	return 0;
}


















int Model_clipToPlane(PolyVert *vertices, int count, PolyVert *out,
	Camera *camera, int index)
{
	int i, j, used;
	const FrustumPlane *plane;
	unsigned char inside, nextInside;
	float d0, d1, fraction;
	float *end;







	used = 0;
	plane = &camera->planes[index];
	inside = quickClip(vertices[0].v, plane->slope, index);

	for (i = 0; i < count; i++) {
		if (inside)
			out[used++] = vertices[i];
		j = (i + 1) % count;
		nextInside = quickClip(vertices[j].v, plane->slope, index);

		if (inside != nextInside) {
			d0 = Vec3_DotProduct(vertices[i].v, plane->local);
			d1 = Vec3_DotProduct(vertices[j].v, plane->local);
			end = &d1;
			fraction = (plane->localDist - d0) / (*end - d0);
			out[used].v[0] = (vertices[j].v[0] - vertices[i].v[0]) * fraction + vertices[i].v[0];
			out[used].v[1] = (vertices[j].v[1] - vertices[i].v[1]) * fraction + vertices[i].v[1];
			out[used].v[2] = (vertices[j].v[2] - vertices[i].v[2]) * fraction + vertices[i].v[2];
			out[used].v[3] = (vertices[j].v[3] - vertices[i].v[3]) * fraction + vertices[i].v[3];
			out[used].v[4] = (vertices[j].v[4] - vertices[i].v[4]) * fraction + vertices[i].v[4];
			used++;
		}



		inside = nextInside;
	}



	return used;
}


















void clipDrawPoly(PolyVert *input, int count, Bitmap *bmp, Camera *camera, int flags,
	int shade, unsigned char skip, CardTexture *texture, Model *light)
{
	vec3_t projected[MAX_POLY_VERTS];
	PolyVert buffer[2][MAX_POLY_VERTS], *rows;
	RasterPoint points[3];
	float delta[3], intensity[MAX_POLY_VERTS], green, red, blue;
	int i, j, k;
	RasterUV coords[3];







	rows = input;
	k = 0;

	if (g_CardFlag && !texture)
		return;

	for (i = 0; i < FRUSTUM_NUMOF; i++) {
		if (!(skip & (1 << i))) {
			count = Model_clipToPlane(rows, count, buffer[k], camera, i);

			if (count == 0)
				return;
			rows = buffer[k];
			k ^= 1;
		}
	}







	if (!g_CardFlag) {
		for (i = 0; i < count; i++) {
			Camera_ProjectVert3(camera, rows[i].v, projected[i]);
			projected[i][2] *= 2097152.0;

			if (projected[i][0] < camera->canvas->clip.left)
				projected[i][0] = camera->canvas->clip.left;

			if (projected[i][0] > camera->canvas->clip.right - 1)
				projected[i][0] = camera->canvas->clip.right;

			if (projected[i][1] < camera->canvas->clip.top)
				projected[i][1] = camera->canvas->clip.top;

			if (projected[i][1] > camera->canvas->clip.bottom - 1)
				projected[i][1] = camera->canvas->clip.bottom;
		}



		points[0][0] = (int)projected[0][0];
		points[0][1] = (int)projected[0][1];
		points[0][2] = (int)projected[0][2];
		coords[0].u = rows[0].v[3];
		coords[0].v = rows[0].v[4];

		for (i = 0; i < count - 2; i++) {
			points[1][0] = (int)projected[i + 1][0];
			points[1][1] = (int)projected[i + 1][1];
			points[1][2] = (int)projected[i + 1][2];
			coords[1].u = rows[i + 1].v[3];
			coords[1].v = rows[i + 1].v[4];
			points[2][0] = (int)projected[i + 2][0];
			points[2][1] = (int)projected[i + 2][1];
			points[2][2] = (int)projected[i + 2][2];
			coords[2].u = rows[i + 2].v[3];
			coords[2].v = rows[i + 2].v[4];
			drawTri(points, coords, bmp, camera->canvas, camera->depth, shade, flags & POLYF_DOUBLESIDED);
		}
	} else {
		vec2_t uv[3];
		vec4_t triangle[3];







		if (light && !s_no3DLight) {
			red = light->lightColor[0];
			green = light->lightColor[1];
			blue = light->lightColor[2];

			for (i = 0; i < count; i++) {
				float distance;







				VectorSubtract(light->lightPosition, rows[i].v, delta);
				distance = 0;

				for (j = 0; j < 3; j++)
					distance += delta[j] * delta[j];
				distance = sqrt(distance);

				if (distance > 8192.0f)
					distance = 8192.0f;
				intensity[i] = 1.0f - distance / 8192.0f;
			}
		} else {
			red = green = blue = 255.0f;

			if (s_no3DLight) {
				for (j = 0; j < count; j++)
					intensity[j] = s_no3DLightVal;
			} else {
				for (i = 0; i < count; i++)
					intensity[i] = 1.0f;
			}
		}



		for (i = 0; i < count; i++) {
			Camera_ProjectVertD3D(camera, rows[i].v, projected[i]);

			if (projected[i][0] < 0)
				projected[i][0] = 0;

			if (projected[i][0] > g_CardClip[0])
				projected[i][0] = g_CardClip[0];

			if (projected[i][1] < 0)
				projected[i][1] = 0;

			if (projected[i][1] > g_CardClip[1])
				projected[i][1] = g_CardClip[1];
		}



		VectorCopy(projected[0], triangle[0]);
		triangle[0][3] = intensity[0];
		uv[0][0] = texture->uScale * rows[0].v[3] / texture->width;
		uv[0][1] = texture->vScale * rows[0].v[4] / texture->height;

		for (i = 0; i < count - 2; i++) {
			VectorCopy(projected[i + 1], triangle[1]);
			triangle[1][3] = intensity[i + 1];
			uv[1][0] = texture->uScale * rows[i + 1].v[3] / texture->width;
			uv[1][1] = texture->vScale * rows[i + 1].v[4] / texture->height;
			VectorCopy(projected[i + 2], triangle[2]);
			triangle[2][3] = intensity[i + 2];
			uv[2][0] = texture->uScale * rows[i + 2].v[3] / texture->width;
			uv[2][1] = texture->vScale * rows[i + 2].v[4] / texture->height;
			Card_DrawModelTri(triangle, uv, texture, (unsigned char)shade * 8, (unsigned char)flags,
			    s_TransFlag, red, green, blue);
		}
	}
}


















void clipDrawPolyPerspec(PolyVert *input, int count, Bitmap *bmp, Camera *camera, int flags,
	unsigned char shade, unsigned char skip, int option, CardTexture *texture, Model *light)
{
	PolyVert *rows = input;
	int i, j, k = 0;
	PolyVert buffer[2][MAX_POLY_VERTS];
	vec3_t projected[MAX_POLY_VERTS];
	RasterUV uv[3];
	RasterPoint coords[3];
	vec3_t triangle[3];







	if (g_CardFlag) {
		clipDrawPoly(rows, count, bmp, camera, flags, shade, skip, texture, light);
		return;
	}



	for (j = 0; j < FRUSTUM_NUMOF; j++) {
		if (!(skip & (1 << j))) {
			count = Model_clipToPlane(rows, count, buffer[k], camera, j);

			if (count == 0)
				return;
			rows = buffer[k];
			k ^= 1;
		}
	}



	for (k = 0; k < count; k++) {
		Camera_ProjectVert3(camera, rows[k].v, projected[k]);

		if (flags & POLYF_DOUBLESIDED)
			projected[k][2] *= 2097152.0;

		if (projected[k][0] < camera->canvas->clip.left)
			projected[k][0] = camera->canvas->clip.left;

		if (projected[k][0] > camera->canvas->clip.right - 1)
			projected[k][0] = camera->canvas->clip.right;

		if (projected[k][1] < camera->canvas->clip.top)
			projected[k][1] = camera->canvas->clip.top;

		if (projected[k][1] > camera->canvas->clip.bottom - 1)
			projected[k][1] = camera->canvas->clip.bottom;
	}



	VectorCopy(projected[0], triangle[0]);
	uv[0].u = rows[0].v[3];
	uv[0].v = rows[0].v[4];

	for (i = 0; i < count - 2; i++) {
		VectorCopy(projected[i + 1], triangle[1]);
		uv[1].u = rows[i + 1].v[3];
		uv[1].v = rows[i + 1].v[4];
		VectorCopy(projected[i + 2], triangle[2]);
		uv[2].u = rows[i + 2].v[3];
		uv[2].v = rows[i + 2].v[4];

		if (flags & POLYF_DOUBLESIDED) {
			if (!flags)
				chunkPtr = drawNormal;
			else if ((flags & POLYF_TL50) && (flags & POLYF_MASKED))
				chunkPtr = drawTL50Mask;
			else if (flags & POLYF_TL50)
				chunkPtr = drawTL50;
			else if (flags & POLYF_MASKED)
				chunkPtr = drawMasked;
			else
				chunkPtr = drawNormal;

			for (j = 0; j < 3; j++)
				for (k = 0; k < 3; k++)
					coords[j][k] = triangle[j][k];
			drawTri(coords, uv, bmp, camera->canvas, camera->depth, shade, flags & POLYF_DOUBLESIDED);
		} else {
			drawTriPerspec(triangle, uv, bmp, camera->canvas, camera->depth, shade,
			    (unsigned char)(flags & POLYF_DOUBLESIDED), option);
		}
	}
}


















static unsigned GetModelMipLevel(float distance)
{
	unsigned level;







	if (distance <= 1536.0f)
		level = 0;
	else if (distance <= 2560.0f)
		level = 1;
	else if (distance <= 4096.0f)
		level = 2;
	else
		level = 3;

	if (level < g_modelmip_detail)
		level = g_modelmip_detail;
	return level;
}


















void Part_Draw(Part *part, Camera *camera, GraphObj *obj, unsigned char mask)
{
	unsigned char all;
	float distance, red;
	vec3_t direction;
	float green, blue, range, radius;
	vec2_t cardUV[3];
	Bitmap *bmp;
	vec3_t lightDirection, lightPosition, offset;
	int n;
	PartPoly *poly;
	unsigned char any;
	int i, trans;
	vec3_t point;
	unsigned char flags;
	RasterUV rasterUV[3];
	CardTexture *texture;
	vec4_t cardTri[3];
	signed char shade;
	int j;
	PartFrame *frame;
	PartPath *run;
	unsigned partFlags;
	int lowOpacity;
	float bias;
	PartCorner *corners;
	vec3_t position;
	int level;
	mat3_t basis;
	PolyVert verts[MAX_POLY_VERTS];
	RasterPoint coords[3];
	vec3_t cameraOrigin;
	Model *model;
	int masked;
	PPPartData *deferred;







	lowOpacity = 0;
	masked = 0;
	model = obj->model;

	if (g_CardFlag) {
		Card_NewModelDraw(0);
		s_TransFlag = 0;
		s_no3DLight = 0;
	}



	if (part->version == MODEL_VERSION && g_modelmip_on) {
		if (part->nSprites) {
			level = 0;
		} else {
			Camera_TransformVert(camera, obj->position, position);
			level = GetModelMipLevel(position[2]);
		}
	} else {
		level = 0;
	}



	if (part->flags & PARTF_HIDDEN)
		return;

	if (g_CardFlag) {
		if (obj->flags & OBJF_FULLBRIGHT) {
			s_no3DLight = 1;
			s_no3DLightVal = 1.0f;
		} else if (obj->ambient < 0) {
			s_no3DLight = 1;
			s_no3DLightVal = -obj->ambient * 8;

			if (s_no3DLightVal < 0)
				s_no3DLightVal = 0.0f;

			if (s_no3DLightVal > 255.0f)
				s_no3DLightVal = 255.0f;
			s_no3DLightVal /= 255.0f;
		}
	}



	if (obj->ambient < 0)
		shade = -obj->ambient;

	if (obj->frame >= part->nFrames)
		return;







	drawNormal = asm_TriChunk;
	drawMasked = asm_TriChunkMasked;

	if (!gTLSwitch) {
		drawSM = asm_TriChunkSM;
		drawAlpha = asm_TriChunkAlpha;
		drawTL12 = asm_TriChunkTL12;
		drawTL25 = asm_TriChunkTL25;
		drawTL37 = asm_TriChunkTL37;
		drawTL50 = asm_TriChunkTL50;
		drawTL62 = asm_TriChunkTL62;
		drawTL75 = asm_TriChunkTL75;
		drawTL87 = asm_TriChunkTL87;
		drawTL12Mask = asm_TriChunkTL12M;
		drawTL25Mask = asm_TriChunkTL25M;
		drawTL37Mask = asm_TriChunkTL37M;
		drawTL50Mask = asm_TriChunkTL50M;
		drawTL62Mask = asm_TriChunkTL62M;
		drawTL75Mask = asm_TriChunkTL75M;
		drawTL87Mask = asm_TriChunkTL87M;
	} else {
		drawSM = asm_TriChunkSM_555;
		drawAlpha = asm_TriChunkAlpha_555;
		drawTL12 = asm_TriChunkTL12_555;
		drawTL25 = asm_TriChunkTL25_555;
		drawTL37 = asm_TriChunkTL37_555;
		drawTL50 = asm_TriChunkTL50_555;
		drawTL62 = asm_TriChunkTL62_555;
		drawTL75 = asm_TriChunkTL75_555;
		drawTL87 = asm_TriChunkTL87_555;
		drawTL12Mask = asm_TriChunkTL12M_555;
		drawTL25Mask = asm_TriChunkTL25M_555;
		drawTL37Mask = asm_TriChunkTL37M_555;
		drawTL50Mask = asm_TriChunkTL50M_555;
		drawTL62Mask = asm_TriChunkTL62M_555;
		drawTL75Mask = asm_TriChunkTL75M_555;
		drawTL87Mask = asm_TriChunkTL87M_555;
	}







	partFlags = part->flags;
	trans = GraphObj_GetTL(obj);

	if (g_TLModelStoreToPostDrawList &&
	    ((obj->flags & (OBJF_ALPHA | OBJF_SHADOW)) || trans ||
	    (partFlags & (PARTF_TL50 | PARTF_TL25 | PARTF_POSTDRAW)) || g_bHalfTrans)) {
		deferred = D6malloc(sizeof(*deferred));







		deferred->part = part;
		deferred->camera = camera;
		deferred->object = obj;
		deferred->clip = mask;

		if (!g_bHalfTrans) {
			AddToPPDrawList(deferred, PPDRAW_PART, obj->position, 0);
			return;
		}



		AddToPPDrawList(deferred, PPDRAW_HALFTRANS, obj->position, 0);
		g_iHalfTransType = 0;
	}



	if (trans) {
		if (trans == TL_INVISIBLE)
			return;

		if (obj->flags & OBJF_SHADOW) {
			if (g_CardFlag) {
				if (trans == TL_12)
					s_TransFlag = TL_12;
				else if (trans == TL_25)
					s_TransFlag = TL_25;
				else if (trans == TL_37)
					s_TransFlag = TL_37;
				else if (trans == TL_50)
					s_TransFlag = TL_50;
				else if (trans == TL_62)
					s_TransFlag = TL_62;
				else if (trans == TL_75)
					s_TransFlag = TL_75;
				else if (trans == TL_87)
					s_TransFlag = TL_87;
				s_TransFlag |= TL_SHADOW;
				s_no3DLight = 1;
				s_no3DLightVal = 0.0f;
			} else {
				shadowVal = trans;
				drawNormal = drawMasked = drawSM;
			}
		} else if (g_CardFlag) {
			if (trans == TL_12)
				s_TransFlag = TL_12;
			else if (trans == TL_25)
				s_TransFlag = TL_25;
			else if (trans == TL_37)
				s_TransFlag = TL_37;
			else if (trans == TL_50)
				s_TransFlag = TL_50;
			else if (trans == TL_62)
				s_TransFlag = TL_62;
			else if (trans == TL_75)
				s_TransFlag = TL_75;
			else if (trans == TL_87)
				s_TransFlag = TL_87;
		} else {
			if (trans == TL_12) {
				drawNormal = drawTL12;
				drawMasked = drawTL12Mask;
				lowOpacity = 1;
			} else if (trans == TL_25) {
				drawNormal = drawTL25;
				drawMasked = drawTL25Mask;
				lowOpacity = 1;
			} else if (trans == TL_37) {
				drawNormal = drawTL37;
				drawMasked = drawTL37Mask;
				lowOpacity = 1;
			} else if (trans == TL_50) {
				drawNormal = drawTL50;
				drawMasked = drawTL50Mask;
			} else if (trans == TL_62) {
				drawNormal = drawTL62;
				drawMasked = drawTL62Mask;
			} else if (trans == TL_75) {
				drawNormal = drawTL75;
				drawMasked = drawTL75Mask;
			} else if (trans == TL_87) {
				drawNormal = drawTL87;
				drawMasked = drawTL87Mask;
			}
		}
	} else if (obj->flags & OBJF_ALPHA) {
		if (g_CardFlag)
			s_TransFlag = TL_ALPHA;
		else
			drawNormal = drawMasked = drawAlpha;
	} else if (g_CardFlag) {
		if (partFlags & PARTF_TL25)
			s_TransFlag = TL_25;

		if (partFlags & PARTF_TL50)
			s_TransFlag = TL_50;

		if (partFlags & (PARTF_TL50 | PARTF_TL25))
			s_TransFlag = TL_75;
		else if (part->flags & PARTF_MASKED)
			masked = 1;
	} else {
		if (partFlags & PARTF_TL25) {
			drawNormal = drawTL25;
			drawMasked = drawTL25Mask;
		}



		if (partFlags & PARTF_TL50) {
			drawNormal = drawTL50;
			drawMasked = drawTL50Mask;
		}



		if (partFlags & (PARTF_TL50 | PARTF_TL25)) {
			drawNormal = drawTL75;
			drawMasked = drawTL75Mask;
		} else if (part->flags & PARTF_MASKED) {
			drawNormal = drawMasked;
		}
	}







	Mat3_MulMat3Copy(camera->transpose, obj->basis, basis);
	Vec3_SubVec3Copy(obj->position, camera->position, offset);
	Vec3_MulMat3(offset, camera->transpose);
	frame = &part->frames[obj->frame];
	n = 0;

	for (i = 0; i < part->nPaths; i++) {
		run = &frame->paths[i];
		position[0] = run->x;
		position[1] = run->y;
		position[2] = run->z;

		for (j = 0; j < part->nPathPoints[i]; j++) {
			Vec3_MulMat3Copy(position, basis, gTransformed[n]);
			Vec3_AddVec3(gTransformed[n], offset);

			if (j < part->nPathPoints[i] - 1) {
				VectorAdd(position, run->delta[j], position);
				n++;
			}
		}



		n++;
	}



	if (n >= MAX_MODEL_VERTS)
		D6Debug("DEEP6: gTransform OVERFLOW!!! i>=MAX_MODEL_VERTS", 1);







	if (g_CardFlag) {
		range = 8192.0f;
		LightsInRadius(obj->position, 0);
		RGBList_Calculate(obj->position, &red, &green, &blue, &radius, direction);
		obj->model->lightColor[0] = red;
		obj->model->lightColor[1] = green;
		obj->model->lightColor[2] = blue;
		point[0] = point[1] = point[2] = 0;
		Camera_TransformVert(camera, point, cameraOrigin);
		VectorCopy(direction, point);
		Camera_TransformVert(camera, point, lightDirection);
		lightDirection[0] -= cameraOrigin[0];
		lightDirection[1] -= cameraOrigin[1];
		lightDirection[2] -= cameraOrigin[2];
		VectorNormalize(lightDirection);
		VectorScale(lightDirection, radius * range, lightDirection);
		VectorCopy(obj->position, point);
		Camera_TransformVert(camera, point, cameraOrigin);
		VectorAdd(lightDirection, cameraOrigin, lightPosition);
		VectorCopy(lightPosition, obj->model->lightPosition);

		if (!s_no3DLight) {
			for (i = 0; i < part->nPoints; i++) {
				VectorSubtract(lightPosition, gTransformed[i], lightDirection);
				distance = 0;

				for (j = 0; j < 3; j++)
					distance += lightDirection[j] * lightDirection[j];
				distance = sqrt(distance);

				if (distance > range)
					distance = range;
				gProjected[i][3] = 1.0 - distance / range;
			}
		} else {
			obj->model->lightColor[0] = 255;
			obj->model->lightColor[1] = 255;
			obj->model->lightColor[2] = 255;

			for (i = 0; i < part->nPoints; i++)
				gProjected[i][3] = s_no3DLightVal;
		}
	}







	if (mask != CLIPF_ALL) {
		for (i = 0; i < part->nPoints; i++) {
			insideFrustum(gTransformed[i], camera->planes, &gInside[i], mask);

			if (gInside[i] != CLIPF_ALL)
				continue;

			if (g_CardFlag) {
				Camera_ProjectVertD3D(camera, gTransformed[i], gProjected[i]);

				if (s_ms && gCurGraphObj) {
					for (j = 0; j < 3; j++) {
						if (s_ms->low[j] > gProjected[i][j])
							s_ms->low[j] = gProjected[i][j];

						if (s_ms->high[j] < gProjected[i][j])
							s_ms->high[j] = gProjected[i][j];
					}
				}



				if (gProjected[i][0] < 0)
					gProjected[i][0] = 0;

				if (gProjected[i][0] > g_CardClip[0])
					gProjected[i][0] = g_CardClip[0];

				if (gProjected[i][1] < 0)
					gProjected[i][1] = 0;

				if (gProjected[i][1] > g_CardClip[1])
					gProjected[i][1] = g_CardClip[1];
			} else {
				Camera_ProjectVert3(camera, gTransformed[i], gProjected[i]);
				gProjected[i][2] *= 2097152.0;

				if (gProjected[i][0] < camera->canvas->clip.left)
					gProjected[i][0] = camera->canvas->clip.left;

				if (gProjected[i][0] > camera->canvas->clip.right - 1)
					gProjected[i][0] = camera->canvas->clip.right;

				if (gProjected[i][1] < camera->canvas->clip.top)
					gProjected[i][1] = camera->canvas->clip.top;

				if (gProjected[i][1] > camera->canvas->clip.bottom - 1)
					gProjected[i][1] = camera->canvas->clip.bottom;
			}
		}



		for (i = 0; i < part->nPolys[level]; i++) {
			poly = &part->polys[level][i];
			assert(poly->nVertices <= 32);
			flags = part->polyFlags[level][i];



			if (!obj->visibility[flags & POLYF_GROUP])
				continue;



			if (masked)
				flags |= POLYF_MASKED;



			if (g_bHalfTrans && ((g_iHalfTransType == 0 && (flags & POLYF_TL50)) ||
			    (g_iHalfTransType == 1 && !(flags & POLYF_TL50))))
				continue;



			if (poly->texture >= part->nTextures || !part->textures)
				continue;
			bmp = part->textures[poly->texture];



			if (!bmp || !bmp->surface)
				continue;



			if (g_CardFlag) {
				if (!part->cardTextures)
					continue;



				if (!part->cardTextures[poly->texture])
					continue;
				texture = part->cardTextures[poly->texture];
			}






			if (poly->nVertices == 1) {
				if ((part->flags & PARTF_TREE) && i == part->tallestSprite)
					continue;
				bias = (part->flags & PARTF_FLOAT) && i == part->tallestSprite ? 1024.0 : 0.0;



				if (part->flags & PARTF_YLOCKSPRITE)
					Part_DrawSpriteLocY(part, camera, poly, obj->frame, obj->position,
					    obj->basis[0], bias, obj->ambient, model);
				else
					Part_DrawSprite(part, camera, poly, obj->frame, obj->position,
					    obj->basis[0], bias, obj->ambient, model);
				continue;
			}






			if (!g_CardFlag)
				if (!flags)
					chunkPtr = drawNormal;
				else if ((flags & POLYF_TL50) && (flags & POLYF_MASKED)) {
					if (lowOpacity)
						chunkPtr = drawMasked;
					else
						chunkPtr = drawTL50Mask;
				} else if (flags & POLYF_TL50) {
					if (lowOpacity)
						chunkPtr = drawNormal;
					else
						chunkPtr = drawTL50;
				} else if (flags & POLYF_MASKED)
					chunkPtr = drawMasked;
				else
					chunkPtr = drawNormal;
			corners = &part->corners[level][poly->firstCorner];
			any = 0;
			all = CLIPF_ALL;



			for (j = 0; j < poly->nVertices; corners++, j++) {
				any |= gInside[corners->point];
				all &= gInside[corners->point];
			}






			if (any != CLIPF_ALL)
				continue;



			if (all != CLIPF_ALL) {
				corners = &part->corners[level][poly->firstCorner];



				if (obj->flags & OBJF_FULLBRIGHT) {
					shade = MAX_SHADE;
				} else if (obj->ambient >= 0) {
					if (obj->flags & OBJF_POINTLIT)
						shade = terrain_lightfade(obj->ambient + g_tlightadj + obj->brightness,
						    gTransformed[corners->point][2]);
					else
						shade = terrain_lightfade(obj->ambient + g_tlightadj, gTransformed[corners->point][2]);



					if (shade < 0)
						shade = 0;



					if (shade > MAX_SHADE)
						shade = MAX_SHADE;
				}






				for (j = 0; j < poly->nVertices; corners++, j++) {
					VectorCopy(gTransformed[corners->point], verts[j].v);
					verts[j].v[3] = corners->u;
					verts[j].v[4] = corners->v;
				}






				clipDrawPoly(verts, poly->nVertices, bmp, camera, flags, (unsigned char)shade, all, texture, model);
			} else {
				corners = &part->corners[level][poly->firstCorner];



				if (obj->flags & OBJF_FULLBRIGHT) {
					shade = MAX_SHADE;
				} else if (obj->ambient >= 0) {
					if (obj->flags & OBJF_POINTLIT)
						shade = terrain_lightfade(obj->ambient + g_tlightadj + obj->brightness,
						    gTransformed[corners->point][2]);
					else
						shade = terrain_lightfade(obj->ambient + g_tlightadj, gTransformed[corners->point][2]);



					if (shade < 0)
						shade = 0;



					if (shade > MAX_SHADE)
						shade = MAX_SHADE;
				}






				if (!g_CardFlag) {
					coords[0][0] = (int)corners->projected[0];
					coords[0][1] = (int)corners->projected[1];
					coords[0][2] = (int)corners->projected[2];
					rasterUV[0].u = corners->u;
					rasterUV[0].v = corners->v;



					for (j = 0; j < poly->nVertices - 2; j++) {
						corners = &part->corners[level][poly->firstCorner] + j + 1;
						coords[1][0] = (int)corners->projected[0];
						coords[1][1] = (int)corners->projected[1];
						coords[1][2] = (int)corners->projected[2];
						rasterUV[1].u = corners->u;
						rasterUV[1].v = corners->v;
						corners++;
						coords[2][0] = (int)corners->projected[0];
						coords[2][1] = (int)corners->projected[1];
						coords[2][2] = (int)corners->projected[2];
						rasterUV[2].u = corners->u;
						rasterUV[2].v = corners->v;
						drawTri(coords, rasterUV, bmp, camera->canvas, camera->depth, shade, flags & POLYF_DOUBLESIDED);
					}
				} else {
					cardTri[0][0] = corners->projected[0];
					cardTri[0][1] = corners->projected[1];
					cardTri[0][2] = corners->projected[2];
					cardTri[0][3] = corners->projected[3];
					cardUV[0][0] = corners->u * texture->uScale / texture->width;
					cardUV[0][1] = corners->v * texture->vScale / texture->height;



					for (j = 0; j < poly->nVertices - 2; j++) {
						corners = &part->corners[level][poly->firstCorner] + j + 1;
						cardTri[1][0] = corners->projected[0];
						cardTri[1][1] = corners->projected[1];
						cardTri[1][2] = corners->projected[2];
						cardTri[1][3] = corners->projected[3];
						cardUV[1][0] = corners->u * texture->uScale / texture->width;
						cardUV[1][1] = corners->v * texture->vScale / texture->height;
						corners++;
						cardTri[2][0] = corners->projected[0];
						cardTri[2][1] = corners->projected[1];
						cardTri[2][2] = corners->projected[2];
						cardTri[2][3] = corners->projected[3];
						cardUV[2][0] = corners->u * texture->uScale / texture->width;
						cardUV[2][1] = corners->v * texture->vScale / texture->height;
						Card_DrawModelTri(cardTri, cardUV, texture, shade * 8, flags, s_TransFlag,
						    model->lightColor[0], model->lightColor[1], model->lightColor[2]);
					}
				}
			}
		}
	} else {
		for (i = 0; i < part->nPoints; i++) {
			if (g_CardFlag) {
				Camera_ProjectVertD3D(camera, gTransformed[i], gProjected[i]);



				if (s_ms && gCurGraphObj) {
					for (j = 0; j < 3; j++) {
						if (s_ms->low[j] > gProjected[i][j])
							s_ms->low[j] = gProjected[i][j];



						if (s_ms->high[j] < gProjected[i][j])
							s_ms->high[j] = gProjected[i][j];
					}
				}






				if (gProjected[i][0] < 0)
					gProjected[i][0] = 0;



				if (gProjected[i][0] > g_CardClip[0])
					gProjected[i][0] = g_CardClip[0];



				if (gProjected[i][1] < 0)
					gProjected[i][1] = 0;



				if (gProjected[i][1] > g_CardClip[1])
					gProjected[i][1] = g_CardClip[1];
			} else {
				Camera_ProjectVert3(camera, gTransformed[i], gProjected[i]);
				gProjected[i][2] *= 2097152.0;



				if (gProjected[i][0] < camera->canvas->clip.left)
					gProjected[i][0] = camera->canvas->clip.left;



				if (gProjected[i][0] > camera->canvas->clip.right - 1)
					gProjected[i][0] = camera->canvas->clip.right;



				if (gProjected[i][1] < camera->canvas->clip.top)
					gProjected[i][1] = camera->canvas->clip.top;



				if (gProjected[i][1] > camera->canvas->clip.bottom - 1)
					gProjected[i][1] = camera->canvas->clip.bottom;
			}
		}






		for (i = 0; i < part->nPolys[level]; i++) {
			poly = &part->polys[level][i];
			flags = part->polyFlags[level][i];



			if (!obj->visibility[flags & POLYF_GROUP])
				continue;



			if (masked)
				flags |= POLYF_MASKED;



			if (g_bHalfTrans && ((g_iHalfTransType == 0 && (flags & POLYF_TL50)) ||
			    (g_iHalfTransType == 1 && !(flags & POLYF_TL50))))
				continue;



			if (poly->texture >= part->nTextures || !part->textures)
				continue;
			bmp = part->textures[poly->texture];


			if (g_CardFlag) {
				if (!part->cardTextures)
					continue;


				if (!part->cardTextures[poly->texture])
					continue;
				texture = part->cardTextures[poly->texture];
			}






			if (poly->nVertices == 1) {
				if ((part->flags & PARTF_TREE) && i == part->tallestSprite)
					continue;
				bias = (part->flags & PARTF_FLOAT) && i == part->tallestSprite ? 1024.0 : 0.0;


				if (part->flags & PARTF_YLOCKSPRITE)
					Part_DrawSpriteLocY(part, camera, poly, obj->frame, obj->position,
					    obj->basis[0], bias, obj->ambient, model);
				else
					Part_DrawSprite(part, camera, poly, obj->frame, obj->position,
					    obj->basis[0], bias, obj->ambient, model);
				continue;
			}






			if (!g_CardFlag)
				if (!flags)
					chunkPtr = drawNormal;
				else if ((flags & POLYF_TL50) && (flags & POLYF_MASKED)) {
					if (lowOpacity)
						chunkPtr = drawMasked;
					else
						chunkPtr = drawTL50Mask;
				} else if (flags & POLYF_TL50) {
					if (lowOpacity)
						chunkPtr = drawNormal;
					else
						chunkPtr = drawTL50;
				} else if (flags & POLYF_MASKED)
					chunkPtr = drawMasked;
				else
					chunkPtr = drawNormal;


			if (!bmp || !bmp->surface)
				continue;
			assert(poly->nVertices <= 32);
			corners = &part->corners[level][poly->firstCorner];



			if (obj->flags & OBJF_FULLBRIGHT) {
				shade = MAX_SHADE;
			} else if (obj->ambient >= 0) {
				if (obj->flags & OBJF_POINTLIT)
					shade = terrain_lightfade(obj->ambient + g_tlightadj + obj->brightness,
					    gTransformed[corners->point][2]);
				else
					shade = terrain_lightfade(obj->ambient + g_tlightadj, gTransformed[corners->point][2]);



				if (shade < 0)
					shade = 0;



				if (shade > MAX_SHADE)
					shade = MAX_SHADE;
			}






			if (!g_CardFlag) {
				coords[0][0] = (int)corners->projected[0];
				coords[0][1] = (int)corners->projected[1];
				coords[0][2] = (int)corners->projected[2];
				rasterUV[0].u = corners->u;
				rasterUV[0].v = corners->v;


				for (j = 0; j < poly->nVertices - 2; j++) {
					corners = &part->corners[level][poly->firstCorner] + j + 1;
					coords[1][0] = (int)corners->projected[0];
					coords[1][1] = (int)corners->projected[1];
					coords[1][2] = (int)corners->projected[2];
					rasterUV[1].u = corners->u;
					rasterUV[1].v = corners->v;
					corners++;
					coords[2][0] = (int)corners->projected[0];
					coords[2][1] = (int)corners->projected[1];
					coords[2][2] = (int)corners->projected[2];
					rasterUV[2].u = corners->u;
					rasterUV[2].v = corners->v;
					drawTri(coords, rasterUV, bmp, camera->canvas, camera->depth, shade, flags & POLYF_DOUBLESIDED);
				}
			} else {
				cardTri[0][0] = corners->projected[0];
				cardTri[0][1] = corners->projected[1];
				cardTri[0][2] = corners->projected[2];
				cardTri[0][3] = corners->projected[3];
				cardUV[0][0] = corners->u * texture->uScale / texture->width;
				cardUV[0][1] = corners->v * texture->vScale / texture->height;


				for (j = 0; j < poly->nVertices - 2; j++) {
					corners = &part->corners[level][poly->firstCorner] + j + 1;
					cardTri[1][0] = corners->projected[0];
					cardTri[1][1] = corners->projected[1];
					cardTri[1][2] = corners->projected[2];
					cardTri[1][3] = corners->projected[3];
					cardUV[1][0] = corners->u * texture->uScale / texture->width;
					cardUV[1][1] = corners->v * texture->vScale / texture->height;
					corners++;
					cardTri[2][0] = corners->projected[0];
					cardTri[2][1] = corners->projected[1];
					cardTri[2][2] = corners->projected[2];
					cardTri[2][3] = corners->projected[3];
					cardUV[2][0] = corners->u * texture->uScale / texture->width;
					cardUV[2][1] = corners->v * texture->vScale / texture->height;
					Card_DrawModelTri(cardTri, cardUV, texture, shade * 8, flags, s_TransFlag,
					    model->lightColor[0], model->lightColor[1], model->lightColor[2]);
				}
			}
		}
	}






	if (g_CardFlag) {
		s_TransFlag = 0;
		s_no3DLight = 0;
	}
}
































void Part_DrawPerspec(Part *part, Camera *camera, GraphObj *obj, unsigned char mask)
{
	CardTexture *texture;
	vec3_t position;
	signed char shade;
	PartPoly *poly;
	Bitmap *bmp;
	mat3_t basis;
	int n, i;
	RasterPoint coords[3];
	int j;
	RasterUV rasterUV[3];
	unsigned char flags;
	PolyVert verts[MAX_POLY_VERTS];
	unsigned char all;
	PartCorner *corners;
	int m;
	PartFrame *frame;
	vec3_t tri[3];
	vec2_t cardUV[3];
	PartPath *run;
	float bias;
	int level;
	vec3_t offset;
	unsigned char any;
	Model *model;
	vec4_t cardTri[3];
	int lowOpacity, k;












	lowOpacity = 0;
	model = obj->model;


	if (g_CardFlag) {
		Card_NewModelDraw(1);
		s_TransFlag = 0;
		s_no3DLight = 0;
	}






	if (part->version == MODEL_VERSION && g_modelmip_on) {
		if (part->nSprites) {
			level = 0;
		} else {
			Camera_TransformVert(camera, obj->position, position);
			level = GetModelMipLevel(position[2]);
		}
	} else {
		level = 0;
	}






	if (part->flags & PARTF_HIDDEN)
		return;


	if (g_CardFlag) {
		if (obj->flags & OBJF_FULLBRIGHT) {
			s_no3DLight = 1;
			s_no3DLightVal = 1.0f;
		} else if (obj->ambient < 0) {
			s_no3DLight = 1;
			s_no3DLightVal = -obj->ambient * 8;


			if (s_no3DLightVal < 0)
				s_no3DLightVal = 0.0f;


			if (s_no3DLightVal > 255.0f)
				s_no3DLightVal = 255.0f;
			s_no3DLightVal /= 255.0f;
		}
	}






	if (obj->ambient < 0)
		shade = -obj->ambient;


	if (obj->frame >= part->nFrames)
		return;












	drawNormal = asm_TriChunk;
	drawMasked = asm_TriChunkMasked;


	if (!gTLSwitch) {
		drawSM = asm_TriChunkSM;
		drawAlpha = asm_TriChunkAlpha;
		drawTL12 = asm_TriChunkTL12;
		drawTL25 = asm_TriChunkTL25;
		drawTL37 = asm_TriChunkTL37;
		drawTL50 = asm_TriChunkTL50;
		drawTL62 = asm_TriChunkTL62;
		drawTL75 = asm_TriChunkTL75;
		drawTL87 = asm_TriChunkTL87;
		drawTL12Mask = asm_TriChunkTL12M;
		drawTL25Mask = asm_TriChunkTL25M;
		drawTL37Mask = asm_TriChunkTL37M;
		drawTL50Mask = asm_TriChunkTL50M;
		drawTL62Mask = asm_TriChunkTL62M;
		drawTL75Mask = asm_TriChunkTL75M;
		drawTL87Mask = asm_TriChunkTL87M;
	} else {
		drawSM = asm_TriChunkSM_555;
		drawAlpha = asm_TriChunkAlpha_555;
		drawTL12 = asm_TriChunkTL12_555;
		drawTL25 = asm_TriChunkTL25_555;
		drawTL37 = asm_TriChunkTL37_555;
		drawTL50 = asm_TriChunkTL50_555;
		drawTL62 = asm_TriChunkTL62_555;
		drawTL75 = asm_TriChunkTL75_555;
		drawTL87 = asm_TriChunkTL87_555;
		drawTL12Mask = asm_TriChunkTL12M_555;
		drawTL25Mask = asm_TriChunkTL25M_555;
		drawTL37Mask = asm_TriChunkTL37M_555;
		drawTL50Mask = asm_TriChunkTL50M_555;
		drawTL62Mask = asm_TriChunkTL62M_555;
		drawTL75Mask = asm_TriChunkTL75M_555;
		drawTL87Mask = asm_TriChunkTL87M_555;
	}












	Mat3_MulMat3Copy(camera->transpose, obj->basis, basis);
	Vec3_SubVec3Copy(obj->position, camera->position, offset);
	Vec3_MulMat3(offset, camera->transpose);
	frame = &part->frames[obj->frame];
	n = 0;


	for (i = 0; i < part->nPaths; i++) {
		run = &frame->paths[i];
		position[0] = run->x;
		position[1] = run->y;
		position[2] = run->z;


		for (j = 0; j < part->nPathPoints[i]; j++) {
			Vec3_MulMat3Copy(position, basis, gTransformed[n]);
			Vec3_AddVec3(gTransformed[n], offset);


			if (j < part->nPathPoints[i] - 1) {
				VectorAdd(position, run->delta[j], position);
				n++;
			}
		}






		n++;
	}






	if (n >= MAX_MODEL_VERTS)
		D6Debug("DEEP6: gTransform OVERFLOW!!! i>=MAX_MODEL_VERTS", 1);












	if (g_CardFlag) {
		vec3_t cameraOrigin, point, direction, lightDirection, lightPosition;
		float red, green, blue, radius, range, distance;












		range = 8192.0f;
		LightsInRadius(obj->position, 0);
		RGBList_Calculate(obj->position, &red, &green, &blue, &radius, direction);
		obj->model->lightColor[0] = red;
		obj->model->lightColor[1] = green;
		obj->model->lightColor[2] = blue;
		point[0] = point[1] = point[2] = 0;
		Camera_TransformVert(camera, point, cameraOrigin);
		VectorCopy(direction, point);
		Camera_TransformVert(camera, point, lightDirection);
		lightDirection[0] -= cameraOrigin[0];
		lightDirection[1] -= cameraOrigin[1];
		lightDirection[2] -= cameraOrigin[2];
		VectorNormalize(lightDirection);
		VectorScale(lightDirection, radius * range, lightDirection);
		VectorCopy(obj->position, point);
		Camera_TransformVert(camera, point, cameraOrigin);
		VectorAdd(lightDirection, cameraOrigin, lightPosition);
		VectorCopy(lightPosition, obj->model->lightPosition);


		if (!s_no3DLight) {
			for (i = 0; i < part->nPoints; i++) {
				VectorSubtract(lightPosition, gTransformed[i], lightDirection);
				distance = 0;


				for (m = 0; m < 3; m++)
					distance += lightDirection[m] * lightDirection[m];
				distance = sqrt(distance);


				if (distance > range)
					distance = range;
				gProjected[i][3] = 1.0f - distance / range;
			}
		} else {
			obj->model->lightColor[0] = 255;
			obj->model->lightColor[1] = 255;
			obj->model->lightColor[2] = 255;


			for (i = 0; i < part->nPoints; i++)
				gProjected[i][3] = s_no3DLightVal;
		}
	}












	if (mask != CLIPF_ALL) {
		for (i = 0; i < part->nPoints; i++) {
			insideFrustum(gTransformed[i], camera->planes, &gInside[i], mask);


			if (gInside[i] != CLIPF_ALL)
				continue;


			if (g_CardFlag) {
				Camera_ProjectVertD3D(camera, gTransformed[i], gProjected[i]);


				if (s_ms && gCurGraphObj) {
					for (j = 0; j < 3; j++) {
						if (s_ms->low[j] > gProjected[i][j])
							s_ms->low[j] = gProjected[i][j];


						if (s_ms->high[j] < gProjected[i][j])
							s_ms->high[j] = gProjected[i][j];
					}
				}






				if (gProjected[i][0] < 0)
					gProjected[i][0] = 0;


				if (gProjected[i][0] > g_CardClip[0])
					gProjected[i][0] = g_CardClip[0];


				if (gProjected[i][1] < 0)
					gProjected[i][1] = 0;


				if (gProjected[i][1] > g_CardClip[1])
					gProjected[i][1] = g_CardClip[1];
			} else {
				Camera_ProjectVert3(camera, gTransformed[i], gProjected[i]);


				if (gProjected[i][0] < camera->canvas->clip.left)
					gProjected[i][0] = camera->canvas->clip.left;


				if (gProjected[i][0] > camera->canvas->clip.right - 1)
					gProjected[i][0] = camera->canvas->clip.right;


				if (gProjected[i][1] < camera->canvas->clip.top)
					gProjected[i][1] = camera->canvas->clip.top;


				if (gProjected[i][1] > camera->canvas->clip.bottom - 1)
					gProjected[i][1] = camera->canvas->clip.bottom;
			}
		}






		for (i = 0; i < part->nPolys[level]; i++) {
			poly = &part->polys[level][i];
			assert(poly->nVertices <= 32);
			flags = part->polyFlags[level][i];



			if (!obj->visibility[flags & POLYF_GROUP])
				continue;
			m = 0;



			if (flags)
				m = 4;



			if (poly->texture >= part->nTextures || !part->textures)
				continue;
			bmp = part->textures[poly->texture];



			if (!bmp || !bmp->surface)
				continue;



			if (g_CardFlag) {
				if (!part->cardTextures)
					continue;



				if (!part->cardTextures[poly->texture])
					continue;
				texture = part->cardTextures[poly->texture];
			}






			if (poly->nVertices == 1) {
				if ((part->flags & PARTF_TREE) && i == part->tallestSprite)
					continue;
				bias = (part->flags & PARTF_FLOAT) && i == part->tallestSprite ? 1024.0 : 0.0;



				if (part->flags & PARTF_YLOCKSPRITE)
					Part_DrawSpriteLocY(part, camera, poly, obj->frame, obj->position,
					    obj->basis[0], bias, obj->ambient, model);
				else
					Part_DrawSprite(part, camera, poly, obj->frame, obj->position,
					    obj->basis[0], bias, obj->ambient, model);
				continue;
			}






			any = 0;
			all = CLIPF_ALL;
			corners = &part->corners[level][poly->firstCorner];



			for (j = 0; j < poly->nVertices; corners++, j++) {
				any |= gInside[corners->point];
				all &= gInside[corners->point];
			}






			if (any != CLIPF_ALL)
				continue;



			if (all != CLIPF_ALL) {
				corners = &part->corners[level][poly->firstCorner];



				if (obj->flags & OBJF_FULLBRIGHT) {
					shade = MAX_SHADE;
				} else if (obj->ambient >= 0) {
					if (obj->flags & OBJF_POINTLIT)
						shade = terrain_lightfade(obj->ambient + g_tlightadj + obj->brightness,
						    gTransformed[corners->point][2]);
					else
						shade = terrain_lightfade(obj->ambient + g_tlightadj, gTransformed[corners->point][2]);



					if (shade < 0)
						shade = 0;



					if (shade > MAX_SHADE)
						shade = MAX_SHADE;
				}






				for (j = 0; j < poly->nVertices; corners++, j++) {
					VectorCopy(gTransformed[corners->point], verts[j].v);
					verts[j].v[3] = corners->u;
					verts[j].v[4] = corners->v;
				}






				clipDrawPolyPerspec(verts, poly->nVertices, bmp, camera, flags, shade, all, m, texture, model);
			} else {
				corners = &part->corners[level][poly->firstCorner];



				if (obj->flags & OBJF_FULLBRIGHT) {
					shade = MAX_SHADE;
				} else if (obj->ambient >= 0) {
					if (obj->flags & OBJF_POINTLIT)
						shade = terrain_lightfade(obj->ambient + g_tlightadj + obj->brightness,
						    gTransformed[corners->point][2]);
					else
						shade = terrain_lightfade(obj->ambient + g_tlightadj, gTransformed[corners->point][2]);



					if (shade < 0)
						shade = 0;



					if (shade > MAX_SHADE)
						shade = MAX_SHADE;
				}






				if (!g_CardFlag) {
					tri[0][0] = corners->projected[0];
					tri[0][1] = corners->projected[1];
					tri[0][2] = corners->projected[2];
					rasterUV[0].u = corners->u;
					rasterUV[0].v = corners->v;



					for (j = 0; j < poly->nVertices - 2; j++) {
						corners = &part->corners[level][poly->firstCorner] + j + 1;
						tri[1][0] = corners->projected[0];
						tri[1][1] = corners->projected[1];
						tri[1][2] = corners->projected[2];
						rasterUV[1].u = corners->u;
						rasterUV[1].v = corners->v;
						corners++;
						tri[2][0] = corners->projected[0];
						tri[2][1] = corners->projected[1];
						tri[2][2] = corners->projected[2];
						rasterUV[2].u = corners->u;
						rasterUV[2].v = corners->v;



						if (flags & POLYF_DOUBLESIDED) {
							if (!flags)
								chunkPtr = drawNormal;
							else if ((flags & POLYF_TL50) && (flags & POLYF_MASKED)) {
								if (lowOpacity)
									chunkPtr = drawMasked;
								else
									chunkPtr = drawTL50Mask;
							} else if (flags & POLYF_TL50) {
								if (lowOpacity)
									chunkPtr = drawNormal;
								else
									chunkPtr = drawTL50;
							} else if (flags & POLYF_MASKED)
								chunkPtr = drawMasked;
							else
								chunkPtr = drawNormal;



							for (k = 0; k < 3; k++) {
								coords[k][0] = (int)tri[k][0];
								coords[k][1] = (int)tri[k][1];
								coords[k][2] = (int)(tri[k][2] * 32.0 * 65536.0);
							}






							drawTri(coords, rasterUV, bmp, camera->canvas, camera->depth, shade,
							    flags & POLYF_DOUBLESIDED);
						} else {
							drawTriPerspec(tri, rasterUV, bmp, camera->canvas, camera->depth, shade,
							    flags & POLYF_DOUBLESIDED, m);
						}
					}
				} else {
					cardTri[0][0] = corners->projected[0];
					cardTri[0][1] = corners->projected[1];
					cardTri[0][2] = corners->projected[2];
					cardTri[0][3] = corners->projected[3];
					cardUV[0][0] = corners->u * texture->uScale / texture->width;
					cardUV[0][1] = corners->v * texture->vScale / texture->height;



					for (j = 0; j < poly->nVertices - 2; j++) {
						corners = &part->corners[level][poly->firstCorner] + j + 1;
						cardTri[1][0] = corners->projected[0];
						cardTri[1][1] = corners->projected[1];
						cardTri[1][2] = corners->projected[2];
						cardTri[1][3] = corners->projected[3];
						cardUV[1][0] = corners->u * texture->uScale / texture->width;
						cardUV[1][1] = corners->v * texture->vScale / texture->height;
						corners++;
						cardTri[2][0] = corners->projected[0];
						cardTri[2][1] = corners->projected[1];
						cardTri[2][2] = corners->projected[2];
						cardTri[2][3] = corners->projected[3];
						cardUV[2][0] = corners->u * texture->uScale / texture->width;
						cardUV[2][1] = corners->v * texture->vScale / texture->height;
						Card_DrawModelTri(cardTri, cardUV, texture, shade * 8, flags, s_TransFlag,
						    model->lightColor[0], model->lightColor[1], model->lightColor[2]);
					}
				}
			}
		}
	} else {
		for (i = 0; i < part->nPoints; i++) {
			if (g_CardFlag) {
				Camera_ProjectVertD3D(camera, gTransformed[i], gProjected[i]);



				if (s_ms && gCurGraphObj) {
					for (j = 0; j < 3; j++) {
						if (s_ms->low[j] > gProjected[i][j])
							s_ms->low[j] = gProjected[i][j];



						if (s_ms->high[j] < gProjected[i][j])
							s_ms->high[j] = gProjected[i][j];
					}
				}
			} else {
				Camera_ProjectVert3(camera, gTransformed[i], gProjected[i]);
			}
		}






		for (i = 0; i < part->nPolys[level]; i++) {
			poly = &part->polys[level][i];
			flags = part->polyFlags[level][i];



			if (!obj->visibility[flags & POLYF_GROUP])
				continue;
			m = 0;



			if (flags)
				m = 4;



			if (poly->texture >= part->nTextures || !part->textures)
				continue;
			bmp = part->textures[poly->texture];



			if (g_CardFlag) {
				if (!part->cardTextures)
					continue;


				if (!part->cardTextures[poly->texture])
					continue;
				texture = part->cardTextures[poly->texture];
			}






			if (poly->nVertices == 1) {
				if ((part->flags & PARTF_TREE) && i == part->tallestSprite)
					continue;
				bias = (part->flags & PARTF_FLOAT) && i == part->tallestSprite ? 1024.0 : 0.0;


				if (part->flags & PARTF_YLOCKSPRITE)
					Part_DrawSpriteLocY(part, camera, poly, obj->frame, obj->position,
					    obj->basis[0], bias, obj->ambient, model);
				else
					Part_DrawSprite(part, camera, poly, obj->frame, obj->position,
					    obj->basis[0], bias, obj->ambient, model);
				continue;
			}






			if (!bmp || !bmp->surface)
				continue;
			assert(poly->nVertices <= 32);
			corners = &part->corners[level][poly->firstCorner];
			if (obj->flags & OBJF_FULLBRIGHT) {
				shade = MAX_SHADE;
			} else if (obj->ambient >= 0) {
				if (obj->flags & OBJF_POINTLIT)
					shade = terrain_lightfade(obj->ambient + g_tlightadj + obj->brightness,
					    gTransformed[corners->point][2]);
				else
					shade = terrain_lightfade(obj->ambient + g_tlightadj, gTransformed[corners->point][2]);
				if (shade < 0)
					shade = 0;
				if (shade > MAX_SHADE)
					shade = MAX_SHADE;
			}
			if (!g_CardFlag) {
				tri[0][0] = corners->projected[0];
				tri[0][1] = corners->projected[1];
				tri[0][2] = corners->projected[2];
				rasterUV[0].u = corners->u;
				rasterUV[0].v = corners->v;
				for (j = 0; j < poly->nVertices - 2; j++) {
					corners = &part->corners[level][poly->firstCorner] + j + 1;
					tri[1][0] = corners->projected[0];
					tri[1][1] = corners->projected[1];
					tri[1][2] = corners->projected[2];
					rasterUV[1].u = corners->u;
					rasterUV[1].v = corners->v;
					corners++;
					tri[2][0] = corners->projected[0];
					tri[2][1] = corners->projected[1];
					tri[2][2] = corners->projected[2];
					rasterUV[2].u = corners->u;
					rasterUV[2].v = corners->v;
					if (flags & POLYF_DOUBLESIDED) {
						if (!flags)
							chunkPtr = drawNormal;
						else if ((flags & POLYF_TL50) && (flags & POLYF_MASKED)) {
							if (lowOpacity)
								chunkPtr = drawMasked;
							else
								chunkPtr = drawTL50Mask;
						} else if (flags & POLYF_TL50) {
							if (lowOpacity)
								chunkPtr = drawNormal;
							else
								chunkPtr = drawTL50;
						} else if (flags & POLYF_MASKED)
							chunkPtr = drawMasked;
						else
							chunkPtr = drawNormal;
						for (k = 0; k < 3; k++) {
							coords[k][0] = (int)tri[k][0];
							coords[k][1] = (int)tri[k][1];
							coords[k][2] = (int)(tri[k][2] * 32.0 * 65536.0);
						}
						drawTri(coords, rasterUV, bmp, camera->canvas, camera->depth, shade, flags & POLYF_DOUBLESIDED);
					} else {
						drawTriPerspec(tri, rasterUV, bmp, camera->canvas, camera->depth, shade,
						    flags & POLYF_DOUBLESIDED, m);
					}
				}
			} else {
				cardTri[0][0] = corners->projected[0];
				cardTri[0][1] = corners->projected[1];
				cardTri[0][2] = corners->projected[2];
				cardTri[0][3] = corners->projected[3];
				cardUV[0][0] = corners->u * texture->uScale / texture->width;
				cardUV[0][1] = corners->v * texture->vScale / texture->height;
				for (j = 0; j < poly->nVertices - 2; j++) {
					corners = &part->corners[level][poly->firstCorner] + j + 1;
					cardTri[1][0] = corners->projected[0];
					cardTri[1][1] = corners->projected[1];
					cardTri[1][2] = corners->projected[2];
					cardTri[1][3] = corners->projected[3];
					cardUV[1][0] = corners->u * texture->uScale / texture->width;
					cardUV[1][1] = corners->v * texture->vScale / texture->height;
					corners++;
					cardTri[2][0] = corners->projected[0];
					cardTri[2][1] = corners->projected[1];
					cardTri[2][2] = corners->projected[2];
					cardTri[2][3] = corners->projected[3];
					cardUV[2][0] = corners->u * texture->uScale / texture->width;
					cardUV[2][1] = corners->v * texture->vScale / texture->height;
					Card_DrawModelTri(cardTri, cardUV, texture, shade * 8, flags, s_TransFlag,
					    model->lightColor[0], model->lightColor[1], model->lightColor[2]);
				}
			}
		}
	}
	if (g_CardFlag) {
		s_TransFlag = 0;
		s_no3DLight = 0;
	}
}

static void Attachment_DrawModified(Attachment *pose, Camera *camera, GraphObj *parent, int slot)
{
	GraphObj *child;
	vec3_t position;
	mat3_t rotation;
	int oldSlot;
	int frame = parent->frame;

	child = parent->attachments[slot];
	if (!child || frame >= pose->nFrames)
		return;
	child->helmData = parent->helmData;
	oldSlot = parent->helmData->hair;
	parent->helmData->hair = -1;
	Mat3_Identity(rotation);
	Mat3_RotateX(rotation, (int)parent->helmData->rotation[0]);
	Mat3_RotateY(rotation, (int)parent->helmData->rotation[1]);
	Mat3_RotateZ(rotation, (int)parent->helmData->rotation[2]);
	Vec3_MulScalar(rotation[0], parent->helmData->scale[0]);
	Vec3_MulScalar(rotation[1], parent->helmData->scale[1]);
	Vec3_MulScalar(rotation[2], parent->helmData->scale[2]);
	Vec3_MulMat3Copy(parent->helmData->translation, pose->rotations[parent->model->tranRotIdx[frame]], position);
	Vec3_AddVec3(position, pose->translations[parent->model->tranRotIdx[frame]]);
	Vec3_MulMat3(position, parent->basis);
	Vec3_AddVec3Copy(parent->position, position, child->position);
	Mat3_MulMat3Copy(parent->basis, pose->rotations[parent->model->tranRotIdx[frame]], child->basis);
	Mat3_MulMat3(child->basis, rotation);
	Model_Draw(child->model, camera, child);
	child->helmData->hair = oldSlot;
	child->helmData = NULL;
}

void Attachment_Draw(Attachment *pose, Camera *camera, GraphObj *parent, int slot)
{
	int frame = parent->frame;
	GraphObj *child;
	vec3_t position;

	if (parent->helmData && parent->helmData->hair == slot) {
		Attachment_DrawModified(pose, camera, parent, slot);
		return;
	}
	child = parent->attachments[slot];
	if (!child || frame >= pose->nFrames)
		return;

	Vec3_MulMat3Copy(pose->translations[parent->model->tranRotIdx[frame]], parent->basis, position);
	Vec3_AddVec3Copy(parent->position, position, child->position);
	Mat3_MulMat3Copy(parent->basis, pose->rotations[parent->model->tranRotIdx[frame]], child->basis);
	if (child->objID & OBJID_SHIPWHEEL)
		Mat3_RotateZ(child->basis, (int)child->rotation[2]);
	Model_Draw(child->model, camera, child);
}

int Model_CheckBoundSphere(Model *model, Camera *camera, GraphObj *obj, unsigned char *mask)
{
	mat3_t transpose, matrix;
	vec3_t position, center;
	float distance, radius, largest;
	int i, result = 1;

	if (obj->helmData && obj->helmData->hair == -1) {
		if (obj->helmData->scale[0] > obj->helmData->scale[1]) {
			if (obj->helmData->scale[0] > obj->helmData->scale[2])
				largest = obj->helmData->scale[0];
			else
				largest = obj->helmData->scale[2];
		} else {
			if (obj->helmData->scale[1] > obj->helmData->scale[2])
				largest = obj->helmData->scale[1];
			else
				largest = obj->helmData->scale[2];
		}
		radius = model->boundRadius * largest;
	} else {
		radius = model->boundRadius;
	}
	if (obj->curTransform != -1) {
		if (model->attachments[obj->curTransform].nFrames > 0) {
			Mat3_TransposeCopy(model->attachments[obj->curTransform].rotations, transpose);
			Mat3_MulMat3Copy(obj->basis, transpose, matrix);
			Vec3_MulMat3Copy(model->attachments[obj->curTransform].translations, matrix, position);
			Vec3_SubVec3Copy(obj->position, position, position);
		}
	} else {
		memcpy(matrix, obj->basis, sizeof(matrix));
		memcpy(position, obj->position, sizeof(position));
	}
	Vec3_MulMat3Copy(model->boundCenter, matrix, center);
	Vec3_AddVec3(center, position);
	Vec3_SubVec3(center, camera->position);
	Vec3_MulMat3(center, camera->transpose);
	*mask = CLIPF_ALL;
	for (i = 0; i < FRUSTUM_NUMOF; i++) {
		distance = Vec3_DotProduct(center, camera->planes[i].local) - camera->planes[i].localDist;
		if (distance - radius <= 0) {
			if (distance + radius < 0)
				return 0;
			*mask &= ~(1 << i);
			result = 2;
		}
	}
	return result;
}

void Model_Draw(Model *model, Camera *camera, GraphObj *obj)
{
	unsigned char clip;
	mat3_t transpose, savedMatrix;
	vec3_t savedPosition, position, direction;
	Part *part;
	ModelAlpha *sprite;
	int i;

	s_ms = NULL;
	g_bHalfTrans = (model->flags & MODELF_HALFTRANS) != 0;
	if (!obj->visible) {
		g_bHalfTrans = 0;
		goto emitter;
	}
	if (obj->emitter != -1 && !PropEFX_ModelDrawSTATUS(obj->emitter))
		goto emitter;
	if (gPCCamFlag && g_NewCameraFlag && camera == gCamera && scam_ObjTooClose(obj)) {
		g_bHalfTrans = 0;
		return;
	}
	if (obj->rot && (obj->rot->flags & ROTOBJ_WARSHIP)) {
		obj->rotation[2] = obj->rot->roll;
		obj->rotation[0] = obj->rot->pitch;
		Mat3_Identity(obj->basis);
		Mat3_RotateY_REAL(obj->basis, obj->rotation[1]);
		Mat3_RotateZ_REAL(obj->basis, obj->rotation[2]);
		Mat3_RotateX_REAL(obj->basis, obj->rotation[0]);
	}
	if (!Model_CheckBoundSphere(model, camera, obj, &clip) || model == g_NULLModel)
		goto emitter;
	gCurGraphObj = obj;
	if (g_CardFlag && g_NumModSel < MAX_MODSEL) {
		s_ms = &g_ModSelList[g_NumModSel++];
		s_ms->model = obj;
		for (i = 0; i < 3; i++) {
			s_ms->low[i] = 9999999.0f;
			s_ms->high[i] = -999999.0f;
		}
	}
	Model_SetGOBJAnimTextures(model, obj);
	if (obj->curTransform != -1 && !g_bHalfTrans) {
		memcpy(savedMatrix, obj->basis, sizeof(savedMatrix));
		memcpy(savedPosition, obj->position, sizeof(savedPosition));
		if (model->attachments[obj->curTransform].nFrames > 0) {
			Mat3_TransposeCopy(model->attachments[obj->curTransform].rotations, transpose);
			Mat3_MulMat3(obj->basis, transpose);
			Vec3_MulMat3Copy(model->attachments[obj->curTransform].translations, obj->basis, position);
			Vec3_SubVec3(obj->position, position);
		} else {
			D6Err("DEEP6: CURTRANSFORM IS NON-LOADED ATTACH POINT");
		}
	}
	for (part = model->parts; part; part = part->next) {
		if (part->flags & PARTF_PERSPECTIVE)
			Part_DrawPerspec(part, camera, obj, clip);
		else
			Part_Draw(part, camera, obj, clip);
	}
	if (model->alphas) {
		for (sprite = model->alphas; sprite; sprite = sprite->next) {
			VectorCopy(sprite->offset, position);
			Vec3_MulMat3(position, obj->basis);
			Vec3_AddVec3Copy(obj->position, position, position);
			if (CameraHit(gTerrain, camera->position, position, 0, 0, 0) & COLLIDE_HIT)
				continue;
			Vec3_SubVec3Copy(position, camera->position, direction);
			VectorNormalize(direction);
			Vec3_MulScalar(direction, 1024.0f);
			Vec3_SubVec3(position, direction);
			Camera_TransformVert(camera, position, position);
			Alpha_DrawSpriteFixedSize(sprite->alpha, camera, position, sprite->size, sprite->size);
		}
	}
	for (i = 0; i < model->nAttachments; i++)
		Attachment_Draw(&model->attachments[i], camera, obj, i);
	if (g_CardFlag) {
		Card_SetZBufferUpdate(0);
		Shadow_Draw(obj, camera, 1200.0f, 1200.0f);
		Card_SetZBufferUpdate(1);
	} else {
		Shadow_Draw(obj, camera, 1200.0f, 1200.0f);
	}
	if (obj->curTransform != -1 && !g_bHalfTrans) {
		memcpy(obj->basis, savedMatrix, sizeof(savedMatrix));
		memcpy(obj->position, savedPosition, sizeof(savedPosition));
	}
	s_ms = NULL;
emitter:
	if (obj->emitter != -1)
		PropEFX_DrawEmitter(obj->emitter, camera);
	g_bHalfTrans = 0;
}

static void Part_RescaleUV(Part *part, int texture, float scaleU, float scaleV)
{
	int level, i, j;
	PartPoly *face;
	PartCorner *corner;

	for (level = 0; level < part->nLevels; level++) {
		for (i = 0; i < part->nPolys[level]; i++) {
			face = &part->polys[level][i];
			if (face->texture == texture && face->nVertices > 1) {
				for (j = 0; j < face->nVertices; j++) {
					corner = &part->corners[level][face->firstCorner];
					corner[j].u *= scaleU;
					corner[j].v *= scaleV;
				}
			}
		}
	}
}

void Model_AddAnimTex(Model *model, int index, int texture, const char *name)
{
	Part *p;
	Bitmap *old;
	Anim *frames;
	TextureAnim **link;
	int i;

	for (i = 0, p = model->parts; i < index; i++) {
		if (!p) {
			D6Err("Model_AddAnimTex: invalid part number");
			return;
		}
		p = p->next;
	}
	if (texture >= p->nTextures) {
		D6Err("Model_AddAnimTex: invalid texture number");
		return;
	}
	if ((p->flags & PARTF_TREE) && texture == p->polys[0][p->tallestSprite].texture) {
		D6Err("Model_AddAnimTex: cannot animate a tree sprite");
		return;
	}
	frames = Anim_Load(name, 1, model->textureScale);
	old = p->textures[texture];
	if (frames->bmps->size.width != old->size.width ||
	    frames->bmps->size.height != old->size.height)
		Part_RescaleUV(p, texture,
		    (float)frames->bmps->size.width / old->size.width,
		    (float)frames->bmps->size.height / old->size.height);
	link = &p->animations;
	while (*link)
		link = &(*link)->next;
	*link = D6calloc(1, sizeof(**link));
	(*link)->slot = texture;
	(*link)->frame = 0;
	(*link)->anim = frames;
	if (old->surface)
		free(old->surface);
	free(old);
	p->textures[texture] = (*link)->anim->bmps;
	if (g_CardFlag) {
		Card_FreePartTexture(p->cardTextures[texture]);
		p->cardTextures[texture] = (*link)->anim->textures;
	}
}

void Model_AddAnimTex_CA(Model *model, int index, int texture, const char *name)
{
	Part *p;
	Bitmap *old;
	Anim *frames;
	TextureAnim **link;
	int i;

	for (i = 0, p = model->parts; i < index; i++) {
		if (!p) {
			D6Err("Model_AddAnimTex: invalid part number");
			return;
		}
		p = p->next;
	}
	if (texture >= p->nTextures) {
		D6Err("Model_AddAnimTex: invalid texture number");
		return;
	}
	if ((p->flags & PARTF_TREE) && texture == p->polys[0][p->tallestSprite].texture) {
		D6Err("Model_AddAnimTex: cannot animate a tree sprite");
		return;
	}
	frames = Anim_CA_Load(name, 1, model->textureScale);
	old = p->textures[texture];
	if (frames->bmps->size.width != old->size.width ||
	    frames->bmps->size.height != old->size.height)
		Part_RescaleUV(p, texture,
		    (float)frames->bmps->size.width / old->size.width,
		    (float)frames->bmps->size.height / old->size.height);
	link = &p->animations;
	while (*link)
		link = &(*link)->next;
	*link = D6calloc(1, sizeof(**link));
	(*link)->slot = texture;
	(*link)->frame = 0;
	(*link)->anim = frames;
	if (old->surface)
		free(old->surface);
	free(old);
	p->textures[texture] = (*link)->anim->bmps;
	if (g_CardFlag) {
		Card_FreePartTexture(p->cardTextures[texture]);
		p->cardTextures[texture] = (*link)->anim->textures;
	}
}

void Model_AnimateTextures(Model *model)
{
	Part *p;
	TextureAnim *a;

	for (p = model->parts; p; p = p->next) {
		for (a = p->animations; a; a = a->next) {
			if (++a->frame >= a->anim->nFrames)
				a->frame = 0;
			p->textures[a->slot] = &a->anim->bmps[a->frame];
			if (g_CardFlag)
				p->cardTextures[a->slot] = &a->anim->textures[a->frame];
		}
	}
}

void Model_ApplyAnimatedTextures(Model *model)
{
	Part *p;
	TextureAnim *a;

	for (p = model->parts; p; p = p->next) {
		for (a = p->animations; a; a = a->next) {
			p->textures[a->slot] = &a->anim->bmps[a->frame];
			if (g_CardFlag)
				p->cardTextures[a->slot] = &a->anim->textures[a->frame];
		}
	}
}

int Model_NumberOfModelAnimTextures(Model *model)
{
	int n = 0;
	Part *p;
	const TextureAnim *a;

	for (p = model->parts; p; p = p->next)
		for (a = p->animations; a; a = a->next)
			n++;
	return n;
}

void Model_SetGOBJAnimTextures(Model *model, GraphObj *obj)
{
	Part *p;
	TextureAnim *a;
	short *frame;
	int frameIndex = 0;

	if (!obj || !obj->nAnimTextures)
		return;
	for (p = model->parts; p; p = p->next) {
		for (a = p->animations; a; a = a->next) {
			frame = &obj->animFrames[frameIndex];
			if (*frame >= a->anim->nFrames)
				*frame = 0;
			p->textures[a->slot] = a->anim->bmps + *frame;
			if (g_CardFlag)
				p->cardTextures[a->slot] = a->anim->textures + *frame;
		}
	}
}

void Model_CreateNULLModel(void)
{
	g_NULLModel = Model_Read("efx/firebomb.mdl", MODELREAD_NORMAL, 0, gDataSetFlag,
	    gAttachSetFlag, 0.5f);
}

void Model_DestroyNULLModel(void)
{
	Model_Free(g_NULLModel);
	g_NULLModel = NULL;
}

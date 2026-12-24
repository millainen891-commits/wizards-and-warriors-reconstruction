#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "bspobj.h"
#include "cardctrl.h"
#include "cardlite.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "dynlight.h"
#include "fileutil.h"
#include "globals.h"
#include "pointlgt.h"
#include "rpal.h"
#include "swcache.h"
#include "terrain.h"
#include "texlist.h"
#include "winmain.h"
#include "rgb16.h"
#include "bspfile.h"

int gFuckLightValue = 0;
static vec3_t s_nullvec = {0, 0, 0};
BSPFile *pCurTerBSP = NULL;
u8 s_nodeclip[MAX_MAP_NODES];
char com_token[1024];
u8 s_faceisvisible[MAX_MAP_FACES];
int s_nodesort[MAX_MAP_NODES];

typedef struct {
	int texmins[2];
	int width, height;
	int size;
	int offset;
} dlightmap_t;

BSPFile *g_bsp;
int g_fullbright;
int g_mipmap;
char *g_bspfilename;

i16 BigShort(i16 l)
{
	u8 b1, b2;

	b1 = l & 255;
	b2 = (l >> 8) & 255;

	return (b1 << 8) + b2;
}

i16 LittleShort(i16 l)
{
	return l;
}

int BigLong(int l)
{
	u8 b1, b2, b3, b4;

	b1 = l & 255;
	b2 = (l >> 8) & 255;
	b3 = (l >> 16) & 255;
	b4 = (l >> 24) & 255;

	return ((int)b1 << 24) + ((int)b2 << 16) + ((int)b3 << 8) + b4;
}

int LittleLong(int l)
{
	return l;
}

float BigFloat(float l)
{
	union { u8 b[4]; float f; } in, out;

	in.f = l;
	out.b[0] = in.b[3];
	out.b[1] = in.b[2];
	out.b[2] = in.b[1];
	out.b[3] = in.b[0];

	return out.f;
}

float LittleFloat(float l)
{
	return l;
}

dheader_t *header;

static u8 s_markedverts[MAX_MAP_VERTS];

static char *COM_Parse(char *data)
{
	int c;
	int len;

	len = 0;
	com_token[0] = 0;

	if (!data)
		return NULL;

skipwhite:
	while ((c = *data) <= ' ') {
		if (c == 0)
			return NULL;
		data++;
	}

	if (c == '/' && data[1] == '/') {
		while (*data && *data != '\n')
			data++;
		goto skipwhite;
	}

	if (c == '\"') {
		data++;
		do {
			c = *data++;
			if (c == '\"') {
				com_token[len] = 0;
				return data;
			}
			com_token[len] = c;
			len++;
		} while (1);
	}

	if (c == '{' || c == '}' || c == ')' || c == '(' || c == '\'' || c == ':') {
		com_token[len] = c;
		len++;
		com_token[len] = 0;
		return data + 1;
	}

	do {
		com_token[len] = c;
		data++;
		len++;
		c = *data;
		if (c == '{' || c == '}' || c == ')' || c == '(' || c == '\'' || c == ':')
			break;
	} while (c > 32);

	com_token[len] = 0;
	return data;
}

void SetRuntimeEntities(BSPFile *bsp)
{
	int i, axis;
	dmodel_t *model;
	float radius, dist;
	char key[64], *data = bsp->dentdata;
	BSPEntity *e;
	u8 model_seen;

	bsp->num_entities = 0;
	for (i = 0; i < MAX_ENTITY_IDS; i++)
		bsp->entity_index[i] = -1;

	while (1) {
		data = COM_Parse(data);
		if (!data)
			break;
		e = &bsp->entities[bsp->num_entities];
		model_seen = 0;
		e->id = 0;

		while (1) {
			data = COM_Parse(data);
			if (!strcmp(com_token, "}"))
				break;
			strcpy(key, com_token);
			data = COM_Parse(data);

			if (!strcmp(key, "model")) {
				e->model_index = atoi(com_token + 1);
				bsp->dmodels[e->model_index].entity = bsp->num_entities;
				model_seen = 1;
			} else if (!strcmp(key, "d6type"))
				e->type = atoi(com_token);
			else if (!strcmp(key, "d6axis"))
				e->axis = atoi(com_token);
			else if (!strcmp(key, "d6maxmove"))
				e->maxmove = atof(com_token);
			else if (!strcmp(key, "d6entid"))
				e->id = atoi(com_token);
			else if (!strcmp(key, "d6flags"))
				e->flags = atoi(com_token);
			else if (!strcmp(key, "d6string")) {
				strncpy(e->string, com_token, 16);
				e->string[15] = 0;
			} else if (!strcmp(key, "d6rotx"))
				e->pivot[0] = atof(com_token);
			else if (!strcmp(key, "d6roty"))
				e->pivot[1] = atof(com_token);
			else if (!strcmp(key, "d6rotz")) {
				e->pivot[2] = atof(com_token);
				e->angle = 0;
				Identity(e->rotation);
			}
		}

		if (model_seen) {
			if ((i16)e->id >= 0)
				bsp->entity_index[e->id] = bsp->num_entities;
			bsp->num_entities++;
		}
	}

	e = &bsp->entities[bsp->num_entities];
	e->model_index = 0;
	bsp->dmodels[e->model_index].entity = bsp->num_entities;
	e->type = ENTTYPE_NONE;
	e->flags = 0;
	e->maxmove = 0;
	e->string[0] = 0;
	bsp->num_entities++;

	for (i = 0; i < bsp->num_entities; i++) {
		e = &bsp->entities[i];
		if (e->type != ENTTYPE_ROTATE)
			continue;

		model = &bsp->dmodels[e->model_index];
		radius = 0;
		for (axis = 0; axis < 3; axis++) {
			if (axis != e->axis) {
				dist = fabs(model->mins[axis] - e->pivot[axis]);
				if (dist > radius)
					radius = dist;
				dist = fabs(model->maxs[axis] - e->pivot[axis]);
				if (dist > radius)
					radius = dist;
			}
		}

		radius = floor(radius * 1.4142135624 + 1);
		for (axis = 0; axis < 3; axis++) {
			if (axis != e->axis) {
				model->mins[axis] = e->pivot[axis] - radius;
				model->maxs[axis] = e->pivot[axis] + radius;
			}
		}
	}
}

TexWad *LoadTexWad(const char *name)
{
	int i, j, mips;
	TexWad *wad;
	FILE *file;

	file = fopen(name, "rb");
	if (!file)
		return NULL;

	wad = D6malloc(sizeof(TexWad));
	memset(wad, 0, sizeof(TexWad));

	fread(&wad->palette_count, sizeof(int), 1, file);
	if (wad->palette_count == TWAD_MIPMAPS) {
		fread(&wad->palette_count, sizeof(int), 1, file);
		g_mipmap = 1;
		mips = MIPLEVELS;
	} else {
		g_mipmap = 0;
		mips = 1;
	}
	fread(&wad->texture_count, sizeof(int), 1, file);

	for (i = 0; i < wad->palette_count; i++) {
		wad->palettes[i] = D6malloc(sizeof(Pal16));
		fread(wad->palettes[i], sizeof(Pal16), 1, file);
		Pal16_SetRGBGamma(wad->palettes[i], g_GammaVal);
		if (gRGBBitsType != RGB_565)
			Pal16_ConvertRBGBits(wad->palettes[i], gRGBBitsType);
		RPal__Add(wad->palettes[i]);
	}

	for (i = 0; i < wad->texture_count; i++) {
		wad->textures[i] = D6malloc(sizeof(Texture));
		wad->textures[i]->mips[0] = NULL;
		wad->textures[i]->mips[1] = NULL;
		wad->textures[i]->mips[2] = NULL;
		wad->textures[i]->mips[3] = NULL;
		wad->textures[i]->cache[0] = NULL;
		wad->textures[i]->cache[1] = NULL;
		wad->textures[i]->cache[2] = NULL;
		wad->textures[i]->cache[3] = NULL;

		fread(wad->textures[i]->name, 1, sizeof(wad->textures[i]->name), file);
		fread(&wad->textures[i]->palette, sizeof(i16), 1, file);
		fread(&wad->textures[i]->size, sizeof(Size), 1, file);
		for (j = 0; j < mips; j++) {
			wad->textures[i]->mips[j] = D6malloc((wad->textures[i]->size.width >> j) *
			    (wad->textures[i]->size.height >> j));
			fread(wad->textures[i]->mips[j], 1, (wad->textures[i]->size.width >> j) *
			    (wad->textures[i]->size.height >> j), file);
		}
	}

	fclose(file);
	if (gNoMIPMapping)
		g_mipmap = 0;
	return wad;
}

void FreeTexWad(TexWad *wad)
{
	Texture *tex;
	int i, p, j;

	if (!wad)
		return;

	for (p = 0; p < wad->palette_count; p++) {
		free(wad->palettes[p]);
		wad->palettes[p] = NULL;
	}

	for (i = 0; i < wad->texture_count; i++) {
		for (j = 0; j < MIPLEVELS; j++) {
			tex = wad->textures[i];
			if (tex->mips[j]) {
				free(tex->mips[j]);
				wad->textures[i]->mips[j] = NULL;
			}
		}
		free(wad->textures[i]);
		wad->textures[i] = NULL;
	}

	free(wad);
}

int filelength(FILE *f)
{
	int pos;
	int end;

	pos = ftell(f);
	fseek(f, 0, SEEK_END);
	end = ftell(f);
	fseek(f, pos, SEEK_SET);

	return end;
}

FILE *SafeOpenRead(const char *filename)
{
	FILE *f;

	f = fopen(filename, "rb");

	return f;
}

void SafeRead(FILE *f, void *buffer, int count)
{
	fread(buffer, 1, count, f);
}

int LoadFile(const char *filename, void **bufferptr)
{
	FILE *f;
	int length;
	void *buffer;

	f = SafeOpenRead(filename);
	if (!f)
		return -1;
	length = filelength(f);
	buffer = malloc(length + 1);
	((char *)buffer)[length] = 0;
	SafeRead(f, buffer, length);
	fclose(f);

	*bufferptr = buffer;
	return length;
}

void SwapBSPFile(BSPFile *bsp)
{
	dmodel_t *d;
	int i, j, m, v;

	for (m = 0; m < bsp->nummodels; m++) {
		d = &bsp->dmodels[m];

		for (j = 0; j < MAX_MAP_HULLS; j++)
			d->headnode[j] = LittleLong(d->headnode[j]);

		for (j = 0; j < 3; j++) {
			d->mins[j] = LittleFloat(d->mins[j]);
			d->maxs[j] = LittleFloat(d->maxs[j]);
			d->origin[j] = LittleFloat(d->origin[j]);
		}
	}

	for (v = 0; v < bsp->numvertexes; v++) {
		for (j = 0; j < 3; j++)
			bsp->dvertexes[v].point[j] = LittleFloat(bsp->dvertexes[v].point[j]);
	}

	for (i = 0; i < bsp->numplanes; i++) {
		for (j = 0; j < 3; j++)
			bsp->dplanes[i].normal[j] = LittleFloat(bsp->dplanes[i].normal[j]);
		bsp->dplanes[i].dist = LittleFloat(bsp->dplanes[i].dist);
		bsp->dplanes[i].type = LittleLong(bsp->dplanes[i].type);
	}

	for (i = 0; i < bsp->numtexinfo; i++) {
		for (j = 0; j < 8; j++)
			bsp->texinfo[i].vecs[0][j] = LittleFloat(bsp->texinfo[i].vecs[0][j]);
		bsp->texinfo[i].miptex = LittleLong(bsp->texinfo[i].miptex);
		bsp->texinfo[i].miptex &= ~(MIPTEX_SLIME | MIPTEX_CLIP | 0x10000);
		bsp->texinfo[i].flags = LittleLong(bsp->texinfo[i].flags);
	}

	for (i = 0; i < bsp->numfaces; i++) {
		bsp->dfaces[i].texinfo = LittleShort(bsp->dfaces[i].texinfo);
		bsp->dfaces[i].planenum = LittleShort(bsp->dfaces[i].planenum);
		bsp->dfaces[i].side = LittleShort(bsp->dfaces[i].side);
		bsp->dfaces[i].lightofs = LittleLong(bsp->dfaces[i].lightofs);
		bsp->dfaces[i].firstedge = LittleLong(bsp->dfaces[i].firstedge);
		bsp->dfaces[i].numedges = LittleShort(bsp->dfaces[i].numedges);
	}

	for (i = 0; i < bsp->numnodes; i++) {
		bsp->dnodes[i].planenum = LittleLong(bsp->dnodes[i].planenum);
		for (j = 0; j < 3; j++) {
			bsp->dnodes[i].mins[j] = LittleShort(bsp->dnodes[i].mins[j]);
			bsp->dnodes[i].maxs[j] = LittleShort(bsp->dnodes[i].maxs[j]);
		}
		bsp->dnodes[i].children[0] = LittleShort(bsp->dnodes[i].children[0]);
		bsp->dnodes[i].children[1] = LittleShort(bsp->dnodes[i].children[1]);
		bsp->dnodes[i].firstface = LittleShort(bsp->dnodes[i].firstface);
		bsp->dnodes[i].numfaces = LittleShort(bsp->dnodes[i].numfaces);
	}

	for (i = 0; i < bsp->numleafs; i++) {
		bsp->dleafs[i].contents = LittleLong(bsp->dleafs[i].contents);
		for (j = 0; j < 3; j++) {
			bsp->dleafs[i].mins[j] = LittleShort(bsp->dleafs[i].mins[j]);
			bsp->dleafs[i].maxs[j] = LittleShort(bsp->dleafs[i].maxs[j]);
		}

		bsp->dleafs[i].firstmarksurface = LittleShort(bsp->dleafs[i].firstmarksurface);
		bsp->dleafs[i].nummarksurfaces = LittleShort(bsp->dleafs[i].nummarksurfaces);
		bsp->dleafs[i].visofs = LittleLong(bsp->dleafs[i].visofs);
	}

	for (i = 0; i < bsp->numclipnodes; i++) {
		bsp->dclipnodes[i].planenum = LittleLong(bsp->dclipnodes[i].planenum);
		bsp->dclipnodes[i].children[0] = LittleShort(bsp->dclipnodes[i].children[0]);
		bsp->dclipnodes[i].children[1] = LittleShort(bsp->dclipnodes[i].children[1]);
	}

	for (i = 0; i < bsp->nummarksurfaces; i++)
		bsp->dmarksurfaces[i] = LittleShort(bsp->dmarksurfaces[i]);

	for (i = 0; i < bsp->numsurfedges; i++)
		bsp->dsurfedges[i] = LittleLong(bsp->dsurfedges[i]);

	for (i = 0; i < bsp->numedges; i++) {
		bsp->dedges[i].v[0] = LittleShort(bsp->dedges[i].v[0]);
		bsp->dedges[i].v[1] = LittleShort(bsp->dedges[i].v[1]);
	}
}

int CopyLump(int lump, void *dest, int size)
{
	int length, ofs;

	length = header->lumps[lump].filelen;
	ofs = header->lumps[lump].fileofs;

	memcpy(dest, (u8 *)header + ofs, length);

	return length / size;
}

u8 LoadLightFile(BSPFile *bsp, char *name)
{
	FILE *file;
	int i;
	u8 value;

	StripExtension(name);
	DefaultExtension(name, ".lt");
	file = fopen(name, "rb");
	if (!file)
		return 0;

	bsp->dlightdata = D6malloc(2 * (bsp->numsurfedges + 1));
	bsp->memsize += 2 * (bsp->numsurfedges + 1);
	bsp->cachesize += 2 * (bsp->numsurfedges + 1);

	for (i = 0; i < bsp->numsurfedges; i++) {
		SafeRead(file, &value, 1);
		bsp->dlightdata[i] = value;
	}

	fclose(file);
	return 1;
}

static void ChangeLightData(u16 *samples, int bytes)
{
	int i, g;
	u16 r, b;

	for (i = 0; i < (bytes >> 1); i++, samples++) {
		r = (*samples & RED565_MASK) >> 11;
		g = (*samples & GREEN565_MASK) >> 6;
		b = *samples & BLUE565_MASK;
		*samples = r << 10;
		*samples |= g << 5;
		*samples |= b;
	}
}

static void FuckLightData(u16 *samples, int bytes)
{
	int i, count;
	u16 b, r, g;

	if (gFuckLightValue > 16)
		gFuckLightValue = 16;
	else if (gFuckLightValue < 0)
		gFuckLightValue = 0;

	count = bytes >> 1;
	for (i = 0; i < count; i++) {
		r = (samples[i] & RED565_MASK) >> 11;
		g = (samples[i] & GREEN565_MASK) >> 5;
		b = samples[i] & BLUE565_MASK;

		r += gFuckLightValue;
		if (r > 31)
			r = 31;
		g += 2 * gFuckLightValue;
		if (g > 63)
			g = 63;
		b += gFuckLightValue;
		if (b > 31)
			b = 31;

		samples[i] = (r << 11) + (g << 5) + b;
	}
}

void BSP_LoadSurfaceLight(BSPFile *bsp, const char *filename)
{
	char name[1024];
	FILE *file;
	dlightmap_t *input, *in;
	LightMap *out;
	int i;

	strcpy(name, filename);
	bsp->surface_lights = NULL;
	bsp->light_data = NULL;

	StripExtension(name);
	DefaultExtension(name, ".ls");
	file = fopen(name, "rb");
	if (!file) {
		bsp->light_data_size = 0;
		bsp->light_flag = 0;
		bsp->num_surface_lights = 0;
		return;
	}

	fread(&bsp->light_data_size, sizeof(int), 1, file);
	bsp->light_data = D6malloc(bsp->light_data_size + 1);
	bsp->memsize += bsp->light_data_size + 1;
	bsp->cachesize += bsp->light_data_size + 1;
	SafeRead(file, bsp->light_data, bsp->light_data_size);
	fclose(file);

	FuckLightData(bsp->light_data, bsp->light_data_size);
	if (gRGBBitsType == RGB_555)
		ChangeLightData(bsp->light_data, bsp->light_data_size);

	StripExtension(name);
	DefaultExtension(name, ".lf");
	file = fopen(name, "rb");
	if (!file) {
		free(bsp->light_data);
		bsp->light_data = NULL;
		bsp->light_data_size = 0;
		bsp->light_flag = 0;
		bsp->num_surface_lights = 0;
		return;
	}

	input = malloc((bsp->numfaces + 1) * sizeof(dlightmap_t));
	fread(input, sizeof(dlightmap_t), bsp->numfaces, file);
	fclose(file);

	bsp->surface_lights = D6malloc(bsp->numfaces * sizeof(LightMap));
	bsp->memsize += bsp->numfaces * sizeof(LightMap);
	bsp->cachesize += bsp->numfaces * sizeof(LightMap);

	in = input;
	out = bsp->surface_lights;
	for (i = 0; i < bsp->numfaces; i++, out++, in++) {
		out->size = in->size;
		out->width = in->width;
		out->height = in->height;
		out->texmins[0] = in->texmins[0];
		out->texmins[1] = in->texmins[1];
		out->samples = (u8 *)bsp->light_data + in->offset;
		out->cache[0] = out->cache[1] = out->cache[2] = out->cache[3] = NULL;
		out->slot = NULL;
		out->lights = 0;
	}

	bsp->light_flag = 1;
	free(input);
}

void BSP_LoadSWSurfLight(BSPFile *bsp, const char *filename)
{
	char name[1024];
	FILE *file;
	dlightmap_t *input, *in;
	LightMap *out;
	int i, size;

	strcpy(name, filename);

	StripExtension(name);
	DefaultExtension(name, ".lss");
	file = fopen(name, "rb");
	if (!file) {
		bsp->light_data_size = 0;
		bsp->light_data = NULL;
		bsp->light_flag = 0;
		bsp->num_surface_lights = 0;
		bsp->light_data_size = 0;
		return;
	}

	fread(&bsp->light_data_size, sizeof(int), 1, file);
	bsp->light_data = D6malloc(bsp->light_data_size + 1);
	bsp->memsize += bsp->light_data_size + 1;
	bsp->cachesize += bsp->light_data_size + 1;
	SafeRead(file, bsp->light_data, bsp->light_data_size);
	fclose(file);

	StripExtension(name);
	DefaultExtension(name, ".lfs");
	file = fopen(name, "rb");
	if (!file) {
		free(bsp->light_data);
		bsp->light_data = NULL;
		bsp->light_data_size = 0;
		bsp->light_flag = 0;
		bsp->num_surface_lights = 0;
		return;
	}

	input = malloc((bsp->numfaces + 1) * sizeof(dlightmap_t));
	fread(input, sizeof(dlightmap_t), bsp->numfaces, file);
	fclose(file);

	bsp->surface_lights = D6malloc(bsp->numfaces * sizeof(LightMap));
	bsp->memsize += bsp->numfaces * sizeof(LightMap);
	bsp->cachesize += bsp->numfaces * sizeof(LightMap);

	in = input;
	out = bsp->surface_lights;
	for (i = 0; i < bsp->numfaces; i++, out++, in++) {
		out->size = in->size;
		out->width = in->width;
		out->height = in->height;
		out->texmins[0] = in->texmins[0];
		out->texmins[1] = in->texmins[1];
		out->samples = (u8 *)bsp->light_data + in->offset;
		if (in->offset >= bsp->light_data_size) {
			i++;
			i--;
		}
		out->cache[0] = out->cache[1] = out->cache[2] = out->cache[3] = out->cache[4] = NULL;
		out->lights = 0;

		size = out->width;
		if (out->height > size)
			size = out->height;
		size *= 64;
		if (size <= 32)
			out->level = 4;
		else if (size <= 64)
			out->level = 3;
		else if (size <= 128)
			out->level = 2;
		else if (size <= 256)
			out->level = 1;
		else if (size <= 512)
			out->level = 0;
		else
			out->level = 0;

		out->offset = in->offset;
	}

	bsp->light_flag = 1;
	free(input);
}

static void SetWorldCornerFlags(BSPFile *bsp)
{
	int i, j, edge, vertex;
	dface_t *face = bsp->dfaces;
	vec3_t a, b, pos;

	for (i = 0; i < bsp->numfaces; i++, face++) {
		bsp->cornerFlags[i] = 0;
		for (j = 0; j < face->numedges; j++) {
			edge = bsp->dsurfedges[face->firstedge + j];
			if (edge < 0)
				vertex = bsp->dedges[-edge].v[1];
			else
				vertex = bsp->dedges[edge].v[0];
			VectorCopy(bsp->dvertexes[vertex].point, pos);

			edge = j + 1;
			if (edge == face->numedges)
				edge = 0;
			edge = bsp->dsurfedges[face->firstedge + edge];
			if (edge < 0)
				vertex = bsp->dedges[-edge].v[1];
			else
				vertex = bsp->dedges[edge].v[0];
			VectorSubtract(bsp->dvertexes[vertex].point, pos, a);

			edge = j - 1;
			if (edge == -1)
				edge = face->numedges - 1;
			edge = bsp->dsurfedges[face->firstedge + edge];
			if (edge < 0)
				vertex = bsp->dedges[-edge].v[1];
			else
				vertex = bsp->dedges[edge].v[0];
			VectorSubtract(bsp->dvertexes[vertex].point, pos, b);

			CrossProduct(a, b, pos);
			if (!VectorCompare(pos, s_nullvec))
				bsp->cornerFlags[i] |= 1 << j;
		}
	}
}

void LoadBSPTexwad(BSPFile *bsp)
{
	char name[1024];

	if (bsp) {
		strcpy(name, bsp->filename);
		StripExtension(name);
		DefaultExtension(name, ".twd");
	}
}

static void BSPFile_SetModelLightMinimum(BSPFile *, u32, u32, u32);

BSPFile *LoadBSPFile(char *name, int id)
{
	int i;
	unsigned count;
	BSPFile *bsp;

	StripExtension(name);
	DefaultExtension(name, ".bsp");
	if (LoadFile(name, (void **)&header) == -1)
		return NULL;

	bsp = D6calloc(1, sizeof(BSPFile));
	strcpy(bsp->filename, name);
	bsp->id = id;

	for (i = 0; i < sizeof(dheader_t) / 4; i++)
		((int *)header)[i] = LittleLong(((int *)header)[i]);

	count = header->lumps[LUMP_MODELS].filelen / sizeof(dmodel_t);
	bsp->dmodels = D6malloc(count * sizeof(dmodel_t));
	bsp->nummodels = CopyLump(LUMP_MODELS, bsp->dmodels, sizeof(dmodel_t));

	count = header->lumps[LUMP_VERTEXES].filelen / sizeof(dvertex_t);
	bsp->dvertexes = D6malloc(count * sizeof(dvertex_t));
	bsp->numvertexes = CopyLump(LUMP_VERTEXES, bsp->dvertexes, sizeof(dvertex_t));

	count = header->lumps[LUMP_PLANES].filelen / sizeof(dplane_t);
	bsp->dplanes = D6malloc(count * sizeof(dplane_t));
	bsp->numplanes = CopyLump(LUMP_PLANES, bsp->dplanes, sizeof(dplane_t));

	count = header->lumps[LUMP_LEAFS].filelen / sizeof(dleaf_t);
	bsp->dleafs = D6malloc(count * sizeof(dleaf_t));
	bsp->numleafs = CopyLump(LUMP_LEAFS, bsp->dleafs, sizeof(dleaf_t));

	count = header->lumps[LUMP_NODES].filelen / sizeof(dnode_t);
	bsp->dnodes = D6malloc(count * sizeof(dnode_t));
	bsp->numnodes = CopyLump(LUMP_NODES, bsp->dnodes, sizeof(dnode_t));

	count = header->lumps[LUMP_TEXINFO].filelen / sizeof(texinfo_t);
	bsp->texinfo = D6malloc(count * sizeof(texinfo_t));
	bsp->numtexinfo = CopyLump(LUMP_TEXINFO, bsp->texinfo, sizeof(texinfo_t));

	count = header->lumps[LUMP_CLIPNODES].filelen / sizeof(dclipnode_t);
	bsp->dclipnodes = D6malloc(count * sizeof(dclipnode_t));
	bsp->numclipnodes = CopyLump(LUMP_CLIPNODES, bsp->dclipnodes, sizeof(dclipnode_t));

	count = header->lumps[LUMP_FACES].filelen / sizeof(dface_t);
	bsp->dfaces = D6malloc(count * sizeof(dface_t));
	bsp->numfaces = CopyLump(LUMP_FACES, bsp->dfaces, sizeof(dface_t));

	count = header->lumps[LUMP_MARKSURFACES].filelen / sizeof(bsp->dmarksurfaces[0]);
	bsp->dmarksurfaces = D6malloc(count * sizeof(bsp->dmarksurfaces[0]));
	bsp->nummarksurfaces = CopyLump(LUMP_MARKSURFACES, bsp->dmarksurfaces, sizeof(bsp->dmarksurfaces[0]));

	count = header->lumps[LUMP_SURFEDGES].filelen / sizeof(bsp->dsurfedges[0]);
	bsp->dsurfedges = D6malloc(count * sizeof(bsp->dsurfedges[0]));
	bsp->numsurfedges = CopyLump(LUMP_SURFEDGES, bsp->dsurfedges, sizeof(bsp->dsurfedges[0]));

	count = header->lumps[LUMP_EDGES].filelen / sizeof(dedge_t);
	bsp->dedges = D6malloc(count * sizeof(dedge_t));
	bsp->numedges = CopyLump(LUMP_EDGES, bsp->dedges, sizeof(dedge_t));

	count = header->lumps[LUMP_VISIBILITY].filelen;
	bsp->dvisdata = D6malloc(count);
	bsp->visdatasize = CopyLump(LUMP_VISIBILITY, bsp->dvisdata, 1);

	count = header->lumps[LUMP_LIGHTING].filelen / sizeof(u16);
	bsp->dlightdata = D6malloc(count * sizeof(u16));
	bsp->lightdatasize = CopyLump(LUMP_LIGHTING, bsp->dlightdata, 1);

	count = header->lumps[LUMP_ENTITIES].filelen;
	bsp->dentdata = D6malloc(count);
	bsp->entdatasize = CopyLump(LUMP_ENTITIES, bsp->dentdata, 1);

	free(header);

	SwapBSPFile(bsp);
	bsp->light_flag = 0;
	bsp->light_data_size = 0;
	bsp->light_data = NULL;
	bsp->num_surface_lights = 0;
	bsp->surface_lights = NULL;
	if (g_cacheactive && !g_CardFlag)
		BSP_LoadSWSurfLight(bsp, name);

	bsp->num_dynlights = bsp->num_backups = 0;
	bsp->cornerFlags = D6malloc(bsp->numfaces * sizeof(u32));
	SetWorldCornerFlags(bsp);
	SetRuntimeEntities(bsp);

	if (bsp->numnodes + 1 >= MAX_MAP_NODES)
		D6Err("DEEP6: BSP NumNodes > MAX_MAP_NODES");
	if (bsp->numfaces + 1 >= MAX_MAP_FACES)
		D6Err("DEEP6: BSP NumFaces > MAX_MAP_FACES");

	bsp->leaf_objs = D6malloc((bsp->numleafs + 1) * sizeof(GraphObj *));
	bsp_flush_objects(bsp);

	g_fullbright = bsp->lightdatasize < bsp->numsurfedges;
	bsp->transwater = 1;

	return bsp;
}

void FreeBSP(BSPFile *bsp)
{
	if (g_CardFlag) {
		Card_Reset_DynamicLights(bsp);
		Card_FlushLCache();
		Card_FlushWCache();
	} else {
		swc_FlushCache();
	}
	free(bsp->dlightdata);
	free(bsp->dmodels);
	free(bsp->dvertexes);
	free(bsp->dplanes);
	free(bsp->dleafs);
	free(bsp->dnodes);
	free(bsp->texinfo);
	free(bsp->dclipnodes);
	free(bsp->dfaces);
	free(bsp->dmarksurfaces);
	free(bsp->dsurfedges);
	free(bsp->dedges);
	free(bsp->dvisdata);
	free(bsp->dlightdata);
	free(bsp->dentdata);
	free(bsp);
}

void World2BspTrans(const BSPFile *bsp, const vec3_t in, vec3_t out)
{
	VectorSubtract(in, bsp->origin, out);
	VectorScale(out, 1 / BSP_SCALE, out);
}

void Bsp2WorldTrans(const BSPFile *bsp, const vec3_t in, vec3_t out)
{
	VectorScale(in, BSP_SCALE, out);
	VectorAdd(out, bsp->origin, out);
}

char *GetEntityText(BSPFile *bsp, int id)
{
	i16 index;

	index = bsp->entity_index[id];
	if (index < 0)
		return NULL;

	return bsp->entities[index].string;
}

void Bsp_SetBorderLights(BSPFile *bsp, int area, u8 value)
{
	u16 vertex;
	int marked, j, edge, i;
	float *v;
	vec3_t world, low, high;
	dface_t *f;

	memset(s_markedverts, 0, sizeof(s_markedverts));

	world[0] = bspBounds[area][BOUND_X0] * 1024.0f;
	world[1] = 0;
	world[2] = bspBounds[area][BOUND_Z0] * 1024.0f;
	World2BspTrans(bsp, world, low);
	world[0] = bspBounds[area][BOUND_X1] * 1024.0f;
	world[1] = 0;
	world[2] = bspBounds[area][BOUND_Z1] * 1024.0f;
	World2BspTrans(bsp, world, high);

	for (i = 0; i < bsp->numvertexes; i++) {
		v = bsp->dvertexes[i].point;
		if (v[0] == low[0] || v[0] == high[0])
			s_markedverts[i] = 1;
		else if (v[2] == low[2] || v[2] == high[2])
			s_markedverts[i] = 1;
	}

	f = bsp->dfaces;
	for (i = 0; i < bsp->numfaces; i++, f++) {
		marked = 0;
		for (j = 0; j < f->numedges; j++) {
			edge = bsp->dsurfedges[f->firstedge + j];
			if (edge < 0)
				vertex = bsp->dedges[-edge].v[1];
			else
				vertex = bsp->dedges[edge].v[0];
			if (s_markedverts[vertex] == 1)
				marked = 1;
		}

		if (marked) {
			for (j = 0; j < f->numedges; j++) {
				edge = bsp->dsurfedges[f->firstedge + j];
				if (edge < 0)
					vertex = bsp->dedges[-edge].v[1];
				else
					vertex = bsp->dedges[edge].v[0];
				bsp->dlightdata[f->firstedge + j] = value;
				if (!s_markedverts[vertex])
					s_markedverts[vertex] = 2;
			}
		}
	}

	f = bsp->dfaces;
	for (i = 0; i < bsp->numfaces; i++, f++) {
		for (j = 0; j < f->numedges; j++) {
			edge = bsp->dsurfedges[f->firstedge + j];
			if (edge < 0)
				vertex = bsp->dedges[-edge].v[1];
			else
				vertex = bsp->dedges[edge].v[0];
			if (s_markedverts[vertex] == 2)
				bsp->dlightdata[f->firstedge + j] = value;
		}
	}
}

void Free_RotObjectBSP(BSPFile *bsp)
{
	free(bsp->dmodels);
	free(bsp->dplanes);
	free(bsp->dclipnodes);
	free(bsp->dentdata);
	free(bsp->dleafs);
	free(bsp->dnodes);
	free(bsp);
}

BSPFile *Load_RotObjectBSP(char *name)
{
	dmodel_t *d;
	int j, m, p, c, i;
	BSPFile *bsp;

	StripExtension(name);
	DefaultExtension(name, ".bsp");
	if (LoadFile(name, (void **)&header) == -1)
		return NULL;

	bsp = D6calloc(1, sizeof(BSPFile));
	strcpy(bsp->filename, name);
	bsp->id = 0;

	for (i = 0; i < sizeof(dheader_t) / 4; i++)
		((int *)header)[i] = LittleLong(((int *)header)[i]);

	bsp->dmodels = D6malloc(header->lumps[LUMP_MODELS].filelen / sizeof(dmodel_t) * sizeof(dmodel_t));
	bsp->nummodels = CopyLump(LUMP_MODELS, bsp->dmodels, sizeof(dmodel_t));

	bsp->dplanes = D6malloc(header->lumps[LUMP_PLANES].filelen / sizeof(dplane_t) * sizeof(dplane_t));
	bsp->numplanes = CopyLump(LUMP_PLANES, bsp->dplanes, sizeof(dplane_t));

	bsp->dclipnodes = D6malloc(header->lumps[LUMP_CLIPNODES].filelen / sizeof(dclipnode_t) * sizeof(dclipnode_t));
	bsp->numclipnodes = CopyLump(LUMP_CLIPNODES, bsp->dclipnodes, sizeof(dclipnode_t));

	bsp->dentdata = D6malloc(header->lumps[LUMP_ENTITIES].filelen);
	bsp->entdatasize = CopyLump(LUMP_ENTITIES, bsp->dentdata, 1);

	bsp->dleafs = D6malloc(header->lumps[LUMP_LEAFS].filelen / sizeof(dleaf_t) * sizeof(dleaf_t));
	bsp->numleafs = CopyLump(LUMP_LEAFS, bsp->dleafs, sizeof(dleaf_t));

	bsp->dnodes = D6malloc(header->lumps[LUMP_NODES].filelen / sizeof(dnode_t) * sizeof(dnode_t));
	bsp->numnodes = CopyLump(LUMP_NODES, bsp->dnodes, sizeof(dnode_t));

	for (m = 0; m < bsp->nummodels; m++) {
		d = &bsp->dmodels[m];

		for (j = 0; j < MAX_MAP_HULLS; j++)
			d->headnode[j] = LittleLong(d->headnode[j]);

		for (j = 0; j < 3; j++) {
			d->mins[j] = LittleFloat(d->mins[j]);
			d->maxs[j] = LittleFloat(d->maxs[j]);
			d->origin[j] = LittleFloat(d->origin[j]);
		}
	}

	for (p = 0; p < bsp->numplanes; p++) {
		for (j = 0; j < 3; j++)
			bsp->dplanes[p].normal[j] = LittleFloat(bsp->dplanes[p].normal[j]);
		bsp->dplanes[p].dist = LittleFloat(bsp->dplanes[p].dist);
		bsp->dplanes[p].type = LittleLong(bsp->dplanes[p].type);
	}

	for (c = 0; c < bsp->numclipnodes; c++) {
		bsp->dclipnodes[c].planenum = LittleLong(bsp->dclipnodes[c].planenum);
		bsp->dclipnodes[c].children[0] = LittleShort(bsp->dclipnodes[c].children[0]);
		bsp->dclipnodes[c].children[1] = LittleShort(bsp->dclipnodes[c].children[1]);
	}

	SetRuntimeEntities(bsp);
	return bsp;
}

BSPFile *CreateBSPFile(char *name, int id, int bounded)
{
	int i;
	unsigned count;
	BSPFile *bsp;

	StripExtension(name);
	DefaultExtension(name, ".bsp");
	strcmp(name, "DRAGONA.bsp");
	if (LoadFile(name, (void **)&header) == -1)
		return NULL;
	bsp = D6calloc(1, sizeof(BSPFile));
	strcpy(bsp->filename, name);
	bsp->id = id;
	bsp->complete = 0;
	bsp->memsize = sizeof(BSPFile);
	bsp->exterior = bounded;
	for (i = 0; i < sizeof(dheader_t) / 4; i++)
		((int *)header)[i] = LittleLong(((int *)header)[i]);

	count = header->lumps[LUMP_MODELS].filelen / sizeof(dmodel_t);
	bsp->dmodels = D6malloc(count * sizeof(dmodel_t));
	bsp->nummodels = CopyLump(LUMP_MODELS, bsp->dmodels, sizeof(dmodel_t));
	bsp->memsize += count * sizeof(dmodel_t);

	count = header->lumps[LUMP_PLANES].filelen / sizeof(dplane_t);
	bsp->dplanes = D6malloc(count * sizeof(dplane_t));
	bsp->numplanes = CopyLump(LUMP_PLANES, bsp->dplanes, sizeof(dplane_t));
	bsp->memsize += count * sizeof(dplane_t);

	count = header->lumps[LUMP_LEAFS].filelen / sizeof(dleaf_t);
	bsp->dleafs = D6malloc(count * sizeof(dleaf_t));
	bsp->numleafs = CopyLump(LUMP_LEAFS, bsp->dleafs, sizeof(dleaf_t));
	bsp->memsize += count * sizeof(dleaf_t);

	count = header->lumps[LUMP_NODES].filelen / sizeof(dnode_t);
	bsp->dnodes = D6malloc(count * sizeof(dnode_t));
	bsp->numnodes = CopyLump(LUMP_NODES, bsp->dnodes, sizeof(dnode_t));
	bsp->memsize += count * sizeof(dnode_t);

	count = header->lumps[LUMP_CLIPNODES].filelen / sizeof(dclipnode_t);
	bsp->dclipnodes = D6malloc(count * sizeof(dclipnode_t));
	bsp->numclipnodes = CopyLump(LUMP_CLIPNODES, bsp->dclipnodes, sizeof(dclipnode_t));
	bsp->memsize += count * sizeof(dclipnode_t);

	count = header->lumps[LUMP_ENTITIES].filelen;
	bsp->dentdata = D6malloc(count);
	bsp->entdatasize = CopyLump(LUMP_ENTITIES, bsp->dentdata, 1);
	bsp->memsize += count;

	free(header);
	bsp->light_flag = 0;
	bsp->light_data_size = 0;
	bsp->light_data = NULL;
	bsp->num_surface_lights = 0;
	bsp->surface_lights = NULL;
	bsp->num_dynlights = bsp->num_backups = 0;
	SetRuntimeEntities(bsp);
	if (bsp->numnodes + 1 >= MAX_MAP_NODES)
		D6Err("DEEP6: BSP NumNodes > MAX_MAP_NODES");
	bsp->leaf_objs = D6malloc((bsp->numleafs + 1) * sizeof(GraphObj *));
	bsp->memsize += (bsp->numleafs + 1) * sizeof(GraphObj *);
	bsp_flush_objects(bsp);
	bsp->transwater = 1;
	g_fullbright = 0;
	bsp->yon_clip = !bsp->exterior;
	return bsp;
}

void RevertBSPFile(BSPFile *bsp)
{
	if (bsp->complete != 1)
		return;
	if (g_CardFlag) {
		Card_Reset_DynamicLights(bsp);
		Card_FlushLCache();
		Card_FlushWCache();
	}
	Free_BSP_ColoredLights(bsp);
	Card_FreeBSPLightMaps(bsp);
	Texlist_FreeBSPWadfile(bsp);
	if (!g_CardFlag)
		swc_FlushCache();
	bsp->memsize -= _msize(bsp->dvertexes);
	free(bsp->dvertexes);
	bsp->dvertexes = NULL;
	bsp->numvertexes = 0;
	bsp->memsize -= _msize(bsp->texinfo);
	free(bsp->texinfo);
	bsp->texinfo = NULL;
	bsp->numtexinfo = 0;
	bsp->memsize -= _msize(bsp->dfaces);
	free(bsp->dfaces);
	bsp->dfaces = NULL;
	bsp->numfaces = 0;
	bsp->memsize -= _msize(bsp->dmarksurfaces);
	free(bsp->dmarksurfaces);
	bsp->dmarksurfaces = NULL;
	bsp->nummarksurfaces = 0;
	bsp->memsize -= _msize(bsp->dsurfedges);
	free(bsp->dsurfedges);
	bsp->dsurfedges = NULL;
	bsp->numsurfedges = 0;
	bsp->memsize -= _msize(bsp->dedges);
	free(bsp->dedges);
	bsp->dedges = NULL;
	bsp->numedges = 0;
	bsp->memsize -= _msize(bsp->dvisdata);
	free(bsp->dvisdata);
	bsp->dvisdata = NULL;
	bsp->visdatasize = 0;
	bsp->memsize -= _msize(bsp->dlightdata);
	free(bsp->dlightdata);
	bsp->dlightdata = NULL;
	bsp->lightdatasize = 0;
	bsp->memsize -= _msize(bsp->cornerFlags);
	free(bsp->cornerFlags);
	bsp->cornerFlags = NULL;
	bsp->complete = 0;
}

int CompleteBSPFile(BSPFile *bsp)
{
	int i;
	unsigned count;

	bsp->cachesize = 0;
	if (bsp->complete)
		return 1;
	strcmp(bsp->filename, "DRAGONA.bsp");
	StripExtension(bsp->filename);
	DefaultExtension(bsp->filename, ".bsp");
	if (LoadFile(bsp->filename, (void **)&header) == -1)
		return 0;
	for (i = 0; i < sizeof(dheader_t) / 4; i++)
		((int *)header)[i] = LittleLong(((int *)header)[i]);

	count = header->lumps[LUMP_VERTEXES].filelen / sizeof(dvertex_t);
	bsp->dvertexes = D6malloc(count * sizeof(dvertex_t));
	bsp->numvertexes = CopyLump(LUMP_VERTEXES, bsp->dvertexes, sizeof(dvertex_t));
	bsp->memsize += count * sizeof(dvertex_t);
	bsp->cachesize += count * sizeof(dvertex_t);

	count = header->lumps[LUMP_TEXINFO].filelen / sizeof(texinfo_t);
	bsp->texinfo = D6malloc(count * sizeof(texinfo_t));
	bsp->numtexinfo = CopyLump(LUMP_TEXINFO, bsp->texinfo, sizeof(texinfo_t));
	bsp->memsize += count * sizeof(texinfo_t);
	bsp->cachesize += count * sizeof(texinfo_t);

	count = header->lumps[LUMP_FACES].filelen / sizeof(dface_t);
	bsp->dfaces = D6malloc(count * sizeof(dface_t));
	bsp->numfaces = CopyLump(LUMP_FACES, bsp->dfaces, sizeof(dface_t));
	bsp->memsize += count * sizeof(dface_t);
	bsp->cachesize += count * sizeof(dface_t);

	count = header->lumps[LUMP_MARKSURFACES].filelen / sizeof(bsp->dmarksurfaces[0]);
	bsp->dmarksurfaces = D6malloc(count * sizeof(bsp->dmarksurfaces[0]));
	bsp->nummarksurfaces = CopyLump(LUMP_MARKSURFACES, bsp->dmarksurfaces, sizeof(bsp->dmarksurfaces[0]));
	bsp->memsize += count * sizeof(bsp->dmarksurfaces[0]);
	bsp->cachesize += count * sizeof(bsp->dmarksurfaces[0]);

	count = header->lumps[LUMP_SURFEDGES].filelen / sizeof(bsp->dsurfedges[0]);
	bsp->dsurfedges = D6malloc(count * sizeof(bsp->dsurfedges[0]));
	bsp->numsurfedges = CopyLump(LUMP_SURFEDGES, bsp->dsurfedges, sizeof(bsp->dsurfedges[0]));
	bsp->memsize += count * sizeof(bsp->dsurfedges[0]);
	bsp->cachesize += count * sizeof(bsp->dsurfedges[0]);

	count = header->lumps[LUMP_EDGES].filelen / sizeof(dedge_t);
	bsp->dedges = D6malloc(count * sizeof(dedge_t));
	bsp->numedges = CopyLump(LUMP_EDGES, bsp->dedges, sizeof(dedge_t));
	bsp->memsize += count * sizeof(dedge_t);
	bsp->cachesize += count * sizeof(dedge_t);

	count = header->lumps[LUMP_VISIBILITY].filelen;
	bsp->dvisdata = D6malloc(count);
	bsp->visdatasize = CopyLump(LUMP_VISIBILITY, bsp->dvisdata, 1);
	bsp->memsize += count;
	bsp->cachesize += count;

	count = header->lumps[LUMP_LIGHTING].filelen / sizeof(u16);
	bsp->dlightdata = D6malloc(count * sizeof(u16));
	bsp->lightdatasize = CopyLump(LUMP_LIGHTING, bsp->dlightdata, 1);
	bsp->memsize += count * sizeof(u16);
	bsp->cachesize += count * sizeof(u16);

	free(header);
	SwapBSPFile(bsp);
	bsp->light_flag = 0;
	bsp->light_data_size = 0;
	bsp->light_data = NULL;
	bsp->num_surface_lights = 0;
	bsp->surface_lights = NULL;
	if (g_CardFlag) {
		BSP_LoadSurfaceLight(bsp, bsp->filename);
		Card_LoadBSPLightMaps(bsp);
	} else if (g_cacheactive)
		BSP_LoadSWSurfLight(bsp, bsp->filename);
	bsp->num_dynlights = bsp->num_backups = 0;
	bsp->cornerFlags = D6malloc(bsp->numfaces * sizeof(u32));
	bsp->memsize += bsp->numfaces * sizeof(u32);
	bsp->cachesize += bsp->numfaces * sizeof(u32);
	SetWorldCornerFlags(bsp);
	if (bsp->numfaces + 1 >= MAX_MAP_FACES)
		D6Err("DEEP6: BSP NumFaces > MAX_MAP_FACES");
	g_fullbright = bsp->lightdatasize < bsp->numsurfedges;
	bsp->complete = 1;
	if (bsp->exterior)
		ptl_reset(bsp);
	if (!Texlist_LoadBSPWadfile(bsp)) {
		sprintf(zStr, "DEEP6: Unable To Load TWAD %s", bsp->filename);
		D6Err(zStr);
	}
	gSkyType = -1;
	gResetSkyFlag = 1;
	Load_BSP_ColoredLights(bsp);
	if (g_CardFlag) {
		Card_Reset_DynamicLights(bsp);
		Card_FlushLCache();
		Card_FlushWCache();
	} else
		swc_FlushCache();
	if (g_cacheactive && bsp->light_flag)
		BSPFile_SetModelLightMinimum(bsp, 64, 64, 64);
	return 1;
}

void FreeBSPFile(BSPFile *bsp)
{
	if (bsp->complete == 1)
		RevertBSPFile(bsp);
	free(bsp->dmodels);
	bsp->dmodels = NULL;
	free(bsp->dplanes);
	bsp->dplanes = NULL;
	free(bsp->dleafs);
	bsp->dleafs = NULL;
	free(bsp->dnodes);
	bsp->dnodes = NULL;
	free(bsp->dclipnodes);
	bsp->dclipnodes = NULL;
	free(bsp->dentdata);
	bsp->dentdata = NULL;
	free(bsp->leaf_objs);
	bsp->leaf_objs = NULL;
	free(bsp);
}

void UpdateBSPFileStates(const vec3_t position)
{
	int i;
	vec3_t delta;
	float range;
	BSPFile *bsp;

	for (i = 0; i < bspListN; i++) {
		if (!bspListBSP[i])
			continue;
		bsp = bspListBSP[i];
		if (!bsp->exterior)
			continue;

		VectorSubtract(bsp->center, position, delta);
		delta[1] = 0;
		range = VectorMagnitude(delta);
		range -= bsp->radius;
		if (range <= 0 && !bsp->complete) {
			if (!CompleteBSPFile(bsp)) {
				sprintf(zStr, "DEEP6: Unable To Complete BSP %s", bsp->filename);
				D6Err(zStr);
			}

			if (pCurTerBSP && bsp != pCurTerBSP) {
				VectorSubtract(pCurTerBSP->center, position, delta);
				delta[1] = 0;
				range = VectorMagnitude(delta);
				range -= pCurTerBSP->radius;
				if (range >= 8192.0f)
					RevertBSPFile(pCurTerBSP);
			}
			pCurTerBSP = bsp;
		}
	}
}

static void BSPFile_RGBLightFloor(u16 *samples, int count, u32 r_min, u32 g_min, u32 b_min)
{
	int i;
	u32 r, g, b;

	for (i = 0; i < count; i++, samples++) {
		if (gRGBBitsType == RGB_555) {
			r = ((*samples & RED555_MASK) >> 10) << 3;
			g = ((*samples & GREEN555_MASK) >> 5) << 3;
			b = (*samples & BLUE555_MASK) << 3;
		} else {
			r = ((*samples & RED565_MASK) >> 11) << 3;
			g = ((*samples & GREEN565_MASK) >> 5) << 2;
			b = (*samples & BLUE565_MASK) << 3;
		}

		if (r < r_min)
			r = r_min;
		if (g < g_min)
			g = g_min;
		if (b < b_min)
			b = b_min;

		if (gRGBBitsType == RGB_555) {
			*samples = (r >> 3) << 10;
			*samples |= (u16)((g >> 3) << 5);
			*samples |= (u16)(b >> 3);
		} else {
			*samples = (r >> 3) << 11;
			*samples |= (u16)((g >> 2) << 5);
			*samples |= (u16)(b >> 3);
		}
	}
}

static void BSPFile_LightFloor(u8 *samples, int count, u32 r, u32 g, u32 b)
{
	int i;
	u8 floor;

	floor = 0;
	if (r > floor)
		floor = r;
	if (g > floor)
		floor = g;
	if (b > floor)
		floor = b;

	floor = floor >> 3;
	if (floor > MAX_SHADE)
		floor = MAX_SHADE;

	for (i = 0; i < count; i++, samples++) {
		if (*samples < floor)
			*samples = floor;
	}
}

static void BSPFile_SetModelLightMinimum(BSPFile *bsp, u32 r, u32 g, u32 b)
{
	int i, j, count;
	BSPEntity *e;
	dmodel_t *m;
	LightMap *map;

	for (i = 0; i < bsp->num_entities; i++) {
		e = &bsp->entities[i];
		if (e->type) {
			m = &bsp->dmodels[e->model_index];
			for (j = 0; j < m->numfaces; j++) {
				map = &bsp->surface_lights[m->firstface + j];
				count = map->width * map->height;
				if (g_CardFlag)
					BSPFile_RGBLightFloor(map->samples, count, r, g, b);
				else
					BSPFile_LightFloor(map->samples, count, r, g, b);
			}
		}
	}
}

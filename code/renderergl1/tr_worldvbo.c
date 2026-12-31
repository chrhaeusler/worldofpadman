#include "tr_local.h"
#ifdef __vita__
#define wvboGenBuffers glGenBuffers
#define wvboBindBuffer glBindBuffer
#define wvboBufferData glBufferData
#define wvboDeleteBuffers glDeleteBuffers
#else
#include <SDL.h>
static PFNGLGENBUFFERSPROC wvboGenBuffers;
static PFNGLBINDBUFFERPROC wvboBindBuffer;
static PFNGLBUFFERDATAPROC wvboBufferData;
static PFNGLDELETEBUFFERSPROC wvboDeleteBuffers;
static qboolean WVBO_InitProcs(void) {
	if (!wvboGenBuffers) {
		wvboGenBuffers = (PFNGLGENBUFFERSPROC)SDL_GL_GetProcAddress("glGenBuffers");
		wvboBindBuffer = (PFNGLBINDBUFFERPROC)SDL_GL_GetProcAddress("glBindBuffer");
		wvboBufferData = (PFNGLBUFFERDATAPROC)SDL_GL_GetProcAddress("glBufferData");
		wvboDeleteBuffers = (PFNGLDELETEBUFFERSPROC)SDL_GL_GetProcAddress("glDeleteBuffers");
	}
	return (wvboGenBuffers && wvboBindBuffer && wvboBufferData && wvboDeleteBuffers);
}
#endif

#define WVBO_STRIDE 32
#define WVBO_OFS_ST 12
#define WVBO_OFS_LM 20
#define WVBO_OFS_RGBA 28
#define WVBO_GROUPVERTS 64000
#define WVBO_MAXGROUPS 16
#define WVBO_MAXIDX 65536
#define WVBO_HASH_SIZE 8192

typedef struct { GLuint vbo; int numVerts; } wvboGroup_t;
typedef struct wvboSurfRef_s {
	const srfSurfaceFace_t *face;
	int group, numIndices;
	unsigned short *indices;
	struct wvboSurfRef_s *next;
} wvboSurfRef_t;
typedef struct { srfSurfaceFace_t *face; int shaderIndex; qboolean vertexLit; } wvboBuildItem_t;

cvar_t *r_worldVBO;
static wvboGroup_t wvbo_groups[WVBO_MAXGROUPS];
static int wvbo_numGroups = 0;
static qboolean wvbo_failed = qfalse;
static wvboSurfRef_t *wvbo_hash[WVBO_HASH_SIZE], *wvbo_refs = NULL;
static GLuint wvbo_ibo = 0;
static int wvbo_numRefs = 0, wvbo_numIdx = 0, wvbo_curGroup = -1;
static unsigned short wvbo_idx[WVBO_MAXIDX];

static unsigned int WVBO_HashPtr(const void *p) {
	uintptr_t v = (uintptr_t)p;
	v ^= v >> 16; v *= 0x85ebca6bu; v ^= v >> 13;
	return (unsigned int)(v & (WVBO_HASH_SIZE - 1));
}

static const wvboSurfRef_t *WVBO_FindRef(const srfSurfaceFace_t *face) {
	const wvboSurfRef_t *r;
	if (!wvbo_refs) return NULL;
	for (r = wvbo_hash[WVBO_HashPtr(face)]; r != NULL; r = r->next)
		if (r->face == face) return r;
	return NULL;
}

static qboolean WVBO_ShaderEligible(const shader_t *sh) {
	const shaderStage_t *st;
	int i, b;
	if (!sh || sh->isSky || sh->numDeforms || sh->entityMergable || sh->polygonOffset) return qfalse;
	if (sh->numUnfoggedPasses != 1 || !sh->stages || !sh->stages[0] || !sh->stages[0]->active) return qfalse;
	st = sh->stages[0];
	if ((st->stateBits & (GLS_SRCBLEND_BITS | GLS_DSTBLEND_BITS | GLS_ATEST_BITS)) != 0) return qfalse;
	if (st->adjustColorsForFog != ACFF_NONE) return qfalse;
	if (st->rgbGen != CGEN_IDENTITY && st->rgbGen != CGEN_IDENTITY_LIGHTING &&
		st->rgbGen != CGEN_VERTEX && st->rgbGen != CGEN_EXACT_VERTEX) return qfalse;
	if (st->alphaGen != AGEN_SKIP && st->alphaGen != AGEN_IDENTITY) return qfalse;
	for (b = 0; b < NUM_TEXTURE_BUNDLES; b++) {
		const textureBundle_t *bd = &st->bundle[b];
		if (!bd->image[0]) { if (b == 0) return qfalse; continue; }
		if (bd->isVideoMap || bd->numImageAnimations > 1) return qfalse;
		for (i = 0; i < bd->numTexMods; i++) if (bd->texMods[i].type != TMOD_NONE) return qfalse;
		if ((b == 0 && bd->tcGen != TCGEN_TEXTURE) || (b == 1 && bd->tcGen != TCGEN_LIGHTMAP)) return qfalse;
	}
	return qtrue;
}

static int WVBO_Cmp(const void *a, const void *b) {
	return ((const wvboBuildItem_t *)a)->shaderIndex - ((const wvboBuildItem_t *)b)->shaderIndex;
}

void R_WorldVBO_Clear(void) {
	int i;
	for (i = 0; i < wvbo_numGroups; i++)
		if (wvbo_groups[i].vbo && wvboDeleteBuffers) wvboDeleteBuffers(1, &wvbo_groups[i].vbo);
	Com_Memset(wvbo_groups, 0, sizeof(wvbo_groups));
	wvbo_numGroups = 0; wvbo_failed = qfalse;
	Com_Memset(wvbo_hash, 0, sizeof(wvbo_hash));
	if (wvbo_ibo && wvboDeleteBuffers) { wvboDeleteBuffers(1, &wvbo_ibo); wvbo_ibo = 0; }
	if (wvbo_refs) { ri.Free(wvbo_refs); wvbo_refs = NULL; }
	wvbo_numRefs = 0; wvbo_numIdx = 0; wvbo_curGroup = -1;
}

void R_BuildWorldVBO(world_t *world) {
	wvboBuildItem_t *list;
	byte *verts;
	int i, numEligible = 0, groupVerts = 0, resident = 0, totalVerts = 0, totalIdx = 0;

	R_WorldVBO_Clear();
	#ifndef __vita__
	if (!WVBO_InitProcs()) return;
#endif
	if (!r_worldVBO || !r_worldVBO->integer || !world || world->numsurfaces <= 0) return;

	list = (wvboBuildItem_t *)ri.Malloc(world->numsurfaces * sizeof(wvboBuildItem_t));
	for (i = 0; i < world->numsurfaces; i++) {
		msurface_t *surf = &world->surfaces[i];
		srfSurfaceFace_t *face;
		if (!surf->data || *surf->data != SF_FACE || !WVBO_ShaderEligible(surf->shader)) continue;
		face = (srfSurfaceFace_t *)surf->data;
		if (face->numPoints <= 0 || face->numPoints > WVBO_GROUPVERTS || face->numIndices <= 0) continue;
		list[numEligible].face = face;
		list[numEligible].shaderIndex = surf->shader->index;
		list[numEligible].vertexLit = (surf->shader->lightmapIndex == LIGHTMAP_BY_VERTEX || !surf->shader->stages[0]->bundle[1].image[0]);
		numEligible++;
	}
	if (numEligible == 0) { ri.Free(list); return; }

	qsort(list, numEligible, sizeof(wvboBuildItem_t), WVBO_Cmp);
	wvbo_refs = (wvboSurfRef_t *)ri.Malloc(numEligible * sizeof(wvboSurfRef_t));
	Com_Memset(wvbo_refs, 0, numEligible * sizeof(wvboSurfRef_t));
	verts = (byte *)ri.Malloc(WVBO_GROUPVERTS * WVBO_STRIDE);

	for (i = 0; i <= numEligible; i++) {
		srfSurfaceFace_t *face = (i < numEligible) ? list[i].face : NULL;
		const shaderStage_t *buildSt = (i < numEligible) ? tr.shaders[list[i].shaderIndex]->stages[0] : NULL;
		if (groupVerts > 0 && (i == numEligible || (face && groupVerts + face->numPoints > WVBO_GROUPVERTS))) {
			GLuint id = 0;
			if (wvbo_numGroups >= WVBO_MAXGROUPS) break;
			wvboGenBuffers(1, &id);
			if (!id) { wvbo_failed = qtrue; break; }
			wvboBindBuffer(GL_ARRAY_BUFFER, id);
			wvboBufferData(GL_ARRAY_BUFFER, groupVerts * WVBO_STRIDE, verts, GL_STATIC_DRAW);
			wvboBindBuffer(GL_ARRAY_BUFFER, 0);
			wvbo_groups[wvbo_numGroups].vbo = id;
			wvbo_groups[wvbo_numGroups].numVerts = groupVerts;
			wvbo_numGroups++;
			groupVerts = 0;
		}
		if (!face || groupVerts + face->numPoints > WVBO_GROUPVERTS) continue;
		{
			int v, n, base = groupVerts;
			const int *srcIdx = (const int *)((byte *)face + face->ofsIndices);
			unsigned short *dstIdx = (unsigned short *)ri.Hunk_Alloc(face->numIndices * sizeof(unsigned short), h_low);
			wvboSurfRef_t *ref = &wvbo_refs[wvbo_numRefs++];
			unsigned int h = WVBO_HashPtr(face);

			for (v = 0; v < face->numPoints; v++) {
				const float *p = face->points[v];
				byte *dst = verts + (base + v) * WVBO_STRIDE;
				const byte *c = (const byte *)&p[7];
				byte *o = dst + WVBO_OFS_RGBA;
				Com_Memcpy(dst, p, 3 * sizeof(float));
				Com_Memcpy(dst + WVBO_OFS_ST, &p[3], 2 * sizeof(float));
				Com_Memcpy(dst + WVBO_OFS_LM, &p[5], 2 * sizeof(float));
				if (buildSt->rgbGen == CGEN_IDENTITY) {
					o[0] = o[1] = o[2] = o[3] = 255;
				} else if (buildSt->rgbGen == CGEN_IDENTITY_LIGHTING) {
					o[0] = o[1] = o[2] = tr.identityLightByte; o[3] = 255;
				} else if (list[i].vertexLit && !r_fullbright->integer) {
					o[0] = (byte)((c[0] * 255) >> 8);
					o[1] = (byte)((c[1] * 255) >> 8);
					o[2] = (byte)((c[2] * 255) >> 8);
					o[3] = c[3];
				} else if (list[i].vertexLit) {
					o[0] = o[1] = o[2] = 255; o[3] = c[3];
				} else {
					Com_Memcpy(o, c, 4);
				}
			}
			for (n = 0; n < face->numIndices; n++) dstIdx[n] = (unsigned short)(base + srcIdx[n]);
			ref->face = face; ref->group = wvbo_numGroups; ref->numIndices = face->numIndices; ref->indices = dstIdx;
			ref->next = wvbo_hash[h]; wvbo_hash[h] = ref;
			groupVerts += face->numPoints; resident++; totalVerts += face->numPoints; totalIdx += face->numIndices;
		}
	}
	if (wvbo_numGroups > 0) {
		wvboGenBuffers(1, &wvbo_ibo);
		if (wvbo_ibo) {
			wvboBindBuffer(GL_ELEMENT_ARRAY_BUFFER, wvbo_ibo);
			wvboBufferData(GL_ELEMENT_ARRAY_BUFFER, WVBO_MAXIDX * sizeof(unsigned short), NULL, GL_DYNAMIC_DRAW);
			wvboBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
		} else {
			wvbo_failed = qtrue;
		}
	}
	ri.Free(verts); ri.Free(list);
	ri.Printf(PRINT_ALL, "r_worldVBO: %i/%i surfaces resident (%i verts, %i tris, %i groups)\n",
		resident, world->numsurfaces, totalVerts, totalIdx / 3, wvbo_numGroups);
}

qboolean R_WorldVBO_Surface(surfaceType_t *surface, shader_t *shader, int fogNum, int dlighted) {
	const wvboSurfRef_t *ref;
	(void)shader;
	if (!r_worldVBO || !r_worldVBO->integer || wvbo_failed || wvbo_numGroups == 0) return qfalse;
	if (!surface || *surface != SF_FACE || fogNum != 0 || dlighted != 0) return qfalse;
	ref = WVBO_FindRef((const srfSurfaceFace_t *)surface);
	if (!ref || wvbo_numIdx + ref->numIndices > WVBO_MAXIDX) return qfalse;
	if (wvbo_curGroup >= 0 && wvbo_curGroup != ref->group) return qfalse;
	wvbo_curGroup = ref->group;
	Com_Memcpy(wvbo_idx + wvbo_numIdx, ref->indices, ref->numIndices * sizeof(unsigned short));
	wvbo_numIdx += ref->numIndices;
	return qtrue;
}

void R_WorldVBO_Flush(shader_t *shader) {
	const shaderStage_t *st;
	qboolean hasLightmap;
	if (!wvbo_numIdx || !shader || !wvbo_ibo || wvbo_curGroup < 0 || wvbo_curGroup >= wvbo_numGroups) {
		wvbo_numIdx = 0; wvbo_curGroup = -1; return;
	}
	st = shader->stages[0];
	hasLightmap = (st->bundle[1].image[0] != NULL);
	GL_Cull(shader->cullType);
	GL_State(st->stateBits);

	wvboBindBuffer(GL_ARRAY_BUFFER, wvbo_groups[wvbo_curGroup].vbo);
	qglEnableClientState(GL_VERTEX_ARRAY);
	qglVertexPointer(3, GL_FLOAT, WVBO_STRIDE, (const void *)0);
	qglEnableClientState(GL_COLOR_ARRAY);
	qglColorPointer(4, GL_UNSIGNED_BYTE, WVBO_STRIDE, (const void *)WVBO_OFS_RGBA);

	GL_SelectTexture(0);
	qglEnable(GL_TEXTURE_2D);
	GL_Bind(st->bundle[0].image[0]);
	qglEnableClientState(GL_TEXTURE_COORD_ARRAY);
	qglTexCoordPointer(2, GL_FLOAT, WVBO_STRIDE, (const void *)WVBO_OFS_ST);

	if (hasLightmap) {
		GL_SelectTexture(1);
		qglEnable(GL_TEXTURE_2D);
		GL_TexEnv(r_lightmap->integer ? GL_REPLACE : shader->multitextureEnv);
		GL_Bind(st->bundle[1].image[0]);
		qglEnableClientState(GL_TEXTURE_COORD_ARRAY);
		qglTexCoordPointer(2, GL_FLOAT, WVBO_STRIDE, (const void *)WVBO_OFS_LM);
	}

	wvboBindBuffer(GL_ELEMENT_ARRAY_BUFFER, wvbo_ibo);
	wvboBufferData(GL_ELEMENT_ARRAY_BUFFER, wvbo_numIdx * sizeof(unsigned short), wvbo_idx, GL_DYNAMIC_DRAW);
	qglDrawElements(GL_TRIANGLES, wvbo_numIdx, GL_UNSIGNED_SHORT, (const void *)0);
	backEnd.pc.c_totalIndexes += wvbo_numIdx;

	wvboBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	wvboBindBuffer(GL_ARRAY_BUFFER, 0);
	if (hasLightmap) {
		qglTexCoordPointer(2, GL_FLOAT, 0, tess.svars.texcoords[1]);
		qglDisableClientState(GL_TEXTURE_COORD_ARRAY);
		qglDisable(GL_TEXTURE_2D);
		GL_SelectTexture(0);
	}
	qglTexCoordPointer(2, GL_FLOAT, 0, tess.svars.texcoords[0]);
	qglColorPointer(4, GL_UNSIGNED_BYTE, 0, tess.svars.colors);
	qglVertexPointer(3, GL_FLOAT, 16, tess.xyz);
	wvbo_numIdx = 0; wvbo_curGroup = -1;
}

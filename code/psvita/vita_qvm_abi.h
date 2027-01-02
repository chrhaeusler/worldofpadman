#ifndef VITA_QVM_ABI_H
#define VITA_QVM_ABI_H

typedef struct {
	char renderer_string[MAX_STRING_CHARS];
	char vendor_string[MAX_STRING_CHARS];
	char version_string[MAX_STRING_CHARS];
	char extensions_string[BIG_INFO_STRING];
	int maxTextureSize;
	int numTextureUnits;
	int colorBits, depthBits, stencilBits;
	int driverType;
	int hardwareType;
	int deviceSupportsGamma;
	int textureCompression;
	int textureEnvAddAvailable;
	int vidWidth, vidHeight;
	float windowAspect;
	int displayFrequency;
	int isFullscreen;
	int stereoEnabled;
	int smpActive;
	int textureFilterAnisotropic;
	int haveClampToEdge;
	int maxAnisotropy;
	float displayAspect;
} vita_qvm_glconfig_t;

typedef struct {
	int reType;
	int renderfx;
	qhandle_t hModel;
	vec3_t lightingOrigin;
	float shadowPlane;
	vec3_t axis[3];
	int nonNormalizedAxes;
	float origin[3];
	int frame;
	float oldorigin[3];
	int oldframe;
	float backlerp;
	int skinNum;
	qhandle_t customSkin;
	qhandle_t customShader;
	byte shaderRGBA[4];
	float shaderTexCoord[2];
	float shaderTime;
	float radius;
	float rotation;
} vita_qvm_refEntity_t;

typedef struct {
	int trType;
	int trTime;
	int trDuration;
	vec3_t trBase;
	vec3_t trDelta;
} vita_qvm_trajectory_t;

typedef struct {
	int number;
	int eType;
	int eFlags;
	vita_qvm_trajectory_t pos;
	vita_qvm_trajectory_t apos;
	int time;
	int time2;
	vec3_t origin;
	vec3_t origin2;
	vec3_t angles;
	vec3_t angles2;
	int otherEntityNum;
	int otherEntityNum2;
	int groundEntityNum;
	int constantLight;
	int loopSound;
	int modelindex;
	int modelindex2;
	int clientNum;
	int frame;
	int solid;
	int event;
	int eventParm;
	int powerups;
	int weapon;
	int legsAnim;
	int torsoAnim;
	int generic1;
} vita_qvm_entityState_t;

typedef struct {
	int snapFlags;
	int ping;
	int serverTime;
	byte areamask[MAX_MAP_AREA_BYTES];
	playerState_t ps;
	int numEntities;
	vita_qvm_entityState_t entities[MAX_ENTITIES_IN_SNAPSHOT];
	int numServerCommands;
	int serverCommandSequence;
} vita_qvm_snapshot_t;

typedef struct {
	int allsolid;
	int startsolid;
	float fraction;
	vec3_t endpos;
	cplane_t plane;
	int surfaceFlags;
	int contents;
	int entityNum;
} vita_qvm_trace_t;

#define VITA_QVM_STATIC_ASSERT(cond, msg) typedef char static_assert_##msg[(cond) ? 1 : -1]
VITA_QVM_STATIC_ASSERT(sizeof(vita_qvm_glconfig_t) == 11348, glconfig_size);
VITA_QVM_STATIC_ASSERT(sizeof(vita_qvm_refEntity_t) == 140, refentity_size);
VITA_QVM_STATIC_ASSERT(sizeof(vita_qvm_entityState_t) == 208, entitystate_size);
VITA_QVM_STATIC_ASSERT(sizeof(vita_qvm_trace_t) == 56, trace_size);

static ID_INLINE void Vita_QVM_WriteGlconfig(void *dst, const glconfig_t *src) {
	vita_qvm_glconfig_t q;
	Com_Memcpy(q.renderer_string, src->renderer_string, sizeof(q.renderer_string));
	Com_Memcpy(q.vendor_string, src->vendor_string, sizeof(q.vendor_string));
	Com_Memcpy(q.version_string, src->version_string, sizeof(q.version_string));
	Com_Memcpy(q.extensions_string, src->extensions_string, sizeof(q.extensions_string));
	q.maxTextureSize = src->maxTextureSize;
	q.numTextureUnits = src->numTextureUnits;
	q.colorBits = src->colorBits;
	q.depthBits = src->depthBits;
	q.stencilBits = src->stencilBits;
	q.driverType = (int)src->driverType;
	q.hardwareType = (int)src->hardwareType;
	q.deviceSupportsGamma = (int)src->deviceSupportsGamma;
	q.textureCompression = (int)src->textureCompression;
	q.textureEnvAddAvailable = (int)src->textureEnvAddAvailable;
	q.vidWidth = src->vidWidth;
	q.vidHeight = src->vidHeight;
	q.windowAspect = src->windowAspect;
	q.displayFrequency = src->displayFrequency;
	q.isFullscreen = (int)src->isFullscreen;
	q.stereoEnabled = (int)src->stereoEnabled;
	q.smpActive = (int)src->smpActive;
	q.textureFilterAnisotropic = (int)src->textureFilterAnisotropic;
	q.haveClampToEdge = (int)src->haveClampToEdge;
	q.maxAnisotropy = src->maxAnisotropy;
	q.displayAspect = src->displayAspect;
	Com_Memcpy(dst, &q, sizeof(q));
}

static ID_INLINE void Vita_QVM_ReadRefEntity(refEntity_t *dst, const void *src) {
	vita_qvm_refEntity_t q;
	Com_Memcpy(&q, src, sizeof(q));
	dst->reType = (refEntityType_t)q.reType;
	dst->renderfx = q.renderfx;
	dst->hModel = q.hModel;
	VectorCopy(q.lightingOrigin, dst->lightingOrigin);
	dst->shadowPlane = q.shadowPlane;
	VectorCopy(q.axis[0], dst->axis[0]);
	VectorCopy(q.axis[1], dst->axis[1]);
	VectorCopy(q.axis[2], dst->axis[2]);
	dst->nonNormalizedAxes = (qboolean)q.nonNormalizedAxes;
	VectorCopy(q.origin, dst->origin);
	dst->frame = q.frame;
	VectorCopy(q.oldorigin, dst->oldorigin);
	dst->oldframe = q.oldframe;
	dst->backlerp = q.backlerp;
	dst->skinNum = q.skinNum;
	dst->customSkin = q.customSkin;
	dst->customShader = q.customShader;
	Com_Memcpy(dst->shaderRGBA, q.shaderRGBA, sizeof(dst->shaderRGBA));
	dst->shaderTexCoord[0] = q.shaderTexCoord[0];
	dst->shaderTexCoord[1] = q.shaderTexCoord[1];
	dst->shaderTime = q.shaderTime;
	dst->radius = q.radius;
	dst->rotation = q.rotation;
}

static ID_INLINE void Vita_QVM_WriteSnapshot(void *dst, const snapshot_t *src) {
	vita_qvm_snapshot_t q;
	int i, count = src->numEntities;
	if (count > MAX_ENTITIES_IN_SNAPSHOT) count = MAX_ENTITIES_IN_SNAPSHOT;
	q.snapFlags = src->snapFlags;
	q.ping = src->ping;
	q.serverTime = src->serverTime;
	Com_Memcpy(q.areamask, src->areamask, sizeof(q.areamask));
	q.ps = src->ps;
	q.numEntities = src->numEntities;
	for (i = 0; i < count; i++) {
		const entityState_t *se = &src->entities[i];
		vita_qvm_entityState_t *de = &q.entities[i];
		de->number = se->number; de->eType = se->eType; de->eFlags = se->eFlags;
		de->pos.trType = (int)se->pos.trType; de->pos.trTime = se->pos.trTime; de->pos.trDuration = se->pos.trDuration;
		VectorCopy(se->pos.trBase, de->pos.trBase); VectorCopy(se->pos.trDelta, de->pos.trDelta);
		de->apos.trType = (int)se->apos.trType; de->apos.trTime = se->apos.trTime; de->apos.trDuration = se->apos.trDuration;
		VectorCopy(se->apos.trBase, de->apos.trBase); VectorCopy(se->apos.trDelta, de->apos.trDelta);
		de->time = se->time; de->time2 = se->time2;
		VectorCopy(se->origin, de->origin); VectorCopy(se->origin2, de->origin2);
		VectorCopy(se->angles, de->angles); VectorCopy(se->angles2, de->angles2);
		de->otherEntityNum = se->otherEntityNum; de->otherEntityNum2 = se->otherEntityNum2;
		de->groundEntityNum = se->groundEntityNum; de->constantLight = se->constantLight;
		de->loopSound = se->loopSound; de->modelindex = se->modelindex; de->modelindex2 = se->modelindex2;
		de->clientNum = se->clientNum; de->frame = se->frame; de->solid = se->solid;
		de->event = se->event; de->eventParm = se->eventParm;
		de->powerups = se->powerups; de->weapon = se->weapon;
		de->legsAnim = se->legsAnim; de->torsoAnim = se->torsoAnim; de->generic1 = se->generic1;
	}
	q.numServerCommands = src->numServerCommands;
	q.serverCommandSequence = src->serverCommandSequence;
	Com_Memcpy(dst, &q, sizeof(q));
}

static ID_INLINE void Vita_QVM_WriteTrace(void *dst, const trace_t *src) {
	vita_qvm_trace_t q;
	q.allsolid = (int)src->allsolid;
	q.startsolid = (int)src->startsolid;
	q.fraction = src->fraction;
	VectorCopy(src->endpos, q.endpos);
	q.plane = src->plane;
	q.surfaceFlags = src->surfaceFlags;
	q.contents = src->contents;
	q.entityNum = src->entityNum;
	Com_Memcpy(dst, &q, sizeof(q));
}

#endif

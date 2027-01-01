#include <vitaGL.h>
#include "../renderergl1/tr_local.h"

int qglMajorVersion = 1, qglMinorVersion = 5, qglesMajorVersion = 0, qglesMinorVersion = 0;
#define GLE(ret, name, ...) name##proc *qgl##name;
QGL_1_1_PROCS;
QGL_1_1_FIXED_FUNCTION_PROCS;
QGL_DESKTOP_1_1_PROCS;
QGL_DESKTOP_1_1_FIXED_FUNCTION_PROCS;
#undef GLE
void (APIENTRYP qglActiveTextureARB)(GLenum texture);
void (APIENTRYP qglClientActiveTextureARB)(GLenum texture);
void (APIENTRYP qglMultiTexCoord2fARB)(GLenum target, GLfloat s, GLfloat t);
void (APIENTRYP qglLockArraysEXT)(GLint first, GLsizei count);
void (APIENTRYP qglUnlockArraysEXT)(void);
const GLubyte *(APIENTRYP qglGetStringi)(GLenum name, GLuint index);

static void APIENTRY stub_DrawBuffer(GLenum m) { (void)m; }
static void APIENTRY stub_ArrayElement(GLint i) { (void)i; }
static void APIENTRY stub_LockArraysEXT(GLint first, GLsizei count) { (void)first; (void)count; }
static void APIENTRY stub_UnlockArraysEXT(void) {}
static void APIENTRY stub_ClipPlane(GLenum p, const GLdouble *e) { (void)p; (void)e; }
static void APIENTRY stub_Color4ubv(const GLubyte *v) { glColor4ub(v[0], v[1], v[2], v[3]); }
static void APIENTRY stub_MultiTexCoord2f(GLenum t, GLfloat s, GLfloat u) { (void)t; glTexCoord2f(s, u); }

int g_vitaActiveBackEnd = 0;
int g_vitaRendBackEnd = 0;
SceUID g_vitaRendThreadId = -1;
SceUID g_vitaRendMutexIn = -1;
SceUID g_vitaRendMutexOut = -1;
static qboolean s_vitaGlInited = qfalse;
extern int Vita_RenderThread(unsigned int argc, void *argv);

void Vita_SyncRenderThread(void) {
	if (g_vitaRendMutexOut >= 0 && sceKernelGetThreadId() != g_vitaRendThreadId) {
		sceKernelWaitSema(g_vitaRendMutexOut, 1, NULL);
		sceKernelSignalSema(g_vitaRendMutexOut, 1);
	}
}

void GLimp_Init(qboolean fixedFunction) {
	(void)fixedFunction;
	if (!s_vitaGlInited) {
		ri.Printf(PRINT_ALL, "Initializing vitaGL SMP (960x544)...\n");
		g_vitaRendMutexIn = sceKernelCreateSema("wop_rend_in", 0, 0, 1, NULL);
		g_vitaRendMutexOut = sceKernelCreateSema("wop_rend_out", 0, 0, 1, NULL);
		SceUID thid = sceKernelCreateThread("WoPRenderThread", Vita_RenderThread, 0x10000102, 0x40000, 0, SCE_KERNEL_CPU_MASK_USER_2, NULL);
		sceKernelStartThread(thid, 0, NULL);
		sceKernelWaitSema(g_vitaRendMutexOut, 1, NULL);
		sceKernelSignalSema(g_vitaRendMutexOut, 1);
		s_vitaGlInited = qtrue;
	}
	ri.Malloc = (void *(*)(int))malloc;
	ri.Free = free;
	qglAlphaFunc = glAlphaFunc; qglArrayElement = stub_ArrayElement; qglBegin = glBegin;
	qglBindTexture = glBindTexture; qglBlendFunc = glBlendFunc; qglClear = glClear;
	qglClearColor = glClearColor; qglClearDepth = glClearDepth; qglClearStencil = glClearStencil;
	qglClipPlane = stub_ClipPlane; qglColor3f = glColor3f; qglColor4f = glColor4f;
	qglColor4ubv = stub_Color4ubv; qglColorMask = glColorMask; qglColorPointer = glColorPointer;
	qglCopyTexSubImage2D = glCopyTexSubImage2D; qglCullFace = glCullFace; qglDeleteTextures = glDeleteTextures;
	qglDepthFunc = glDepthFunc; qglDepthMask = glDepthMask; qglDepthRange = glDepthRange;
	qglDisable = glDisable; qglDisableClientState = glDisableClientState; qglDrawArrays = glDrawArrays;
	qglDrawBuffer = stub_DrawBuffer; qglDrawElements = glDrawElements; qglEnable = glEnable;
	qglEnableClientState = glEnableClientState; qglEnd = glEnd; qglFinish = glFinish;
	qglFlush = glFlush; qglGenTextures = glGenTextures; qglGetBooleanv = glGetBooleanv;
	qglGetError = glGetError; qglGetIntegerv = glGetIntegerv; qglGetString = glGetString;
	qglLineWidth = glLineWidth; qglLoadIdentity = glLoadIdentity; qglLoadMatrixf = glLoadMatrixf;
	qglMatrixMode = glMatrixMode; qglOrtho = glOrtho; qglPolygonMode = glPolygonMode;
	qglPolygonOffset = glPolygonOffset; qglPopMatrix = glPopMatrix; qglPushMatrix = glPushMatrix;
	qglReadPixels = glReadPixels; qglScissor = glScissor; qglShadeModel = glShadeModel;
	qglStencilFunc = glStencilFunc; qglStencilMask = glStencilMask; qglStencilOp = glStencilOp;
	qglTexCoord2f = glTexCoord2f; qglTexCoord2fv = (TexCoord2fvproc *)glTexCoord2fv; qglTexCoordPointer = glTexCoordPointer;
	qglTexEnvf = glTexEnvf;  qglTexImage2D = glTexImage2D;
	qglTexParameterf = glTexParameterf; qglTexParameteri = glTexParameteri; qglTexSubImage2D = glTexSubImage2D;
	qglTranslatef = glTranslatef; qglVertex2f = glVertex2f; qglVertex3f = glVertex3f;
	qglVertex3fv = glVertex3fv; qglVertexPointer = glVertexPointer; qglViewport = glViewport;
	qglActiveTextureARB = glActiveTexture; qglClientActiveTextureARB = glClientActiveTexture;
	qglMultiTexCoord2fARB = stub_MultiTexCoord2f;
	qglLockArraysEXT = stub_LockArraysEXT;
	qglUnlockArraysEXT = stub_UnlockArraysEXT;
	glConfig.vidWidth = 960; glConfig.vidHeight = 544; glConfig.windowAspect = 960.0f / 544.0f;
	glConfig.colorBits = 32; glConfig.depthBits = 24; glConfig.stencilBits = 8;
	glConfig.isFullscreen = qtrue; glConfig.stereoEnabled = qfalse; glConfig.smpActive = qfalse;
	glConfig.driverType = GLDRV_ICD; glConfig.hardwareType = GLHW_GENERIC;
	glConfig.textureCompression = TC_S3TC_ARB; glConfig.maxTextureSize = 2048; glConfig.numTextureUnits = 2;
	Q_strncpyz(glConfig.vendor_string, (const char *)qglGetString(GL_VENDOR), sizeof(glConfig.vendor_string));
	Q_strncpyz(glConfig.renderer_string, (const char *)qglGetString(GL_RENDERER), sizeof(glConfig.renderer_string));
	Q_strncpyz(glConfig.version_string, (const char *)qglGetString(GL_VERSION), sizeof(glConfig.version_string));
	Q_strncpyz(glConfig.extensions_string, (const char *)qglGetString(GL_EXTENSIONS), sizeof(glConfig.extensions_string));
	qglClearColor(0.0f, 0.0f, 0.0f, 1.0f); qglClear(GL_COLOR_BUFFER_BIT); vglSwapBuffers(GL_FALSE);
}
void GLimp_Shutdown(void) {}
void GLimp_EndFrame(void) {
	/* Only force VSync in 2D-only screens (menus/loading); in-game frames end with 2D HUD draws (projection2D=1)
	   and would otherwise quantize 34-49ms frames down to a hard 20.0 FPS VBlank lock. */
	qboolean vsync = (r_swapInterval && r_swapInterval->integer != 0);
	int swT0 = Sys_Milliseconds();
	vglSwapBuffers(vsync ? GL_TRUE : GL_FALSE);
	{ extern int g_vitaSwapMs; g_vitaSwapMs = Sys_Milliseconds() - swT0; }
}
void GLimp_SetGamma(unsigned char red[256], unsigned char green[256], unsigned char blue[256]) { (void)red; (void)green; (void)blue; }
void GLimp_Minimize(void) {}
void GLimp_LogComment(const char *comment) { (void)comment; }

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <vitasdk.h>
#include "../qcommon/q_shared.h"
#include "../qcommon/qcommon.h"
#include "../client/client.h"
#include "../sys/sys_local.h"
#include "psvita_local.h"

int _newlib_heap_size_user = 256 * 1024 * 1024;
unsigned int sceUserMainThreadStackSize = 4 * 1024 * 1024;
static FILE *s_vitaLogFile = NULL;
static qboolean sys_exiting = qfalse;

void PSVita_LogWrite(const char *msg) {
	if (!msg || !msg[0]) return;
	sceClibPrintf("%s", msg);
	if (s_vitaLogFile) { fputs(msg, s_vitaLogFile); fflush(s_vitaLogFile); }
}
void Q_NORETURN Sys_Exit(int code) {
	PSVita_LogWrite(va("[WoP] Sys_Exit(%d)\n", code));
	if (s_vitaLogFile) { fclose(s_vitaLogFile); s_vitaLogFile = NULL; }
	sceKernelExitProcess(code);
	for (;;) sceKernelDelayThread(100000);
}
void Q_NORETURN Sys_Quit(void) {
	if (!sys_exiting) {
		sys_exiting = qtrue; PSVita_NetShutdown(); NET_Shutdown();
		if (com_cl_running && com_cl_running->integer) CL_Shutdown("", qtrue, qtrue);
	}
	Sys_Exit(0);
}
void Sys_Init(void) {
	SceAppUtilInitParam ip; SceAppUtilBootParam bp; char name[SCE_SYSTEM_PARAM_USERNAME_MAXSIZE];
	memset(&ip, 0, sizeof(ip)); memset(&bp, 0, sizeof(bp)); memset(name, 0, sizeof(name));
	Cvar_Set("arch", OS_STRING " " ARCH_STRING);
	if (sceAppUtilInit(&ip, &bp) >= 0 && sceAppUtilSystemParamGetString(SCE_SYSTEM_PARAM_ID_USERNAME, (SceChar8 *)name, sizeof(name)) >= 0 && name[0]) {
		Cvar_Set("username", name); Cvar_Get("name", name, CVAR_USERINFO | CVAR_ARCHIVE);
	} else Cvar_Set("username", "Padman");
}
void Q_NORETURN QDECL Sys_Error(const char *fmt, ...) {
	va_list ap; char text[1024]; va_start(ap, fmt); Q_vsnprintf(text, sizeof(text), fmt, ap); va_end(ap);
	PSVita_LogWrite(va("[WoP] Sys_Error: %s\n", text)); sceKernelDelayThread(300000); Sys_Exit(1);
}
void Sys_ErrorDialog(const char *e) { PSVita_LogWrite(va("[WoP] ERROR: %s\n", e)); }
void Sys_Print(const char *m) { PSVita_LogWrite(m); }
void Sys_AnsiColorPrint(const char *m) { Sys_Print(m); }
void QDECL Sys_SetStatus(const char *f, ...) { (void)f; }
char *Sys_ConsoleInput(void) { return NULL; }
char *Sys_GetClipboardData(void) { return NULL; }
void Sys_SendKeyEvents(void) {}
void Sys_Sleep(int ms) { if (ms > 0) sceKernelDelayThread((uint32_t)ms * 1000u); }
qboolean Sys_LowPhysicalMemory(void) { return qtrue; }
void Sys_BeginProfiling(void) {}
void Sys_PlatformInit(void) {}
void Sys_PlatformExit(void) {}
void Q_NORETURN Sys_SigHandler(int s) { (void)s; Sys_Quit(); }
int Sys_PID(void) { return sceKernelGetProcessId(); }
qboolean Sys_PIDIsRunning(int p) { (void)p; return qtrue; }
const char *Sys_BinaryPath(void) { return "ux0:data/wop"; }
const char *Sys_BinaryPathRelative(const char *r) { return va("ux0:data/wop/%s", r); }
const char *Sys_DefaultBasePath(void) { return "ux0:data/wop"; }
const char *Sys_DefaultAppPath(void) { return "ux0:data/wop"; }
const char *Sys_DefaultInstallPath(void) { return "ux0:data/wop"; }
char *Sys_GogPath(void) { static char e[] = ""; return e; }
qboolean Sys_DllExtension(const char *n) { (void)n; return qfalse; }
void Sys_UnloadDll(void *h) { (void)h; }
FILE *Sys_Mkfifo(const char *p) { (void)p; return NULL; }
void Sys_InitPIDFile(const char *g) { (void)g; }
void Sys_RemovePIDFile(const char *g) { (void)g; }
cpuFeatures_t Sys_GetProcessorFeatures(void) { return 0; }
void Sys_SetEnv(const char *n, const char *v) { (void)n; (void)v; }
void Sys_GLimpSafeInit(void) {}
void Sys_GLimpInit(void) {}
void DISCORD_Init(void) {}
void DISCORD_Close(void) {}
void DISCORD_EnqueueMessage(const char *m) { (void)m; }
void HTTP_Init(void) {}
void HTTP_SetTimeouts(int c, int t) { (void)c; (void)t; }
void HTTP_Close(void) {}
int main(int argc, char **argv) {
	static char cmdline[1024] = "+set fs_basepath ux0:data/wop +set fs_homepath ux0:data/wop +set com_basegame wop +set vm_game 0 +set vm_cgame 0 +set vm_ui 0 +set s_initsound 1 +set s_khz 48 +set com_hunkMegs 88 +set com_zoneMegs 48 +set r_picmip 2 +set com_soundMegs 16 +set com_introplayed 1 +set sv_pure 0 +set r_mode -1 +set r_customwidth 960 +set r_customheight 544 +set r_fastsky 0 +set r_drawSun 0 +set r_flares 0 +set r_lodCurveError 1000 +set con_scale 2 +set cg_deferPlayers 0 +set bot_minplayers 5 +set g_spSkill 2 +set bot_nochat 0 +set cl_allowDownload 1 +set cl_aimAssist 1 +set sv_hostname Vita-Server +set com_maxfps 60 +set r_swapInterval 0 +set bot_thinktime 350 +set r_lodscale 2 +set r_lodbias 1";
	(void)argc; (void)argv;
	{ extern int sceAppMgrGrowMemory(SceSize size, int killMiniApps); sceAppMgrGrowMemory(16 * 1024 * 1024, 1); }
	scePowerSetArmClockFrequency(500); scePowerSetBusClockFrequency(222); scePowerSetGpuClockFrequency(222); scePowerSetGpuXbarClockFrequency(166);
	sceIoMkdir("ux0:data/wop", 0777);
	s_vitaLogFile = fopen("ux0:data/wop/vita.log", "w");
	if (s_vitaLogFile) setvbuf(s_vitaLogFile, NULL, _IONBF, 0);
	PSVita_LogWrite("[WoP] PS Vita boot start\n");
	Sys_PlatformInit(); PSVita_NetInit(); Com_Init(cmdline);
	Cvar_Set("com_maxfps", "60");
	Cvar_Set("r_swapInterval", "0");
	{ extern void IN_Init(void *); IN_Init(NULL); }
	Cvar_Set("vm_game", "0"); Cvar_Set("vm_cgame", "0"); Cvar_Set("vm_ui", "0"); Cvar_Set("r_texturebits", "0");
	{ SceAppUtilInitParam ip; SceAppUtilBootParam bp; char uname[SCE_SYSTEM_PARAM_USERNAME_MAXSIZE]; memset(&ip, 0, sizeof(ip)); memset(&bp, 0, sizeof(bp)); memset(uname, 0, sizeof(uname)); sceAppUtilInit(&ip, &bp); if (!Q_stricmp(Cvar_VariableString("name"), "UnnamedPlayer")) { if (sceAppUtilSystemParamGetString(SCE_SYSTEM_PARAM_ID_USERNAME, (SceChar8 *)uname, sizeof(uname)) >= 0 && uname[0]) Cvar_Set("name", uname); else Cvar_Set("name", "Vita-Player"); } }
	NET_Init();
	while (1) Com_Frame();
	Sys_Quit(); return 0;
}


#ifndef PSVITA_LOCAL_H
#define PSVITA_LOCAL_H
#include "../qcommon/q_shared.h"
#include "../qcommon/qcommon.h"
#include <sys/select.h>
void PSVita_LogWrite(const char *msg);
void PSVita_NetInit(void);
void PSVita_NetShutdown(void);
void Q_NORETURN Sys_Exit(int code);
void QDECL Sys_SetStatus(const char *f, ...);
void Sys_SendKeyEvents(void);
void Sys_BeginProfiling(void);
const char *Sys_DefaultBasePath(void);
void DISCORD_Init(void);
void DISCORD_Close(void);
void DISCORD_EnqueueMessage(const char *m);
void HTTP_Init(void);
void HTTP_SetTimeouts(int c, int t);
void HTTP_Close(void);
char *NET_ErrorString(void);
qboolean Sys_StringToAdr(const char *s, netadr_t *a, netadrtype_t family);
qboolean NET_GetPacket(netadr_t *net_from, msg_t *net_message, fd_set *fdr);
#endif

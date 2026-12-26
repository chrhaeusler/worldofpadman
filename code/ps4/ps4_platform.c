#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <sys/time.h>
#include <orbis/libkernel.h>
#include <orbis/_types/pad.h>
#include <orbis/_types/audio_out.h>
#include "../playstation/ps_platform.h"
#include "../qcommon/q_shared.h"
#include "../qcommon/qcommon.h"

void platform_init(const char *title_name) { (void)title_name; }

void say(const char *format, ...) {
	va_list ap;
	va_start(ap, format);
	vprintf(format, ap);
	va_end(ap);
	printf("\n");
	fflush(stdout);
}

double now_seconds(void) {
	struct timeval tv;
	gettimeofday(&tv, NULL);
	return (double)tv.tv_sec + (double)tv.tv_usec * 1e-6;
}

static int (*p_sceUserServiceInitialize)(void *param);
static int (*p_sceUserServiceGetInitialUser)(int *userId);
static int (*p_sceUserServiceGetUserName)(int userId, char *userName, const size_t size);

static int ps4_get_user(void) {
	static int loaded;
	int userId = -1;
	if (!loaded) {
		const char *sw = sceKernelGetFsSandboxRandomWord();
		char path[256];
		int hUser;
		loaded = 1;
		snprintf(path, sizeof(path), "/%s/common/lib/libSceUserService.sprx", sw ? sw : "system");
		hUser = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, NULL);
		if (hUser >= 0) {
			sceKernelDlsym(hUser, "sceUserServiceInitialize", (void **)&p_sceUserServiceInitialize);
			sceKernelDlsym(hUser, "sceUserServiceGetInitialUser", (void **)&p_sceUserServiceGetInitialUser);
			sceKernelDlsym(hUser, "sceUserServiceGetUserName", (void **)&p_sceUserServiceGetUserName);
		}
		if (p_sceUserServiceInitialize) p_sceUserServiceInitialize(NULL);
	}
	if (p_sceUserServiceGetInitialUser) p_sceUserServiceGetInitialUser(&userId);
	return userId;
}

static int (*p_scePadInit)(void);
static int (*p_scePadOpen)(int userID, int type, int index, void *param);
static int (*p_scePadReadState)(int handle, OrbisPadData *data);
static int (*p_scePadSetLightBar)(int handle, OrbisPadColor *inputColor);
static int (*p_scePadResetLightBar)(int handle);
static int (*p_scePadSetVibration)(int handle, const OrbisPadVibeParam *param);

static int s_padHandle = -1;
static uint32_t s_prevButtons = 0;
static union { OrbisPadData data; uint8_t pad[256]; } s_padBuf;

static float NormStick(uint8_t v) {
	float f = ((float)v - 128.0f) / 127.0f;
	return f < -1.0f ? -1.0f : (f > 1.0f ? 1.0f : f);
}

bool pad_open(void) {
	const char *sw = sceKernelGetFsSandboxRandomWord();
	char path[256];
	int hPad, userId;
	if (s_padHandle >= 0) return true;
	snprintf(path, sizeof(path), "/%s/common/lib/libScePad.sprx", sw ? sw : "system");
	hPad = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, NULL);
	if (hPad < 0) return false;
	sceKernelDlsym(hPad, "scePadInit", (void **)&p_scePadInit);
	sceKernelDlsym(hPad, "scePadOpen", (void **)&p_scePadOpen);
	sceKernelDlsym(hPad, "scePadReadState", (void **)&p_scePadReadState);
	sceKernelDlsym(hPad, "scePadSetLightBar", (void **)&p_scePadSetLightBar);
	sceKernelDlsym(hPad, "scePadResetLightBar", (void **)&p_scePadResetLightBar);
	sceKernelDlsym(hPad, "scePadSetVibration", (void **)&p_scePadSetVibration);
	if (!p_scePadInit || !p_scePadOpen || !p_scePadReadState) return false;
	userId = ps4_get_user();
	p_scePadInit();
	s_padHandle = p_scePadOpen(userId, ORBIS_PAD_PORT_TYPE_STANDARD, 0, NULL);
	if (s_padHandle < 0 && userId != 1)
		s_padHandle = p_scePadOpen(1, ORBIS_PAD_PORT_TYPE_STANDARD, 0, NULL);
	if (s_padHandle >= 0 && p_sceUserServiceGetUserName) {
		char uname[32] = {0};
		if (p_sceUserServiceGetUserName(userId, uname, sizeof(uname)) == 0 && uname[0]) {
			const char *cur = Cvar_VariableString("name");
			if (!cur || !cur[0] || !Q_stricmp(cur, "Padman") || !Q_stricmp(cur, "UnnamedPlayer") || !Q_stricmp(cur, "PadPlayer") || !Q_stricmp(cur, "PS4-Player"))
				Cvar_Set("name", uname);
		}
	}
	return s_padHandle >= 0;
}

void pad_poll(struct pad *pad) {
	int rc;
	memset(pad, 0, sizeof(*pad));
	if (s_padHandle < 0 || !p_scePadReadState) return;
	memset(&s_padBuf, 0, sizeof(s_padBuf));
	rc = p_scePadReadState(s_padHandle, &s_padBuf.data);
	if (rc != 0 || !s_padBuf.data.connected) { s_prevButtons = 0; return; }
	pad->held    = s_padBuf.data.buttons;
	pad->pressed = s_padBuf.data.buttons & ~s_prevButtons;
	s_prevButtons = s_padBuf.data.buttons;
	pad->left_x  = NormStick(s_padBuf.data.leftStick.x);
	pad->left_y  = NormStick(s_padBuf.data.leftStick.y);
	pad->right_x = NormStick(s_padBuf.data.rightStick.x);
	pad->right_y = NormStick(s_padBuf.data.rightStick.y);
	pad->l2      = (float)s_padBuf.data.analogButtons.l2 / 255.0f;
	pad->r2      = (float)s_padBuf.data.analogButtons.r2 / 255.0f;
}

uint32_t pad_players(void) { return s_padHandle >= 0 ? 1u : 0u; }
bool pad_player(int player, struct pad *pad) { if (player == 0 && pad) { pad_poll(pad); return s_padHandle >= 0; } if (pad) memset(pad, 0, sizeof(*pad)); return false; }
int32_t pad_player_user(int player) { return player == 0 ? ps4_get_user() : -1; }
int pad_readings(const struct pad_reading **readings) { if (readings) *readings = NULL; return 0; }
int pad_player_readings(int player, const struct pad_reading **readings) { (void)player; if (readings) *readings = NULL; return 0; }

void pad_vibrate(float large, float small) {
	OrbisPadVibeParam vp;
	if (s_padHandle < 0 || !p_scePadSetVibration) return;
	vp.lgMotor = (uint8_t)((large < 0.0f ? 0.0f : (large > 1.0f ? 1.0f : large)) * 255.0f);
	vp.smMotor = (uint8_t)((small < 0.0f ? 0.0f : (small > 1.0f ? 1.0f : small)) * 255.0f);
	p_scePadSetVibration(s_padHandle, &vp);
}
void pad_player_vibrate(int player, float large, float small) { if (player == 0) pad_vibrate(large, small); }

void pad_light_bar(uint8_t r, uint8_t g, uint8_t b) {
	OrbisPadColor c = { r, g, b, 255 };
	if (s_padHandle >= 0 && p_scePadSetLightBar) p_scePadSetLightBar(s_padHandle, &c);
}
void pad_player_light_bar(int player, uint8_t r, uint8_t g, uint8_t b) { if (player == 0) pad_light_bar(r, g, b); }
void pad_player_reset_light_bar(int player) { (void)player; if (s_padHandle >= 0 && p_scePadResetLightBar) p_scePadResetLightBar(s_padHandle); }

#define MOUSE_INTERCEPTED 0x80000000u
#define MOUSE_READINGS 64
struct ps4_mouse_sample { uint64_t timestamp_us; uint8_t connected; uint8_t padding[3]; uint32_t buttons; int32_t x, y, wheel, tilt; uint8_t reserved[8]; };
_Static_assert(sizeof(struct ps4_mouse_sample) == 40, "mouse sample is 40 bytes");
static int32_t (*p_sceMouseInit)(void);
static int32_t (*p_sceMouseOpen)(int32_t userId, int32_t type, int32_t index, const void *param);
static int32_t (*p_sceMouseRead)(int32_t handle, void *samples, int32_t capacity);
static int32_t s_mouseHandle = -1;

bool mouse_open(void) {
	const char *sw = sceKernelGetFsSandboxRandomWord();
	char path[256];
	int hMouse, userId;
	if (s_mouseHandle >= 0) return true;
	snprintf(path, sizeof(path), "/%s/common/lib/libSceMouse.sprx", sw ? sw : "system");
	hMouse = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, NULL);
	if (hMouse < 0) return false;
	sceKernelDlsym(hMouse, "sceMouseInit", (void **)&p_sceMouseInit);
	sceKernelDlsym(hMouse, "sceMouseOpen", (void **)&p_sceMouseOpen);
	sceKernelDlsym(hMouse, "sceMouseRead", (void **)&p_sceMouseRead);
	if (!p_sceMouseInit || !p_sceMouseOpen || !p_sceMouseRead) return false;
	userId = ps4_get_user();
	p_sceMouseInit();
	s_mouseHandle = p_sceMouseOpen(userId, 0, 0, NULL);
	if (s_mouseHandle < 0 && userId != 1) s_mouseHandle = p_sceMouseOpen(1, 0, 0, NULL);
	return s_mouseHandle >= 0;
}

bool mouse_poll(struct mouse *mouse) {
	static struct ps4_mouse_sample samples[MOUSE_READINGS];
	static uint32_t held;
	static bool connected;
	bool taken = false;
	int count, i;
	memset(mouse, 0, sizeof(*mouse));
	if (s_mouseHandle < 0 || !p_sceMouseRead) return false;
	count = p_sceMouseRead(s_mouseHandle, samples, MOUSE_READINGS);
	for (i = 0; i < count && i < MOUSE_READINGS; i++) {
		const struct ps4_mouse_sample *s = &samples[i];
		connected = s->connected != 0;
		if (!connected || (s->buttons & MOUSE_INTERCEPTED)) continue;
		mouse->dx += s->x; mouse->dy += s->y; mouse->wheel += s->wheel;
		held = s->buttons; taken = true;
	}
	if (!connected) held = 0;
	mouse->buttons = held; mouse->connected = connected;
	return taken;
}

#define KEYBOARD_KEYS 16
#define KEYBOARD_READINGS 16
struct ps4_keyboard_sample { uint64_t timestamp_us; uint8_t unknown; uint8_t padding[7]; uint8_t connected; uint8_t padding2[3]; uint32_t count; uint32_t unknown2; uint32_t modifiers; uint16_t usages[KEYBOARD_KEYS]; };
_Static_assert(sizeof(struct ps4_keyboard_sample) == 64, "keyboard sample is 64 bytes");
static int32_t (*p_sceKeyboardInit)(void);
static int32_t (*p_sceKeyboardOpen)(int32_t userId, int32_t type, int32_t index, const void *param);
static int32_t (*p_sceKeyboardRead)(int32_t handle, void *samples, int32_t capacity);
static int32_t s_keyboardHandle = -1;

bool keyboard_open(void) {
	const char *sw = sceKernelGetFsSandboxRandomWord();
	char path[256];
	int hKbd, userId;
	if (s_keyboardHandle >= 0) return true;
	snprintf(path, sizeof(path), "/%s/common/lib/libSceKeyboard.sprx", sw ? sw : "system");
	hKbd = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, NULL);
	if (hKbd < 0) return false;
	sceKernelDlsym(hKbd, "sceKeyboardInit", (void **)&p_sceKeyboardInit);
	sceKernelDlsym(hKbd, "sceKeyboardOpen", (void **)&p_sceKeyboardOpen);
	sceKernelDlsym(hKbd, "sceKeyboardRead", (void **)&p_sceKeyboardRead);
	if (!p_sceKeyboardInit || !p_sceKeyboardOpen || !p_sceKeyboardRead) return false;
	userId = ps4_get_user();
	p_sceKeyboardInit();
	s_keyboardHandle = p_sceKeyboardOpen(userId, 0, 0, NULL);
	if (s_keyboardHandle < 0 && userId != 1) s_keyboardHandle = p_sceKeyboardOpen(1, 0, 0, NULL);
	return s_keyboardHandle >= 0;
}

static bool ps4_kbd_has(const uint16_t *usages, uint16_t usage) {
	for (int i = 0; i < KEYBOARD_KEYS; i++) if (usages[i] == usage) return true;
	return false;
}
static void ps4_kbd_changes(struct keyboard *kb, const uint16_t *from, const uint16_t *to, bool down) {
	for (int i = 0; i < KEYBOARD_KEYS; i++) {
		if (to[i] < 4 || to[i] > 0xff || ps4_kbd_has(from, to[i])) continue;
		if (kb->event_count < (int)(sizeof(kb->events) / sizeof(kb->events[0])))
			kb->events[kb->event_count++] = (struct keyboard_event){(uint8_t)to[i], down};
	}
}

bool keyboard_poll(struct keyboard *keyboard) {
	static const uint16_t none[KEYBOARD_KEYS];
	static struct ps4_keyboard_sample samples[KEYBOARD_READINGS];
	static uint16_t held[KEYBOARD_KEYS];
	static uint8_t modifiers;
	static bool connected;
	int count, i;
	memset(keyboard, 0, sizeof(*keyboard));
	if (s_keyboardHandle < 0 || !p_sceKeyboardRead) return false;
	count = p_sceKeyboardRead(s_keyboardHandle, samples, KEYBOARD_READINGS);
	for (i = 0; i < count && i < KEYBOARD_READINGS; i++) {
		const struct ps4_keyboard_sample *s = &samples[i];
		const uint16_t *now;
		connected = s->connected != 0;
		now = connected ? s->usages : none;
		if (now[0] >= 1 && now[0] <= 3) continue;
		ps4_kbd_changes(keyboard, now, held, false);
		ps4_kbd_changes(keyboard, held, now, true);
		memcpy(held, now, sizeof(held));
		modifiers = connected ? (uint8_t)s->modifiers : 0;
	}
	keyboard->connected = connected;
	keyboard->modifiers = modifiers;
	return connected;
}

static int32_t (*p_sceAudioOutInit)(void);
static int32_t (*p_sceAudioOutOpen)(int32_t userId, enum OrbisAudioOutPort type, int32_t index, uint32_t length, uint32_t sampleRate, uint32_t paramType);
static int32_t (*p_sceAudioOutOutput)(int32_t handle, const void *ptr);
static int32_t (*p_sceAudioOutClose)(int32_t handle);

static volatile qboolean s_audioRunning;
static int32_t s_audioHandle = -1;
static pthread_t s_audioThread;
static audio_fill_fn s_audioFill;
static void *s_audioUser;
static int16_t s_audioBuf[256 * 2];

static void *ps4_audio_thread(void *arg) {
	(void)arg;
	while (s_audioRunning) {
		if (s_audioFill) s_audioFill(s_audioBuf, 256, s_audioUser);
		else memset(s_audioBuf, 0, sizeof(s_audioBuf));
		if (p_sceAudioOutOutput && s_audioHandle >= 0)
			p_sceAudioOutOutput(s_audioHandle, s_audioBuf);
	}
	return NULL;
}

bool audio_start(audio_fill_fn fill, void *user) {
	const char *sw = sceKernelGetFsSandboxRandomWord();
	char path[256];
	int hAudio, ret, userId;
	if (s_audioRunning) return true;
	snprintf(path, sizeof(path), "/%s/common/lib/libSceAudioOut.sprx", sw ? sw : "system");
	hAudio = sceKernelLoadStartModule(path, 0, NULL, 0, NULL, NULL);
	if (hAudio < 0) return false;
	sceKernelDlsym(hAudio, "sceAudioOutInit", (void **)&p_sceAudioOutInit);
	sceKernelDlsym(hAudio, "sceAudioOutOpen", (void **)&p_sceAudioOutOpen);
	sceKernelDlsym(hAudio, "sceAudioOutOutput", (void **)&p_sceAudioOutOutput);
	sceKernelDlsym(hAudio, "sceAudioOutClose", (void **)&p_sceAudioOutClose);
	if (!p_sceAudioOutInit || !p_sceAudioOutOpen || !p_sceAudioOutOutput || !p_sceAudioOutClose) return false;
	userId = ps4_get_user();
	ret = p_sceAudioOutInit();
	if (ret < 0 && ret != (int32_t)0x8026000E) return false;
	s_audioHandle = p_sceAudioOutOpen(userId, ORBIS_AUDIO_OUT_PORT_TYPE_MAIN, 0, 256, 48000, ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);
	if (s_audioHandle < 0 && userId != 1)
		s_audioHandle = p_sceAudioOutOpen(1, ORBIS_AUDIO_OUT_PORT_TYPE_MAIN, 0, 256, 48000, ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);
	if (s_audioHandle < 0)
		s_audioHandle = p_sceAudioOutOpen(0xFF, ORBIS_AUDIO_OUT_PORT_TYPE_MAIN, 0, 256, 48000, ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);
	if (s_audioHandle < 0) return false;
	s_audioFill = fill;
	s_audioUser = user;
	s_audioRunning = qtrue;
	if (pthread_create(&s_audioThread, NULL, ps4_audio_thread, NULL) != 0) {
		s_audioRunning = qfalse;
		p_sceAudioOutClose(s_audioHandle);
		s_audioHandle = -1;
		return false;
	}
	return true;
}

void audio_stop(void) {
	if (!s_audioRunning) return;
	s_audioRunning = qfalse;
	pthread_join(s_audioThread, NULL);
	if (s_audioHandle >= 0 && p_sceAudioOutClose) {
		p_sceAudioOutClose(s_audioHandle);
		s_audioHandle = -1;
	}
}

bool audio_in_start(void) { return false; }
void audio_in_stop(void) {}
int audio_in_available(void) { return 0; }
int audio_in_read(int16_t *dst, int samples) { (void)dst; (void)samples; return 0; }

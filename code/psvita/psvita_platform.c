#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vitasdk.h>
#include "../playstation/ps_platform.h"
void PSVita_LogWrite(const char *msg);
void platform_init(const char *title_name) { (void)title_name; }
void say(const char *fmt, ...) {
	va_list ap; char b[1024]; va_start(ap, fmt); vsnprintf(b, sizeof(b), fmt, ap); va_end(ap);
	PSVita_LogWrite(b); PSVita_LogWrite("\n");
}
double now_seconds(void) { return (double)sceKernelGetProcessTimeWide() * 1e-6; }
static bool s_padOpen = false; static uint32_t s_prevBtn = 0;
static float NormStick(uint8_t v) { float f = ((float)v - 128.0f) / 127.0f; return f < -1.0f ? -1.0f : (f > 1.0f ? 1.0f : f); }
bool pad_open(void) {
	if (!s_padOpen) { sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE); sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START); sceTouchSetSamplingState(SCE_TOUCH_PORT_BACK, SCE_TOUCH_SAMPLING_STATE_START); s_padOpen = true; }
	return true;
}
void pad_poll(struct pad *pad) {
	SceCtrlData c; uint32_t h = 0; memset(pad, 0, sizeof(*pad));
	if (!s_padOpen && !pad_open()) return;
	memset(&c, 0, sizeof(c)); if (sceCtrlPeekBufferPositive(0, &c, 1) < 0) return;
	if (c.buttons & SCE_CTRL_SELECT) h |= PAD_TOUCH_PAD;
	if (c.buttons & SCE_CTRL_START) h |= PAD_OPTIONS;
	if (c.buttons & SCE_CTRL_UP) h |= PAD_UP;
	if (c.buttons & SCE_CTRL_RIGHT) h |= PAD_RIGHT;
	if (c.buttons & SCE_CTRL_DOWN) h |= PAD_DOWN;
	if (c.buttons & SCE_CTRL_LEFT) h |= PAD_LEFT;
	{ SceTouchData bt; memset(&bt, 0, sizeof(bt)); if (sceTouchPeek(SCE_TOUCH_PORT_BACK, &bt, 1) > 0) { for (uint32_t i = 0; i < bt.reportNum; i++) { if (bt.report[i].x < 960) h |= PAD_L1; else h |= PAD_R1; } } }
	if (c.buttons & SCE_CTRL_TRIANGLE) h |= PAD_TRIANGLE;
	if (c.buttons & SCE_CTRL_CIRCLE) h |= PAD_CIRCLE;
	if (c.buttons & SCE_CTRL_CROSS) h |= PAD_CROSS;
	if (c.buttons & SCE_CTRL_SQUARE) h |= PAD_SQUARE;
	pad->held = h; pad->pressed = h & ~s_prevBtn; s_prevBtn = h;
	pad->left_x = NormStick(c.lx); pad->left_y = NormStick(c.ly);
	pad->right_x = NormStick(c.rx); pad->right_y = NormStick(c.ry);
	pad->l2 = (c.buttons & SCE_CTRL_LTRIGGER) ? 1.0f : 0.0f;
	pad->r2 = (c.buttons & SCE_CTRL_RTRIGGER) ? 1.0f : 0.0f;
}
uint32_t pad_players(void) { return s_padOpen ? 1u : 0u; }
bool pad_player(int p, struct pad *pad) { if (p == 0) { pad_poll(pad); return true; } memset(pad, 0, sizeof(*pad)); return false; }
int32_t pad_player_user(int p) { return p == 0 ? 0 : -1; }
int pad_readings(const struct pad_reading **r) { if (r) *r = NULL; return 0; }
int pad_player_readings(int p, const struct pad_reading **r) { (void)p; if (r) *r = NULL; return 0; }
void pad_vibrate(float l, float s) { (void)l; (void)s; }
void pad_player_vibrate(int p, float l, float s) { (void)p; (void)l; (void)s; }
void pad_light_bar(uint8_t r, uint8_t g, uint8_t b) { (void)r; (void)g; (void)b; }
void pad_player_light_bar(int p, uint8_t r, uint8_t g, uint8_t b) { (void)p; (void)r; (void)g; (void)b; }
void pad_player_reset_light_bar(int p) { (void)p; }
bool mouse_open(void) { return false; }
bool mouse_poll(struct mouse *m) { if (m) memset(m, 0, sizeof(*m)); return false; }
bool keyboard_open(void) { return false; }
bool keyboard_poll(struct keyboard *k) { if (k) memset(k, 0, sizeof(*k)); return false; }
static SceUID s_audTh = -1; static int s_audPort = -1; static volatile bool s_audRun = false; static audio_fill_fn s_audFill = NULL; static void *s_audUser = NULL;
static int PSVita_AudioThread(SceSize a, void *p) {
	int16_t buf[512]; (void)a; (void)p;
	while (s_audRun) { memset(buf, 0, sizeof(buf)); if (s_audFill) s_audFill(buf, 256, s_audUser); sceAudioOutOutput(s_audPort, buf); }
	return 0;
}
bool audio_start(audio_fill_fn fill, void *user) {
	if (s_audRun) return true;
	s_audPort = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_BGM, 256, 48000, SCE_AUDIO_OUT_MODE_STEREO);
	if (s_audPort < 0) return false;
	s_audFill = fill; s_audUser = user; s_audRun = true;
	s_audTh = sceKernelCreateThread("wop_audio", PSVita_AudioThread, 0x10000100, 0x10000, 0, 0, NULL);
	if (s_audTh < 0) { s_audRun = false; sceAudioOutReleasePort(s_audPort); s_audPort = -1; return false; }
	sceKernelStartThread(s_audTh, 0, NULL); return true;
}
void audio_stop(void) {
	if (!s_audRun) return;
	s_audRun = false;
	if (s_audTh >= 0) { sceKernelWaitThreadEnd(s_audTh, NULL, NULL); sceKernelDeleteThread(s_audTh); s_audTh = -1; }
	if (s_audPort >= 0) { sceAudioOutReleasePort(s_audPort); s_audPort = -1; }
}
bool audio_in_start(void) { return false; }
void audio_in_stop(void) {}
int audio_in_available(void) { return 0; }
int audio_in_read(int16_t *d, int s) { (void)d; (void)s; return 0; }

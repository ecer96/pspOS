/* Video: lista de MP4 de ms0:/VIDEO y ms0:/MP_ROOT/100MNV01, y la vista de
   reproducción a pantalla completa. Los controles aparecen al tocar un
   botón y se esconden solos a los tres segundos. */
#include <pspiofilemgr.h>
#include <pspctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "ui.h"
#include "gfx.h"
#include "text.h"
#include "settings.h"
#include "widgets.h"
#include "quick.h"
#include "video.h"

#define MAX_VIDEOS 128
#define LIST_X 18.0f
#define LIST_Y 86.0f
#define LIST_W 444.0f
#define LIST_H 150.0f
#define ROW_H 33.0f
#define ROW_STEP 37.0f
#define VISIBLE 4

typedef struct {
	char name[96], path[192];
	long long size;
} Video;

static const char *dirs[] = { "ms0:/VIDEO", "ms0:/MP_ROOT/100MNV01", "ef0:/VIDEO" };
static Video *videos;
static int count, sel, playing, show_stats;
static float scroll, anim[MAX_VIDEOS], hud_until;

static int is_mp4(const char *n)
{
	const char *e = strrchr(n, '.');
	return e && (!strcasecmp(e, ".mp4") || !strcasecmp(e, ".m4v"));
}

static int by_name(const void *a, const void *b)
{
	return strcasecmp(((const Video *)a)->name, ((const Video *)b)->name);
}

static void scan(void)
{
	if (!videos) videos = malloc(MAX_VIDEOS * sizeof(Video));
	count = 0;
	for (unsigned d = 0; videos && d < sizeof(dirs) / sizeof(dirs[0]); d++) {
		SceUID fd = sceIoDopen(dirs[d]);
		if (fd < 0) continue;
		SceIoDirent e;
		memset(&e, 0, sizeof(e));
		while (count < MAX_VIDEOS && sceIoDread(fd, &e) > 0) {
			if (FIO_S_ISREG(e.d_stat.st_mode) && is_mp4(e.d_name)) {
				Video *v = &videos[count++];
				snprintf(v->path, sizeof(v->path), "%s/%s", dirs[d], e.d_name);
				snprintf(v->name, sizeof(v->name), "%s", e.d_name);
				char *dot = strrchr(v->name, '.');
				if (dot) *dot = 0;
				v->size = e.d_stat.st_size;
			}
			memset(&e, 0, sizeof(e));
		}
		sceIoDclose(fd);
	}
	qsort(videos, count, sizeof(Video), by_name);
}

void video_enter(void)
{
	scan();
	if (sel >= count) sel = 0;
	playing = 0;
}

static void show_hud(void)
{
	hud_until = ui_now() + 3;
}

static void play_update(const Input *in)
{
	if (in->pressed) show_hud();
	if (in->pressed & PSP_CTRL_CIRCLE) {
		video_close();
		playing = 0;
		return;
	}
	if (video_state() != VIDEO_PLAYING && video_state() != VIDEO_ENDED) return;
	if (in->pressed & (PSP_CTRL_CROSS | PSP_CTRL_START)) video_toggle();
	if (in->pressed & PSP_CTRL_TRIANGLE) show_stats = !show_stats;
	if (in->pressed & PSP_CTRL_LEFT) video_seek(-10);
	if (in->pressed & PSP_CTRL_RIGHT) video_seek(10);
	if (in->pressed & PSP_CTRL_LTRIGGER) video_seek(-60);
	if (in->pressed & PSP_CTRL_RTRIGGER) video_seek(60);
}

void video_update(const Input *in)
{
	if (playing) {
		play_update(in);
		return;
	}
	if (in->pressed & PSP_CTRL_CIRCLE) {
		ui_go(SCREEN_HOME);
		return;
	}
	if (in->pressed & PSP_CTRL_TRIANGLE) quick_open(0);
	if ((in->pressed & PSP_CTRL_UP) && sel > 0) sel--;
	if ((in->pressed & PSP_CTRL_DOWN) && sel < count - 1) sel++;
	if ((in->pressed & PSP_CTRL_CROSS) && count) {
		video_open(videos[sel].path);
		playing = 1;
		show_hud();
	}
	float target = scroll;
	if (sel * ROW_STEP < target) target = sel * ROW_STEP;
	if ((sel - VISIBLE + 1) * ROW_STEP > target) target = (sel - VISIBLE + 1) * ROW_STEP;
	scroll += (target - scroll) * 0.5f;
	for (int i = 0; i < count && i < MAX_VIDEOS; i++) anim[i] += ((i == sel ? 1.0f : 0.0f) - anim[i]) * 0.55f;
}

static void clock_text(float s, char *out, int n)
{
	int t = s < 0 ? 0 : (int)s;
	if (t >= 3600) snprintf(out, n, "%d:%02d:%02d", t / 3600, t / 60 % 60, t % 60);
	else snprintf(out, n, "%d:%02d", t / 60, t % 60);
}

static void play_draw(void)
{
	gfx_rect(0, 0, SCR_W, SCR_H, RGBA(0, 0, 0, 255));
	uint32_t white = RGBA(255, 255, 255, 255), dim = RGBA(255, 255, 255, 190);
	const Tex *f = video_frame();
	if (f && f->w > 0 && f->h > 0) {
		float s = SCR_W / (float)f->w < SCR_H / (float)f->h ? SCR_W / (float)f->w : SCR_H / (float)f->h;
		float w = f->w * s, h = f->h * s;
		gfx_tex_opaque(f, (SCR_W - w) / 2, (SCR_H - h) / 2, w, h);
	}
	int st = video_state();
	if (st == VIDEO_ERROR) {
		char buf[64];
		int e = video_error();
		const char *why = !strcmp(video_error_step(), "MP4") && e == -3 ? "Only H.264 video is supported" : !strcmp(video_error_step(), "MP4") && e == -1 ? "Couldn't open the file" : buf;
		snprintf(buf, sizeof(buf), "%s: error %08X", video_error_step(), e);
		if (e == (int)0x8002013A) why = "ARK-4 isn't running: open ARK-4 Loader first";
		text_draw(SCR_W / 2, 130, "Can't play this video", 0.7f, white, ALIGN_CENTER, 1);
		text_draw(SCR_W / 2, 150, why, 0.5f, dim, ALIGN_CENTER, 0);
	} else if (!f) {
		w_spinner(SCR_W / 2, SCR_H / 2, white);
	}
	if (show_stats) {
		/* Medidor: si el promedio pasa de 33 ms no alcanza para 30 cuadros */
		const VideoStats *vs = video_stats();
		/* Cuadros por segundo de la interfaz, contados aquí mismo */
		static int draws, ui_fps;
		static float since;
		draws++;
		if (ui_now() - since >= 1) ui_fps = draws, draws = 0, since = ui_now();
		char l1[64], l2[80];
		snprintf(l1, sizeof(l1), "%.1f ms  \xc2\xb7  shown %d  \xc2\xb7  skipped %d  \xc2\xb7  UI %d fps", vs->decode_ms,
		         vs->shown, vs->skipped, ui_fps);
		snprintf(l2, sizeof(l2), "failed %d  \xc2\xb7  no pic %d  \xc2\xb7  csc %d  \xc2\xb7  %08X", vs->failed,
		         vs->no_picture, vs->csc_failed, vs->last_err);
		gfx_rrect(SCR_W - 300, 46, 286, 36, 4, RGBA(0, 0, 0, 190));
		text_draw(SCR_W - 157, 60, l1, 0.42f, white, ALIGN_CENTER, 0);
		text_draw(SCR_W - 157, 75, l2, 0.42f, white, ALIGN_CENTER, 0);
	}
	if (ui_now() > hud_until && !video_paused() && st == VIDEO_PLAYING) return;

	uint32_t shade = RGBA(0, 0, 0, 170);
	gfx_vgradient(0, 0, SCR_W, 40, shade, col_alpha(shade, 0));
	gfx_vgradient(0, SCR_H - 64, SCR_W, 64, col_alpha(shade, 0), shade);
	char fit[96];
	text_fit(videos[sel].name, 0.6f, 1, SCR_W - 36, fit, sizeof(fit));
	text_draw(18, 24, fit, 0.6f, white, ALIGN_LEFT, 1);
	float pos = video_clock(), len = video_duration();
	char a[16], b[16];
	clock_text(pos, a, sizeof(a));
	clock_text(len, b, sizeof(b));
	text_draw(18, 230, a, 0.45f, dim, ALIGN_LEFT, 0);
	text_draw(462, 230, b, 0.45f, dim, ALIGN_RIGHT, 0);
	float bx = 60, bw = 360, p = len > 0 ? pos / len : 0;
	if (p > 1) p = 1;
	gfx_rrect(bx, 226, bw, 4, 2, RGBA(255, 255, 255, 70));
	gfx_rrect(bx, 226, bw * p, 4, 2, th.accent);
	gfx_circle(bx + bw * p, 228, 5, white);
	float x = 18;
	x = w_hint(x, 257, GLYPH_CROSS, video_paused() ? "Play" : "Pause", dim);
	x = w_hint(x, 257, GLYPH_CIRCLE, "Back", dim);
	text_draw(462, 257, "Left/Right 10 s  \xc2\xb7  L/R 1 min", 0.45f, dim, ALIGN_RIGHT, 0);
}

static void draw_row(int i, float y)
{
	float a = anim[i];
	gfx_rrect(LIST_X, y, LIST_W, ROW_H, 4, col_mix(th.panel, th.accent, a));
	uint32_t fg = col_mix(th.text, th.on_accent, a), dim = col_mix(th.dim, th.on_accent, a);
	char fit[96], size[24];
	text_fit(videos[i].name, 0.58f, 1, LIST_W - 110, fit, sizeof(fit));
	text_draw(LIST_X + 14, y + 15, fit, 0.58f, fg, ALIGN_LEFT, 1);
	text_draw(LIST_X + 14, y + 27, strchr(videos[i].path, '/') + 1, 0.42f, dim, ALIGN_LEFT, 0);
	w_size(videos[i].size, size, sizeof(size));
	text_draw(LIST_X + LIST_W - 14, y + 21, size, 0.5f, dim, ALIGN_RIGHT, 0);
}

void video_draw(void)
{
	if (playing) {
		play_draw();
		return;
	}
	w_topbar();
	text_draw(18, 77, "Video", 1.1f, th.text, ALIGN_LEFT, 1);
	char buf[16];
	snprintf(buf, sizeof(buf), "%d", count);
	text_draw(462, 72, buf, 0.5f, th.dim, ALIGN_RIGHT, 0);
	if (!count) {
		text_draw(LIST_X, LIST_Y + 24, "No videos yet", 0.65f, th.dim, ALIGN_LEFT, 0);
		text_draw(LIST_X, LIST_Y + 42, "Copy MP4 files to ms0:/VIDEO", 0.48f, th.dim, ALIGN_LEFT, 0);
	}
	gfx_clip(LIST_X, LIST_Y, LIST_W, LIST_H);
	int first = (int)(scroll / ROW_STEP);
	for (int i = first; i < count && i <= first + VISIBLE; i++) draw_row(i, LIST_Y + i * ROW_STEP - scroll);
	gfx_noclip();
	w_bottombar(count ? "Play" : NULL, "Back", NULL, "Options");
}

/* Photos: cuadrícula de miniaturas y visor a pantalla completa con
   presentación automática. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <pspctrl.h>
#include "ui.h"
#include "gfx.h"
#include "text.h"
#include "settings.h"
#include "widgets.h"
#include "quick.h"
#include "photos.h"
#include "lang.h"

#define GRID_X 18.0f
#define GRID_Y 86.0f
#define GRID_W 444.0f
#define VIEW_H 150.0f
#define COLS 4
#define GAP 6.0f
#define ROW_STEP (THUMB_H + GAP)
#define SLIDE_SECS 4.0f
#define OVERLAY_SECS 3.0f

static const char *months[] = { "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" };
static int sel, viewer, slideshow, info;
static float scroll, touched;

void photos_enter(void)
{
	photos_scan("ms0:/PSP/PSPOS/cache");
	if (sel >= photo_count) sel = 0;
}

static void open_photo(int idx)
{
	sel = (idx + photo_count) % photo_count;
	photos_want(sel);
}

static void viewer_update(const Input *in)
{
	if (in->pressed) touched = ui_now();
	if (in->pressed & PSP_CTRL_CIRCLE) {
		viewer = slideshow = info = 0;
		photos_want(-1);
		return;
	}
	if (in->pressed & (PSP_CTRL_LEFT | PSP_CTRL_LTRIGGER)) open_photo(sel - 1);
	if (in->pressed & (PSP_CTRL_RIGHT | PSP_CTRL_RTRIGGER)) open_photo(sel + 1);
	if (in->pressed & PSP_CTRL_SQUARE) slideshow = !slideshow;
	if (in->pressed & PSP_CTRL_TRIANGLE) info = !info;
	if (in->pressed & PSP_CTRL_CROSS)
		ui_toast(settings_set_photo(photos[sel].path) ? "Set as background" : "Couldn't use this photo");

	int w, h, failed;
	float age;
	const Tex *t = photos_full(sel, &w, &h, &age, &failed);
	if (slideshow && (t || failed) && age > SLIDE_SECS) open_photo(sel + 1);
}

static void grid_update(const Input *in)
{
	if (in->pressed & PSP_CTRL_CIRCLE) {
		photos_window(0, 0);
		ui_go(SCREEN_HOME);
		return;
	}
	if (in->pressed & PSP_CTRL_TRIANGLE) quick_open(0);
	if (in->pressed & PSP_CTRL_SQUARE) {
		ui_go(SCREEN_CAMERA);
		return;
	}
	if ((in->pressed & PSP_CTRL_LEFT) && sel > 0) sel--;
	if ((in->pressed & PSP_CTRL_RIGHT) && sel < photo_count - 1) sel++;
	if ((in->pressed & PSP_CTRL_UP) && sel >= COLS) sel -= COLS;
	if (in->pressed & PSP_CTRL_DOWN) {
		if (sel + COLS < photo_count) sel += COLS;
		else if (sel / COLS < (photo_count - 1) / COLS) sel = photo_count - 1;
	}
	if ((in->pressed & PSP_CTRL_CROSS) && photo_count) {
		viewer = 1;
		touched = ui_now();
		open_photo(sel);
	}
}

void photos_update(const Input *in)
{
	photos_poll();
	if (viewer) viewer_update(in);
	else grid_update(in);
	if (!viewer && !photo_count) return;

	/* La fila elegida siempre se ve (caben dos filas y asoma la tercera) */
	int row = sel / COLS;
	float target = scroll;
	if (row * ROW_STEP < target) target = row * ROW_STEP;
	if ((row - 1) * ROW_STEP > target) target = (row - 1) * ROW_STEP;
	scroll += (target - scroll) * 0.5f;
	int first = (int)(scroll / ROW_STEP);
	if (viewer) photos_window(sel - 1, sel + 2);
	else photos_window(first * COLS, (first + 4) * COLS);
	for (int i = 0; i < photo_count; i++)
		photos[i].anim += ((i == sel ? 1.0f : 0.0f) - photos[i].anim) * 0.55f;
}

static void fmt_size(long long b, char *out, int n)
{
	if (b >= 1024 * 1024) snprintf(out, n, "%.1f MB", b / 1048576.0);
	else snprintf(out, n, "%d KB", (int)((b + 1023) / 1024));
}

static void fmt_date(const Photo *p, char *out, int n)
{
	int m = p->month >= 1 && p->month <= 12 ? p->month - 1 : 0;
	snprintf(out, n, "%02d %s %04d", p->day, tr(months[m]), p->year);
}

static void draw_header(void)
{
	char buf[48], fit[64];
	text_draw(18, 77, "Photos", 1.1f, th.text, ALIGN_LEFT, 1);
	if (!photo_count) return;
	const Photo *p = &photos[sel];
	snprintf(buf, sizeof(buf), tr("%02d OF %02d"), sel + 1, photo_count);
	text_spaced(462, 52, buf, LABEL_SIZE, th.dim, LABEL_GAP, ALIGN_RIGHT, 0);
	fmt_date(p, buf, sizeof(buf));
	text_spaced(462, 72, buf, 0.38f, th.accent, LABEL_GAP, ALIGN_RIGHT, 0);
	float dw = text_spaced_width(buf, 0.38f, LABEL_GAP, 0);
	text_fit(p->name, 0.5f, 1, 200 - dw, fit, sizeof(fit));
	text_draw(462 - dw - 12, 72, fit, 0.5f, th.text, ALIGN_RIGHT, 1);
}

static void draw_cell(int i, float x, float y)
{
	Photo *p = &photos[i];
	float a = p->anim;
	gfx_rrect(x, y, THUMB_W, THUMB_H, 4, th.panel);
	if (p->state == THUMB_READY) {
		gfx_tex(&p->thumb, x, y, THUMB_W, THUMB_H, 0xFFFFFFFF);
	} else {
		w_tile_icon(TILE_PHOTOS, x + THUMB_W / 2, y + THUMB_H / 2 - 4, th.dim);
		text_draw(x + THUMB_W / 2, y + THUMB_H - 12, p->state == THUMB_NONE ? "Can't read" : "Loading",
		          0.4f, th.dim, ALIGN_CENTER, 0);
	}
	gfx_rrect_line(x, y, THUMB_W, THUMB_H, 4, th.line);
	if (a > 0.02f) gfx_rrect_stroke(x - 2.5f, y - 2.5f, THUMB_W + 5, THUMB_H + 5, 5, 2, col_alpha(th.accent, a));
}

static void draw_grid(void)
{
	if (!photos_ready()) {
		w_spinner(GRID_X + 12, GRID_Y + 20, th.accent);
		return;
	}
	if (!photo_count) {
		text_draw(GRID_X, GRID_Y + 24, "No photos yet", 0.65f, th.dim, ALIGN_LEFT, 0);
		text_draw(GRID_X, GRID_Y + 42, "Copy JPG, PNG or BMP files to ms0:/PICTURE", 0.48f, th.dim, ALIGN_LEFT, 0);
		return;
	}
	float cw = (GRID_W - GAP * (COLS - 1)) / COLS, ox = (cw - THUMB_W) / 2;
	gfx_clip(GRID_X - 4, GRID_Y - 4, GRID_W + 8, VIEW_H + 4);
	int first = (int)(scroll / ROW_STEP);
	for (int r = first; r <= first + 2; r++)
		for (int c = 0; c < COLS; c++) {
			int i = r * COLS + c;
			if (i >= photo_count) break;
			draw_cell(i, GRID_X + c * (cw + GAP) + ox, GRID_Y + r * ROW_STEP - scroll);
		}
	gfx_noclip();
}

static void draw_info(const Photo *p, int w, int h)
{
	const char *keys[] = { "FILE", "DATE", "SIZE", "PIXELS" };
	char vals[4][64];
	text_fit(p->name, 0.5f, 0, 110, vals[0], sizeof(vals[0]));
	fmt_date(p, vals[1], sizeof(vals[1]));
	fmt_size(p->size, vals[2], sizeof(vals[2]));
	if (w) snprintf(vals[3], sizeof(vals[3]), "%d x %d", w, h);
	else snprintf(vals[3], sizeof(vals[3]), "-");
	float x = 300, y = 46;
	gfx_rrect(x, y, 162, 92, 6, col_alpha(th.panel, 0.92f));
	gfx_rrect_line(x, y, 162, 92, 6, th.line);
	for (int i = 0; i < 4; i++) {
		text_spaced(x + 12, y + 22 + i * 19, keys[i], 0.36f, th.accent, LABEL_GAP, ALIGN_LEFT, 0);
		text_draw(x + 150, y + 22 + i * 19, vals[i], 0.5f, th.text, ALIGN_RIGHT, 0);
	}
}

static void draw_viewer(void)
{
	gfx_rect(0, 0, SCR_W, SCR_H, RGBA(0, 0, 0, 255));
	const Photo *p = &photos[sel];
	int w = 0, h = 0, failed;
	float age = 0;
	const Tex *t = photos_full(sel, &w, &h, &age, &failed);
	uint32_t white = RGBA(255, 255, 255, 255);
	if (t) {
		float s = fminf(fminf((float)SCR_W / t->w, (float)SCR_H / t->h), 2.0f);
		float dw = t->w * s, dh = t->h * s;
		gfx_tex(t, (SCR_W - dw) / 2, (SCR_H - dh) / 2, dw, dh, col_alpha(white, fminf(1, age * 5)));
	} else if (failed) {
		text_draw(SCR_W / 2, 132, "Can't open this photo", 0.7f, white, ALIGN_CENTER, 1);
		text_draw(SCR_W / 2, 152, "It's too big or in an unsupported format", 0.5f,
		          col_alpha(white, 0.6f), ALIGN_CENTER, 0);
	} else {
		if (p->state == THUMB_READY) {
			float s = fminf((float)SCR_W / THUMB_W, (float)SCR_H / THUMB_H);
			gfx_tex(&p->thumb, (SCR_W - THUMB_W * s) / 2, (SCR_H - THUMB_H * s) / 2,
			        THUMB_W * s, THUMB_H * s, col_alpha(white, 0.5f));
		}
		w_spinner(SCR_W / 2, SCR_H / 2, th.accent);
	}
	if (slideshow && t) gfx_rect(0, SCR_H - 2, SCR_W * fminf(1, age / SLIDE_SECS), 2, th.accent);

	float show = fminf(1, (OVERLAY_SECS - (ui_now() - touched)) * 3);
	if (info) show = 1;
	if (show <= 0) return;
	uint32_t shade = RGBA(0, 0, 0, 170);
	gfx_vgradient(0, 0, SCR_W, 44, col_alpha(shade, show), col_alpha(shade, 0));
	gfx_vgradient(0, SCR_H - 44, SCR_W, 44, col_alpha(shade, 0), col_alpha(shade, show));
	char fit[64], buf[24];
	text_fit(p->name, 0.6f, 1, 330, fit, sizeof(fit));
	text_draw(18, 25, fit, 0.6f, col_alpha(white, show), ALIGN_LEFT, 1);
	snprintf(buf, sizeof(buf), "%d / %d", sel + 1, photo_count);
	text_draw(462, 25, buf, 0.55f, col_alpha(white, show * 0.7f), ALIGN_RIGHT, 0);

	uint32_t dim = col_alpha(white, show * 0.75f);
	float x = 18, y = 257;
	gfx_tri(x, y - 3.5f, x + 6, y - 7.5f, x + 6, y + 0.5f, dim);
	gfx_tri(x + 16, y - 3.5f, x + 10, y - 7.5f, x + 10, y + 0.5f, dim);
	text_draw(x + 22, y, "Browse", 0.5f, dim, ALIGN_LEFT, 0);
	x += 22 + text_width("Browse", 0.5f, 0) + 14;
	x = w_hint(x, y, GLYPH_CROSS, "Set as background", dim);
	x = w_hint(x, y, GLYPH_SQUARE, slideshow ? "Stop" : "Slideshow", dim);
	x = w_hint(x, y, GLYPH_TRIANGLE, "Info", dim);
	w_hint(x, y, GLYPH_CIRCLE, "Back", dim);
	if (info) draw_info(p, w, h);
}

void photos_draw(void)
{
	if (viewer) {
		draw_viewer();
		return;
	}
	w_topbar();
	draw_header();
	draw_grid();
	w_bottombar(photo_count ? "View" : NULL, "Back", "Camera", "Options");
}

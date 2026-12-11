/* Game library: lista numerada a la izquierda y vista previa a la derecha. */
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
#include "cover.h"
#include "lang.h"

#define LIST_X 18.0f
#define LIST_Y 86.0f
#define LIST_W 244.0f
#define LIST_H 150.0f
#define ROW_H 33.0f
#define ROW_STEP 37.0f
#define VISIBLE 4
/* Vista de tarjetas: tres columnas con la portada a su tamaño (144x80) */
#define COLS 3
#define CARD_W 142.0f
#define CARD_H 79.0f
#define CARD_GAP 9.0f
#define CARD_STEP (CARD_H + 24)

enum { F_ALL, F_PSP, F_PS1, F_HOMEBREW, FILTERS };
static const char *filter_names[FILTERS] = { "All", "PSP", "PS1", "Homebrew" };

static int filter, items[MAX_ENTRIES], count, sel, counts[FILTERS];
static float scroll, tab_anim[FILTERS];
static int grid;

static int kind_of(const Entry *e)
{
	if (e->tab == TAB_APPS) return F_HOMEBREW;
	return !strcmp(e->cat, "ME") ? F_PS1 : F_PSP;
}

static void rebuild(void)
{
	static int all[MAX_ENTRIES];
	int n = lib_list(1 << TAB_GAMES | 1 << TAB_APPS, all, MAX_ENTRIES);
	count = 0;
	for (int f = 0; f < FILTERS; f++) counts[f] = 0;
	for (int i = 0; i < n; i++) {
		int k = kind_of(&lib[all[i]]);
		counts[F_ALL]++;
		counts[k]++;
		if (filter == F_ALL || filter == k) items[count++] = all[i];
	}
	sel = 0;
	scroll = 0;
}

int games_grid(void)
{
	return grid;
}

void games_set_grid(int on)
{
	grid = on;
}

void games_init(void)
{
	rebuild();
}

void games_update(const Input *in)
{
	if (in->pressed & PSP_CTRL_CIRCLE) {
		ui_go(SCREEN_HOME);
		return;
	}
	if (in->pressed & PSP_CTRL_TRIANGLE) quick_open(1);
	if (in->pressed & PSP_CTRL_LTRIGGER) filter = (filter + FILTERS - 1) % FILTERS, rebuild();
	if (in->pressed & PSP_CTRL_RTRIGGER) filter = (filter + 1) % FILTERS, rebuild();
	if (in->pressed & PSP_CTRL_SQUARE) {
		grid = !grid;
		scroll = 0;
		settings_save();
	}
	int step = grid ? COLS : 1;
	if (grid && (in->pressed & PSP_CTRL_LEFT) && sel > 0) sel--;
	if (grid && (in->pressed & PSP_CTRL_RIGHT) && sel < count - 1) sel++;
	if ((in->pressed & PSP_CTRL_UP) && sel >= step) sel -= step;
	if (in->pressed & PSP_CTRL_DOWN) {
		if (sel + step < count) sel += step;
		else if (grid && sel / COLS < (count - 1) / COLS) sel = count - 1;
	}
	if ((in->pressed & PSP_CTRL_CROSS) && count) ui_launch(&lib[items[sel]]);

	float target = scroll;
	if (grid) {
		float top = (sel / COLS) * CARD_STEP;
		if (top < target) target = top;
		if (top + CARD_STEP - 8 > target + LIST_H) target = top + CARD_STEP - 8 - LIST_H;
	} else {
		if (sel * ROW_STEP < target) target = sel * ROW_STEP;
		if ((sel - VISIBLE + 1) * ROW_STEP > target) target = (sel - VISIBLE + 1) * ROW_STEP;
	}
	scroll += (target - scroll) * 0.5f;
	for (int i = 0; i < count; i++) {
		Entry *e = &lib[items[i]];
		e->anim += ((i == sel ? 1.0f : 0.0f) - e->anim) * 0.55f;
	}
	for (int f = 0; f < FILTERS; f++) tab_anim[f] += ((f == filter ? 1.0f : 0.0f) - tab_anim[f]) * 0.5f;
}

static void draw_header(void)
{
	text_draw(18, 77, "Library", 1.1f, th.text, ALIGN_LEFT, 1);
	char label[FILTERS][24];
	float w[FILTERS], x = 462;
	for (int f = FILTERS - 1; f >= 0; f--) {
		snprintf(label[f], sizeof(label[f]), "%s  %d", tr(filter_names[f]), counts[f]);
		w[f] = text_width(label[f], 0.5f, 1) + 16;
		x -= w[f] + (f < FILTERS - 1 ? 4 : 0);
	}
	for (int f = 0; f < FILTERS; f++) {
		float a = tab_anim[f];
		gfx_rrect(x, 58, w[f], 20, 4, col_mix(th.panel, th.accent, a));
		text_draw(x + w[f] / 2, 72, label[f], 0.5f, col_mix(th.text, th.on_accent, a), ALIGN_CENTER, 1);
		x += w[f] + 4;
	}
}

static void draw_row(int i, float y)
{
	Entry *e = &lib[items[i]];
	float a = e->anim;
	gfx_rrect(LIST_X, y, LIST_W, ROW_H, 4, col_mix(th.panel, th.accent, a));
	if (a < 0.95f) gfx_rrect_line(LIST_X, y, LIST_W, ROW_H, 4, col_alpha(th.line, 1 - a));
	uint32_t fg = col_mix(th.text, th.on_accent, a), dim = col_mix(th.dim, th.on_accent, a);
	char num[12], fit[96];
	snprintf(num, sizeof(num), "%02d", i + 1);
	text_spaced(LIST_X + 12, y + 21, num, 0.45f, dim, 1, ALIGN_LEFT, 0);
	text_fit(e->title, 0.58f, 1, LIST_W - 70, fit, sizeof(fit));
	text_draw(LIST_X + 38, y + 15, fit, 0.58f, fg, ALIGN_LEFT, 1);
	text_draw(LIST_X + 38, y + 27, e->sub, 0.42f, dim, ALIGN_LEFT, 0);
	if (a > 0.05f) {
		float cx = LIST_X + LIST_W - 16, cy = y + ROW_H / 2;
		float p[] = { cx - 3, cy - 5, cx + 2, cy, cx - 3, cy + 5 };
		gfx_stroke_poly(p, 3, 1.6f, col_alpha(th.on_accent, a));
	}
}

static void draw_list(void)
{
	if (!count) {
		text_draw(LIST_X, LIST_Y + 24, "Nothing here yet", 0.65f, th.dim, ALIGN_LEFT, 0);
		text_draw(LIST_X, LIST_Y + 42, "Press L / R to change the filter", 0.48f, th.dim, ALIGN_LEFT, 0);
		return;
	}
	gfx_clip(LIST_X, LIST_Y, LIST_W, LIST_H);
	int first = (int)(scroll / ROW_STEP);
	for (int i = first; i < count && i <= first + VISIBLE; i++)
		draw_row(i, LIST_Y + i * ROW_STEP - scroll);
	gfx_noclip();
}

static void draw_card(int i, float x, float y)
{
	Entry *e = &lib[items[i]];
	float a = e->anim;
	gfx_rrect(x, y, CARD_W, CARD_H, 5, th.panel);
	/* La elegida con la portada grande; las demás con la miniatura */
	const Tex *t = i == sel ? cover_get(e) : NULL;
	if (!t && e->icon_state == ICON_READY) t = &e->icon;
	if (t) {
		float s = fminf(CARD_W / t->w, CARD_H / t->h), w = t->w * s, h = t->h * s;
		gfx_tex(t, x + (CARD_W - w) / 2, y + (CARD_H - h) / 2, w, h, 0xFFFFFFFF);
	} else {
		w_tile_icon(TILE_GAMES, x + CARD_W / 2, y + CARD_H / 2, th.dim);
	}
	if (a > 0.02f) gfx_rrect_stroke(x - 2.5f, y - 2.5f, CARD_W + 5, CARD_H + 5, 6, 2, col_alpha(th.accent, a));
	char fit[96];
	text_fit(e->title, 0.5f, 1, CARD_W, fit, sizeof(fit));
	text_draw(x, y + CARD_H + 15, fit, 0.5f, col_mix(th.dim, th.text, a), ALIGN_LEFT, i == sel);
}

static void draw_grid(void)
{
	gfx_clip(LIST_X - 4, LIST_Y - 4, 452, LIST_H + 4);
	int first = (int)(scroll / CARD_STEP);
	for (int r = first; r <= first + 2; r++)
		for (int c = 0; c < COLS; c++) {
			int i = r * COLS + c;
			if (i >= count) break;
			draw_card(i, LIST_X + c * (CARD_W + CARD_GAP), LIST_Y + r * CARD_STEP - scroll);
		}
	gfx_noclip();
}

static void draw_details(const Entry *e)
{
	char size[24], buf[64];
	w_size(e->size, size, sizeof(size));
	const char *fmt = e->kind == KIND_ISO ? "ISO" : e->kind == KIND_CSO ? "CSO" : "EBOOT";
	snprintf(buf, sizeof(buf), "%s  ·  %s  ·  %s", tr(filter_names[kind_of(e)]), fmt, size);
	text_draw(272, 216, buf, 0.5f, th.dim, ALIGN_LEFT, 0);
}

void games_draw(void)
{
	w_topbar();
	draw_header();
	if (grid && count) {
		draw_grid();
	} else {
		draw_list();
		const Entry *e = count ? &lib[items[sel]] : NULL;
		w_art(272, LIST_Y, 190, 118, e);
		if (e) draw_details(e);
	}
	/* "Play" en las demás pantallas es Reproducir; aquí es Jugar */
	w_bottombar(count ? (lang_spanish() ? "Jugar" : "Play") : NULL, "Back", grid ? "List" : "Grid", "Options");
}

/* Themes: lista de temas a la izquierda y una vista previa a la derecha
   con el fondo y los colores del tema elegido. */
#include <stdio.h>
#include <stdlib.h>
#include <pspctrl.h>
#include "ui.h"
#include "gfx.h"
#include "text.h"
#include "settings.h"
#include "widgets.h"
#include "quick.h"
#include "theme.h"

#define LIST_X 18.0f
#define LIST_Y 86.0f
#define LIST_W 244.0f
#define LIST_H 150.0f
#define ROW_H 33.0f
#define ROW_STEP 37.0f
#define VISIBLE 4
#define PV_X 272.0f
#define PV_W 190.0f
#define PV_H 108.0f

static int sel, shown = -1;
static float scroll, anim[MAX_THEMES];
static Tex preview;
static Theme look;

void themes_enter(void)
{
	theme_scan();
	sel = theme_current();
	shown = -1;
}

/* La vista previa se lee al cambiar de tema (un JPG chico) */
static void refresh_preview(void)
{
	if (shown == sel) return;
	free(preview.data);
	preview.data = NULL;
	theme_peek(sel, &look);
	theme_preview(sel, &preview);
	shown = sel;
}

void themes_update(const Input *in)
{
	if (in->pressed & PSP_CTRL_CIRCLE) {
		free(preview.data);
		preview.data = NULL;
		ui_go(SCREEN_HOME);
		return;
	}
	if (in->pressed & PSP_CTRL_TRIANGLE) quick_open(0);
	if ((in->pressed & PSP_CTRL_UP) && sel > 0) sel--;
	if ((in->pressed & PSP_CTRL_DOWN) && sel < theme_count() - 1) sel++;
	if ((in->pressed & PSP_CTRL_CROSS) && sel != theme_current()) settings_set_theme(sel);
	if ((in->pressed & PSP_CTRL_SQUARE) && theme_photo()) {
		settings_clear_photo();
		ui_toast("Photo background removed");
	}
	refresh_preview();

	float target = scroll;
	if (sel * ROW_STEP < target) target = sel * ROW_STEP;
	if ((sel - VISIBLE + 1) * ROW_STEP > target) target = (sel - VISIBLE + 1) * ROW_STEP;
	scroll += (target - scroll) * 0.5f;
	for (int i = 0; i < theme_count(); i++) anim[i] += ((i == sel ? 1.0f : 0.0f) - anim[i]) * 0.55f;
}

static void draw_row(int i, float y)
{
	float a = anim[i];
	gfx_rrect(LIST_X, y, LIST_W, ROW_H, 4, col_mix(th.panel, th.accent, a));
	uint32_t fg = col_mix(th.text, th.on_accent, a), dim = col_mix(th.dim, th.on_accent, a);
	char fit[64];
	text_fit(theme_name(i), 0.58f, 1, LIST_W - 70, fit, sizeof(fit));
	text_draw(LIST_X + 14, y + 15, fit, 0.58f, fg, ALIGN_LEFT, 1);
	text_draw(LIST_X + 14, y + 27, i == 0 ? "Built in" : "Memory Stick", 0.42f, dim, ALIGN_LEFT, 0);
	if (i == theme_current()) {
		/* Palomita en el tema puesto */
		float cx = LIST_X + LIST_W - 18, cy = y + ROW_H / 2;
		float p[] = { cx - 5, cy, cx - 1.5f, cy + 3.5f, cx + 5, cy - 4 };
		gfx_stroke_poly(p, 3, 1.8f, fg);
	}
}

static void draw_list(void)
{
	gfx_clip(LIST_X, LIST_Y, LIST_W, LIST_H);
	int first = (int)(scroll / ROW_STEP);
	for (int i = first; i < theme_count() && i <= first + VISIBLE; i++)
		draw_row(i, LIST_Y + i * ROW_STEP - scroll);
	gfx_noclip();
}

/* Miniatura de la interfaz pintada con los colores del tema */
static void draw_preview(void)
{
	float x = PV_X, y = LIST_Y;
	gfx_clip(x, y, PV_W, PV_H);
	gfx_rect(x, y, PV_W, PV_H, look.bg);
	if (preview.data) {
		gfx_tex(&preview, x, y, PV_W, PV_H, 0xFFFFFFFF);
		gfx_rect(x, y, PV_W, PV_H, col_alpha(look.bg, 0.45f));
	}
	for (int r = 0; r < 3; r++) {
		float ry = y + 30 + r * 22;
		gfx_rrect(x + 10, ry, 92, 18, 3, r == 0 ? look.accent : look.panel);
		gfx_rect(x + 18, ry + 6, 40, 3, r == 0 ? look.on_accent : look.text);
		gfx_rect(x + 18, ry + 11, 26, 2, r == 0 ? look.on_accent : look.dim);
	}
	gfx_rect(x + 10, y + 10, 50, 5, look.text);
	gfx_rrect(x + 112, y + 30, 68, 62, 4, look.panel);
	gfx_noclip();
	gfx_rrect_line(x, y, PV_W, PV_H, 4, th.line);

	/* Muestras de color */
	uint32_t sw[] = { look.bg, look.panel, look.text, look.dim, look.accent };
	for (int i = 0; i < 5; i++) {
		gfx_circle(x + 9 + i * 20, y + PV_H + 16, 7, sw[i]);
		gfx_ring(x + 9 + i * 20, y + PV_H + 16, 7, th.line);
	}
	if (theme_photo())
		text_draw(x, y + PV_H + 44, "Using a photo as background", 0.45f, th.dim, ALIGN_LEFT, 0);
}

void themes_draw(void)
{
	w_topbar();
	text_draw(18, 77, "Themes", 1.1f, th.text, ALIGN_LEFT, 1);
	char buf[16];
	snprintf(buf, sizeof(buf), "%d", theme_count());
	text_draw(462, 72, buf, 0.5f, th.dim, ALIGN_RIGHT, 0);
	draw_list();
	draw_preview();
	w_bottombar(sel != theme_current() ? "Apply" : NULL, "Back", theme_photo() ? "Remove photo" : NULL, "Options");
}

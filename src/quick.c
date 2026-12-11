/* Panel de opciones: entra desde la derecha con △ o la tile Settings. */
#include <pspctrl.h>
#include "quick.h"
#include "gfx.h"
#include "text.h"
#include "settings.h"
#include "widgets.h"

#define COUNT 7
#define ROW_STEP 31
static const int home_items[COUNT] = { ACT_THEME, ACT_SYSTEM, ACT_USB, ACT_BACKGROUND, ACT_ACCENT, ACT_CPU, ACT_POWER };
static const int library_items[COUNT] = { ACT_THEME, ACT_SYSTEM, ACT_USB, ACT_BACKGROUND, ACT_ACCENT, ACT_CPU, ACT_POWER };
static const int *items = home_items;

static int open, sel;
static float slide;

void quick_open(int in_library)
{
	items = in_library ? library_items : home_items;
	sel = 0;
	open = 1;
}

int quick_is_open(void)
{
	return open;
}

void quick_update(const Input *in)
{
	if (in->pressed & (PSP_CTRL_TRIANGLE | PSP_CTRL_CIRCLE)) {
		open = 0;
		return;
	}
	if ((in->pressed & PSP_CTRL_UP) && sel > 0) sel--;
	if ((in->pressed & PSP_CTRL_DOWN) && sel < COUNT - 1) sel++;
	if (in->pressed & PSP_CTRL_LEFT) settings_adjust(items[sel], -1);
	if (in->pressed & PSP_CTRL_RIGHT) settings_adjust(items[sel], 1);
	if (in->pressed & PSP_CTRL_CROSS) {
		settings_activate(items[sel]);
		/* THEME, USB y SYSTEM abren su propia pantalla */
		if (items[sel] == ACT_THEME || items[sel] == ACT_USB || items[sel] == ACT_SYSTEM) open = 0;
	}
}

void quick_animate(void)
{
	slide += ((open ? 1.0f : 0.0f) - slide) * 0.45f;
}

void quick_draw(void)
{
	if (slide < 0.01f) return;
	gfx_rect(0, 0, SCR_W, SCR_H, RGBA(0, 0, 0, (int)(140 * slide)));
	float w = 196, x = SCR_W - (w + 10) * slide, y = 10;
	gfx_rrect(x, y, w, SCR_H - 20, 6, th.bg);
	gfx_rrect_line(x, y, w, SCR_H - 20, 6, th.line);
	text_spaced(x + 14, y + 22, "OPTIONS", LABEL_SIZE, th.accent, LABEL_GAP, ALIGN_LEFT, 0);
	gfx_rect(x + 14, y + 30, w - 28, 1, th.line);

	for (int i = 0; i < COUNT; i++) {
		float ry = y + 38 + i * ROW_STEP;
		int on = i == sel;
		gfx_rrect(x + 10, ry, w - 20, 28, 4, on ? th.accent : th.panel);
		uint32_t fg = on ? th.on_accent : th.text, dim = on ? th.on_accent : th.dim;
		text_spaced(x + 20, ry + 11, settings_label(items[i]), 0.36f, dim, LABEL_GAP, ALIGN_LEFT, 0);
		char v[40];
		settings_value(items[i], v, sizeof(v));
		text_draw(x + 20, ry + 23, v, 0.58f, fg, ALIGN_LEFT, 1);
	}
}

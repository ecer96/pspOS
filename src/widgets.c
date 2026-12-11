/* Piezas comunes del estilo Horizon. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "widgets.h"
#include "gfx.h"
#include "text.h"
#include "settings.h"
#include "sys.h"
#include "ui.h"
#include "net.h"
#include "theme.h"
#include "cover.h"
#include "sysconf.h"
#include "lang.h"

#define LEFT 18.0f
#define RIGHT 462.0f

static void wifi_icon(float cx, float by, uint32_t c)
{
	const float a0 = -135 * (float)M_PI / 180, a1 = -45 * (float)M_PI / 180;
	for (int r = 1; r <= 3; r++)
		gfx_arc_solid(cx, by, 1.5f + r * 3, 1.5f, a0, a1, c);
	gfx_circle(cx, by - 0.8f, 1.5f, c);
}

static void battery_icon(float x, float y, int pct, uint32_t c)
{
	/* Solo contorno: con fondo de pantalla no se ve un hueco de otro color */
	gfx_rrect_stroke(x, y, 19, 10, 2.5f, 1.2f, c);
	gfx_rrect(x + 19.6f, y + 3, 1.8f, 4, 0.8f, c);
	if (pct > 0) {
		uint32_t fill = pct < 20 ? RGBA(255, 110, 100, 255) : th.accent;
		gfx_rrect(x + 2.6f, y + 2.6f, 13.8f * pct / 100.0f, 4.8f, 1, fill);
	}
}

void w_topbar(void)
{
	/* Saludo con el apodo de la PSP */
	char nick[32], hello[64], fit[64];
	sysconf_nickname(nick, sizeof(nick));
	if (nick[0]) snprintf(hello, sizeof(hello), tr("Hello, %s"), nick);
	else snprintf(hello, sizeof(hello), "PSP");
	text_fit(hello, 0.6f, 1, 220, fit, sizeof(fit));
	text_draw(LEFT, 25, fit, 0.6f, th.text, ALIGN_LEFT, 1);
	float x;
	int h, m;
	sys_time(&h, &m);
	char buf[16];
	snprintf(buf, sizeof(buf), "%02d:%02d", h, m);
	text_draw(RIGHT, 25, buf, 0.6f, th.text, ALIGN_RIGHT, 1);
	x = RIGHT - text_width(buf, 0.6f, 1) - 10;

	int pct = sys_battery();
	if (pct >= 0) {
		snprintf(buf, sizeof(buf), "%d%%", pct);
		text_draw(x, 24, buf, 0.42f, th.dim, ALIGN_RIGHT, 0);
		x -= text_width(buf, 0.42f, 0) + 28;
		battery_icon(x, 16, pct, th.text);
	}
	uint32_t wc = !sys_wlan_switch() ? th.dim : net_state() == NET_CONNECTED ? th.accent : th.text;
	wifi_icon((int)x - 12.5f, 25, wc);
	gfx_rect(LEFT, 34, RIGHT - LEFT, 1, th.line);
}

/* Colores insignia de los botones de PlayStation */
static uint32_t glyph_color(int glyph)
{
	switch (glyph) {
	case GLYPH_CROSS: return RGBA(124, 178, 232, 255);
	case GLYPH_CIRCLE: return RGBA(255, 102, 102, 255);
	case GLYPH_TRIANGLE: return RGBA(64, 226, 160, 255);
	default: return RGBA(255, 105, 248, 255);
	}
}

float w_hint(float x, float y, int glyph, const char *label, uint32_t color)
{
	/* Centro en medio píxel y a la mitad de la altura del texto */
	uint32_t c = glyph_color(glyph);
	float cx = (int)x + 6.5f, cy = (int)y - 3.5f;
	gfx_circle(cx, cy, 5.5f, col_alpha(c, 0.15f));
	gfx_glyph(glyph, cx, cy, 6, c);
	text_draw(x + 16, y, label, 0.5f, color, ALIGN_LEFT, 0);
	return x + 16 + text_width(label, 0.5f, 0) + 14;
}

static float hint(float x, int glyph, const char *label)
{
	return w_hint(x, 257, glyph, label, th.dim);
}

void w_bottombar(const char *cross, const char *circle, const char *square, const char *triangle)
{
	gfx_rect(LEFT, 241, RIGHT - LEFT, 1, th.line);
	float x = LEFT;
	if (cross) x = hint(x, GLYPH_CROSS, cross);
	if (circle) x = hint(x, GLYPH_CIRCLE, circle);
	if (square) x = hint(x, GLYPH_SQUARE, square);
	if (triangle) hint(x, GLYPH_TRIANGLE, triangle);
}

#define ICON_T 1.5f

void w_tile_icon(int tile, float cx, float cy, uint32_t c)
{
	/* Ícono del tema: blanco teñido con el color del estado, de 24 px */
	const Tex *t = theme_icon(tile);
	if (t) {
		float s = 24.0f / (t->w > t->h ? t->w : t->h);
		gfx_tex(t, cx - t->w * s / 2, cy - t->h * s / 2, t->w * s, t->h * s, c);
		return;
	}
	switch (tile) {
	case TILE_PHOTOS: {
		gfx_rrect_stroke(cx - 9, cy - 7, 18, 14, 2.5f, ICON_T, c);
		float p[] = { cx - 6, cy + 4, cx - 2, cy - 0.5f, cx + 1, cy + 2.5f, cx + 3, cy + 0.5f, cx + 6, cy + 4 };
		gfx_stroke_poly(p, 5, ICON_T, c);
		gfx_ring_solid(cx + 3.5f, cy - 3, 1.8f, 1.2f, c);
		break;
	}
	case TILE_MUSIC:
		gfx_stroke(cx - 3, cy + 4, cx - 3, cy - 6, ICON_T, c);
		gfx_stroke(cx + 6, cy + 2, cx + 6, cy - 8, ICON_T, c);
		gfx_stroke(cx - 3, cy - 6, cx + 6, cy - 8, ICON_T + 0.4f, c);
		gfx_stroke(cx - 3, cy - 2.5f, cx + 6, cy - 4.5f, ICON_T, c);
		gfx_ring_solid(cx - 5.2f, cy + 4.2f, 2.5f, ICON_T, c);
		gfx_ring_solid(cx + 3.8f, cy + 2.2f, 2.5f, ICON_T, c);
		break;
	case TILE_GAMES:
		gfx_rrect_stroke(cx - 10, cy - 6, 20, 12, 6, ICON_T, c);
		gfx_stroke(cx - 6.5f, cy, cx - 2.5f, cy, ICON_T, c);
		gfx_stroke(cx - 4.5f, cy - 2, cx - 4.5f, cy + 2, ICON_T, c);
		gfx_circle(cx + 3, cy + 1.2f, 1.3f, c);
		gfx_circle(cx + 5.8f, cy - 1.4f, 1.3f, c);
		break;
	case TILE_NETWORK:
		gfx_ring_solid(cx, cy, 8, ICON_T, c);
		gfx_ellipse_stroke(cx, cy, 3.8f, 8, ICON_T, c);
		gfx_stroke(cx - 7.5f, cy, cx + 7.5f, cy, ICON_T, c);
		break;
	case TILE_VIDEO:
		gfx_rrect_stroke(cx - 10, cy - 7, 20, 14, 2.5f, ICON_T, c);
		gfx_tri(cx - 2.5f, cy - 3.5f, cx - 2.5f, cy + 3.5f, cx + 3.5f, cy, c);
		break;
	case TILE_BROWSER:
		gfx_rrect_stroke(cx - 10, cy - 8, 20, 16, 2.5f, ICON_T, c);
		gfx_stroke(cx - 10, cy - 3.5f, cx + 10, cy - 3.5f, ICON_T, c);
		gfx_circle(cx - 6.5f, cy - 5.8f, 0.9f, c);
		gfx_circle(cx - 3.8f, cy - 5.8f, 0.9f, c);
		break;
	case TILE_STORE:
		/* Bolsa de compras */
		gfx_rrect_stroke(cx - 8, cy - 4, 16, 12, 2, ICON_T, c);
		gfx_stroke(cx - 3.5f, cy - 4, cx - 3.5f, cy - 6, ICON_T, c);
		gfx_stroke(cx + 3.5f, cy - 4, cx + 3.5f, cy - 6, ICON_T, c);
		gfx_stroke(cx - 3.5f, cy - 6, cx - 1.5f, cy - 8, ICON_T, c);
		gfx_stroke(cx + 3.5f, cy - 6, cx + 1.5f, cy - 8, ICON_T, c);
		gfx_stroke(cx - 1.5f, cy - 8, cx + 1.5f, cy - 8, ICON_T, c);
		break;
	case TILE_SETTINGS:
		for (int i = 0; i < 3; i++) {
			float y = cy - 5 + i * 5, k = cx + (i == 1 ? 3.5f : -3.5f);
			gfx_stroke(cx - 8, y, cx + 8, y, ICON_T, c);
			gfx_rrect(k - 1.5f, y - 2.5f, 3, 5, 1, c);
		}
		break;
	}
}

void w_art(float x, float y, float w, float h, const Entry *e)
{
	float cx = x + w / 2, cy = y + h / 2;
	const Tex *t = e ? cover_get(e) : NULL;
	if (!t && e && e->icon_state == ICON_READY) t = &e->icon;
	if (t) {
		float sc = fminf(w / t->w, h / t->h);
		gfx_tex(t, cx - t->w * sc / 2, cy - t->h * sc / 2, t->w * sc, t->h * sc, 0xFFFFFFFF);
	} else {
		w_tile_icon(TILE_GAMES, cx, cy, th.dim);
	}
}

void w_spinner(float cx, float cy, uint32_t c)
{
	float a = ui_now() * 6;
	gfx_ring_solid(cx, cy, 10, 2, col_alpha(c, 0.2f));
	gfx_arc_solid(cx, cy, 10, 2, a, a + 1.8f, c);
}

void w_size(long long bytes, char *out, int n)
{
	if (bytes >= 1024LL * 1024 * 1024) snprintf(out, n, "%.1f GB", bytes / 1073741824.0);
	else snprintf(out, n, "%.1f MB", bytes / 1048576.0);
}

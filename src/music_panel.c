/* Panel «Now playing»: arte generativo, datos, barra de progreso y
   controles. */
#include <math.h>
#include <stdio.h>
#include "music_ui.h"
#include "gfx.h"
#include "text.h"
#include "settings.h"
#include "widgets.h"
#include "player.h"
#include "ui.h"
#include "radio.h"

/* Arte tipo espirógrafo, distinto para cada canción */
static void spiro_art(float x, float y, float s, const char *seed, int spinning)
{
	gfx_rrect(x, y, s, s, 4, th.bg);
	unsigned h = 0;
	for (const char *p = seed; *p; p++) h = h * 31 + (unsigned char)*p;
	float R = 5 + h % 4, r = 1 + (h >> 3) % 3, d = 1.5f + ((h >> 6) % 20) / 10.0f;
	float rot = spinning ? ui_now() * 0.4f : 0, cx = x + s / 2, cy = y + s / 2, sc = s * 0.42f / (R - r + d);
	float pts[2 * 181];
	for (int i = 0; i <= 180; i++) {
		float t = i * r * 2 * (float)M_PI / 180;
		float px = (R - r) * cosf(t) + d * cosf((R - r) / r * t);
		float py = (R - r) * sinf(t) - d * sinf((R - r) / r * t);
		pts[i * 2] = cx + (px * cosf(rot) - py * sinf(rot)) * sc;
		pts[i * 2 + 1] = cy + (px * sinf(rot) + py * cosf(rot)) * sc;
	}
	gfx_polyline(pts, 181, 0, col_alpha(th.accent, 0.8f));
	for (int i = 0; i < 48; i += 2) {
		float a = i * 2 * (float)M_PI / 48;
		gfx_circle(cx + cosf(a) * s * 0.46f, cy + sinf(a) * s * 0.46f, 0.6f, col_alpha(th.accent, 0.5f));
	}
}

static void fmt_time(int secs, char *out, int n)
{
	if (secs < 0) secs = 0;
	snprintf(out, n, "%d:%02d", secs / 60, secs % 60);
}

static void key_box(float cx, float cy, const char *k)
{
	gfx_rrect_stroke(cx - 6, cy - 6, 12, 12, 2, 1, th.dim);
	text_draw(cx, cy + 3.5f, k, 0.36f, th.dim, ALIGN_CENTER, 1);
}

static void skip_icon(float cx, float cy, int dir, uint32_t c)
{
	float tip = cx + 4 * dir, back = cx - 3 * dir;
	gfx_tri(back, cy - 5, back, cy + 5, tip, cy, c);
	gfx_rect(dir > 0 ? tip : tip - 1.6f, cy - 5, 1.6f, 10, c);
}

static void controls(float cx, float cy, int playing)
{
	key_box(cx - 50, cy, "L");
	skip_icon(cx - 27, cy, -1, th.text);
	gfx_circle(cx, cy, 13, th.accent);
	if (playing) {
		gfx_rect(cx - 4, cy - 5, 2.6f, 10, th.on_accent);
		gfx_rect(cx + 1.4f, cy - 5, 2.6f, 10, th.on_accent);
	} else {
		gfx_tri(cx - 3, cy - 6, cx - 3, cy + 6, cx + 6, cy, th.on_accent);
	}
	skip_icon(cx + 27, cy, 1, th.text);
	key_box(cx + 50, cy, "R");
}

void music_panel(float x, float y, float w, float h, const Song *s)
{
	gfx_rrect(x, y, w, h, 7, th.panel);
	gfx_vgradient(x + 1, y + 1, w - 2, h - 2, col_alpha(th.accent, 0.06f), col_alpha(th.accent, 0.0f));
	gfx_rrect_line(x, y, w, h, 7, th.line);
	if (!s) {
		text_draw(x + w / 2, y + h / 2, "Nothing playing", 0.6f, th.dim, ALIGN_CENTER, 0);
		return;
	}
	int playing_this = player_current() >= 0 && &songs[player_current()] == s;
	int playing = playing_this && !player_paused();

	spiro_art(x + 10, y + 10, 62, s->title, playing);
	float tx = x + 82, tw = w - 92;
	char fit[96];
	text_spaced(tx, y + 22, playing_this ? "NOW PLAYING" : "READY", 0.36f, th.accent, LABEL_GAP, ALIGN_LEFT, 0);
	text_fit(s->title, 0.68f, 1, tw, fit, sizeof(fit));
	text_draw(tx, y + 41, fit, 0.68f, th.text, ALIGN_LEFT, 1);
	text_fit(s->artist, 0.5f, 0, tw, fit, sizeof(fit));
	text_draw(tx, y + 56, fit, 0.5f, th.text, ALIGN_LEFT, 0);
	text_fit(s->album, 0.44f, 0, tw, fit, sizeof(fit));
	text_draw(tx, y + 70, fit, 0.44f, th.dim, ALIGN_LEFT, 0);

	float bx = x + 10, bw = w - 20, by = y + 86;
	float pos = playing_this ? player_elapsed() : 0;
	float frac = s->secs > 0 ? fminf(pos / s->secs, 1) : 0;
	gfx_rrect(bx, by, bw, 3, 1.5f, th.line);
	gfx_rrect(bx, by, bw * frac, 3, 1.5f, th.accent);
	char t[16];
	fmt_time((int)pos, t, sizeof(t));
	text_spaced(bx, by + 15, t, 0.4f, th.text, 1, ALIGN_LEFT, 0);
	fmt_time(s->secs, t, sizeof(t));
	text_spaced(bx + bw, by + 15, t, 0.4f, th.text, 1, ALIGN_RIGHT, 0);

	controls(x + w / 2, y + h - 22, playing);
}

void radio_panel(float x, float y, float w, float h, int st)
{
	gfx_rrect(x, y, w, h, 7, th.panel);
	gfx_vgradient(x + 1, y + 1, w - 2, h - 2, col_alpha(th.accent, 0.06f), col_alpha(th.accent, 0.0f));
	gfx_rrect_line(x, y, w, h, 7, th.line);
	if (st < 0) {
		text_draw(x + w / 2, y + h / 2, "No stations", 0.6f, th.dim, ALIGN_CENTER, 0);
		return;
	}
	int on = radio_station() == st, s = on ? radio_state() : RADIO_OFF;
	static const char *labels[] = { "RADIO", "CONNECTING TO WI-FI", "CONNECTING", "BUFFERING", "ON AIR", "ERROR" };
	spiro_art(x + 10, y + 10, 62, stations[st].name, s == RADIO_PLAYING);
	float tx = x + 82, tw = w - 92;
	char fit[96];
	text_spaced(tx, y + 22, labels[s], 0.36f, s == RADIO_ERROR ? RGBA(255, 110, 100, 255) : th.accent,
	            LABEL_GAP, ALIGN_LEFT, 0);
	text_fit(stations[st].name, 0.68f, 1, tw, fit, sizeof(fit));
	text_draw(tx, y + 41, fit, 0.68f, th.text, ALIGN_LEFT, 1);
	text_fit(stations[st].url + 7, 0.44f, 0, tw, fit, sizeof(fit));
	text_draw(tx, y + 56, fit, 0.44f, th.dim, ALIGN_LEFT, 0);
	/* La canción que anuncia la emisora, en dos líneas si hace falta */
	if (on && radio_text()[0]) {
		text_fit(radio_text(), 0.5f, 0, w - 20, fit, sizeof(fit));
		text_draw(x + 10, y + 96, fit, 0.5f, th.text, ALIGN_LEFT, 0);
	}
	if (on && s > RADIO_OFF && s < RADIO_PLAYING) {
		float a = ui_now() * 6, cx = x + w / 2, cy = y + h - 22;
		gfx_ring_solid(cx, cy, 10, 2, col_alpha(th.accent, 0.2f));
		gfx_arc_solid(cx, cy, 10, 2, a, a + 1.8f, th.accent);
	} else {
		float cx = x + w / 2, cy = y + h - 22;
		gfx_circle(cx, cy, 13, th.accent);
		if (s == RADIO_PLAYING) gfx_rect(cx - 4.5f, cy - 4.5f, 9, 9, th.on_accent);
		else gfx_tri(cx - 3, cy - 6, cx - 3, cy + 6, cx + 6, cy, th.on_accent);
	}
}

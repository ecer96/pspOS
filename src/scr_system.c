/* System settings: idioma, apodo, fecha y hora, botones y WLAN.
   ◀▶ cambia el valor, ✕ abre el teclado en el apodo. Se guarda al momento. */
#include <stdio.h>
#include <stdlib.h>
#include <pspctrl.h>
#include "ui.h"
#include "gfx.h"
#include "text.h"
#include "settings.h"
#include "widgets.h"
#include "quick.h"
#include "sysconf.h"
#include "osk.h"
#include "lang.h"

#define LIST_X 18.0f
#define LIST_Y 86.0f
#define LIST_W 444.0f
#define LIST_H 150.0f
#define ROW_H 33.0f
#define ROW_STEP 37.0f
#define VISIBLE 4

static const char *languages[] = { "Japanese", "English", "French", "Spanish", "German", "Italian",
                                   "Dutch", "Portuguese", "Russian", "Korean", "Chinese (Trad.)",
                                   "Chinese (Simpl.)" };
static const char *date_formats[] = { "YYYY/MM/DD", "MM/DD/YYYY", "DD/MM/YYYY" };
static const char *labels[SYSCONF_COUNT] = { "Language", "Nickname", "Date format", "Time format",
                                             "Time zone", "Daylight saving", "Enter button",
                                             "WLAN power save" };
static const char *notes[SYSCONF_COUNT] = { "Games and the XMB use it after a restart", "Shown to other players",
                                            "", "", "Moves the clock to your local time", "Adds one hour",
                                            "Button that confirms in system dialogs", "Saves battery on Wi-Fi" };

static int sel, val[SYSCONF_COUNT];
static char nick[64];
static float scroll, anim[SYSCONF_COUNT];

void system_enter(void)
{
	for (int i = 0; i < SYSCONF_COUNT; i++)
		if (i != SC_NICKNAME) val[i] = sysconf_get(i);
	sysconf_nickname(nick, sizeof(nick));
}

static void save(int which, int v)
{
	int r = sysconf_set(which, v);
	if (r < 0) {
		char msg[48];
		snprintf(msg, sizeof(msg), tr("Couldn't save (%08X)"), r);
		ui_toast(msg);
		return;
	}
	val[which] = v;
	/* Los textos cambian de idioma en cuanto se elige otro */
	if (which == SC_LANGUAGE) lang_init();
}

/* Un paso a la izquierda (-1) o a la derecha (+1), dando la vuelta */
static void step(int which, int d)
{
	int v = val[which];
	switch (which) {
	case SC_LANGUAGE: v = (v + d + 12) % 12; break;
	case SC_DATE_FORMAT: v = (v + d + 3) % 3; break;
	case SC_TIMEZONE:
		v += d * 30;
		if (v > 840) v = -720;
		if (v < -720) v = 840;
		break;
	default: v = !v;
	}
	save(which, v);
}

void system_update(const Input *in)
{
	if (in->pressed & PSP_CTRL_CIRCLE) {
		ui_go(SCREEN_HOME);
		return;
	}
	if (in->pressed & PSP_CTRL_TRIANGLE) quick_open(0);
	if ((in->pressed & PSP_CTRL_UP) && sel > 0) sel--;
	if ((in->pressed & PSP_CTRL_DOWN) && sel < SYSCONF_COUNT - 1) sel++;
	if (sel == SC_NICKNAME) {
		char name[64];
		if ((in->pressed & PSP_CTRL_CROSS) && osk_input(tr("Nickname"), nick, name, 26) && name[0]) {
			int r = sysconf_set_nickname(name);
			if (r < 0) ui_toast("Couldn't save the nickname");
			else snprintf(nick, sizeof(nick), "%s", name);
		}
	} else {
		if (in->pressed & PSP_CTRL_LEFT) step(sel, -1);
		if (in->pressed & (PSP_CTRL_RIGHT | PSP_CTRL_CROSS)) step(sel, 1);
	}

	float target = scroll;
	if (sel * ROW_STEP < target) target = sel * ROW_STEP;
	if ((sel - VISIBLE + 1) * ROW_STEP > target) target = (sel - VISIBLE + 1) * ROW_STEP;
	scroll += (target - scroll) * 0.5f;
	for (int i = 0; i < SYSCONF_COUNT; i++) anim[i] += ((i == sel ? 1.0f : 0.0f) - anim[i]) * 0.55f;
}

static void value_text(int i, char *out, int n)
{
	int v = val[i];
	switch (i) {
	case SC_LANGUAGE: snprintf(out, n, "%s", v >= 0 && v < 12 ? languages[v] : "?"); break;
	case SC_NICKNAME: snprintf(out, n, "%s", nick); break;
	case SC_DATE_FORMAT: snprintf(out, n, "%s", date_formats[v % 3]); break;
	case SC_TIME_FORMAT: snprintf(out, n, "%s", v ? "12-hour" : "24-hour"); break;
	case SC_TIMEZONE: snprintf(out, n, "UTC%c%02d:%02d", v < 0 ? '-' : '+', abs(v) / 60, abs(v) % 60); break;
	case SC_BUTTONS: snprintf(out, n, "%s", v ? "Cross" : "Circle"); break;
	default: snprintf(out, n, "%s", v ? "On" : "Off");
	}
}

static void draw_row(int i, float y)
{
	float a = anim[i];
	gfx_rrect(LIST_X, y, LIST_W, ROW_H, 4, col_mix(th.panel, th.accent, a));
	uint32_t fg = col_mix(th.text, th.on_accent, a), dim = col_mix(th.dim, th.on_accent, a);
	text_draw(LIST_X + 14, y + (notes[i][0] ? 15 : 21), labels[i], 0.58f, fg, ALIGN_LEFT, 1);
	if (notes[i][0]) text_draw(LIST_X + 14, y + 27, notes[i], 0.42f, dim, ALIGN_LEFT, 0);
	char v[64];
	value_text(i, v, sizeof(v));
	float rx = LIST_X + LIST_W - 14;
	if (a > 0.05f && i != SC_NICKNAME) {
		/* Flechas ◀ ▶ alrededor del valor elegido */
		float cy = y + ROW_H / 2, w = text_width(v, 0.55f, 1);
		gfx_tri(rx, cy, rx - 5, cy - 5, rx - 5, cy + 5, col_alpha(th.on_accent, a));
		rx -= 12;
		float lx = rx - w - 12;
		gfx_tri(lx, cy, lx + 5, cy - 5, lx + 5, cy + 5, col_alpha(th.on_accent, a));
	}
	text_draw(rx, y + 21, v, 0.55f, fg, ALIGN_RIGHT, 1);
}

void system_draw(void)
{
	w_topbar();
	text_draw(18, 77, "System", 1.1f, th.text, ALIGN_LEFT, 1);
	gfx_clip(LIST_X, LIST_Y, LIST_W, LIST_H);
	int first = (int)(scroll / ROW_STEP);
	for (int i = first; i < SYSCONF_COUNT && i <= first + VISIBLE; i++)
		draw_row(i, LIST_Y + i * ROW_STEP - scroll);
	gfx_noclip();
	w_bottombar(sel == SC_NICKNAME ? "Edit" : "Change", "Back", NULL, "Options");
}

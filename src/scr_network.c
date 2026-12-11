/* Network: redes cercanas y conexiones guardadas a la izquierda (L / R
   cambia), estado de la conexión a la derecha. */
#include <math.h>
#include <stdio.h>
#include <pspctrl.h>
#include "ui.h"
#include "gfx.h"
#include "text.h"
#include "settings.h"
#include "widgets.h"
#include "quick.h"
#include "net.h"
#include "lang.h"

#define LIST_X 18.0f
#define LIST_Y 86.0f
#define LIST_W 244.0f
#define LIST_H 150.0f
#define ROW_H 33.0f
#define ROW_STEP 37.0f
#define VISIBLE 4
#define MAX_ROWS (MAX_NEARBY > MAX_PROFILES ? MAX_NEARBY : MAX_PROFILES)

enum { TAB_NEARBY, TAB_SAVED, TABS };
static const char *tab_names[TABS] = { "Nearby", "Saved" };
static const char *security[] = { "OPEN", "WEP", "WPA" };
static int tab, sel, last_state;
static float scroll, anim[MAX_ROWS], tab_anim[TABS], info_at = -10;
static NetInfo info;
static char mac[24];

static int busy(int s)
{
	return s == NET_SCANNING || s == NET_JOINING || s == NET_GETTING_IP;
}

static int linked(void)
{
	int s = net_state();
	return busy(s) || s == NET_CONNECTED;
}

static int row_count(void)
{
	return tab == TAB_NEARBY ? net_nearby_count : net_profile_count;
}

/* Conexión guardada de la fila, o -1 si la red no está guardada */
static int row_profile(int i)
{
	return tab == TAB_NEARBY ? net_nearby[i].profile : i;
}

static void search(void)
{
	if (!sys_wlan_switch() || linked() || net_scanning()) return;
	int r = net_scan();
	if (r < 0) {
		char m[64];
		snprintf(m, sizeof(m), tr("Couldn't search (%08X)"), r);
		ui_toast(m);
	}
}

void network_enter(void)
{
	net_load_profiles();
	if (!mac[0]) net_mac(mac, sizeof(mac));
	if (sel >= row_count()) sel = 0;
	search();
}

static void toggle(void)
{
	char m[80];
	int p = row_profile(sel);
	if (p >= 0 && net_active() == p && linked()) {
		net_disconnect();
		ui_toast("Disconnected");
		return;
	}
	if (p < 0) {
		ui_toast("Save this network first in the system's Network Settings");
		return;
	}
	if (!sys_wlan_switch()) {
		ui_toast("Turn on the WLAN switch first");
		return;
	}
	int r = net_connect(p);
	if (r < 0) {
		snprintf(m, sizeof(m), tr("Couldn't start Wi-Fi (%08X)"), r);
		ui_toast(m);
	}
}

void network_update(const Input *in)
{
	if (in->pressed & PSP_CTRL_CIRCLE) {
		ui_go(SCREEN_HOME);
		return;
	}
	if (in->pressed & PSP_CTRL_TRIANGLE) quick_open(0);
	if (in->pressed & (PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER)) {
		tab = !tab;
		sel = 0;
		scroll = 0;
	}
	if ((in->pressed & PSP_CTRL_UP) && sel > 0) sel--;
	if ((in->pressed & PSP_CTRL_DOWN) && sel < row_count() - 1) sel++;
	if ((in->pressed & PSP_CTRL_CROSS) && row_count()) toggle();
	if (in->pressed & PSP_CTRL_SQUARE) {
		if (linked()) ui_toast("Disconnect to search for networks");
		else search();
	}
	net_scanning();
	if (sel >= row_count()) sel = row_count() ? row_count() - 1 : 0;

	/* Avisos al terminar de conectar o al fallar */
	int s = net_state();
	if (s != last_state && net_active() >= 0) {
		char m[80];
		if (s == NET_CONNECTED) {
			snprintf(m, sizeof(m), tr("Connected to %s"), net_profiles[net_active()].name);
			ui_toast(m);
			info_at = -10;
		} else if (s == NET_FAILED) {
			snprintf(m, sizeof(m), tr("Couldn't connect to %s"), net_profiles[net_active()].name);
			ui_toast(m);
		}
	}
	last_state = s;
	if (s == NET_CONNECTED && ui_now() - info_at > 1) {
		net_info(&info);
		info_at = ui_now();
	}

	float target = scroll;
	if (sel * ROW_STEP < target) target = sel * ROW_STEP;
	if ((sel - VISIBLE + 1) * ROW_STEP > target) target = (sel - VISIBLE + 1) * ROW_STEP;
	scroll += (target - scroll) * 0.5f;
	for (int i = 0; i < MAX_ROWS; i++) anim[i] += ((i == sel ? 1.0f : 0.0f) - anim[i]) * 0.55f;
	for (int t = 0; t < TABS; t++) tab_anim[t] += ((t == tab ? 1.0f : 0.0f) - tab_anim[t]) * 0.5f;
}

static void draw_header(void)
{
	text_draw(18, 77, "Network", 1.1f, th.text, ALIGN_LEFT, 1);
	char label[TABS][24];
	int counts[TABS] = { net_nearby_count, net_profile_count };
	float w[TABS], x = 462;
	for (int t = TABS - 1; t >= 0; t--) {
		snprintf(label[t], sizeof(label[t]), "%s  %d", tab_names[t], counts[t]);
		w[t] = text_width(label[t], 0.5f, 1) + 16;
		x -= w[t] + (t < TABS - 1 ? 4 : 0);
	}
	for (int t = 0; t < TABS; t++) {
		float a = tab_anim[t];
		gfx_rrect(x, 58, w[t], 20, 4, col_mix(th.panel, th.accent, a));
		text_draw(x + w[t] / 2, 72, label[t], 0.5f, col_mix(th.text, th.on_accent, a), ALIGN_CENTER, 1);
		x += w[t] + 4;
	}
}

static void signal_bars(float x, float by, int pct, uint32_t on, uint32_t off)
{
	int lit = pct >= 75 ? 4 : pct >= 50 ? 3 : pct >= 25 ? 2 : pct > 0;
	for (int i = 0; i < 4; i++) {
		float h = 4 + i * 3;
		gfx_rrect(x + i * 5, by - h, 3, h, 1, i < lit ? on : off);
	}
}

static void draw_row(int i, float y)
{
	float a = anim[i];
	gfx_rrect(LIST_X, y, LIST_W, ROW_H, 4, col_mix(th.panel, th.accent, a));
	uint32_t fg = col_mix(th.text, th.on_accent, a), dim = col_mix(th.dim, th.on_accent, a);
	const char *title, *sub;
	char subbuf[48], fit[96];
	int p = row_profile(i), s = net_state();
	if (tab == TAB_NEARBY) {
		const NetAP *ap = &net_nearby[i];
		title = ap->ssid;
		snprintf(subbuf, sizeof(subbuf), tr("%sChannel %d"), p >= 0 ? tr("Saved  ·  ") : "", ap->channel);
		sub = subbuf;
		signal_bars(LIST_X + LIST_W - 30, y + 24, ap->strength, fg, col_alpha(dim, 0.35f));
	} else {
		const NetProfile *np = &net_profiles[i];
		title = np->name;
		sub = np->ssid[0] ? np->ssid : "Hidden network";
		text_spaced(LIST_X + LIST_W - 12, y + 21, security[np->secure >= 0 && np->secure <= 2 ? np->secure : 2],
		            0.4f, fg, LABEL_GAP, ALIGN_RIGHT, 0);
	}
	/* Punto en la red conectada (late mientras conecta) */
	if (p >= 0 && net_active() == p && linked()) {
		float pulse = s == NET_CONNECTED ? 1 : 0.5f + 0.5f * sinf(ui_now() * 6);
		gfx_circle(LIST_X + 14, y + ROW_H / 2, 3.5f, col_alpha(a > 0.5f ? th.on_accent : th.accent, pulse));
	}
	text_fit(title, 0.58f, 1, LIST_W - 80, fit, sizeof(fit));
	text_draw(LIST_X + 26, y + 15, fit, 0.58f, fg, ALIGN_LEFT, 1);
	text_fit(sub, 0.42f, 0, LIST_W - 80, fit, sizeof(fit));
	text_draw(LIST_X + 26, y + 27, fit, 0.42f, dim, ALIGN_LEFT, 0);
}

static void draw_list(void)
{
	if (!row_count()) {
		const char *msg = tab == TAB_SAVED ? "No saved connections"
		                : net_scanning() ? "Searching..." : "No networks found";
		const char *hint = tab == TAB_SAVED ? "Add one in the system's Network Settings"
		                 : sys_wlan_switch() ? "Press Square to search again" : "Turn on the WLAN switch";
		text_draw(LIST_X, LIST_Y + 24, msg, 0.65f, th.dim, ALIGN_LEFT, 0);
		text_draw(LIST_X, LIST_Y + 42, hint, 0.48f, th.dim, ALIGN_LEFT, 0);
		return;
	}
	gfx_clip(LIST_X, LIST_Y, LIST_W, LIST_H);
	int first = (int)(scroll / ROW_STEP);
	for (int i = first; i < row_count() && i <= first + VISIBLE; i++)
		draw_row(i, LIST_Y + i * ROW_STEP - scroll);
	gfx_noclip();
}

static void kv(float x, float y, const char *k, const char *v)
{
	text_spaced(x, y, k, 0.36f, th.dim, LABEL_GAP, ALIGN_LEFT, 0);
	text_draw(x + 166, y, v, 0.48f, th.text, ALIGN_RIGHT, 0);
}

static void draw_status(float x, float y, float w, float h)
{
	gfx_rrect(x, y, w, h, 6, th.panel);
	int s = net_state();
	const char *title, *sub = "";
	const char *name = net_active() >= 0 ? net_profiles[net_active()].name : "";
	if (!sys_wlan_switch()) title = "Wi-Fi is off", sub = "Turn on the WLAN switch";
	else if (s == NET_SCANNING) title = "Searching...", sub = name;
	else if (s == NET_JOINING) title = "Joining...", sub = name;
	else if (s == NET_GETTING_IP) title = "Getting address...", sub = name;
	else if (s == NET_CONNECTED) title = "Connected", sub = name;
	else if (s == NET_FAILED) title = "Couldn't connect", sub = "Check the password or signal";
	else if (net_scanning()) title = "Looking for networks";
	else title = "Not connected";

	char fit[64], buf[32];
	text_draw(x + 12, y + 24, title, 0.7f, th.text, ALIGN_LEFT, 1);
	text_fit(sub, 0.48f, 0, w - 24, fit, sizeof(fit));
	text_draw(x + 12, y + 40, fit, 0.48f, th.dim, ALIGN_LEFT, 0);

	if (busy(s) || (s != NET_CONNECTED && net_scanning())) {
		float a = ui_now() * 6, cx = x + w - 20, cy = y + 20;
		gfx_ring_solid(cx, cy, 8, 2, col_alpha(th.accent, 0.2f));
		gfx_arc_solid(cx, cy, 8, 2, a, a + 1.8f, th.accent);
	}
	float ky = y + 66;
	if (s == NET_CONNECTED) {
		signal_bars(x + w - 32, y + 26, info.strength, th.accent, th.line);
		snprintf(buf, sizeof(buf), "%d%%", info.strength);
		kv(x + 12, ky, "SIGNAL", buf);
		kv(x + 12, ky + 16, "IP", info.ip[0] ? info.ip : "-");
		kv(x + 12, ky + 32, "GATEWAY", info.gateway[0] ? info.gateway : "-");
		snprintf(buf, sizeof(buf), "%d", info.channel);
		kv(x + 12, ky + 48, "CHANNEL", info.channel ? buf : "-");
	}
	kv(x + 12, y + h - 10, "MAC", mac);
}

void network_draw(void)
{
	w_topbar();
	draw_header();
	draw_list();
	draw_status(272, LIST_Y, 190, 150);
	const char *cross = NULL;
	if (row_count()) {
		int p = row_profile(sel);
		cross = p >= 0 && net_active() == p && linked() ? "Disconnect" : "Connect";
	}
	w_bottombar(cross, "Back", linked() ? NULL : "Search", "Options");
}

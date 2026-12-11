/* Your music: pestañas Songs / Albums / Playlists, lista a la izquierda y
   el reproductor a la derecha. */
#include <math.h>
#include <stdio.h>
#include <pspctrl.h>
#include "ui.h"
#include "gfx.h"
#include "text.h"
#include "settings.h"
#include "widgets.h"
#include "quick.h"
#include "music_ui.h"
#include "player.h"
#include "radio.h"
#include "lang.h"

#define LIST_X 18.0f
#define LIST_Y 86.0f
#define LIST_W 244.0f
#define LIST_H 150.0f
#define ROW_H 33.0f
#define ROW_STEP 37.0f
#define VISIBLE 4

enum { TAB_SONGS, TAB_ALBUMS, TAB_PLAYLISTS, TAB_RADIO, TABS };
static const char *tab_names[TABS] = { "Songs", "Albums", "Playlists", "Radio" };

static int tab, drill = -1; /* drill: álbum o lista abierta */
static int items[MAX_SONGS], count, sel;
static float scroll, tab_anim[TABS];

static int showing_songs(void)
{
	return tab == TAB_SONGS || drill >= 0;
}

static int was_ready;

static void rebuild(void)
{
	was_ready = music_ready();
	if (tab == TAB_RADIO) {
		radio_load();
		count = station_count;
		for (int i = 0; i < count; i++) items[i] = i;
	} else if (drill >= 0 && tab == TAB_ALBUMS) count = music_album_songs(drill, items, MAX_SONGS);
	else if (drill >= 0) count = music_playlist_songs(drill, items, MAX_SONGS);
	else if (!was_ready) count = 0;
	else {
		count = tab == TAB_SONGS ? song_count : tab == TAB_ALBUMS ? album_count : playlist_count;
		for (int i = 0; i < count; i++) items[i] = i;
	}
	sel = 0;
	scroll = 0;
}

void music_enter(void)
{
	music_scan();
	rebuild();
}

static float *row_anim(int i)
{
	if (showing_songs()) return &songs[items[i]].anim;
	if (tab == TAB_RADIO) return &stations[items[i]].anim;
	return tab == TAB_ALBUMS ? &albums[items[i]].anim : &playlists[items[i]].anim;
}

void music_update(const Input *in)
{
	if (!was_ready && music_ready()) rebuild();
	if (in->pressed & PSP_CTRL_CIRCLE) {
		if (drill >= 0) {
			sel = drill;
			drill = -1;
			int keep = sel;
			rebuild();
			sel = keep;
		} else {
			ui_go(SCREEN_HOME);
		}
		return;
	}
	if (in->pressed & PSP_CTRL_TRIANGLE) quick_open(0);
	if (drill < 0 && (in->pressed & PSP_CTRL_LEFT) && tab > 0) tab--, rebuild();
	if (drill < 0 && (in->pressed & PSP_CTRL_RIGHT) && tab < TABS - 1) tab++, rebuild();
	if ((in->pressed & PSP_CTRL_UP) && sel > 0) sel--;
	if ((in->pressed & PSP_CTRL_DOWN) && sel < count - 1) sel++;
	if (in->pressed & PSP_CTRL_LTRIGGER) player_prev();
	if (in->pressed & PSP_CTRL_RTRIGGER) player_next();
	if ((in->pressed & PSP_CTRL_CROSS) && count && tab == TAB_RADIO) {
		if (radio_station() == items[sel] && radio_state() != RADIO_ERROR) radio_stop();
		else radio_play(items[sel]);
	} else if ((in->pressed & PSP_CTRL_CROSS) && count) {
		if (!showing_songs()) {
			drill = items[sel];
			rebuild();
		} else if (items[sel] == player_current()) {
			player_toggle();
		} else {
			player_play(items, count, sel);
		}
	}

	float target = scroll;
	if (sel * ROW_STEP < target) target = sel * ROW_STEP;
	if ((sel - VISIBLE + 1) * ROW_STEP > target) target = (sel - VISIBLE + 1) * ROW_STEP;
	scroll += (target - scroll) * 0.5f;
	for (int i = 0; i < count; i++) {
		float *a = row_anim(i);
		*a += ((i == sel ? 1.0f : 0.0f) - *a) * 0.55f;
	}
	for (int t = 0; t < TABS; t++) tab_anim[t] += ((t == tab ? 1.0f : 0.0f) - tab_anim[t]) * 0.5f;
}

static void draw_tabs(void)
{
	float w[TABS], x = 462;
	for (int t = TABS - 1; t >= 0; t--) {
		w[t] = text_width(tab_names[t], 0.5f, 1) + 20;
		x -= w[t] + (t < TABS - 1 ? 4 : 0);
	}
	for (int t = 0; t < TABS; t++) {
		float a = drill >= 0 ? (t == tab) * 0.5f : tab_anim[t];
		gfx_rrect(x, 58, w[t], 20, 4, col_mix(th.panel, th.accent, a));
		if (a < 0.95f) gfx_rrect_line(x, 58, w[t], 20, 4, col_alpha(th.line, 1 - a));
		text_draw(x + w[t] / 2, 72, tab_names[t], 0.5f, col_mix(th.text, th.on_accent, a), ALIGN_CENTER, 1);
		x += w[t] + 4;
	}
}

static void draw_header(void)
{
	char head[64], fit[96];
	const char *title = "Your music";
	if (drill >= 0 && tab == TAB_ALBUMS) {
		snprintf(head, sizeof(head), tr("ALBUM  /  %d SONGS"), count);
		title = albums[drill].name;
	} else if (drill >= 0) {
		snprintf(head, sizeof(head), tr("PLAYLIST  /  %d SONGS"), count);
		title = playlists[drill].name;
	} else {
		head[0] = 0;
	}
	text_spaced(18, 52, head, LABEL_SIZE, th.accent, LABEL_GAP, ALIGN_LEFT, 0);
	text_fit(title, 1.1f, 1, 250, fit, sizeof(fit));
	text_draw(18, 77, fit, 1.1f, th.text, ALIGN_LEFT, 1);
	draw_tabs();
}

static void eq_bars(float x, float cy, uint32_t c, int moving)
{
	for (int i = 0; i < 3; i++) {
		float h = moving ? 4 + 4 * (1 + sinf(ui_now() * (5 + i * 2.3f) + i)) : 4 + i * 2;
		gfx_rect(x + i * 4, cy + 6 - h, 2.4f, h, c);
	}
}

static void draw_row(int i, float y)
{
	float a = *row_anim(i);
	gfx_rrect(LIST_X, y, LIST_W, ROW_H, 4, col_mix(th.panel, th.accent, a));
	if (a < 0.95f) gfx_rrect_line(LIST_X, y, LIST_W, ROW_H, 4, col_alpha(th.line, 1 - a));
	uint32_t fg = col_mix(th.text, th.on_accent, a), dim = col_mix(th.dim, th.on_accent, a);
	const char *title, *sub;
	char right[24] = "", num[12], fit[96];
	if (showing_songs()) {
		const Song *s = &songs[items[i]];
		title = s->title;
		sub = s->artist;
		snprintf(right, sizeof(right), "%d:%02d", s->secs / 60, s->secs % 60);
	} else if (tab == TAB_RADIO) {
		title = stations[items[i]].name;
		sub = radio_station() == items[i] && radio_text()[0] ? radio_text() : stations[items[i]].url + 7;
	} else if (tab == TAB_ALBUMS) {
		title = albums[items[i]].name;
		sub = albums[items[i]].artist;
		snprintf(right, sizeof(right), "%d", albums[items[i]].count);
	} else {
		title = playlists[items[i]].name;
		sub = "Playlist";
	}
	if (showing_songs() && items[i] == player_current()) {
		eq_bars(LIST_X + 12, y + ROW_H / 2, fg, !player_paused());
	} else if (tab == TAB_RADIO && radio_station() == items[i] && radio_state() != RADIO_ERROR) {
		eq_bars(LIST_X + 12, y + ROW_H / 2, fg, radio_state() == RADIO_PLAYING);
	} else {
		snprintf(num, sizeof(num), "%02d", i + 1);
		text_spaced(LIST_X + 12, y + 21, num, 0.45f, dim, 1, ALIGN_LEFT, 0);
	}
	text_fit(title, 0.58f, 1, LIST_W - 96, fit, sizeof(fit));
	text_draw(LIST_X + 38, y + 15, fit, 0.58f, fg, ALIGN_LEFT, 1);
	text_fit(sub, 0.42f, 0, LIST_W - 96, fit, sizeof(fit));
	text_draw(LIST_X + 38, y + 27, fit, 0.42f, dim, ALIGN_LEFT, 0);
	text_spaced(LIST_X + LIST_W - 12, y + 21, right, 0.45f, fg, 1, ALIGN_RIGHT, 0);
}

static void draw_list(void)
{
	if (!was_ready && tab != TAB_RADIO) {
		float a = ui_now() * 6, cx = LIST_X + 12, cy = LIST_Y + 20;
		gfx_ring_solid(cx, cy, 10, 2, col_alpha(th.accent, 0.2f));
		gfx_arc_solid(cx, cy, 10, 2, a, a + 1.8f, th.accent);
		return;
	}
	if (!count) {
		text_draw(LIST_X, LIST_Y + 24, tab == TAB_PLAYLISTS ? "No playlists yet" : "No music yet", 0.65f, th.dim, ALIGN_LEFT, 0);
		text_draw(LIST_X, LIST_Y + 42, tab == TAB_PLAYLISTS ? "Add .m3u files to ms0:/MUSIC" : "Copy MP3s to ms0:/MUSIC",
		          0.48f, th.dim, ALIGN_LEFT, 0);
		return;
	}
	gfx_clip(LIST_X, LIST_Y, LIST_W, LIST_H);
	int first = (int)(scroll / ROW_STEP);
	for (int i = first; i < count && i <= first + VISIBLE; i++)
		draw_row(i, LIST_Y + i * ROW_STEP - scroll);
	gfx_noclip();
}

void music_draw(void)
{
	w_topbar();
	draw_header();
	draw_list();
	const Song *s = NULL;
	if (player_current() >= 0) s = &songs[player_current()];
	else if (count && showing_songs()) s = &songs[items[sel]];
	if (tab == TAB_RADIO || radio_station() >= 0) {
		radio_panel(272, LIST_Y, 190, 150, radio_station() >= 0 ? radio_station() : count ? items[sel] : -1);
		w_bottombar(tab == TAB_RADIO ? "Play / Stop" : "Play", "Back", NULL, "Options");
		return;
	}
	music_panel(272, LIST_Y, 190, 150, s);
	w_bottombar("Play / Pause", "Back", NULL, "Options");
}

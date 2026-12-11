/* Home: tiles de secciones arriba y «Continue playing» abajo. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <pspctrl.h>
#include "ui.h"
#include "gfx.h"
#include "text.h"
#include "settings.h"
#include "widgets.h"
#include "quick.h"
#include "lang.h"

#define TILE_W 51.0f
#define TILE_H 46.0f
#define TILE_GAP 5.5f
#define TILE_Y 41.0f

static const char *tile_names[TILE_COUNT] = { "Photos", "Music", "Video", "Games", "Network", "Browser", "Store", "Settings" };
static int tile = TILE_GAMES, focus;
static float anim[TILE_COUNT], focus_anim;

/* El navegador (Tilefinch) y la tienda (PSPStore) son homebrew aparte: se
   buscan en la biblioteca por su carpeta, sin importar mayúsculas */
static void open_app(const char *dir, const char *missing)
{
	int n = strlen(dir);
	for (int i = 0; i < lib_count; i++)
		for (const char *p = lib[i].path; *p; p++)
			if (!strncasecmp(p, dir, n)) {
				ui_launch(&lib[i]);
				return;
			}
	ui_toast(missing);
}

static void open_tile(void)
{
	switch (tile) {
	case TILE_GAMES: ui_go(SCREEN_GAMES); break;
	case TILE_PHOTOS: ui_go(SCREEN_PHOTOS); break;
	case TILE_MUSIC: ui_go(SCREEN_MUSIC); break;
	case TILE_NETWORK: ui_go(SCREEN_NETWORK); break;
	case TILE_VIDEO: ui_go(SCREEN_VIDEO); break;
	case TILE_BROWSER: open_app("/TILEFINCH/", "Install Tilefinch in PSP/GAME/TILEFINCH"); break;
	case TILE_STORE: open_app("/PSPSTORE/", "Install PSPStore in PSP/GAME/PSPStore"); break;
	case TILE_SETTINGS: quick_open(0); break;
	}
}

void home_update(const Input *in)
{
	int idx, count;
	Entry *hero = ui_hero(&idx, &count);
	if (in->pressed & PSP_CTRL_TRIANGLE) quick_open(0);
	if (focus == 0) {
		if ((in->pressed & PSP_CTRL_LEFT) && tile > 0) tile--;
		if ((in->pressed & PSP_CTRL_RIGHT) && tile < TILE_COUNT - 1) tile++;
		if ((in->pressed & PSP_CTRL_DOWN) && hero) focus = 1;
		if (in->pressed & PSP_CTRL_CROSS) open_tile();
	} else {
		if (in->pressed & (PSP_CTRL_UP | PSP_CTRL_CIRCLE)) focus = 0;
		if ((in->pressed & PSP_CTRL_CROSS) && hero) ui_launch(hero);
	}
	for (int i = 0; i < TILE_COUNT; i++)
		anim[i] += ((i == tile ? 1.0f : 0.0f) - anim[i]) * 0.5f;
	focus_anim += ((float)focus - focus_anim) * 0.5f;
}

static void draw_tiles(void)
{
	for (int i = 0; i < TILE_COUNT; i++) {
		float x = 18 + i * (TILE_W + TILE_GAP), a = anim[i];
		gfx_rrect(x, TILE_Y, TILE_W, TILE_H, 5, col_mix(th.panel, th.accent, a));
		uint32_t fg = col_mix(th.text, th.on_accent, a);
		w_tile_icon(i, x + TILE_W / 2, TILE_Y + 16, fg);
		text_draw(x + TILE_W / 2, TILE_Y + 37, tile_names[i], 0.42f,
		          i == tile ? fg : col_mix(th.dim, th.on_accent, a), ALIGN_CENTER, i == tile);
	}
}

static void draw_resume(float x, float y)
{
	const char *label = "Resume game";
	float w = text_width(label, 0.5f, 1) + 32;
	if (focus_anim > 0.02f)
		gfx_rrect_line(x - 3, y - 3, w + 6, 26, 5, col_alpha(th.text, focus_anim));
	gfx_rrect(x, y, w, 20, 3, th.accent);
	gfx_tri(x + 10, y + 6, x + 10, y + 14, x + 17, y + 10, th.on_accent);
	text_draw(x + 23, y + 14, label, 0.5f, th.on_accent, ALIGN_LEFT, 1);
}

void home_draw(void)
{
	w_topbar();
	draw_tiles();

	int idx, count;
	Entry *hero = ui_hero(&idx, &count);
	float x = 18;
	if (!hero) {
		text_draw(x, 150, "No games yet", 1.1f, th.text, ALIGN_LEFT, 1);
		text_draw(x, 170, "Copy ISOs to ms0:/ISO", 0.55f, th.dim, ALIGN_LEFT, 0);
	} else {
		gfx_circle(x + 2, 116.5f, 1.8f, th.accent);
		text_spaced(x + 9, 120, ui_is_last(hero) ? "CONTINUE PLAYING" : "READY TO PLAY",
		            LABEL_SIZE, th.accent, LABEL_GAP, ALIGN_LEFT, 0);
		char fit[96], sub[96];
		text_fit(hero->title, 1.1f, 1, 255, fit, sizeof(fit));
		text_draw(x, 150, fit, 1.1f, th.text, ALIGN_LEFT, 1);
		snprintf(sub, sizeof(sub), tr("%s  ·  %02d of %02d"), tr(hero->sub), idx + 1, count);
		text_draw(x, 170, sub, 0.55f, th.dim, ALIGN_LEFT, 0);
		draw_resume(x, 202);
	}
	w_art(288, 108, 174, 124, hero);
	w_bottombar("Select", "Back", NULL, "Options");
}

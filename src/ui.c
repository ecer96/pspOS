/* Control de pantallas, avisos y el «último juego abierto». */
#include <pspiofilemgr.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "ui.h"
#include "gfx.h"
#include "text.h"
#include "settings.h"
#include "quick.h"
#include "launch.h"
#include "theme.h"
#include "lang.h"

#define STEP (1.0f / 60)
#define LAST_FILE "ms0:/PSP/PSPOS/last.txt"

static int screen;
static float now;
static char toast[80];
static float toast_t;
static char last_path[192];

float ui_now(void)
{
	return now;
}

void ui_toast(const char *msg)
{
	snprintf(toast, sizeof(toast), "%s", msg);
	toast_t = 2.5f;
}

void ui_go(int s)
{
	if (s == SCREEN_MUSIC) music_enter();
	if (s == SCREEN_PHOTOS) photos_enter();
	if (s == SCREEN_NETWORK) network_enter();
	if (s == SCREEN_THEMES) themes_enter();
	if (s == SCREEN_USB) usb_enter();
	if (s == SCREEN_VIDEO) video_enter();
	if (s == SCREEN_SYSTEM) system_enter();
	if (s == SCREEN_CAMERA) camera_enter();
	screen = s;
}

int ui_is_last(const Entry *e)
{
	return last_path[0] && !strcmp(e->path, last_path);
}

static void load_last(void)
{
	SceUID fd = sceIoOpen(LAST_FILE, PSP_O_RDONLY, 0);
	if (fd < 0) return;
	int n = sceIoRead(fd, last_path, sizeof(last_path) - 1);
	last_path[n > 0 ? n : 0] = 0;
	sceIoClose(fd);
}

static void save_last(const char *path)
{
	SceUID fd = sceIoOpen(LAST_FILE, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
	if (fd < 0) return;
	sceIoWrite(fd, path, strlen(path));
	sceIoClose(fd);
}

Entry *ui_hero(int *index, int *count)
{
	static int all[MAX_ENTRIES];
	int n = lib_list(1 << TAB_GAMES | 1 << TAB_APPS, all, MAX_ENTRIES);
	*count = n;
	*index = 0;
	if (!n) return NULL;
	for (int i = 0; i < n; i++)
		if (ui_is_last(&lib[all[i]])) {
			*index = i;
			return &lib[all[i]];
		}
	/* Sin historial: el primer juego, o la primera app */
	for (int i = 0; i < n; i++)
		if (lib[all[i]].tab == TAB_GAMES) {
			*index = i;
			return &lib[all[i]];
		}
	return &lib[all[0]];
}

void ui_launch(Entry *e)
{
	save_last(e->path);
	snprintf(last_path, sizeof(last_path), "%s", e->path);
	int r = launch_entry(e);
	char m[64];
	if (r == LAUNCH_NEED_CFW) snprintf(m, sizeof(m), "ISOs need ARK-4 running");
	else snprintf(m, sizeof(m), tr("Couldn't open it (%08X)"), r);
	ui_toast(m);
}

void ui_init(void)
{
	load_last();
	games_init();
#ifdef START_GAMES
	screen = SCREEN_GAMES;
#endif
}

void ui_update(const Input *in)
{
	now += STEP;
	if (toast_t > 0) toast_t -= STEP;
	if (quick_is_open()) quick_update(in);
	else if (screen == SCREEN_HOME) home_update(in);
	else if (screen == SCREEN_MUSIC) music_update(in);
	else if (screen == SCREEN_PHOTOS) photos_update(in);
	else if (screen == SCREEN_NETWORK) network_update(in);
	else if (screen == SCREEN_THEMES) themes_update(in);
	else if (screen == SCREEN_USB) usb_update(in);
	else if (screen == SCREEN_VIDEO) video_update(in);
	else if (screen == SCREEN_SYSTEM) system_update(in);
	else if (screen == SCREEN_CAMERA) camera_update(in);
	else games_update(in);
	quick_animate();
}

static void draw_toast(void)
{
	if (toast_t <= 0) return;
	float a = fminf(1, toast_t * 2);
	float w = text_width(toast, 0.5f, 0) + 28;
	float x = SCR_W / 2 - w / 2;
	gfx_rrect(x, 210, w, 22, 4, col_alpha(th.panel_hi, a));
	gfx_rrect_line(x, 210, w, 22, 4, col_alpha(th.line, a));
	text_draw(SCR_W / 2, 225, toast, 0.5f, col_alpha(th.text, a), ALIGN_CENTER, 0);
}

void ui_draw(void)
{
	theme_draw_background();
	if (screen == SCREEN_HOME) home_draw();
	else if (screen == SCREEN_MUSIC) music_draw();
	else if (screen == SCREEN_PHOTOS) photos_draw();
	else if (screen == SCREEN_NETWORK) network_draw();
	else if (screen == SCREEN_THEMES) themes_draw();
	else if (screen == SCREEN_USB) usb_draw();
	else if (screen == SCREEN_VIDEO) video_draw();
	else if (screen == SCREEN_SYSTEM) system_draw();
	else if (screen == SCREEN_CAMERA) camera_draw();
	else games_draw();
	draw_toast();
	quick_draw();
}

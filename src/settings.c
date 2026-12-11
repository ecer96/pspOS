/* Tema Horizon y ajustes del panel de opciones. */
#include <psppower.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "settings.h"
#include "gfx.h"
#include "sys.h"
#include "ui.h"
#include "theme.h"
#include "lang.h"

Theme th;

static const struct {
	const char *name;
	uint32_t color;
} accents[] = {
	{ "Lime", RGBA(212, 242, 90, 255) },
	{ "Cyan", RGBA(100, 222, 242, 255) },
	{ "Coral", RGBA(255, 140, 110, 255) },
	{ "Violet", RGBA(180, 150, 255, 255) },
};
#define ACCENTS (int)(sizeof(accents) / sizeof(accents[0]))

static const struct {
	const char *name;
	uint32_t bg, panel, panel_hi, line;
} backgrounds[] = {
	{ "Graphite", RGBA(23, 26, 31, 255), RGBA(33, 37, 44, 255), RGBA(42, 47, 55, 255), RGBA(54, 60, 70, 255) },
	{ "Midnight", RGBA(13, 17, 32, 255), RGBA(23, 29, 50, 255), RGBA(31, 39, 64, 255), RGBA(46, 56, 86, 255) },
	{ "Forest", RGBA(15, 25, 21, 255), RGBA(25, 38, 32, 255), RGBA(33, 48, 41, 255), RGBA(48, 66, 57, 255) },
	{ "Plum", RGBA(27, 19, 31, 255), RGBA(40, 30, 46, 255), RGBA(50, 38, 58, 255), RGBA(68, 54, 80, 255) },
	{ "Black", RGBA(5, 6, 7, 255), RGBA(20, 22, 25, 255), RGBA(28, 31, 35, 255), RGBA(44, 48, 54, 255) },
};
#define BACKGROUNDS (int)(sizeof(backgrounds) / sizeof(backgrounds[0]))

#define SAVE_FILE "ms0:/PSP/PSPOS/settings.txt"

/* accent y background en -1: los del tema */
static int accent = -1;
static int background = -1;

static void apply_overrides(void)
{
	if (accent >= 0) th.accent = accents[accent].color;
	if (background >= 0) {
		th.bg = backgrounds[background].bg;
		th.panel = backgrounds[background].panel;
		th.panel_hi = backgrounds[background].panel_hi;
		th.line = backgrounds[background].line;
	}
}

void settings_save(void)
{
	char buf[192];
	int n = snprintf(buf, sizeof(buf), "theme = %s\naccent = %d\nbackground = %d\ncpu = %d\nphoto = %d\ngrid = %d\n",
	                 theme_name(theme_current()), accent, background, sys_cpu(), theme_photo(), games_grid());
	SceUID fd = sceIoOpen(SAVE_FILE, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
	if (fd < 0) return;
	sceIoWrite(fd, buf, n);
	sceIoClose(fd);
}

static void load(char *theme, int n)
{
	SceUID fd = sceIoOpen(SAVE_FILE, PSP_O_RDONLY, 0);
	if (fd < 0) return;
	char buf[256];
	int len = sceIoRead(fd, buf, sizeof(buf) - 1);
	sceIoClose(fd);
	buf[len > 0 ? len : 0] = 0;
	for (char *line = strtok(buf, "\r\n"); line; line = strtok(NULL, "\r\n")) {
		char *eq = strstr(line, " = ");
		if (!eq) continue;
		*eq = 0;
		const char *v = eq + 3;
		if (!strcmp(line, "theme")) snprintf(theme, n, "%s", v);
		else if (!strcmp(line, "accent")) accent = atoi(v);
		else if (!strcmp(line, "background")) background = atoi(v);
		else if (!strcmp(line, "cpu") && atoi(v) > 0) sys_set_cpu(atoi(v));
		else if (!strcmp(line, "photo")) theme_use_photo(atoi(v));
		else if (!strcmp(line, "grid")) games_set_grid(atoi(v));
	}
	if (accent < -1 || accent >= ACCENTS) accent = -1;
	if (background < -1 || background >= BACKGROUNDS) background = -1;
}

void settings_init(void)
{
	char theme[32] = "";
	theme_scan();
	load(theme, sizeof(theme));
	int t = theme_find(theme);
	theme_apply(t < 0 ? 0 : t);
	apply_overrides();
}

void settings_set_theme(int i)
{
	/* Un tema nuevo trae sus propios colores */
	accent = background = -1;
	theme_apply(i);
	settings_save();
}

int settings_set_photo(const char *path)
{
	if (!theme_set_photo(path)) return 0;
	settings_save();
	return 1;
}

void settings_clear_photo(void)
{
	theme_clear_photo();
	apply_overrides();
	settings_save();
}

static int power_restart; /* 0 apagar, 1 reiniciar */

const char *settings_label(int act)
{
	switch (act) {
	case ACT_THEME: return "THEME";
	case ACT_CPU: return "PROCESSOR";
	case ACT_ACCENT: return "ACCENT";
	case ACT_BACKGROUND: return "BACKGROUND";
	case ACT_BATTERY: return "BATTERY";
	case ACT_WLAN: return "WLAN SWITCH";
	case ACT_USB: return "USB CONNECTION";
	case ACT_SYSTEM: return "SYSTEM";
	case ACT_POWER: return "POWER";
	}
	return "";
}

void settings_value(int act, char *out, int n)
{
	switch (act) {
	case ACT_CPU:
		snprintf(out, n, "%d MHz", sys_cpu());
		break;
	case ACT_THEME:
		snprintf(out, n, "%s", theme_name(theme_current()));
		break;
	case ACT_ACCENT:
		snprintf(out, n, "%s", accent < 0 ? "From theme" : accents[accent].name);
		break;
	case ACT_BACKGROUND:
		snprintf(out, n, "%s", background < 0 ? "From theme" : backgrounds[background].name);
		break;
	case ACT_BATTERY: {
		int p = sys_battery();
		if (p < 0) snprintf(out, n, "No battery");
		else snprintf(out, n, "%d%%%s", p, sys_charging() ? tr(" · charging") : "");
		break;
	}
	case ACT_WLAN:
		snprintf(out, n, "%s", sys_wlan_switch() ? "On" : "Off");
		break;
	case ACT_SYSTEM:
		snprintf(out, n, "Language, clock, buttons");
		break;
	case ACT_USB:
		snprintf(out, n, "Connect to a computer");
		break;
	case ACT_POWER:
		/* El launcher reemplaza al XMB (modo launcher de ARK-4): salir solo
		   lo volvería a abrir, así que aquí se apaga o se reinicia */
		snprintf(out, n, "< %s >", tr(power_restart ? "Restart" : "Turn off"));
		break;
	default:
		out[0] = 0;
	}
}

void settings_activate(int act)
{
	switch (act) {
	case ACT_CPU: {
		int c = sys_cpu();
		sys_set_cpu(c >= 333 ? 222 : c >= 266 ? 333 : 266);
		settings_save();
		break;
	}
	case ACT_THEME:
		ui_go(SCREEN_THEMES);
		break;
	case ACT_USB:
		ui_go(SCREEN_USB);
		break;
	case ACT_SYSTEM:
		ui_go(SCREEN_SYSTEM);
		break;
	case ACT_ACCENT:
	case ACT_BACKGROUND:
		if (act == ACT_ACCENT) accent = accent + 1 < ACCENTS ? accent + 1 : -1;
		else background = background + 1 < BACKGROUNDS ? background + 1 : -1;
		theme_reset_colors();
		apply_overrides();
		settings_save();
		break;
	case ACT_POWER:
		if (power_restart) scePowerRequestColdReset(0);
		else scePowerRequestStandby();
		break;
	}
}

void settings_adjust(int act, int dir)
{
	(void)dir;
	if (act == ACT_POWER) power_restart = !power_restart;
}

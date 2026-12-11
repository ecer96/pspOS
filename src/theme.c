/* Temas: cada carpeta de ms0:/PSP/PSPOS/THEMES trae un theme.txt con sus
   colores y, si quiere, fondo de pantalla, íconos de las tiles y fuentes.
   Ver themes/README.txt. */
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <stdio.h>
#include <stdlib.h>
#include <malloc.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <stddef.h>
#include "theme.h"
#include "image.h"
#include "settings.h"
#include "text.h"
#include "widgets.h"

static const char *icon_files[TILE_COUNT] = { "photos", "music", "video", "games", "network", "browser", "store", "settings" };
static const char *wall_names[] = { "wallpaper.jpg", "wallpaper.png", "wallpaper.bmp" };

static char names[MAX_THEMES][32], dirs[MAX_THEMES][48];
static int count, current;
static Tex wall, icons[TILE_COUNT];
static float wall_dim;
static Theme base; /* colores del tema, sin los cambios de Options */
static int use_photo; /* foto de Photos como fondo, encima del tema */

#define PHOTO_FILE "ms0:/PSP/PSPOS/background.raw"

static const Theme horizon = {
	.bg = RGBA(23, 26, 31, 255),
	.panel = RGBA(33, 37, 44, 255),
	.panel_hi = RGBA(42, 47, 55, 255),
	.line = RGBA(54, 60, 70, 255),
	.text = RGBA(238, 240, 242, 255),
	.dim = RGBA(148, 154, 162, 255),
	.accent = RGBA(212, 242, 90, 255),
	.on_accent = RGBA(20, 23, 27, 255),
};

static char *trim(char *s)
{
	while (isspace((unsigned char)*s)) s++;
	char *e = s + strlen(s);
	while (e > s && isspace((unsigned char)e[-1])) *--e = 0;
	return s;
}

/* #RRGGBB o #RRGGBBAA */
static int parse_color(const char *s, uint32_t *out)
{
	if (*s == '#') s++;
	int n = strlen(s);
	if (n != 6 && n != 8) return 0;
	char *end;
	unsigned long v = strtoul(s, &end, 16);
	if (*end) return 0;
	if (n == 6) v = v << 8 | 0xFF;
	*out = RGBA(v >> 24 & 0xFF, v >> 16 & 0xFF, v >> 8 & 0xFF, v & 0xFF);
	return 1;
}

/* Llama a fn(clave, valor) por cada línea «clave = valor» */
static int read_conf(const char *path, void (*fn)(const char *, const char *, void *), void *arg)
{
	SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0);
	if (fd < 0) return 0;
	static char buf[4096];
	int n = sceIoRead(fd, buf, sizeof(buf) - 1);
	sceIoClose(fd);
	buf[n > 0 ? n : 0] = 0;
	for (char *line = strtok(buf, "\r\n"); line; line = strtok(NULL, "\r\n")) {
		char *eq = strchr(line, '=');
		if (line[0] == '#' || !eq) continue;
		*eq = 0;
		fn(trim(line), trim(eq + 1), arg);
	}
	return 1;
}

static void name_key(const char *k, const char *v, void *arg)
{
	if (!strcasecmp(k, "name")) snprintf(arg, 32, "%s", v);
}

void theme_scan(void)
{
	count = 1;
	strcpy(names[0], "Horizon");
	dirs[0][0] = 0;
	SceUID d = sceIoDopen(THEMES_DIR);
	if (d < 0) return;
	SceIoDirent ent;
	char path[128];
	while (count < MAX_THEMES) {
		memset(&ent, 0, sizeof(ent));
		if (sceIoDread(d, &ent) <= 0) break;
		if (ent.d_name[0] == '.' || !FIO_S_ISDIR(ent.d_stat.st_mode)) continue;
		snprintf(path, sizeof(path), THEMES_DIR "/%s/theme.txt", ent.d_name);
		snprintf(names[count], 32, "%s", ent.d_name);
		if (!read_conf(path, name_key, names[count])) continue;
		snprintf(dirs[count], 48, "%s", ent.d_name);
		count++;
	}
	sceIoDclose(d);
}

int theme_count(void)
{
	return count;
}

const char *theme_name(int i)
{
	return i >= 0 && i < count ? names[i] : "";
}

int theme_find(const char *name)
{
	for (int i = 0; i < count; i++)
		if (!strcasecmp(names[i], name) || !strcasecmp(dirs[i], name)) return i;
	return -1;
}

int theme_current(void)
{
	return current;
}

typedef struct {
	Theme *t;
	float dim;
	char wallpaper[48], font[48], font_bold[48];
} Files;

static void theme_key(const char *k, const char *v, void *arg)
{
	Files *f = arg;
#define C(name) { #name, offsetof(Theme, name) }
	static const struct {
		const char *key;
		size_t off;
	} colors[] = { C(bg), C(panel), C(panel_hi), C(line), C(text), C(dim), C(accent), C(on_accent) };
#undef C
	for (unsigned i = 0; i < sizeof(colors) / sizeof(colors[0]); i++)
		if (!strcasecmp(k, colors[i].key)) {
			parse_color(v, (uint32_t *)((char *)f->t + colors[i].off));
			return;
		}
	if (!strcasecmp(k, "wallpaper")) snprintf(f->wallpaper, sizeof(f->wallpaper), "%s", v);
	else if (!strcasecmp(k, "wallpaper_dim")) f->dim = atoi(v) / 100.0f;
	else if (!strcasecmp(k, "font")) snprintf(f->font, sizeof(f->font), "%s", v);
	else if (!strcasecmp(k, "font_bold")) snprintf(f->font_bold, sizeof(f->font_bold), "%s", v);
}

static void free_images(void)
{
	free(wall.data);
	wall.data = NULL;
	for (int i = 0; i < TILE_COUNT; i++) {
		free(icons[i].data);
		icons[i].data = NULL;
	}
}

static void load_images(const char *dir, const Files *f)
{
	char path[160];
	ImgReq wr = { 512, 512, SCR_W, SCR_H, 1 };
	if (f->wallpaper[0]) {
		snprintf(path, sizeof(path), "%s/%s", dir, f->wallpaper);
		img_load(path, &wr, &wall);
	}
	for (unsigned i = 0; !wall.data && i < sizeof(wall_names) / sizeof(wall_names[0]); i++) {
		snprintf(path, sizeof(path), "%s/%s", dir, wall_names[i]);
		img_load(path, &wr, &wall);
	}
	for (int i = 0; i < TILE_COUNT; i++) {
		ImgReq ir = { 64, 64, 64, 64, 0 };
		snprintf(path, sizeof(path), "%s/icons/%s.png", dir, icon_files[i]);
		img_load(path, &ir, &icons[i]);
	}
	/* La GPU lee de la RAM, no de la caché del CPU */
	sceKernelDcacheWritebackAll();
}

/* Colores y archivos del tema i, sin aplicarlo */
static void read_theme(int i, Files *f, char *dir, int n)
{
	*f->t = horizon;
	f->dim = 0.55f;
	f->wallpaper[0] = f->font[0] = f->font_bold[0] = 0;
	snprintf(dir, n, THEMES_DIR "/%s", dirs[i]);
	if (i == 0) return;
	char path[160];
	snprintf(path, sizeof(path), "%s/theme.txt", dir);
	read_conf(path, theme_key, f);
	if (f->dim < 0) f->dim = 0;
	if (f->dim > 1) f->dim = 1;
}

/* La foto elegida en Photos, guardada ya al tamaño de la pantalla */
static int load_photo(void)
{
	SceUID fd = sceIoOpen(PHOTO_FILE, PSP_O_RDONLY, 0);
	if (fd < 0) return 0;
	int hdr[2], ok = 0;
	if (sceIoRead(fd, hdr, 8) == 8 && hdr[0] > 0 && hdr[0] <= 512 && hdr[1] > 0 && hdr[1] <= 512) {
		uint8_t *d = memalign(16, 512 * 512 * 4);
		ok = d != NULL;
		for (int y = 0; ok && y < hdr[1]; y++)
			ok = sceIoRead(fd, d + y * 512 * 4, hdr[0] * 4) == hdr[0] * 4;
		if (ok) {
			free(wall.data);
			wall = (Tex){ d, 512, 512, hdr[0], hdr[1] };
			sceKernelDcacheWritebackRange(d, 512 * 512 * 4);
		} else {
			free(d);
		}
	}
	sceIoClose(fd);
	return ok;
}

void theme_apply(int i)
{
	if (i < 0 || i >= count) i = 0;
	current = i;
	free_images();
	char dir[96], path[160], bold[160];
	Files f = { &th };
	read_theme(i, &f, dir, sizeof(dir));
	base = th;
	wall_dim = f.dim;
	if (i > 0) load_images(dir, &f);
	if (use_photo && !load_photo()) use_photo = 0;
	if (i == 0) {
		text_set_fonts(NULL, NULL);
		return;
	}

	snprintf(path, sizeof(path), "%s/%s", dir, f.font);
	snprintf(bold, sizeof(bold), "%s/%s", dir, f.font_bold);
	text_set_fonts(f.font[0] ? path : NULL, f.font_bold[0] ? bold : NULL);
}

int theme_peek(int i, Theme *out)
{
	char dir[96];
	Files f = { out };
	if (i < 0 || i >= count) i = 0;
	read_theme(i, &f, dir, sizeof(dir));
	return i > 0;
}

int theme_preview(int i, Tex *out)
{
	char dir[96], path[160];
	Theme t;
	Files f = { &t };
	out->data = NULL;
	if (i <= 0 || i >= count) return 0;
	read_theme(i, &f, dir, sizeof(dir));
	ImgReq rq = { 256, 128, 192, 109, 1 };
	if (f.wallpaper[0]) {
		snprintf(path, sizeof(path), "%s/%s", dir, f.wallpaper);
		img_load(path, &rq, out);
	}
	for (unsigned k = 0; !out->data && k < sizeof(wall_names) / sizeof(wall_names[0]); k++) {
		snprintf(path, sizeof(path), "%s/%s", dir, wall_names[k]);
		img_load(path, &rq, out);
	}
	if (out->data) sceKernelDcacheWritebackRange(out->data, 256 * 128 * 4);
	return out->data != NULL;
}

int theme_set_photo(const char *path)
{
	ImgReq rq = { 512, 512, SCR_W, SCR_H, 1 };
	Tex t;
	if (!img_load(path, &rq, &t)) return 0;
	SceUID fd = sceIoOpen(PHOTO_FILE, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
	if (fd >= 0) {
		int hdr[2] = { t.w, t.h };
		sceIoWrite(fd, hdr, 8);
		for (int y = 0; y < t.h; y++) sceIoWrite(fd, (uint8_t *)t.data + y * 512 * 4, t.w * 4);
		sceIoClose(fd);
	}
	sceKernelDcacheWritebackRange(t.data, 512 * 512 * 4);
	free(wall.data);
	wall = t;
	use_photo = 1;
	return 1;
}

void theme_clear_photo(void)
{
	use_photo = 0;
	sceIoRemove(PHOTO_FILE);
	theme_apply(current);
}

int theme_photo(void)
{
	return use_photo;
}

void theme_use_photo(int on)
{
	use_photo = on;
}

void theme_reset_colors(void)
{
	th = base;
}

void theme_draw_background(void)
{
	if (!wall.data) {
		gfx_rect(0, 0, SCR_W, SCR_H, th.bg);
		return;
	}
	/* Se vuelve a mezclar solo si cambió la imagen, el color o la opacidad */
	static const void *baked;
	static uint32_t baked_bg;
	static float baked_dim = -1;
	if (wall.data != baked || th.bg != baked_bg || wall_dim != baked_dim) {
		gfx_set_wallpaper(&wall, th.bg, wall_dim);
		baked = wall.data;
		baked_bg = th.bg;
		baked_dim = wall_dim;
	}
	gfx_draw_wallpaper();
}

const Tex *theme_icon(int tile)
{
	return tile >= 0 && tile < TILE_COUNT && icons[tile].data ? &icons[tile] : NULL;
}

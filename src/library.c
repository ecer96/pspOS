/* Biblioteca: busca juegos y apps en la Memory Stick (PSP/GAME, con
   carpetas CAT_ de Category Lite, e ISO/) y lee su PARAM.SFO. */
#include <pspiofilemgr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "library.h"

Entry lib[MAX_ENTRIES];
int lib_count;

static uint32_t rd32(const uint8_t *p)
{
	return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

int sfo_get(const uint8_t *sfo, int len, const char *key, char *out, int n)
{
	if (len < 20 || memcmp(sfo, "\0PSF", 4)) return 0;
	uint32_t kt = rd32(sfo + 8), dt = rd32(sfo + 12), count = rd32(sfo + 16);
	for (uint32_t i = 0; i < count && 36 + i * 16 <= (uint32_t)len; i++) {
		const uint8_t *e = sfo + 20 + i * 16;
		uint32_t ko = kt + (e[0] | e[1] << 8), dl = rd32(e + 4), doff = dt + rd32(e + 12);
		if (ko >= (uint32_t)len || strcmp((const char *)sfo + ko, key)) continue;
		if (doff + dl > (uint32_t)len) return 0;
		int m = (int)dl < n - 1 ? (int)dl : n - 1;
		memcpy(out, sfo + doff, m);
		out[m] = 0;
		return 1;
	}
	return 0;
}

uint8_t *pbp_part(const char *path, int idx, int *len)
{
	SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0);
	if (fd < 0) return NULL;
	uint8_t h[40], *buf = NULL;
	if (sceIoRead(fd, h, 40) == 40 && !memcmp(h, "\0PBP", 4)) {
		uint32_t off = rd32(h + 8 + idx * 4), end = rd32(h + 12 + idx * 4);
		if (end > off && end - off < 4 * 1024 * 1024) {
			*len = end - off;
			buf = malloc(*len);
			sceIoLseek(fd, off, PSP_SEEK_SET);
			if (buf && sceIoRead(fd, buf, *len) != *len) {
				free(buf);
				buf = NULL;
			}
		}
	}
	sceIoClose(fd);
	return buf;
}

static int has_ext(const char *name, const char *ext)
{
	int n = strlen(name), e = strlen(ext);
	return n > e && !strcasecmp(name + n - e, ext);
}

static Entry *new_entry(void)
{
	if (lib_count >= MAX_ENTRIES) return NULL;
	Entry *e = &lib[lib_count];
	memset(e, 0, sizeof(*e));
	return e;
}

static void add_eboot(const char *dir, const char *name)
{
	if (!strcasecmp(name, "PSPOS")) return;
	Entry *e = new_entry();
	if (!e) return;
	snprintf(e->path, sizeof(e->path), "%s/%s/EBOOT.PBP", dir, name);
	SceIoStat st;
	if (sceIoGetstat(e->path, &st) < 0) return;

	int len;
	uint8_t *sfo = pbp_part(e->path, 0, &len);
	if (sfo) {
		sfo_get(sfo, len, "TITLE", e->title, sizeof(e->title));
		sfo_get(sfo, len, "CATEGORY", e->cat, sizeof(e->cat));
		free(sfo);
	}
	if (!e->title[0]) snprintf(e->title, sizeof(e->title), "%s", name);
	e->kind = KIND_EBOOT;
	if (!strcmp(e->cat, "ME")) {
		e->tab = TAB_GAMES;
		e->sub = "PlayStation classic";
		e->type = "PS1 GAME";
	} else if (e->cat[0] == 'E' || e->cat[0] == 'U') {
		e->tab = TAB_GAMES;
		e->sub = "PSP game";
		e->type = "PSP GAME";
	} else {
		e->tab = TAB_APPS;
		e->sub = "Homebrew app";
		e->type = "HOMEBREW";
	}
	e->size = st.st_size;
	lib_count++;
}

static void add_iso(const char *dir, const char *name, long long size)
{
	int cso = has_ext(name, ".cso");
	if (!cso && !has_ext(name, ".iso")) return;
	Entry *e = new_entry();
	if (!e) return;
	snprintf(e->path, sizeof(e->path), "%s/%s", dir, name);
	e->kind = cso ? KIND_CSO : KIND_ISO;
	e->tab = TAB_GAMES;
	e->sub = cso ? "PSP game · CSO" : "PSP game · ISO";
	e->type = "PSP GAME";
	e->size = size;
	strcpy(e->cat, "UG");
	if (!cso) {
		int len;
		uint8_t *sfo = iso_file(e->path, "PARAM.SFO", &len);
		if (sfo) {
			sfo_get(sfo, len, "TITLE", e->title, sizeof(e->title));
			free(sfo);
		}
	}
	if (!e->title[0]) {
		snprintf(e->title, sizeof(e->title), "%s", name);
		char *dot = strrchr(e->title, '.');
		if (dot) *dot = 0;
	}
	lib_count++;
}

/* Recorre una carpeta; las subcarpetas se visitan hasta max_depth */
static void scan_dir(const char *dir, int depth, int max_depth, int games)
{
	SceUID d = sceIoDopen(dir);
	if (d < 0) return;
	SceIoDirent ent;
	char sub[192];
	for (;;) {
		memset(&ent, 0, sizeof(ent));
		if (sceIoDread(d, &ent) <= 0) break;
		const char *n = ent.d_name;
		if (n[0] == '.') continue;
		int is_dir = FIO_S_ISDIR(ent.d_stat.st_mode);
		if (games) {
			if (!is_dir) continue;
			if (!strncasecmp(n, "CAT_", 4) && depth < max_depth) {
				snprintf(sub, sizeof(sub), "%s/%s", dir, n);
				scan_dir(sub, depth + 1, max_depth, games);
			} else {
				add_eboot(dir, n);
			}
		} else if (is_dir) {
			if (depth < max_depth) {
				snprintf(sub, sizeof(sub), "%s/%s", dir, n);
				scan_dir(sub, depth + 1, max_depth, games);
			}
		} else {
			add_iso(dir, n, ent.d_stat.st_size);
		}
	}
	sceIoDclose(d);
}

void lib_scan(void)
{
	lib_count = 0;
	scan_dir("ms0:/PSP/GAME", 0, 1, 1);
	scan_dir("ms0:/ISO", 0, 1, 0);
}

int lib_list(int mask, int *out, int max)
{
	int n = 0;
	for (int i = 0; i < lib_count && n < max; i++) {
		if (!(mask & (1 << lib[i].tab))) continue;
		int j = n++;
		while (j > 0 && strcasecmp(lib[out[j - 1]].title, lib[i].title) > 0) {
			out[j] = out[j - 1];
			j--;
		}
		out[j] = i;
	}
	return n;
}

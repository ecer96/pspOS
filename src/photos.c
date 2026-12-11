/* Fotos: busca imágenes en ms0:/PICTURE y las carga en un hilo aparte.
   Las miniaturas se guardan en caché; solo se tienen en memoria las que
   están cerca de la vista. */
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "photos.h"
#include "image.h"
#include "ui.h"

#define TT_W 128
#define TT_H 128
#define KEEP 8 /* miniaturas que se conservan fuera de la vista */

Photo photos[MAX_PHOTOS];
int photo_count;

static char cache_dir[128];
static int scanned, found;
static volatile int ready;
static volatile int win_lo, win_hi, want = -1;
/* Foto grande: el hilo la deja en pend_* y la interfaz la pasa a full_* */
static volatile int pend_ready;
static Tex pend_tex, full_tex;
static int pend_idx, pend_w, pend_h, pend_ok;
static int full_idx = -1, full_w, full_h, full_ok;
static float full_at;

static int is_image(const char *n)
{
	const char *dot = strrchr(n, '.');
	return dot && (!strcasecmp(dot, ".jpg") || !strcasecmp(dot, ".jpeg") ||
	               !strcasecmp(dot, ".png") || !strcasecmp(dot, ".bmp"));
}

static void add(const char *dir, const SceIoDirent *ent)
{
	if (found >= MAX_PHOTOS) return;
	Photo *p = &photos[found++];
	memset(p, 0, sizeof(*p));
	snprintf(p->path, sizeof(p->path), "%s/%s", dir, ent->d_name);
	snprintf(p->name, sizeof(p->name), "%s", ent->d_name);
	const ScePspDateTime *t = &ent->d_stat.sce_st_mtime;
	p->year = t->year;
	p->month = t->month;
	p->day = t->day;
	p->date = (unsigned long long)t->year << 40 | (unsigned long long)t->month << 32 |
	          t->day << 24 | t->hour << 16 | t->minute << 8 | t->second;
	p->size = ent->d_stat.st_size;
}

static void scan_dir(const char *dir, int depth)
{
	SceUID d = sceIoDopen(dir);
	if (d < 0) return;
	SceIoDirent ent;
	char sub[192];
	for (;;) {
		memset(&ent, 0, sizeof(ent));
		if (sceIoDread(d, &ent) <= 0) break;
		if (ent.d_name[0] == '.') continue;
		if (FIO_S_ISDIR(ent.d_stat.st_mode)) {
			if (depth < 2) {
				snprintf(sub, sizeof(sub), "%s/%s", dir, ent.d_name);
				scan_dir(sub, depth + 1);
			}
		} else if (is_image(ent.d_name)) {
			add(dir, &ent);
		}
	}
	sceIoDclose(d);
}

static int newest_first(const void *a, const void *b)
{
	unsigned long long x = ((const Photo *)a)->date, y = ((const Photo *)b)->date;
	return x < y ? 1 : x > y ? -1 : 0;
}

static uint32_t hash(const char *s)
{
	uint32_t h = 5381;
	while (*s) h = (h * 33) ^ (uint8_t)*s++;
	return h;
}

/* La caché guarda solo las filas útiles de la miniatura */
static void cache_path(const Photo *p, char *out, int n)
{
	uint32_t key = hash(p->path) ^ (uint32_t)p->size ^ (uint32_t)p->date;
	snprintf(out, n, "%s/%08lx.th", cache_dir, (unsigned long)key);
}

static int load_cache(const char *path, Tex *t)
{
	SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0);
	if (fd < 0) return 0;
	int hdr[2], ok = 0;
	if (sceIoRead(fd, hdr, 8) == 8 && hdr[0] > 0 && hdr[0] <= TT_W && hdr[1] > 0 && hdr[1] <= TT_H) {
		uint8_t *d = memalign(16, TT_W * TT_H * 4);
		if (d) {
			memset(d, 0, TT_W * TT_H * 4);
			ok = 1;
			for (int y = 0; y < hdr[1] && ok; y++)
				ok = sceIoRead(fd, d + y * TT_W * 4, hdr[0] * 4) == hdr[0] * 4;
			if (ok) *t = (Tex){ d, TT_W, TT_H, hdr[0], hdr[1] };
			else free(d);
		}
	}
	sceIoClose(fd);
	return ok;
}

static void save_cache(const char *path, const Tex *t)
{
	SceUID fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
	if (fd < 0) return;
	int hdr[2] = { t->w, t->h };
	sceIoWrite(fd, hdr, 8);
	for (int y = 0; y < t->h; y++) sceIoWrite(fd, (uint8_t *)t->data + y * TT_W * 4, t->w * 4);
	sceIoClose(fd);
}

/* Las fotos de cámara traen una miniatura dentro del EXIF: leer 64 KB
   es mucho más rápido que decodificar la foto entera */
static int exif_thumb(const char *path, ImgReq *rq, Tex *t)
{
	static uint8_t buf[65536];
	SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0);
	if (fd < 0) return 0;
	int n = sceIoRead(fd, buf, sizeof(buf));
	sceIoClose(fd);
	if (n < 16 || buf[0] != 0xFF || buf[1] != 0xD8) return 0;
	int pos = 2;
	while (pos + 4 <= n && buf[pos] == 0xFF) {
		int marker = buf[pos + 1], len = buf[pos + 2] << 8 | buf[pos + 3];
		int end = pos + 2 + len;
		if (end > n) end = n;
		if (marker == 0xE1 && !memcmp(buf + pos + 4, "Exif", 4)) {
			for (int i = pos + 10; i + 1 < end; i++)
				if (buf[i] == 0xFF && buf[i + 1] == 0xD8)
					for (int j = i + 2; j + 1 < end; j++)
						if (buf[j] == 0xFF && buf[j + 1] == 0xD9) return img_decode(buf + i, j + 2 - i, rq, t);
			return 0;
		}
		if (marker == 0xDA) break;
		pos = end;
	}
	return 0;
}

static void load_thumb(Photo *p)
{
	char cp[192];
	Tex t;
	cache_path(p, cp, sizeof(cp));
	int ok = load_cache(cp, &t);
	if (!ok) {
		ImgReq rq = { TT_W, TT_H, THUMB_W, THUMB_H, 1 };
		ok = exif_thumb(p->path, &rq, &t) || img_load(p->path, &rq, &t);
		if (ok) save_cache(cp, &t);
	}
	if (!ok) {
		p->state = THUMB_NONE;
		return;
	}
	sceKernelDcacheWritebackRange(t.data, TT_W * TT_H * 4);
	p->thumb = t;
	__sync_synchronize();
	p->state = THUMB_READY;
}

static void load_full(int idx)
{
	ImgReq rq = { 512, 512, SCR_W, SCR_H, 0 };
	Tex t = { 0 };
	pend_ok = img_load(photos[idx].path, &rq, &t);
	if (pend_ok) sceKernelDcacheWritebackRange(t.data, 512 * 512 * 4);
	pend_tex = t;
	pend_idx = idx;
	pend_w = rq.src_w;
	pend_h = rq.src_h;
	__sync_synchronize();
	pend_ready = 1;
}

static int worker(SceSize args, void *argp)
{
	int done = -1; /* última foto grande entregada */
	scan_dir("ms0:/PICTURE", 0);
	qsort(photos, found, sizeof(Photo), newest_first);
	photo_count = found;
	__sync_synchronize();
	ready = 1;
	for (;;) {
		int w = want;
		if (w < 0) done = -1;
		if (w >= 0 && w != done && !pend_ready) {
			load_full(w);
			done = w;
			continue;
		}
		int lo = win_lo, hi = win_hi, busy = 0;
		for (int i = lo; i < hi && i < photo_count; i++)
			if (photos[i].state == THUMB_PENDING) {
				photos[i].state = THUMB_LOADING;
				load_thumb(&photos[i]);
				busy = 1;
				break;
			}
		sceKernelDelayThread(busy ? 500 : 16000);
	}
	return 0;
}

void photos_scan(const char *dir)
{
	if (scanned) return;
	scanned = 1;
	snprintf(cache_dir, sizeof(cache_dir), "%s", dir);
	sceIoMkdir(cache_dir, 0777);
	SceUID th = sceKernelCreateThread("photos", worker, 0x38, 0x20000, PSP_THREAD_ATTR_USER, NULL);
	if (th >= 0) sceKernelStartThread(th, 0, NULL);
}

int photos_ready(void)
{
	return ready;
}

void photos_window(int lo, int hi)
{
	win_lo = lo;
	win_hi = hi;
	for (int i = 0; i < photo_count; i++) {
		Photo *p = &photos[i];
		if (p->state == THUMB_READY && (i < lo - KEEP || i >= hi + KEEP)) {
			free(p->thumb.data);
			p->thumb.data = NULL;
			p->state = THUMB_PENDING;
		}
	}
}

void photos_want(int idx)
{
	want = idx;
	if (idx < 0 && full_tex.data) {
		free(full_tex.data);
		full_tex.data = NULL;
		full_idx = -1;
	}
}

void photos_poll(void)
{
	if (!pend_ready) return;
	free(full_tex.data);
	full_tex = pend_tex;
	full_idx = pend_idx;
	full_w = pend_w;
	full_h = pend_h;
	full_ok = pend_ok;
	full_at = ui_now();
	__sync_synchronize();
	pend_ready = 0;
	if (want < 0) photos_want(-1);
}

const Tex *photos_full(int idx, int *src_w, int *src_h, float *age, int *failed)
{
	*failed = 0;
	if (idx != full_idx) return NULL;
	*failed = !full_ok;
	*src_w = full_w;
	*src_h = full_h;
	*age = ui_now() - full_at;
	return full_ok ? &full_tex : NULL;
}

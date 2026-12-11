/* Íconos en segundo plano: la interfaz nunca espera. La primera vez se
   decodifica el PNG y se guarda reducido; después se lee directo de caché. */
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "icons.h"
#include "library.h"
#include "image.h"

#define IW 128
#define IH 64
#define TEX_BYTES (IW * IH * 4)

static char cache_dir[128];

static uint32_t hash(const char *s)
{
	uint32_t h = 5381;
	while (*s) h = (h * 33) ^ (uint8_t)*s++;
	return h;
}

static int cache_path(const Entry *e, char *out, int n)
{
	SceIoStat st;
	if (sceIoGetstat(e->path, &st) < 0) return 0;
	uint32_t key = hash(e->path) ^ (uint32_t)st.st_size;
	snprintf(out, n, "%s/%08lx.ic", cache_dir, (unsigned long)key);
	return 1;
}

static int load_cache(const char *p, Tex *t)
{
	SceUID fd = sceIoOpen(p, PSP_O_RDONLY, 0);
	if (fd < 0) return 0;
	int hdr[2], ok = 0;
	if (sceIoRead(fd, hdr, 8) == 8 && hdr[0] > 0 && hdr[0] <= IW && hdr[1] > 0 && hdr[1] <= IH) {
		t->data = memalign(16, TEX_BYTES);
		if (t->data && sceIoRead(fd, t->data, TEX_BYTES) == TEX_BYTES) {
			t->tw = IW;
			t->th = IH;
			t->w = hdr[0];
			t->h = hdr[1];
			ok = 1;
		} else {
			free(t->data);
		}
	}
	sceIoClose(fd);
	return ok;
}

static void save_cache(const char *p, const Tex *t)
{
	SceUID fd = sceIoOpen(p, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
	if (fd < 0) return;
	int hdr[2] = { t->w, t->h };
	sceIoWrite(fd, hdr, 8);
	sceIoWrite(fd, t->data, TEX_BYTES);
	sceIoClose(fd);
}

static int load_icon(Entry *e, Tex *t)
{
	char cp[192];
	int cached = cache_path(e, cp, sizeof(cp));
	if (cached && load_cache(cp, t)) return 1;

	int len = 0;
	uint8_t *png = NULL;
	if (e->kind == KIND_EBOOT) png = pbp_part(e->path, 1, &len);
	else if (e->kind == KIND_ISO) png = iso_file(e->path, "ICON0.PNG", &len);
	ImgReq rq = { IW, IH, IW, IH, 0 };
	int ok = png && img_decode(png, len, &rq, t);
	free(png);
	if (ok && cached) save_cache(cp, t);
	return ok;
}

static int worker(SceSize args, void *argp)
{
	for (int i = 0; i < lib_count; i++) {
		Entry *e = &lib[i];
		Tex t;
		if (!load_icon(e, &t)) {
			e->icon_state = ICON_NONE;
			continue;
		}
		sceKernelDcacheWritebackRange(t.data, TEX_BYTES);
		e->icon = t;
		__sync_synchronize();
		e->icon_state = ICON_READY;
		sceKernelDelayThread(500);
	}
	return 0;
}

void icons_start(const char *dir)
{
	snprintf(cache_dir, sizeof(cache_dir), "%s", dir);
	char parent[128];
	snprintf(parent, sizeof(parent), "%s", dir);
	char *slash = strrchr(parent, '/');
	if (slash) {
		*slash = 0;
		sceIoMkdir(parent, 0777);
	}
	sceIoMkdir(cache_dir, 0777);
	SceUID th = sceKernelCreateThread("icons", worker, 0x30, 0x10000, PSP_THREAD_ATTR_USER, NULL);
	if (th >= 0) sceKernelStartThread(th, 0, NULL);
}

/* Portada grande del juego elegido: se lee en un hilo aparte a su tamaño
   real (ICON0 es de 144x80), no la miniatura reducida de la lista. */
#include <pspkernel.h>
#include <stdlib.h>
#include "cover.h"
#include "image.h"

#define CW 256
#define CH 128

static const Entry *volatile want;
static const Entry *shown, *pend_entry;
static Tex tex, pend;
static volatile int pend_ready;

static void load(const Entry *e)
{
	int len = 0;
	uint8_t *png = NULL;
	if (e->kind == KIND_EBOOT) png = pbp_part(e->path, 1, &len);
	else if (e->kind == KIND_ISO) png = iso_file(e->path, "ICON0.PNG", &len);
	ImgReq rq = { CW, CH, CW, CH, 0 };
	Tex t = { 0 };
	if (png && img_decode(png, len, &rq, &t)) sceKernelDcacheWritebackRange(t.data, CW * CH * 4);
	free(png);
	pend = t;
	pend_entry = e;
	__sync_synchronize();
	pend_ready = 1;
}

static int worker(SceSize args, void *argp)
{
	const Entry *done = NULL;
	for (;;) {
		const Entry *w = want;
		if (w && w != done && !pend_ready) {
			load(w);
			done = w;
		} else {
			sceKernelDelayThread(8000);
		}
	}
	return 0;
}

void cover_start(void)
{
	SceUID th = sceKernelCreateThread("cover", worker, 0x28, 0x10000, PSP_THREAD_ATTR_USER, NULL);
	if (th >= 0) sceKernelStartThread(th, 0, NULL);
}

const Tex *cover_get(const Entry *e)
{
	want = e;
	if (pend_ready) {
		free(tex.data);
		tex = pend;
		shown = pend_entry;
		__sync_synchronize();
		pend_ready = 0;
	}
	return shown == e && tex.data ? &tex : NULL;
}

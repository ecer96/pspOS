/* Cuadros en pantalla: lista de comandos, tres búferes en la VRAM y el
   fondo de pantalla. */
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspge.h>
#include "gfx.h"

#define BUF_W 512
#define FRAME_SIZE (BUF_W * SCR_H * 4)
/* Tres búferes: siempre se dibuja en uno que no se ve ni está por verse.
   Nota: el parpadeo que se veía en la PSP real no era del launcher sino del
   plugin ScanLine.prx de ARK-4 cargado con "game" (también entra en
   homebrew): pintaba líneas sobre uno solo de los búferes. */
#define BUFS 3

static unsigned int __attribute__((aligned(64))) list_mem[262144];
/* La GPU lee la lista directo de la RAM. Escribirla por la dirección sin
   caché (| 0x40000000) evita que lea comandos o vértices viejos que aún
   estaban en la caché del CPU */
#define list ((unsigned int *)((uintptr_t)list_mem | 0x40000000))

/* El fondo ya no cabe en la VRAM junto a los tres búferes: va en la RAM */
static uint32_t __attribute__((aligned(64))) wall[BUF_W * SCR_H];

static int drawing; /* búfer en el que se dibuja el cuadro actual */

typedef struct { float u, v; uint32_t c; float x, y, z; } TV;
#define TV_FMT (GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D)

static void *vram(int i)
{
	return (char *)sceGeEdramGetAddr() + i * FRAME_SIZE;
}

void gfx_init(void)
{
	/* Que ninguna línea sucia de la caché caiga después encima de la lista */
	sceKernelDcacheWritebackInvalidateRange(list_mem, sizeof(list_mem));
	/* Los tres búferes empiezan en negro */
	uint32_t *p = (uint32_t *)((uintptr_t)vram(0) | 0x40000000);
	for (int i = 0; i < BUFS * FRAME_SIZE / 4; i++) p[i] = 0xFF000000;
	sceGuInit();
	sceGuStart(GU_DIRECT, list);
	sceGuDrawBuffer(GU_PSM_8888, (void *)0, BUF_W);
	sceGuDispBuffer(SCR_W, SCR_H, (void *)(FRAME_SIZE * (BUFS - 1)), BUF_W);
	sceGuDepthBuffer((void *)(FRAME_SIZE * BUFS), BUF_W);
	sceGuOffset(2048 - SCR_W / 2, 2048 - SCR_H / 2);
	sceGuViewport(2048, 2048, SCR_W, SCR_H);
	sceGuScissor(0, 0, SCR_W, SCR_H);
	sceGuEnable(GU_SCISSOR_TEST);
	sceGuDisable(GU_DEPTH_TEST);
	sceGuDisable(GU_CULL_FACE);
	sceGuShadeModel(GU_SMOOTH);
	sceGuEnable(GU_BLEND);
	sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
	sceGuFinish();
	sceGuSync(0, 0);
	sceDisplayWaitVblankStart();
	sceGuDisplay(GU_TRUE);
	drawing = 0;
}

void gfx_begin(uint32_t clear)
{
	/* Por si el cambio de búfer se atrasó más de un refresco: nunca dibujar
	   en el que está en pantalla */
	void *top;
	int bw, fmt;
	for (int tries = 0; tries < 3; tries++) {
		sceDisplayGetFrameBuf(&top, &bw, &fmt, PSP_DISPLAY_SETBUF_IMMEDIATE);
		if (((uintptr_t)top & 0x1FFFFF) != ((uintptr_t)vram(drawing) & 0x1FFFFF)) break;
		sceDisplayWaitVblankStart();
	}
	sceGuStart(GU_DIRECT, list);
	sceGuDrawBufferList(GU_PSM_8888, (void *)(drawing * FRAME_SIZE), BUF_W);
	/* Estado limpio en cada cuadro: un recorte, una textura o la prueba de
	   profundidad que quedaran del anterior (o de un diálogo del sistema)
	   cambiarían lo que se dibuja de un cuadro a otro */
	sceGuScissor(0, 0, SCR_W, SCR_H);
	sceGuDisable(GU_DEPTH_TEST);
	sceGuDisable(GU_TEXTURE_2D);
	sceGuEnable(GU_BLEND);
	sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
	sceGuClearColor(clear);
	sceGuClear(GU_COLOR_BUFFER_BIT);
}

void gfx_finish(void)
{
	/* Texturas escritas por el CPU durante el cuadro tienen que estar en la
	   RAM antes de dibujar */
	sceKernelDcacheWritebackAll();
	sceGuFinish();
	sceGuSync(0, 0);
}

/* El búfer terminado se muestra desde el siguiente refresco y el próximo
   cuadro se dibuja en el que sigue de los tres */
void gfx_swap(void)
{
	sceDisplaySetFrameBuf(vram(drawing), BUF_W, PSP_DISPLAY_PIXEL_FORMAT_8888, PSP_DISPLAY_SETBUF_NEXTFRAME);
	drawing = (drawing + 1) % BUFS;
	sceDisplayWaitVblankStart();
}

void gfx_end(void)
{
	gfx_finish();
	gfx_swap();
}

void gfx_set_wallpaper(const Tex *t, uint32_t bg, float dim)
{
	/* Se mezcla una sola vez con el color de fondo: dibujarlo cada cuadro ya
	   no necesita una segunda capa a pantalla completa */
	unsigned k = dim * 256, br = bg & 0xFF, bgc = bg >> 8 & 0xFF, bb = bg >> 16 & 0xFF;
	unsigned ar = br * k, ag = bgc * k, ab = bb * k, keep = 256 - k;
	for (int y = 0; y < SCR_H; y++) {
		const uint32_t *s = (const uint32_t *)t->data + y * t->tw;
		uint32_t *d = wall + y * BUF_W;
		for (int x = 0; x < SCR_W; x++) {
			uint32_t c = y < t->h && x < t->w ? s[x] : 0;
			unsigned r = ((c & 0xFF) * keep + ar) >> 8;
			unsigned g = ((c >> 8 & 0xFF) * keep + ag) >> 8;
			unsigned b = ((c >> 16 & 0xFF) * keep + ab) >> 8;
			d[x] = 0xFF000000 | b << 16 | g << 8 | r;
		}
	}
	sceKernelDcacheWritebackRange(wall, sizeof(wall));
}

void gfx_draw_wallpaper(void)
{
	/* En tiras de 64 px: la caché de texturas de la GPU es de 8 KB y una
	   sola figura de pantalla completa la desborda */
	sceGuEnable(GU_TEXTURE_2D);
	sceGuTexMode(GU_PSM_8888, 0, 0, 0);
	sceGuTexImage(0, 512, 512, BUF_W, wall);
	sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGB);
	sceGuTexFilter(GU_NEAREST, GU_NEAREST);
	sceGuTexFlush();
	for (int x = 0; x < SCR_W; x += 64) {
		TV *v = sceGuGetMemory(2 * sizeof(TV));
		v[0] = (TV){ (float)x, 0, 0xFFFFFFFF, (float)x, 0, 0 };
		v[1] = (TV){ (float)x + 64, SCR_H, 0xFFFFFFFF, (float)x + 64, SCR_H, 0 };
		sceGuDrawArray(GU_SPRITES, TV_FMT, 2, 0, v);
	}
	sceGuDisable(GU_TEXTURE_2D);
}

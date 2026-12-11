/* Texto con las fuentes del propio firmware (flash0) vía intraFont. */
#include <intraFont.h>
#include <pspgu.h>
#include <stdio.h>
#include <string.h>
#include "text.h"
#include "lang.h"

/* Cada texto que se dibuja o se mide pasa por tr(): así las pantallas
   escriben en inglés y salen en el idioma de la PSP */

/* Todas las letras ASCII se dibujan al abrir la fuente en una textura de
   512x512: así intraFont no reescribe su caché de letras a mitad del cuadro
   mientras la GPU la lee */
#define FONT_FLAGS (INTRAFONT_STRING_UTF8 | INTRAFONT_CACHE_LARGE | INTRAFONT_CACHE_ASCII)

static intraFont *regular, *bold_font;
static intraFont *sys_regular, *sys_bold, *own_regular, *own_bold;

/* Primero las fuentes del firmware; si no abren (p. ej. en PPSSPP),
   una copia en la Memory Stick. */
static intraFont *load(const char *name)
{
	char path[64];
	snprintf(path, sizeof(path), "flash0:/font/%s", name);
	intraFont *f = intraFontLoad(path, FONT_FLAGS);
	if (f) return f;
	snprintf(path, sizeof(path), "ms0:/PSP/PSPOS/font/%s", name);
	return intraFontLoad(path, FONT_FLAGS);
}

void text_init(void)
{
	intraFontInit();
	sys_regular = regular = load("ltn0.pgf");
	sys_bold = bold_font = load("ltn4.pgf");
	if (!bold_font) sys_bold = bold_font = regular;
}

void text_set_fonts(const char *reg, const char *bold)
{
	if (own_bold) intraFontUnload(own_bold);
	if (own_regular) intraFontUnload(own_regular);
	own_regular = reg ? intraFontLoad(reg, FONT_FLAGS) : NULL;
	own_bold = bold ? intraFontLoad(bold, FONT_FLAGS) : NULL;
	/* Sin negrita propia, la regular del tema hace las dos */
	regular = own_regular ? own_regular : sys_regular;
	bold_font = own_bold ? own_bold : own_regular ? own_regular : sys_bold;
}

/* intraFont vuelve a encender la prueba de profundidad al terminar y deja
   la textura de letras puesta: los rectángulos siguientes (sin coordenadas
   de textura) tomarían el color de un punto de esa textura, que cambia
   cuando entra una letra nueva. */
static void restore_state(void)
{
	sceGuDisable(GU_DEPTH_TEST);
	sceGuDisable(GU_TEXTURE_2D);
}

static intraFont *pick(int bold)
{
	return bold ? bold_font : regular;
}

void text_draw(float x, float y, const char *s, float size, uint32_t c, int align, int bold)
{
	intraFont *f = pick(bold);
	if (!f) return;
	s = tr(s);
	int opt = align == ALIGN_CENTER ? INTRAFONT_ALIGN_CENTER
	        : align == ALIGN_RIGHT  ? INTRAFONT_ALIGN_RIGHT
	                                : INTRAFONT_ALIGN_LEFT;
	intraFontSetStyle(f, size, c, 0, 0.0f, opt);
	intraFontPrint(f, x, y, s);
	restore_state();
}

float text_width(const char *s, float size, int bold)
{
	intraFont *f = pick(bold);
	if (!f) return 0;
	s = tr(s);
	intraFontSetStyle(f, size, 0xFFFFFFFF, 0, 0.0f, 0);
	return intraFontMeasureText(f, s);
}

/* Bytes de la letra UTF-8 que empieza en s */
static int utf8_len(const char *s)
{
	unsigned char c = *s;
	int n = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
	for (int i = 1; i < n; i++)
		if (!s[i]) return i;
	return n;
}

float text_spaced_width(const char *s, float size, float spacing, int bold)
{
	s = tr(s);
	int n = 0;
	for (const char *p = s; *p; p += utf8_len(p)) n++;
	return n ? text_width(s, size, bold) + spacing * (n - 1) : 0;
}

/* Etiquetas en mayúsculas con letras separadas */
void text_spaced(float x, float y, const char *s, float size, uint32_t c, float spacing, int align, int bold)
{
	intraFont *f = pick(bold);
	if (!f) return;
	s = tr(s);
	float w = text_spaced_width(s, size, spacing, bold);
	if (align == ALIGN_CENTER) x -= w / 2;
	else if (align == ALIGN_RIGHT) x -= w;
	intraFontSetStyle(f, size, c, 0, 0.0f, INTRAFONT_ALIGN_LEFT);
	/* Una letra por vez; con UTF-8, intraFont lee la letra completa */
	for (; *s; s += utf8_len(s))
		x = intraFontPrintEx(f, x, y, s, 1) + spacing;
	restore_state();
}

void text_fit(const char *s, float size, int bold, float maxw, char *out, int n)
{
	snprintf(out, n, "%s", tr(s));
	if (text_width(out, size, bold) <= maxw) return;
	int len = strlen(out);
	while (len > 0) {
		len--;
		while (len > 0 && (out[len] & 0xC0) == 0x80) len--;
		if (len + 4 > n) continue;
		memcpy(out + len, "...", 4);
		if (text_width(out, size, bold) <= maxw) return;
	}
}

#ifndef GFX_H
#define GFX_H
#include <stdint.h>

#define SCR_W 480
#define SCR_H 272

/* Colores en el orden de la PSP: 0xAABBGGRR */
#define RGBA(r, g, b, a) ((uint32_t)(a) << 24 | (uint32_t)(b) << 16 | (uint32_t)(g) << 8 | (uint32_t)(r))

/* Textura RGBA de tw x th (potencias de 2); la imagen útil ocupa w x h */
typedef struct {
	void *data;
	int tw, th, w, h;
} Tex;

enum { GLYPH_CROSS, GLYPH_CIRCLE, GLYPH_TRIANGLE, GLYPH_SQUARE };

void gfx_init(void);
void gfx_begin(uint32_t clear);
void gfx_end(void);
/* gfx_end en dos partes: entre ellas dibuja un diálogo del sistema */
void gfx_finish(void);
void gfx_swap(void);

void gfx_rect(float x, float y, float w, float h, uint32_t c);
void gfx_vgradient(float x, float y, float w, float h, uint32_t top, uint32_t bot);
void gfx_rrect(float x, float y, float w, float h, float r, uint32_t c);
void gfx_circle(float cx, float cy, float r, uint32_t c);
void gfx_glow(float cx, float cy, float r, uint32_t c);
void gfx_rrect_line(float x, float y, float w, float h, float r, uint32_t c);
void gfx_rrect_stroke(float x, float y, float w, float h, float r, float t, uint32_t c);
void gfx_stroke(float x0, float y0, float x1, float y1, float t, uint32_t c);
void gfx_stroke_poly(const float *p, int n, float t, uint32_t c);
void gfx_ellipse_stroke(float cx, float cy, float rx, float ry, float t, uint32_t c);
void gfx_ring(float cx, float cy, float r, uint32_t c);
void gfx_ring_solid(float cx, float cy, float r, float thick, uint32_t c);
void gfx_arc_solid(float cx, float cy, float r, float thick, float a0, float a1, uint32_t c);
void gfx_line(float x0, float y0, float x1, float y1, uint32_t c);
void gfx_lines(const float *p, int npts, uint32_t c);
void gfx_polyline(const float *p, int n, int closed, uint32_t c);
void gfx_tri(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c);
void gfx_tex(const Tex *t, float x, float y, float w, float h, uint32_t tint);
void gfx_tex_opaque(const Tex *t, float x, float y, float w, float h);
/* Fondo de pantalla (480x272) ya mezclado con bg en la proporción dim; se
   guarda en la RAM y se dibuja con gfx_draw_wallpaper */
void gfx_set_wallpaper(const Tex *t, uint32_t bg, float dim);
void gfx_draw_wallpaper(void);
void gfx_glyph(int glyph, float cx, float cy, float r, uint32_t c);
void gfx_clip(float x, float y, float w, float h);
void gfx_noclip(void);

uint32_t col_alpha(uint32_t c, float a);
uint32_t col_mix(uint32_t a, uint32_t b, float t);

#endif

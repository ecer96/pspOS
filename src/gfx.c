/* Dibujo 2D sobre la GPU de la PSP (sceGu): rectángulos, esquinas
   redondeadas, degradados, brillos y texturas. */
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspge.h>
#include <math.h>
#include "gfx.h"

typedef struct { uint32_t c; float x, y, z; } CV;
typedef struct { float u, v; uint32_t c; float x, y, z; } TV;

#define CV_FMT (GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D)
#define TV_FMT (GU_TEXTURE_32BITF | GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D)

static CV *cv_alloc(int n)
{
	sceGuDisable(GU_TEXTURE_2D);
	return sceGuGetMemory(n * sizeof(CV));
}

static void cv_set(CV *v, float x, float y, uint32_t c)
{
	v->c = c;
	v->x = x;
	v->y = y;
	v->z = 0;
}

void gfx_rect(float x, float y, float w, float h, uint32_t c)
{
	CV *v = cv_alloc(2);
	cv_set(&v[0], x, y, c);
	cv_set(&v[1], x + w, y + h, c);
	sceGuDrawArray(GU_SPRITES, CV_FMT, 2, 0, v);
}

void gfx_vgradient(float x, float y, float w, float h, uint32_t top, uint32_t bot)
{
	CV *v = cv_alloc(4);
	cv_set(&v[0], x, y, top);
	cv_set(&v[1], x + w, y, top);
	cv_set(&v[2], x, y + h, bot);
	cv_set(&v[3], x + w, y + h, bot);
	sceGuDrawArray(GU_TRIANGLE_STRIP, CV_FMT, 4, 0, v);
}

#define CORNER_SEGS 5
#define RR_POINTS (4 * (CORNER_SEGS + 1))

/* Contorno de un rectángulo redondeado; devuelve cuántos puntos */
static int rr_points(float x, float y, float w, float h, float r, float *out)
{
	if (r > w / 2) r = w / 2;
	if (r > h / 2) r = h / 2;
	const float cx[4] = { x + w - r, x + w - r, x + r, x + r };
	const float cy[4] = { y + r, y + h - r, y + h - r, y + r };
	int k = 0;
	for (int q = 0; q < 4; q++) {
		float a0 = (q - 1) * (float)M_PI / 2;
		for (int s = 0; s <= CORNER_SEGS; s++) {
			float a = a0 + s * (float)M_PI / 2 / CORNER_SEGS;
			out[k * 2] = cx[q] + cosf(a) * r;
			out[k * 2 + 1] = cy[q] + sinf(a) * r;
			k++;
		}
	}
	return k;
}

void gfx_rrect(float x, float y, float w, float h, float r, uint32_t c)
{
	if (r < 1) {
		gfx_rect(x, y, w, h, c);
		return;
	}
	float p[RR_POINTS * 2];
	int n = rr_points(x, y, w, h, r, p);
	CV *v = cv_alloc(n + 2);
	cv_set(&v[0], x + w / 2, y + h / 2, c);
	for (int i = 0; i < n; i++)
		cv_set(&v[i + 1], p[i * 2], p[i * 2 + 1], c);
	v[n + 1] = v[1];
	sceGuDrawArray(GU_TRIANGLE_FAN, CV_FMT, n + 2, 0, v);
}

void gfx_polyline(const float *p, int n, int closed, uint32_t c)
{
	CV *v = cv_alloc(n + closed);
	for (int i = 0; i < n; i++)
		cv_set(&v[i], p[i * 2], p[i * 2 + 1], c);
	if (closed) v[n] = v[0];
	sceGuDrawArray(GU_LINE_STRIP, CV_FMT, n + closed, 0, v);
}

/* Contorno sólido de grosor t (franja entre el borde exterior y el interior) */
void gfx_rrect_stroke(float x, float y, float w, float h, float r, float t, uint32_t c)
{
	float o[RR_POINTS * 2], in[RR_POINTS * 2];
	int n = rr_points(x, y, w, h, r, o);
	rr_points(x + t, y + t, w - 2 * t, h - 2 * t, r > t ? r - t : 0.01f, in);
	CV *v = cv_alloc((n + 1) * 2);
	for (int i = 0; i <= n; i++) {
		int k = i % n;
		cv_set(&v[i * 2], o[k * 2], o[k * 2 + 1], c);
		cv_set(&v[i * 2 + 1], in[k * 2], in[k * 2 + 1], c);
	}
	sceGuDrawArray(GU_TRIANGLE_STRIP, CV_FMT, (n + 1) * 2, 0, v);
}

void gfx_rrect_line(float x, float y, float w, float h, float r, uint32_t c)
{
	gfx_rrect_stroke(x, y, w, h, r, 1, c);
}

/* Segmento con grosor y puntas redondeadas */
void gfx_stroke(float x0, float y0, float x1, float y1, float t, uint32_t c)
{
	float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy);
	if (len < 0.001f) return;
	float nx = -dy / len * t / 2, ny = dx / len * t / 2;
	CV *v = cv_alloc(4);
	cv_set(&v[0], x0 + nx, y0 + ny, c);
	cv_set(&v[1], x0 - nx, y0 - ny, c);
	cv_set(&v[2], x1 + nx, y1 + ny, c);
	cv_set(&v[3], x1 - nx, y1 - ny, c);
	sceGuDrawArray(GU_TRIANGLE_STRIP, CV_FMT, 4, 0, v);
	gfx_circle(x0, y0, t / 2, c);
	gfx_circle(x1, y1, t / 2, c);
}

void gfx_stroke_poly(const float *p, int n, float t, uint32_t c)
{
	for (int i = 0; i + 1 < n; i++)
		gfx_stroke(p[i * 2], p[i * 2 + 1], p[i * 2 + 2], p[i * 2 + 3], t, c);
}

void gfx_ellipse_stroke(float cx, float cy, float rx, float ry, float t, uint32_t c)
{
	const int segs = 32;
	CV *v = cv_alloc((segs + 1) * 2);
	for (int s = 0; s <= segs; s++) {
		float a = s * 2 * (float)M_PI / segs, ca = cosf(a), sa = sinf(a);
		cv_set(&v[s * 2], cx + ca * rx, cy + sa * ry, c);
		cv_set(&v[s * 2 + 1], cx + ca * (rx - t), cy + sa * (ry - t), c);
	}
	sceGuDrawArray(GU_TRIANGLE_STRIP, CV_FMT, (segs + 1) * 2, 0, v);
}

void gfx_ring(float cx, float cy, float r, uint32_t c)
{
	float p[48];
	for (int s = 0; s < 24; s++) {
		float a = s * 2 * (float)M_PI / 24;
		p[s * 2] = cx + cosf(a) * r;
		p[s * 2 + 1] = cy + sinf(a) * r;
	}
	gfx_polyline(p, 24, 1, c);
}

/* Anillo relleno: bordes limpios aun con radio pequeño */
void gfx_ring_solid(float cx, float cy, float r, float thick, uint32_t c)
{
	const int segs = 32;
	CV *v = cv_alloc((segs + 1) * 2);
	for (int s = 0; s <= segs; s++) {
		float a = s * 2 * (float)M_PI / segs, ca = cosf(a), sa = sinf(a);
		cv_set(&v[s * 2], cx + ca * r, cy + sa * r, c);
		cv_set(&v[s * 2 + 1], cx + ca * (r - thick), cy + sa * (r - thick), c);
	}
	sceGuDrawArray(GU_TRIANGLE_STRIP, CV_FMT, (segs + 1) * 2, 0, v);
}

/* Arco relleno entre los ángulos a0 y a1 (radianes) */
void gfx_arc_solid(float cx, float cy, float r, float thick, float a0, float a1, uint32_t c)
{
	const int segs = 12;
	CV *v = cv_alloc((segs + 1) * 2);
	for (int s = 0; s <= segs; s++) {
		float a = a0 + (a1 - a0) * s / segs, ca = cosf(a), sa = sinf(a);
		cv_set(&v[s * 2], cx + ca * r, cy + sa * r, c);
		cv_set(&v[s * 2 + 1], cx + ca * (r - thick), cy + sa * (r - thick), c);
	}
	sceGuDrawArray(GU_TRIANGLE_STRIP, CV_FMT, (segs + 1) * 2, 0, v);
}

void gfx_line(float x0, float y0, float x1, float y1, uint32_t c)
{
	float p[] = { x0, y0, x1, y1 };
	gfx_lines(p, 2, c);
}

void gfx_tri(float x0, float y0, float x1, float y1, float x2, float y2, uint32_t c)
{
	CV *v = cv_alloc(3);
	cv_set(&v[0], x0, y0, c);
	cv_set(&v[1], x1, y1, c);
	cv_set(&v[2], x2, y2, c);
	sceGuDrawArray(GU_TRIANGLES, CV_FMT, 3, 0, v);
}

/* sceGuScissor recibe ancho y alto (la librería resta el 1 de la esquina) */
void gfx_clip(float x, float y, float w, float h)
{
	sceGuScissor((int)x, (int)y, (int)w, (int)h);
}

void gfx_noclip(void)
{
	sceGuScissor(0, 0, SCR_W, SCR_H);
}

static void fan(float cx, float cy, float r, uint32_t center, uint32_t edge)
{
	const int segs = 24;
	CV *v = cv_alloc(segs + 2);
	cv_set(&v[0], cx, cy, center);
	for (int s = 0; s <= segs; s++) {
		float a = s * 2 * (float)M_PI / segs;
		cv_set(&v[s + 1], cx + cosf(a) * r, cy + sinf(a) * r, edge);
	}
	sceGuDrawArray(GU_TRIANGLE_FAN, CV_FMT, segs + 2, 0, v);
}

void gfx_circle(float cx, float cy, float r, uint32_t c)
{
	fan(cx, cy, r, c, c);
}

void gfx_glow(float cx, float cy, float r, uint32_t c)
{
	fan(cx, cy, r, c, c & 0x00FFFFFF);
}

void gfx_tex(const Tex *t, float x, float y, float w, float h, uint32_t tint)
{
	TV *v = sceGuGetMemory(2 * sizeof(TV));
	v[0] = (TV){ 0, 0, tint, x, y, 0 };
	v[1] = (TV){ (float)t->w, (float)t->h, tint, x + w, y + h, 0 };
	sceGuEnable(GU_TEXTURE_2D);
	sceGuTexMode(GU_PSM_8888, 0, 0, 0);
	sceGuTexImage(0, t->tw, t->th, t->tw, t->data);
	sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
	sceGuTexFilter(GU_LINEAR, GU_LINEAR);
	sceGuTexWrap(GU_CLAMP, GU_CLAMP);
	sceGuTexFlush();
	sceGuDrawArray(GU_SPRITES, TV_FMT, 2, 0, v);
	sceGuDisable(GU_TEXTURE_2D);
}

/* Imagen opaca grande (cuadros de video): se ignora su alfa, que el
   convertidor de color deja en 0, y va en tiras como el fondo */
void gfx_tex_opaque(const Tex *t, float x, float y, float w, float h)
{
	sceGuEnable(GU_TEXTURE_2D);
	sceGuTexMode(GU_PSM_8888, 0, 0, 0);
	sceGuTexImage(0, t->tw, t->th, t->tw, t->data);
	sceGuTexFunc(GU_TFX_REPLACE, GU_TCC_RGB);
	sceGuTexFilter(GU_LINEAR, GU_LINEAR);
	sceGuTexWrap(GU_CLAMP, GU_CLAMP);
	sceGuTexFlush();
	sceGuDisable(GU_BLEND);
	float k = w / t->w;
	for (int u = 0; u < t->w; u += 64) {
		float u2 = u + 64 < t->w ? u + 64 : t->w;
		TV *v = sceGuGetMemory(2 * sizeof(TV));
		v[0] = (TV){ (float)u, 0, 0xFFFFFFFF, x + u * k, y, 0 };
		v[1] = (TV){ u2, (float)t->h, 0xFFFFFFFF, x + u2 * k, y + h, 0 };
		sceGuDrawArray(GU_SPRITES, TV_FMT, 2, 0, v);
	}
	sceGuEnable(GU_BLEND);
	sceGuDisable(GU_TEXTURE_2D);
}

void gfx_lines(const float *p, int npts, uint32_t c)
{
	CV *v = cv_alloc(npts);
	for (int i = 0; i < npts; i++)
		cv_set(&v[i], p[i * 2], p[i * 2 + 1], c);
	sceGuDrawArray(GU_LINES, CV_FMT, npts, 0, v);
}

/* Botón de la PSP como contorno de un color, estilo Horizon */
void gfx_glyph(int glyph, float cx, float cy, float r, uint32_t c)
{
	gfx_ring_solid(cx, cy, r, 1.2f, c);
	float k = r * 0.45f;
	switch (glyph) {
	case GLYPH_CROSS: {
		gfx_stroke(cx - k, cy - k, cx + k, cy + k, 1.2f, c);
		gfx_stroke(cx - k, cy + k, cx + k, cy - k, 1.2f, c);
		break;
	}
	case GLYPH_CIRCLE:
		gfx_ring_solid(cx, cy, k + 0.6f, 1.2f, c);
		break;
	case GLYPH_TRIANGLE: {
		float p[] = { cx, cy - k, cx + k, cy + k * 0.75f, cx - k, cy + k * 0.75f, cx, cy - k };
		gfx_stroke_poly(p, 4, 1.2f, c);
		break;
	}
	case GLYPH_SQUARE: {
		gfx_rrect_stroke(cx - k, cy - k, 2 * k, 2 * k, 0.8f, 1.2f, c);
		break;
	}
	}
}

uint32_t col_alpha(uint32_t c, float a)
{
	if (a < 0) a = 0;
	if (a > 1) a = 1;
	uint32_t al = (uint32_t)((c >> 24) * a);
	return (c & 0x00FFFFFF) | al << 24;
}

uint32_t col_mix(uint32_t a, uint32_t b, float t)
{
	uint32_t out = 0;
	for (int s = 0; s < 32; s += 8) {
		float ca = (a >> s) & 0xFF, cb = (b >> s) & 0xFF;
		out |= (uint32_t)(ca + (cb - ca) * t) << s;
	}
	return out;
}

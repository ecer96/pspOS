/* Decodifica JPEG (turbojpeg, ya reducido al decodificar), PNG y BMP, y
   lo reduce con promedio por área a una textura. */
#include <pspiofilemgr.h>
#include <png.h>
#include <turbojpeg.h>
#include <malloc.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "image.h"

#define MAX_PIXELS (1536 * 1024)
#define MAX_FILE (12 * 1024 * 1024)

typedef struct {
	uint8_t *px;
	int w, h;
} Raw;

static float scale_for(int sw, int sh, const ImgReq *rq)
{
	float fx = (float)rq->w / sw, fy = (float)rq->h / sh;
	return rq->cover ? fmaxf(fx, fy) : fminf(fminf(fx, fy), 1.0f);
}

static uint32_t rd32(const uint8_t *p)
{
	return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

static int raw_png(const uint8_t *buf, int len, Raw *r)
{
	png_image img;
	memset(&img, 0, sizeof(img));
	img.version = PNG_IMAGE_VERSION;
	if (!png_image_begin_read_from_memory(&img, buf, len)) return 0;
	if (img.width * img.height > MAX_PIXELS) {
		png_image_free(&img);
		return 0;
	}
	img.format = PNG_FORMAT_RGBA;
	r->px = malloc(PNG_IMAGE_SIZE(img));
	if (!r->px) {
		png_image_free(&img);
		return 0;
	}
	if (!png_image_finish_read(&img, NULL, r->px, 0, NULL)) {
		free(r->px);
		return 0;
	}
	r->w = img.width;
	r->h = img.height;
	return 1;
}

/* Decodifica a la escala más chica (1/8, 1/4...) que aún alcanza la caja */
static int raw_jpeg(const uint8_t *buf, int len, ImgReq *rq, Raw *r)
{
	tjhandle h = tjInitDecompress();
	if (!h) return 0;
	int w, hh, ss, cs, ok = 0;
	if (!tjDecompressHeader3(h, buf, len, &w, &hh, &ss, &cs)) {
		rq->src_w = w;
		rq->src_h = hh;
		float need = scale_for(w, hh, rq);
		int n, bw = w, bh = hh;
		tjscalingfactor *sf = tjGetScalingFactors(&n);
		for (int i = 0; sf && i < n; i++) {
			float f = (float)sf[i].num / sf[i].denom;
			int sw = TJSCALED(w, sf[i]), sh = TJSCALED(hh, sf[i]);
			if (f <= 1 && f >= need * 0.999f && sw * sh < bw * bh) bw = sw, bh = sh;
		}
		if (bw * bh <= MAX_PIXELS && (r->px = malloc(bw * bh * 4))) {
			ok = !tjDecompress2(h, buf, len, r->px, bw, 0, bh, TJPF_RGBA, TJFLAG_FASTDCT);
			if (ok) {
				r->w = bw;
				r->h = bh;
			} else {
				free(r->px);
			}
		}
	}
	tjDestroy(h);
	return ok;
}

/* BMP sin comprimir de 24 o 32 bits (las capturas de la PSP) */
static int raw_bmp(const uint8_t *buf, int len, Raw *r)
{
	if (len < 54) return 0;
	uint32_t off = rd32(buf + 10);
	int w = (int)rd32(buf + 18), h = (int)rd32(buf + 22), bpp = buf[28] | buf[29] << 8;
	uint32_t comp = rd32(buf + 30);
	int flip = h > 0;
	if (h < 0) h = -h;
	if (w <= 0 || h <= 0 || w * h > MAX_PIXELS || (bpp != 24 && bpp != 32)) return 0;
	if (comp != 0 && !(comp == 3 && bpp == 32)) return 0;
	int bytes = bpp / 8, stride = (w * bytes + 3) & ~3;
	if (off + (uint32_t)stride * h > (uint32_t)len) return 0;
	r->px = malloc(w * h * 4);
	if (!r->px) return 0;
	for (int y = 0; y < h; y++) {
		const uint8_t *s = buf + off + (flip ? h - 1 - y : y) * stride;
		uint8_t *d = r->px + y * w * 4;
		for (int x = 0; x < w; x++, s += bytes, d += 4) {
			d[0] = s[2];
			d[1] = s[1];
			d[2] = s[0];
			d[3] = 255;
		}
	}
	r->w = w;
	r->h = h;
	return 1;
}

/* Promedio por área de la región (sx, sy, cw, ch), premultiplicado para no
   ensuciar los bordes transparentes */
static void downscale(const Raw *r, float sx, float sy, float cw, float ch,
                      uint8_t *dst, int stride, int dw, int dh)
{
	for (int y = 0; y < dh; y++) {
		int y0 = sy + y * ch / dh, y1 = sy + (y + 1) * ch / dh;
		if (y1 <= y0) y1 = y0 + 1;
		if (y1 > r->h) y1 = r->h;
		for (int x = 0; x < dw; x++) {
			int x0 = sx + x * cw / dw, x1 = sx + (x + 1) * cw / dw;
			if (x1 <= x0) x1 = x0 + 1;
			if (x1 > r->w) x1 = r->w;
			unsigned cr = 0, cg = 0, cb = 0, ca = 0, n = 0;
			for (int yy = y0; yy < y1; yy++)
				for (int xx = x0; xx < x1; xx++) {
					const uint8_t *p = r->px + (yy * r->w + xx) * 4;
					cr += p[0] * p[3];
					cg += p[1] * p[3];
					cb += p[2] * p[3];
					ca += p[3];
					n++;
				}
			uint8_t *d = dst + (y * stride + x) * 4;
			if (ca) {
				d[0] = cr / ca;
				d[1] = cg / ca;
				d[2] = cb / ca;
			}
			d[3] = n ? ca / n : 0;
		}
	}
}

int img_decode(const uint8_t *buf, int len, ImgReq *rq, Tex *out)
{
	Raw r;
	int ok;
	rq->src_w = rq->src_h = 0;
	if (len > 8 && !memcmp(buf, "\x89PNG", 4)) ok = raw_png(buf, len, &r);
	else if (len > 3 && buf[0] == 0xFF && buf[1] == 0xD8) ok = raw_jpeg(buf, len, rq, &r);
	else if (len > 2 && buf[0] == 'B' && buf[1] == 'M') ok = raw_bmp(buf, len, &r);
	else ok = 0;
	if (!ok) return 0;
	if (!rq->src_w) {
		rq->src_w = r.w;
		rq->src_h = r.h;
	}

	float s = scale_for(r.w, r.h, rq), sx = 0, sy = 0, cw = r.w, ch = r.h;
	int dw, dh;
	if (rq->cover) {
		dw = rq->w;
		dh = rq->h;
		cw = dw / s;
		ch = dh / s;
		sx = (r.w - cw) / 2;
		sy = (r.h - ch) / 2;
	} else {
		dw = r.w * s;
		dh = r.h * s;
	}
	if (dw < 1) dw = 1;
	if (dh < 1) dh = 1;
	if (dw > rq->tw) dw = rq->tw;
	if (dh > rq->th) dh = rq->th;
	int bytes = rq->tw * rq->th * 4;
	uint8_t *dst = memalign(16, bytes);
	if (dst) {
		memset(dst, 0, bytes);
		downscale(&r, sx, sy, cw, ch, dst, rq->tw, dw, dh);
	}
	free(r.px);
	if (!dst) return 0;
	*out = (Tex){ dst, rq->tw, rq->th, dw, dh };
	return 1;
}

int img_load(const char *path, ImgReq *rq, Tex *out)
{
	SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0);
	if (fd < 0) return 0;
	int len = sceIoLseek32(fd, 0, PSP_SEEK_END), ok = 0;
	sceIoLseek32(fd, 0, PSP_SEEK_SET);
	uint8_t *buf = len > 0 && len < MAX_FILE ? malloc(len) : NULL;
	if (buf && sceIoRead(fd, buf, len) == len) ok = img_decode(buf, len, rq, out);
	sceIoClose(fd);
	free(buf);
	return ok;
}

/* Lector de MP4: solo la caja moov. Saca la tabla de muestras de la pista de
   video H.264 (avc1) y de la de audio AAC (mp4a); los datos se leen después
   directo del archivo con esas posiciones. */
#include <pspiofilemgr.h>
#include <malloc.h>
#include <stdlib.h>
#include <string.h>
#include "mp4.h"

#define MOOV_MAX (8 * 1024 * 1024)

static uint32_t be32(const uint8_t *p)
{
	return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
}

static uint16_t be16(const uint8_t *p)
{
	return p[0] << 8 | p[1];
}

/* Cajas de una pista que hacen falta para armar su tabla */
typedef struct {
	const uint8_t *stsd, *stsc, *stsz, *stco, *stss;
	uint32_t stsd_len, stsc_len, stsz_len, stco_len, stss_len;
	int co64;
	char handler[5];
	uint32_t timescale;
	uint64_t duration;
} Trak;

static void walk(const uint8_t *p, const uint8_t *end, Trak *t)
{
	while (p + 8 <= end) {
		uint32_t len = be32(p);
		if (len < 8 || p + len > end) return;
		const uint8_t *body = p + 8;
		uint32_t blen = len - 8;
		if (!memcmp(p + 4, "mdia", 4) || !memcmp(p + 4, "minf", 4) || !memcmp(p + 4, "stbl", 4)) {
			walk(body, body + blen, t);
		} else if (!memcmp(p + 4, "hdlr", 4) && blen >= 12) {
			memcpy(t->handler, body + 8, 4);
		} else if (!memcmp(p + 4, "mdhd", 4) && blen >= 24) {
			if (body[0] == 1 && blen >= 32) t->timescale = be32(body + 20), t->duration = (uint64_t)be32(body + 24) << 32 | be32(body + 28);
			else t->timescale = be32(body + 12), t->duration = be32(body + 16);
		}
#define KEEP(name, field) \
	else if (!memcmp(p + 4, name, 4)) t->field = body, t->field##_len = blen;
		KEEP("stsd", stsd)
		KEEP("stsc", stsc)
		KEEP("stsz", stsz)
		KEEP("stco", stco)
		KEEP("stss", stss)
		else if (!memcmp(p + 4, "co64", 4)) t->stco = body, t->stco_len = blen, t->co64 = 1;
		p += len;
	}
}

/* stsc + stsz + stco → posición y tamaño de cada muestra */
static int build(const Trak *t, Mp4Track *k)
{
	if (!t->stsz || !t->stsc || !t->stco || t->stsz_len < 12) return MP4_ERR_FORMAT;
	uint32_t fixed = be32(t->stsz + 4), n = be32(t->stsz + 8);
	if (!n || (!fixed && t->stsz_len < 12 + n * 4)) return MP4_ERR_FORMAT;
	k->off = malloc(n * 4);
	k->size = malloc(n * 4);
	if (!k->off || !k->size) return MP4_ERR_MEMORY;
	for (uint32_t i = 0; i < n; i++) k->size[i] = fixed ? fixed : be32(t->stsz + 12 + i * 4);

	uint32_t chunks = be32(t->stco + 4), runs = be32(t->stsc + 4), s = 0;
	if (t->stco_len < 8 + chunks * (t->co64 ? 8 : 4) || t->stsc_len < 8 + runs * 12) return MP4_ERR_FORMAT;
	for (uint32_t r = 0; r < runs && s < n; r++) {
		const uint8_t *e = t->stsc + 8 + r * 12;
		uint32_t first = be32(e) - 1, per = be32(e + 4);
		uint32_t last = r + 1 < runs ? be32(e + 12) - 1 : chunks;
		for (uint32_t c = first; c < last && c < chunks && s < n; c++) {
			/* Archivos de más de 4 GB no caben en la Memory Stick FAT32 */
			uint32_t off = t->co64 ? be32(t->stco + 8 + c * 8 + 4) : be32(t->stco + 8 + c * 4);
			for (uint32_t j = 0; j < per && s < n; j++) {
				k->off[s] = off;
				off += k->size[s++];
			}
		}
	}
	k->count = s;
	return MP4_OK;
}

static int parse_avc(const Trak *t, Mp4 *m)
{
	/* stsd: versión(4) + cuenta(4) + la primera entrada */
	if (!t->stsd || t->stsd_len < 8 + 8 + 78) return MP4_ERR_FORMAT;
	const uint8_t *e = t->stsd + 8, *end = e + be32(e);
	if (memcmp(e + 4, "avc1", 4) && memcmp(e + 4, "avc3", 4)) return MP4_ERR_CODEC;
	m->width = be16(e + 8 + 24);
	m->height = be16(e + 8 + 26);
	for (const uint8_t *b = e + 8 + 78; b + 8 <= end; b += be32(b)) {
		if (be32(b) < 8) break;
		if (memcmp(b + 4, "avcC", 4)) continue;
		const uint8_t *c = b + 8;
		m->profile = c[1];
		m->nal_len = (c[4] & 3) + 1;
		if ((c[5] & 0x1F) < 1) return MP4_ERR_FORMAT;
		m->sps_len = be16(c + 6);
		if (m->sps_len > (int)sizeof(m->sps)) return MP4_ERR_FORMAT;
		memcpy(m->sps, c + 8, m->sps_len);
		const uint8_t *q = c + 8 + m->sps_len;
		if (q[0] < 1) return MP4_ERR_FORMAT;
		m->pps_len = be16(q + 1);
		if (m->pps_len > (int)sizeof(m->pps)) return MP4_ERR_FORMAT;
		memcpy(m->pps, q + 3, m->pps_len);
		return MP4_OK;
	}
	return MP4_ERR_FORMAT;
}

static void parse_aac(const Trak *t, Mp4 *m)
{
	if (!t->stsd || t->stsd_len < 8 + 8 + 28) return;
	const uint8_t *e = t->stsd + 8;
	if (memcmp(e + 4, "mp4a", 4)) return;
	m->channels = be16(e + 8 + 16);
	m->rate = be16(e + 8 + 24);
	if (!m->rate) m->rate = t->timescale;
}

static int parse_moov(const uint8_t *p, const uint8_t *end, Mp4 *m)
{
	int have_video = 0;
	for (; p + 8 <= end; p += be32(p)) {
		uint32_t len = be32(p);
		if (len < 8 || p + len > end) break;
		if (memcmp(p + 4, "trak", 4)) continue;
		Trak t;
		memset(&t, 0, sizeof(t));
		walk(p + 8, p + len, &t);
		if (!memcmp(t.handler, "vide", 4) && !have_video) {
			int r = parse_avc(&t, m);
			if (r == MP4_OK) r = build(&t, &m->v);
			if (r != MP4_OK) return r;
			if (t.timescale && t.duration) {
				m->duration = (float)t.duration / t.timescale;
				m->fps = m->v.count / m->duration;
			}
			if (t.stss && t.stss_len >= 8) {
				int n = be32(t.stss + 4);
				m->keys = malloc(n * sizeof(int));
				for (int i = 0; m->keys && i < n && 8 + i * 4 + 4 <= (int)t.stss_len; i++)
					m->keys[m->key_count++] = be32(t.stss + 8 + i * 4) - 1;
			}
			have_video = 1;
		} else if (!memcmp(t.handler, "soun", 4) && !m->rate) {
			parse_aac(&t, m);
			if (m->rate && build(&t, &m->a) != MP4_OK) {
				m->rate = 0;
				m->a.count = 0;
			}
		}
	}
	if (!have_video) return MP4_ERR_CODEC;
	if (m->fps < 1 || m->fps > 120) m->fps = 30;
	return MP4_OK;
}

int mp4_open(const char *path, Mp4 *m)
{
	memset(m, 0, sizeof(*m));
	SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0);
	if (fd < 0) return MP4_ERR_OPEN;
	int r = MP4_ERR_FORMAT;
	uint8_t h[16];
	SceOff pos = 0;
	/* Las cajas de arriba: ftyp, mdat y moov en cualquier orden */
	while (sceIoLseek(fd, pos, PSP_SEEK_SET) == pos && sceIoRead(fd, h, 16) >= 8) {
		uint64_t len = be32(h);
		if (len == 1) len = (uint64_t)be32(h + 8) << 32 | be32(h + 12);
		if (len < 8) break;
		if (!memcmp(h + 4, "moov", 4)) {
			if (len > MOOV_MAX) {
				r = MP4_ERR_MEMORY;
				break;
			}
			uint8_t *buf = malloc(len);
			if (!buf) {
				r = MP4_ERR_MEMORY;
				break;
			}
			sceIoLseek(fd, pos, PSP_SEEK_SET);
			if (sceIoRead(fd, buf, len) == (int)len) r = parse_moov(buf + 8, buf + len, m);
			free(buf);
			break;
		}
		pos += len;
	}
	sceIoClose(fd);
	if (r != MP4_OK) mp4_free(m);
	return r;
}

void mp4_free(Mp4 *m)
{
	free(m->v.off);
	free(m->v.size);
	free(m->a.off);
	free(m->a.size);
	free(m->keys);
	memset(m, 0, sizeof(*m));
}

int mp4_reader_open(Mp4Reader *r, const char *path, uint32_t cap)
{
	memset(r, 0, sizeof(*r));
	r->fd = sceIoOpen(path, PSP_O_RDONLY, 0);
	r->buf = memalign(64, cap);
	r->cap = cap;
	if (r->fd < 0 || !r->buf) {
		mp4_reader_close(r);
		return -1;
	}
	return 0;
}

void mp4_reader_close(Mp4Reader *r)
{
	if (r->fd > 0) sceIoClose(r->fd);
	free(r->buf);
	memset(r, 0, sizeof(*r));
}

int mp4_read(Mp4Reader *r, uint32_t off, uint32_t n, void *dst)
{
	if (n > r->cap) {
		if (sceIoLseek32(r->fd, off, PSP_SEEK_SET) < 0) return -1;
		return sceIoRead(r->fd, dst, n) == (int)n ? 0 : -1;
	}
	if (off < r->base || off + n > r->base + r->len) {
		if (sceIoLseek32(r->fd, off, PSP_SEEK_SET) < 0) return -1;
		int got = sceIoRead(r->fd, r->buf, r->cap);
		r->base = off;
		r->len = got > 0 ? got : 0;
		if (off + n > r->base + r->len) return -1;
	}
	memcpy(dst, r->buf + (off - r->base), n);
	return 0;
}

int mp4_key_before(const Mp4 *m, int frame)
{
	if (!m->key_count) return frame; /* sin stss: todos son clave */
	int k = m->keys[0];
	for (int i = 0; i < m->key_count && m->keys[i] <= frame; i++) k = m->keys[i];
	return k;
}

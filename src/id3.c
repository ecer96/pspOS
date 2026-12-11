/* Etiquetas ID3 (v1, v2.2-2.4) y duración estimada de un MP3 leyendo
   la cabecera del primer frame (Xing/Info para VBR). */
#include <pspiofilemgr.h>
#include <stdio.h>
#include <string.h>
#include "music.h"

static int put_utf8(char *out, int o, int n, unsigned u)
{
	if (u < 0x80 && o + 1 < n) out[o++] = u;
	else if (u < 0x800 && o + 2 < n) {
		out[o++] = 0xC0 | u >> 6;
		out[o++] = 0x80 | (u & 0x3F);
	} else if (u >= 0x800 && o + 3 < n) {
		out[o++] = 0xE0 | u >> 12;
		out[o++] = 0x80 | ((u >> 6) & 0x3F);
		out[o++] = 0x80 | (u & 0x3F);
	}
	return o;
}

/* Texto de un frame: primer byte = codificación */
static void id3_text(const unsigned char *d, int len, char *out, int n)
{
	int enc = d[0], o = 0, i = 1;
	if (enc == 1 || enc == 2) {
		int be = enc == 2;
		if (enc == 1 && len >= 3) {
			be = d[1] == 0xFE;
			i = 3;
		}
		for (; i + 1 < len; i += 2) {
			unsigned u = be ? d[i] << 8 | d[i + 1] : d[i] | d[i + 1] << 8;
			if (!u) break;
			o = put_utf8(out, o, n, (u >= 0xD800 && u < 0xE000) ? '?' : u);
		}
	} else {
		for (; i < len && d[i]; i++)
			o = enc == 3 ? (o + 1 < n ? (out[o] = d[i], o + 1) : o) : put_utf8(out, o, n, d[i]);
	}
	out[o] = 0;
}

static unsigned syncsafe(const unsigned char *p)
{
	return (p[0] & 0x7F) << 21 | (p[1] & 0x7F) << 14 | (p[2] & 0x7F) << 7 | (p[3] & 0x7F);
}

static unsigned be32(const unsigned char *p)
{
	return (unsigned)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3];
}

/* Recorre los frames de ID3v2; devuelve el tamaño total de la etiqueta */
static unsigned read_id3v2(SceUID fd, Song *s)
{
	unsigned char h[10], buf[256];
	if (sceIoRead(fd, h, 10) != 10 || memcmp(h, "ID3", 3)) return 0;
	int ver = h[3];
	unsigned total = syncsafe(h + 6) + 10 + ((h[5] & 0x10) ? 10 : 0), pos = 10;
	int hl = ver == 2 ? 6 : 10, idl = ver == 2 ? 3 : 4;
	while (pos + hl < total) {
		sceIoLseek32(fd, pos, PSP_SEEK_SET);
		if (sceIoRead(fd, h, hl) != hl || !h[0]) break;
		unsigned size = ver == 2 ? (h[3] << 16 | h[4] << 8 | h[5]) : ver == 4 ? syncsafe(h + 4) : be32(h + 4);
		char *dst = NULL;
		int dn = 0;
		if (!memcmp(h, ver == 2 ? "TT2" : "TIT2", idl)) dst = s->title, dn = sizeof(s->title);
		else if (!memcmp(h, ver == 2 ? "TP1" : "TPE1", idl)) dst = s->artist, dn = sizeof(s->artist);
		else if (!memcmp(h, ver == 2 ? "TAL" : "TALB", idl)) dst = s->album, dn = sizeof(s->album);
		if (dst && size > 1) {
			int r = size < sizeof(buf) ? size : sizeof(buf);
			if (sceIoRead(fd, buf, r) == r) id3_text(buf, r, dst, dn);
		}
		pos += hl + size;
	}
	return total;
}

static void read_id3v1(SceUID fd, int fsize, Song *s)
{
	unsigned char t[128];
	sceIoLseek32(fd, fsize - 128, PSP_SEEK_SET);
	if (fsize < 128 || sceIoRead(fd, t, 128) != 128 || memcmp(t, "TAG", 3)) return;
	char *dst[3] = { s->title, s->artist, s->album };
	int dn[3] = { sizeof(s->title), sizeof(s->artist), sizeof(s->album) };
	for (int f = 0; f < 3; f++) {
		if (dst[f][0]) continue;
		unsigned char tmp[32] = { 0 };
		memcpy(tmp + 1, t + 3 + f * 30, 30);
		id3_text(tmp, 31, dst[f], dn[f]);
		for (int k = strlen(dst[f]) - 1; k >= 0 && dst[f][k] == ' '; k--) dst[f][k] = 0;
	}
}

static const short br1[16] = { 0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 0 };
static const short br2[16] = { 0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0 };
static const int srates[3] = { 44100, 48000, 32000 };

static int duration(SceUID fd, unsigned start, int fsize)
{
	static unsigned char b[4096];
	sceIoLseek32(fd, start, PSP_SEEK_SET);
	int n = sceIoRead(fd, b, sizeof(b));
	for (int i = 0; i + 4 < n; i++) {
		if (b[i] != 0xFF || (b[i + 1] & 0xE0) != 0xE0) continue;
		int ver = (b[i + 1] >> 3) & 3, layer = (b[i + 1] >> 1) & 3;
		int bri = b[i + 2] >> 4, sri = (b[i + 2] >> 2) & 3, mono = (b[i + 3] >> 6) == 3;
		if (layer != 1 || ver == 1 || bri == 0 || bri == 15 || sri == 3) continue;
		int mpeg1 = ver == 3, sr = srates[sri] >> (mpeg1 ? 0 : ver == 2 ? 1 : 2);
		int spf = mpeg1 ? 1152 : 576, side = mpeg1 ? (mono ? 17 : 32) : (mono ? 9 : 17);
		int x = i + 4 + side;
		if (x + 12 < n && (!memcmp(b + x, "Xing", 4) || !memcmp(b + x, "Info", 4)) && (b[x + 7] & 1))
			return (int)((long long)be32(b + x + 8) * spf / sr);
		int kbps = mpeg1 ? br1[bri] : br2[bri];
		return (int)((long long)(fsize - start - i) * 8 / (kbps * 1000));
	}
	return 0;
}

void mp3_read_tags(const char *path, Song *s)
{
	SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0);
	if (fd < 0) return;
	int fsize = sceIoLseek32(fd, 0, PSP_SEEK_END);
	sceIoLseek32(fd, 0, PSP_SEEK_SET);
	unsigned start = read_id3v2(fd, s);
	read_id3v1(fd, fsize, s);
	s->secs = duration(fd, start, fsize);
	sceIoClose(fd);
}

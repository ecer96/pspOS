#ifndef MP4_H
#define MP4_H
#include <stdint.h>

/* Dónde está cada muestra (cuadro de video o bloque de audio) en el archivo */
typedef struct {
	uint32_t *off, *size;
	int count;
} Mp4Track;

typedef struct {
	Mp4Track v, a;
	int width, height, profile;
	float fps, duration; /* segundos */
	int rate, channels;  /* audio AAC; rate 0 = sin audio */
	uint8_t sps[128], pps[64];
	int sps_len, pps_len, nal_len;
	int *keys; /* índices de cuadros clave, para adelantar */
	int key_count;
} Mp4;

/* Lector con ventana: los cuadros de video y audio van intercalados en el
   archivo, así que leer 256 KB de una vez evita una lectura por cuadro */
typedef struct {
	int fd;
	uint8_t *buf;
	uint32_t base, len, cap;
} Mp4Reader;

int mp4_reader_open(Mp4Reader *r, const char *path, uint32_t cap);
void mp4_reader_close(Mp4Reader *r);
/* Copia n bytes desde off; 0 si se pudo */
int mp4_read(Mp4Reader *r, uint32_t off, uint32_t n, void *dst);

enum { MP4_OK, MP4_ERR_OPEN = -1, MP4_ERR_FORMAT = -2, MP4_ERR_CODEC = -3, MP4_ERR_MEMORY = -4 };

int mp4_open(const char *path, Mp4 *m);
void mp4_free(Mp4 *m);
/* Cuadro clave en o antes de frame */
int mp4_key_before(const Mp4 *m, int frame);

#endif

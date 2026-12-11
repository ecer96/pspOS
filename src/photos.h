#ifndef PHOTOS_H
#define PHOTOS_H
#include "gfx.h"

#define MAX_PHOTOS 512
#define THUMB_W 106
#define THUMB_H 68

enum { THUMB_PENDING, THUMB_LOADING, THUMB_READY, THUMB_NONE };

typedef struct {
	char path[192], name[48];
	long long size;
	unsigned long long date; /* año-mes-día-hora-min-seg empacados, para ordenar */
	int year, month, day;
	Tex thumb;
	volatile int state;
	float anim;
} Photo;

extern Photo photos[MAX_PHOTOS];
extern int photo_count;

/* Arranca el hilo que lee ms0:/PICTURE (más recientes primero) y carga las
   miniaturas; la lista vale cuando photos_ready() */
void photos_scan(const char *cache_dir);
int photos_ready(void);
/* Fotos visibles en la cuadrícula: se cargan esas y se sueltan las lejanas */
void photos_window(int lo, int hi);
/* Foto a pantalla completa que se quiere ver; -1 la suelta */
void photos_want(int idx);
/* Llamar cada cuadro: recoge la foto grande que terminó de cargar */
void photos_poll(void);
/* Foto grande lista para idx (NULL si aún carga); failed = no se pudo abrir */
const Tex *photos_full(int idx, int *src_w, int *src_h, float *age, int *failed);

#endif

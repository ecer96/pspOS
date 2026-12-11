#ifndef IMAGE_H
#define IMAGE_H
#include <stdint.h>
#include "gfx.h"

typedef struct {
	int tw, th;       /* textura (potencias de 2) */
	int w, h;         /* caja de destino */
	int cover;        /* 1: llena la caja recortando; 0: cabe dentro sin agrandar */
	int src_w, src_h; /* salida: tamaño original de la imagen */
} ImgReq;

/* JPEG, PNG o BMP a una textura RGBA reducida (memalign; liberar con free) */
int img_decode(const uint8_t *buf, int len, ImgReq *rq, Tex *out);
int img_load(const char *path, ImgReq *rq, Tex *out);

#endif

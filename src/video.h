#ifndef VIDEO_H
#define VIDEO_H
#include "gfx.h"

enum { VIDEO_OFF, VIDEO_LOADING, VIDEO_PLAYING, VIDEO_ENDED, VIDEO_ERROR };

/* Abre y empieza a reproducir un MP4 (H.264 + AAC); < 0 si no se puede leer */
int video_open(const char *path);
void video_close(void);
void video_toggle(void);
void video_seek(float seconds); /* relativo: -10 / +10 */
int video_state(void);
typedef struct {
	float decode_ms;    /* lectura + decodificación por cuadro */
	int shown, skipped; /* cuadros mostrados y saltados por ir atrasado */
	int failed, no_picture, csc_failed, last_err;
} VideoStats;

int video_error(void);
const VideoStats *video_stats(void);
/* En qué paso falló: "MP4", "me.prx", "sceMpegCreate"... */
const char *video_error_step(void);
int video_paused(void);
float video_clock(void);    /* segundos reproducidos */
float video_duration(void);
/* Último cuadro listo (en una textura de 512 de ancho) o NULL */
const Tex *video_frame(void);
void video_size(int *w, int *h);

#endif

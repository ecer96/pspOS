#ifndef WIDGETS_H
#define WIDGETS_H
#include <stdint.h>
#include "library.h"

enum { TILE_PHOTOS, TILE_MUSIC, TILE_VIDEO, TILE_GAMES, TILE_NETWORK, TILE_BROWSER, TILE_STORE, TILE_SETTINGS, TILE_COUNT };

#define LABEL_SIZE 0.42f
#define LABEL_GAP 1.6f

void w_topbar(void);
void w_bottombar(const char *cross, const char *circle, const char *square, const char *triangle);
/* Botón y su texto en la línea base y; devuelve dónde sigue */
/* Rueda de «cargando» */
void w_spinner(float cx, float cy, uint32_t c);
float w_hint(float x, float y, int glyph, const char *label, uint32_t color);
void w_tile_icon(int tile, float cx, float cy, uint32_t c);
/* Portada del juego, lo más grande que quepa en la caja */
void w_art(float x, float y, float w, float h, const Entry *e);
void w_size(long long bytes, char *out, int n);

#endif

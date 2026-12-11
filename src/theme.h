#ifndef THEME_H
#define THEME_H
#include "gfx.h"
#include "settings.h"

#define THEMES_DIR "ms0:/PSP/PSPOS/THEMES"
#define MAX_THEMES 32

/* Busca carpetas de tema (con theme.txt); el 0 es el integrado Horizon */
void theme_scan(void);
int theme_count(void);
const char *theme_name(int i);
int theme_find(const char *name);
int theme_current(void);
/* Pone colores, fondo, iconos y fuentes del tema i */
void theme_apply(int i);
/* Vuelve a los colores del tema sin recargar imágenes ni fuentes */
void theme_reset_colors(void);
void theme_draw_background(void);
/* Colores del tema i sin aplicarlo; 1 si es un tema de carpeta */
int theme_peek(int i, Theme *out);
/* Vista previa del fondo del tema i (192x109); 0 si no tiene */
int theme_preview(int i, Tex *out);
/* Una foto como fondo, encima de cualquier tema (se guarda reducida) */
int theme_set_photo(const char *path);
void theme_clear_photo(void);
int theme_photo(void);
/* Al arrancar, antes de theme_apply */
void theme_use_photo(int on);
/* Ícono de la tile en el tema (blanco sobre transparente) o NULL */
const Tex *theme_icon(int tile);

#endif

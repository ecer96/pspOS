#ifndef TEXT_H
#define TEXT_H
#include <stdint.h>

enum { ALIGN_LEFT, ALIGN_CENTER, ALIGN_RIGHT };

void text_init(void);
/* Fuentes .pgf de un tema; NULL vuelve a las del firmware */
void text_set_fonts(const char *regular, const char *bold);
/* y es la línea base del texto */
void text_draw(float x, float y, const char *s, float size, uint32_t c, int align, int bold);
float text_width(const char *s, float size, int bold);
void text_spaced(float x, float y, const char *s, float size, uint32_t c, float spacing, int align, int bold);
float text_spaced_width(const char *s, float size, float spacing, int bold);
/* Recorta s con "..." para que quepa en maxw */
void text_fit(const char *s, float size, int bold, float maxw, char *out, int n);

#endif

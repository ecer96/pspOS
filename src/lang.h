#ifndef LANG_H
#define LANG_H

/* Idioma de la PSP: los textos se escriben en inglés en el código y, si la
   PSP está en español, tr() devuelve su traducción. Lo que no está en la
   tabla (nombres de juegos, canciones...) sale tal cual. */
void lang_init(void);
int lang_spanish(void);
const char *tr(const char *en);

#endif

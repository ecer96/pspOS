#ifndef COVER_H
#define COVER_H
#include "library.h"

void cover_start(void);
/* Portada a tamaño real de e; la pide si no está y mientras devuelve NULL */
const Tex *cover_get(const Entry *e);

#endif

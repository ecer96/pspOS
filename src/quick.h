#ifndef QUICK_H
#define QUICK_H
#include "sys.h"

/* in_library: muestra también el filtro de la biblioteca */
void quick_open(int in_library);
int quick_is_open(void);
void quick_update(const Input *in);
void quick_animate(void);
void quick_draw(void);

#endif

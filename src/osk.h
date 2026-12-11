#ifndef OSK_H
#define OSK_H

/* Teclado en pantalla del sistema; 1 si el usuario aceptó el texto */
int osk_input(const char *title, const char *initial, char *out, int max);

#endif

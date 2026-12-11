#ifndef LAUNCH_H
#define LAUNCH_H
#include "library.h"

#define LAUNCH_NEED_CFW (-1000)
/* Una función importada que nadie exporta: ARK-4 no está cargado */
#define ERR_NOT_LINKED ((int)0x8002013A)

int launch_has_cfw(void);
/* Solo vuelve si no pudo arrancar: código de error o LAUNCH_NEED_CFW */
int launch_entry(const Entry *e);
/* Vuelve a abrir el shell (al salir del modo USB) */
int launch_self(const char *path);

#endif

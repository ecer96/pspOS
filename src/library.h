#ifndef LIBRARY_H
#define LIBRARY_H
#include <stdint.h>
#include "gfx.h"

#define MAX_ENTRIES 256

enum { KIND_EBOOT, KIND_ISO, KIND_CSO };
enum { TAB_GAMES, TAB_APPS };
enum { ICON_PENDING, ICON_READY, ICON_NONE };

typedef struct {
	char title[64];
	char path[192];
	char cat[4];      /* CATEGORY del PARAM.SFO: MG, EG, UG, ME... */
	const char *sub;  /* texto corto: "Homebrew", "PSP game · ISO"... */
	const char *type; /* etiqueta: "PSP GAME", "PS1 GAME", "HOMEBREW" */
	long long size;
	int kind, tab;
	Tex icon;
	volatile int icon_state;
	float anim;
} Entry;

extern Entry lib[MAX_ENTRIES];
extern int lib_count;

void lib_scan(void);
/* Índices de las entradas cuyas pestañas están en mask (1 << TAB_x),
   ordenados por título */
int lib_list(int mask, int *out, int max);

int sfo_get(const uint8_t *sfo, int len, const char *key, char *out, int n);
/* Lee una parte del EBOOT.PBP (0 = PARAM.SFO, 1 = ICON0.PNG); malloc */
uint8_t *pbp_part(const char *path, int idx, int *len);
/* Lee PSP_GAME/<file> de una ISO sin comprimir; malloc */
uint8_t *iso_file(const char *path, const char *file, int *len);

#endif

#ifndef SETTINGS_H
#define SETTINGS_H
#include <stdint.h>

typedef struct {
	uint32_t bg, panel, panel_hi, line, text, dim, accent, on_accent;
} Theme;

extern Theme th;

enum { ACT_THEME, ACT_CPU, ACT_ACCENT, ACT_BACKGROUND, ACT_BATTERY, ACT_WLAN, ACT_USB, ACT_SYSTEM, ACT_POWER };

/* Lee los temas y lo guardado; va después de text_init */
void settings_init(void);
const char *settings_label(int act);
void settings_value(int act, char *out, int n);
void settings_activate(int act);
/* Izquierda/derecha en una opción con varias elecciones (POWER) */
void settings_adjust(int act, int dir);
void settings_save(void);
void settings_set_theme(int i);
/* Una foto como fondo de pantalla; 0 si no se pudo abrir */
int settings_set_photo(const char *path);
void settings_clear_photo(void);

#endif

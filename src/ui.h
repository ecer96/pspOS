#ifndef UI_H
#define UI_H
#include "sys.h"
#include "library.h"

enum { SCREEN_HOME, SCREEN_GAMES, SCREEN_MUSIC, SCREEN_PHOTOS, SCREEN_NETWORK, SCREEN_THEMES, SCREEN_USB, SCREEN_CAMERA, SCREEN_SYSTEM, SCREEN_VIDEO };

void ui_init(void);
void ui_update(const Input *in);
void ui_draw(void);

void ui_go(int screen);
void ui_toast(const char *msg);
float ui_now(void);
void ui_launch(Entry *e);
int ui_is_last(const Entry *e);
/* Último juego abierto (o el primero de la lista); índice y total en la biblioteca */
Entry *ui_hero(int *index, int *count);

void home_update(const Input *in);
void home_draw(void);
void games_init(void);
/* Biblioteca en tarjetas (1) o en lista (0); se guarda en settings.txt */
int games_grid(void);
void games_set_grid(int on);
void games_update(const Input *in);
void games_draw(void);
void music_enter(void);
void music_update(const Input *in);
void music_draw(void);
void photos_enter(void);
void photos_update(const Input *in);
void photos_draw(void);
void system_enter(void);
void system_update(const Input *in);
void system_draw(void);
void video_enter(void);
void video_update(const Input *in);
void video_draw(void);
void usb_enter(void);
void usb_update(const Input *in);
void usb_draw(void);
void camera_enter(void);
void camera_update(const Input *in);
void camera_draw(void);
void themes_enter(void);
void themes_update(const Input *in);
void themes_draw(void);
void network_enter(void);
void network_update(const Input *in);
void network_draw(void);

#endif

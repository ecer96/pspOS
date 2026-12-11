#ifndef MUSIC_UI_H
#define MUSIC_UI_H
#include "music.h"

void music_panel(float x, float y, float w, float h, const Song *s);
/* Panel de la radio para la emisora st (-1: ninguna) */
void radio_panel(float x, float y, float w, float h, int st);

#endif

#ifndef PLAYER_H
#define PLAYER_H

/* Reproduce la lista desde la posición pos (índices de songs[]) */
void player_play(const int *list, int n, int pos);
void player_toggle(void);
/* Para la música y suelta el canal de audio (lo usa la radio) */
void player_stop(void);
void player_next(void);
void player_prev(void);

int player_current(void); /* índice en songs[] o -1 */
int player_paused(void);
float player_elapsed(void); /* segundos */

#endif

#ifndef RADIO_H
#define RADIO_H

#define MAX_STATIONS 48

typedef struct {
	char name[48], url[160];
	float anim;
} Station;

enum { RADIO_OFF, RADIO_WIFI, RADIO_CONNECTING, RADIO_BUFFERING, RADIO_PLAYING, RADIO_ERROR };

extern Station stations[MAX_STATIONS];
extern int station_count;

/* Emisoras integradas y las de ms0:/PSP/PSPOS/radio.txt («Nombre = URL») */
void radio_load(void);
void radio_play(int station);
void radio_stop(void);
int radio_station(void); /* la que suena o -1 */
int radio_state(void);
/* Canción actual (StreamTitle) o el mensaje de error */
const char *radio_text(void);

#endif

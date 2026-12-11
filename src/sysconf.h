#ifndef SYSCONF_H
#define SYSCONF_H

enum { SC_LANGUAGE, SC_NICKNAME, SC_DATE_FORMAT, SC_TIME_FORMAT, SC_TIMEZONE, SC_SUMMER, SC_BUTTONS,
       SC_WLAN_SAVE, SYSCONF_COUNT };

int sysconf_get(int which);
void sysconf_nickname(char *out, int n);
/* < 0 si no se pudo guardar */
int sysconf_set(int which, int v);
int sysconf_set_nickname(const char *name);

#endif

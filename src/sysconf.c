/* Ajustes del sistema. Se leen con sceUtilityGetSystemParam y se guardan en
   las dos partes: la copia en memoria (sceUtilitySetSystemParam, la que usan
   los diálogos ahora) y el registro de flash1 (lo que lee el XMB al arrancar). */
#include <pspkernel.h>
#include <psputility.h>
#include <pspreg.h>
#include <string.h>
#include "sysconf.h"

static const struct {
	int id;
	const char *cat, *key;
} map[SYSCONF_COUNT] = {
	[SC_LANGUAGE] = { PSP_SYSTEMPARAM_ID_INT_LANGUAGE, "/CONFIG/SYSTEM/XMB", "language" },
	[SC_NICKNAME] = { PSP_SYSTEMPARAM_ID_STRING_NICKNAME, "/CONFIG/SYSTEM", "owner_name" },
	[SC_DATE_FORMAT] = { PSP_SYSTEMPARAM_ID_INT_DATE_FORMAT, "/CONFIG/DATE", "date_format" },
	[SC_TIME_FORMAT] = { PSP_SYSTEMPARAM_ID_INT_TIME_FORMAT, "/CONFIG/DATE", "time_format" },
	[SC_TIMEZONE] = { PSP_SYSTEMPARAM_ID_INT_TIMEZONE, "/CONFIG/DATE", "time_zone_offset" },
	[SC_SUMMER] = { PSP_SYSTEMPARAM_ID_INT_DAYLIGHTSAVINGS, "/CONFIG/DATE", "summer_time" },
	[SC_BUTTONS] = { PSP_SYSTEMPARAM_ID_INT_BUTTON_SWAP, "/CONFIG/SYSTEM/XMB", "button_assign" },
	[SC_WLAN_SAVE] = { PSP_SYSTEMPARAM_ID_INT_WLAN_POWERSAVE, "/CONFIG/SYSTEM/POWER_SAVING", "wlan_mode" },
};

static int reg_write(const char *cat, const char *key, const void *val, int size)
{
	struct RegParam p;
	REGHANDLE h, hc;
	memset(&p, 0, sizeof(p));
	p.regtype = 1;
	p.namelen = strlen("/system");
	p.unk2 = 1;
	p.unk3 = 1;
	strcpy(p.name, "/system");
	int r = sceRegOpenRegistry(&p, 2, &h);
	if (r < 0) return r;
	r = sceRegOpenCategory(h, cat, 2, &hc);
	if (r >= 0) {
		r = sceRegSetKeyValue(hc, key, val, size);
		sceRegFlushCategory(hc);
		sceRegCloseCategory(hc);
	}
	sceRegFlushRegistry(h);
	sceRegCloseRegistry(h);
	return r;
}

int sysconf_get(int which)
{
	int v = 0;
	sceUtilityGetSystemParamInt(map[which].id, &v);
	return v;
}

void sysconf_nickname(char *out, int n)
{
	out[0] = 0;
	sceUtilityGetSystemParamString(PSP_SYSTEMPARAM_ID_STRING_NICKNAME, out, n);
}

/* Basta con que una de las dos escrituras funcione */
int sysconf_set(int which, int v)
{
	int a = sceUtilitySetSystemParamInt(map[which].id, v);
	int b = reg_write(map[which].cat, map[which].key, &v, sizeof(v));
	return b >= 0 ? b : a;
}

int sysconf_set_nickname(const char *name)
{
	int a = sceUtilitySetSystemParamString(PSP_SYSTEMPARAM_ID_STRING_NICKNAME, name);
	int b = reg_write(map[SC_NICKNAME].cat, map[SC_NICKNAME].key, name, strlen(name) + 1);
	return b >= 0 ? b : a;
}

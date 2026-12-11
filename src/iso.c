/* Lectura mínima de ISO 9660 para sacar PARAM.SFO e ICON0.PNG de
   PSP_GAME sin montar la imagen. */
#include <pspiofilemgr.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "library.h"

#define SECTOR 2048

static uint32_t rd32(const uint8_t *p)
{
	return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

static int find(SceUID fd, uint32_t lba, uint32_t size, const char *name,
                uint32_t *out_lba, uint32_t *out_size)
{
	static uint8_t sec[SECTOR];
	int want = strlen(name);
	for (uint32_t pos = 0; pos < size; pos += SECTOR) {
		sceIoLseek(fd, (SceOff)lba * SECTOR + pos, PSP_SEEK_SET);
		if (sceIoRead(fd, sec, SECTOR) != SECTOR) return 0;
		for (int i = 0; i < SECTOR;) {
			int rec = sec[i];
			if (rec == 0 || i + rec > SECTOR) break;
			int nl = sec[i + 32];
			const char *nm = (const char *)sec + i + 33;
			int cut = nl;
			for (int k = 0; k < nl; k++)
				if (nm[k] == ';') cut = k;
			if (cut == want && !strncasecmp(nm, name, cut)) {
				*out_lba = rd32(sec + i + 2);
				*out_size = rd32(sec + i + 10);
				return 1;
			}
			i += rec;
		}
	}
	return 0;
}

uint8_t *iso_file(const char *path, const char *file, int *len)
{
	SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0);
	if (fd < 0) return NULL;
	uint8_t pvd[SECTOR], *buf = NULL;
	uint32_t dl, ds, fl, fs;
	sceIoLseek(fd, 16 * SECTOR, PSP_SEEK_SET);
	if (sceIoRead(fd, pvd, SECTOR) == SECTOR && !memcmp(pvd + 1, "CD001", 5) &&
	    find(fd, rd32(pvd + 158), rd32(pvd + 166), "PSP_GAME", &dl, &ds) &&
	    find(fd, dl, ds, file, &fl, &fs) && fs > 0 && fs < 4 * 1024 * 1024) {
		buf = malloc(fs);
		sceIoLseek(fd, (SceOff)fl * SECTOR, PSP_SEEK_SET);
		if (buf && sceIoRead(fd, buf, fs) == (int)fs) {
			*len = fs;
		} else {
			free(buf);
			buf = NULL;
		}
	}
	sceIoClose(fd);
	return buf;
}

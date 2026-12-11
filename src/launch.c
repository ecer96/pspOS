/* Arranque de juegos con ARK-4: ISO/CSO por Inferno, PSN por NP9660,
   PS1 por POPS y homebrew. Sin CFW solo se pueden abrir EBOOT. */
#include <pspkernel.h>
#include <psploadexec.h>
#include <psploadexec_kernel.h>
#include <systemctrl.h>
#include <systemctrl_se.h>
#include <string.h>
#include "launch.h"
#include "sys.h"

#define APITYPE_HOMEBREW 0x141
#define APITYPE_HOMEBREW_EF 0x152
#define APITYPE_ISO 0x123
#define APITYPE_ISO_EF 0x125
#define APITYPE_POPS 0x144
#define APITYPE_POPS_EF 0x155
#define UMD_TYPE_GAME 0x10

int launch_has_cfw(void)
{
	return sctrlHENGetVersion() > 0;
}

static int on_ef0(const char *path)
{
	return !strncmp(path, "ef0", 3);
}

static int run(int apitype, const char *path, const char *argp, char *key)
{
	struct SceKernelLoadExecVSHParam p;
	memset(&p, 0, sizeof(p));
	p.size = sizeof(p);
	p.args = strlen(argp) + 1;
	p.argp = (void *)argp;
	p.key = key;
	return sctrlKernelLoadExecVSHWithApitype(apitype, path, &p);
}

int launch_self(const char *path)
{
	if (!launch_has_cfw()) return sys_launch_eboot(path);
	return run(on_ef0(path) ? APITYPE_HOMEBREW_EF : APITYPE_HOMEBREW, path, path, "game");
}

int launch_entry(const Entry *e)
{
	int ef = on_ef0(e->path);
	if (!launch_has_cfw()) {
		if (e->kind != KIND_EBOOT) return LAUNCH_NEED_CFW;
		return sys_launch_eboot(e->path);
	}

	if (e->kind != KIND_EBOOT) {
		sctrlSESetUmdFile((char *)e->path);
		sctrlSESetBootConfFileIndex(MODE_INFERNO);
		sctrlSESetDiscType(UMD_TYPE_GAME);
		return run(ef ? APITYPE_ISO_EF : APITYPE_ISO, e->path,
		           "disc0:/PSP_GAME/SYSDIR/EBOOT.BIN", "umdemu");
	}
	if (!strcmp(e->cat, "ME"))
		return run(ef ? APITYPE_POPS_EF : APITYPE_POPS, e->path, e->path, "pops");
	if (e->cat[0] == 'E' || e->cat[0] == 'U') {
		/* Juego de PSN en EBOOT: se monta como disco con NP9660 */
		sctrlSESetUmdFile("");
		sctrlSESetBootConfFileIndex(MODE_NP9660);
		return run(ef ? APITYPE_ISO_EF : APITYPE_ISO, e->path, e->path, "umdemu");
	}
	return run(ef ? APITYPE_HOMEBREW_EF : APITYPE_HOMEBREW, e->path, e->path, "game");
}

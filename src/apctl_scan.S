/* Todas las funciones de sceNetApctl en un solo bloque de importación, con
   las de escaneo que el SDK no trae (firmware 3.xx+). Repartidas en dos
   bloques (este y libpspnet_apctl) la PSP no enlazaba las de escaneo:
   0x8002013A. Por eso el Makefile ya no usa -lpspnet_apctl. */
	.set noreorder

#include "pspimport.s"

	IMPORT_START "sceNetApctl", 0x00090000
	IMPORT_FUNC "sceNetApctl", 0xE2F91F9B, sceNetApctlInit
	IMPORT_FUNC "sceNetApctl", 0x2BEFDF23, sceNetApctlGetInfo
	IMPORT_FUNC "sceNetApctl", 0xCFB957C6, sceNetApctlConnect
	IMPORT_FUNC "sceNetApctl", 0x24FE91A1, sceNetApctlDisconnect
	IMPORT_FUNC "sceNetApctl", 0x5DEAC81B, sceNetApctlGetState
	IMPORT_FUNC "sceNetApctl", 0xE9B2E5E6, sceNetApctlScanUser
	IMPORT_FUNC "sceNetApctl", 0x6BDDCB8C, sceNetApctlGetBSSDescIDListUser
	IMPORT_FUNC "sceNetApctl", 0x04776994, sceNetApctlGetBSSDescEntryUser

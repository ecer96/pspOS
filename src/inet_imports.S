/* Todas las funciones de sceNetInet en un solo bloque de importación.
   Las de libpspnet_inet se enlazaban en dos grupos (Init/Term y los
   sockets que pide libcglue) y psp-fixup-imports mezclaba sus NIDs con
   los de sceNetResolver: la PSP no enlazaba (0x8002013A). Por eso el
   Makefile ya no usa -lpspnet_inet. Revisar con tools/check_stubs.py. */
	.set noreorder

#include "pspimport.s"

	IMPORT_START "sceNetInet", 0x00090000
	IMPORT_FUNC "sceNetInet", 0x17943399, sceNetInetInit
	IMPORT_FUNC "sceNetInet", 0xA9ED66B9, sceNetInetTerm
	IMPORT_FUNC "sceNetInet", 0x8D7284EA, sceNetInetClose
	IMPORT_FUNC "sceNetInet", 0x410B34AA, sceNetInetConnect
	IMPORT_FUNC "sceNetInet", 0xCDA85C99, sceNetInetRecv
	IMPORT_FUNC "sceNetInet", 0x7AA671BC, sceNetInetSend
	IMPORT_FUNC "sceNetInet", 0x2FE71FE7, sceNetInetSetsockopt
	IMPORT_FUNC "sceNetInet", 0x4CFE4E56, sceNetInetShutdown
	IMPORT_FUNC "sceNetInet", 0x8B7B220F, sceNetInetSocket
	IMPORT_FUNC "sceNetInet", 0xFBABE411, sceNetInetGetErrno

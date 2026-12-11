/* Todas las funciones de sceMpeg (mpeg_vsh.prx) en un solo bloque de
   importación, con sceMpegGetAvcNalAu que el SDK no trae: pasa un cuadro
   H.264 tal cual viene en el MP4 al decodificador. Dos bloques de una misma
   librería no siempre enlazan en la PSP, así que el Makefile ya no usa
   -lpspmpeg. Revisar con tools/check_stubs.py. */
	.set noreorder

#include "pspimport.s"

	IMPORT_START "sceMpeg", 0x00090000
	IMPORT_FUNC "sceMpeg", 0x682A619B, sceMpegInit
	IMPORT_FUNC "sceMpeg", 0x874624D6, sceMpegFinish
	IMPORT_FUNC "sceMpeg", 0xC132E22F, sceMpegQueryMemSize
	IMPORT_FUNC "sceMpeg", 0xD8C5F121, sceMpegCreate
	IMPORT_FUNC "sceMpeg", 0x606A4649, sceMpegDelete
	IMPORT_FUNC "sceMpeg", 0x167AFD9E, sceMpegInitAu
	IMPORT_FUNC "sceMpeg", 0x0E3C2E9D, sceMpegAvcDecode
	IMPORT_FUNC "sceMpeg", 0xCF3547A2, sceMpegAvcDecodeDetail2
	IMPORT_FUNC "sceMpeg", 0x11F95CF1, sceMpegGetAvcNalAu

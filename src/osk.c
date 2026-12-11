/* Teclado en pantalla del firmware. Mientras está abierto el bucle es
   este: se dibuja el fondo, se cierra la lista y el diálogo pinta encima. */
#include <pspkernel.h>
#include <psputility.h>
#include <string.h>
#include "osk.h"
#include "gfx.h"
#include "theme.h"

#define MAXLEN 128

static void to_wide(const char *s, unsigned short *w, int n)
{
	int i = 0;
	for (; s[i] && i < n - 1; i++) w[i] = (unsigned char)s[i];
	w[i] = 0;
}

/* Solo ASCII y Latin-1 pasan a UTF-8; lo demás se cambia por ? */
static void from_wide(const unsigned short *w, char *out, int n)
{
	int k = 0;
	for (; *w && k < n - 3; w++) {
		if (*w < 0x80) out[k++] = *w;
		else if (*w < 0x100) out[k++] = 0xC0 | *w >> 6, out[k++] = 0x80 | (*w & 0x3F);
		else out[k++] = '?';
	}
	out[k] = 0;
}

int osk_input(const char *title, const char *initial, char *out, int max)
{
	static unsigned short desc[MAXLEN], in[MAXLEN], res[MAXLEN];
	to_wide(title, desc, MAXLEN);
	to_wide(initial, in, MAXLEN);
	memset(res, 0, sizeof(res));
	if (max > MAXLEN) max = MAXLEN;

	SceUtilityOskData data;
	memset(&data, 0, sizeof(data));
	data.language = PSP_UTILITY_OSK_LANGUAGE_DEFAULT;
	data.lines = 1;
	data.unk_24 = 1;
	data.inputtype = PSP_UTILITY_OSK_INPUTTYPE_ALL;
	data.desc = desc;
	data.intext = in;
	data.outtextlength = max;
	data.outtextlimit = max - 1;
	data.outtext = res;

	SceUtilityOskParams p;
	memset(&p, 0, sizeof(p));
	p.base.size = sizeof(p);
	sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_LANGUAGE, &p.base.language);
	sceUtilityGetSystemParamInt(PSP_SYSTEMPARAM_ID_INT_UNKNOWN, &p.base.buttonSwap);
	p.base.graphicsThread = 17;
	p.base.accessThread = 19;
	p.base.fontThread = 18;
	p.base.soundThread = 16;
	p.datacount = 1;
	p.data = &data;
	if (sceUtilityOskInitStart(&p) < 0) return 0;

	for (;;) {
		gfx_begin(0);
		theme_draw_background();
		gfx_finish();
		int st = sceUtilityOskGetStatus();
		if (st == PSP_UTILITY_DIALOG_VISIBLE) sceUtilityOskUpdate(1);
		else if (st == PSP_UTILITY_DIALOG_QUIT) sceUtilityOskShutdownStart();
		else if (st == PSP_UTILITY_DIALOG_NONE) break;
		gfx_swap();
	}
	if (data.result != PSP_UTILITY_OSK_RESULT_CHANGED) return 0;
	from_wide(res, out, max);
	return 1;
}

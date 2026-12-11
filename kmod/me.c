/* Módulo de kernel del shell: reinicia el Media Engine en el modo que pide
   el decodificador H.264 (sceMeBootStart solo existe en modo kernel).
   El nombre de la función cambia de NID según el firmware. */
#include <pspsdk.h>
#include <pspkernel.h>

PSP_MODULE_INFO("psposKernel", 0x1006, 1, 0);
PSP_MAIN_THREAD_ATTR(0);

int sceMeBootStart620(int type);
int sceMeBootStart635(int type);
int sceMeBootStart660(int type);

int psposMeBoot(int type)
{
	if (type < 0 || type > 5) return -1;
	u32 k1 = pspSdkSetK1(0);
	int fw = sceKernelDevkitVersion(), r;
	if (fw < 0x06030500) r = sceMeBootStart620(type);
	else if (fw < 0x06060000) r = sceMeBootStart635(type);
	else r = sceMeBootStart660(type);
	pspSdkSetK1(k1);
	return r;
}

int module_start(SceSize args, void *argp)
{
	return 0;
}

int module_stop(SceSize args, void *argp)
{
	return 0;
}

#include <pspkernel.h>
#include "gfx.h"
#include "text.h"
#include "sys.h"
#include "library.h"
#include "icons.h"
#include "photos.h"
#include "cover.h"
#include "music.h"
#include "settings.h"
#include "ui.h"
#include "lang.h"

PSP_MODULE_INFO("PSPOS", 0, 0, 1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(-1024);

int main(int argc, char *argv[])
{
	sys_init();
	if (argc > 0) sys_set_self(argv[0]);
	gfx_init();
	lang_init();
	text_init();
	settings_init();
	lib_scan();
	icons_start("ms0:/PSP/PSPOS/cache");
	photos_scan("ms0:/PSP/PSPOS/cache");
	cover_start();
	music_scan();
	ui_init();

	Input in;
	while (sys_running) {
		input_read(&in);
		ui_update(&in);
		gfx_begin(th.bg);
		ui_draw();
		gfx_end();
	}
	sceKernelExitGame();
	return 0;
}

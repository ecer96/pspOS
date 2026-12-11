/* USB connection: la Memory Stick aparece en la PC. Los controladores de
   almacenamiento son módulos de kernel; ARK deja cargarlos con kubridge.
   Al salir se reinicia el shell para volver a leer juegos, fotos y música. */
#include <pspkernel.h>
#include <pspctrl.h>
#include <pspusb.h>
#include <pspusbstor.h>
#include <kubridge.h>
#include <stdio.h>
#include "ui.h"
#include "gfx.h"
#include "text.h"
#include "settings.h"
#include "widgets.h"
#include "launch.h"
#include <systemctrl.h>
#include "player.h"

#define USBSTOR_PID 0x1C8

static const char *mods[] = {
	"flash0:/kd/semawm.prx", "flash0:/kd/usbstor.prx", "flash0:/kd/usbstormgr.prx",
	"flash0:/kd/usbstorms.prx", "flash0:/kd/usbstorboot.prx",
};
static int active, error;

static int usb_on(void)
{
	static int loaded;
	if (!loaded) {
		for (unsigned i = 0; i < sizeof(mods) / sizeof(mods[0]); i++) {
			SceUID m = kuKernelLoadModule(mods[i], 0, NULL);
			/* Ya cargado (p. ej. por el XMB) no es error */
			if (m >= 0) sceKernelStartModule(m, 0, NULL, NULL, NULL);
			else if (m != (int)0x80020139 && i > 0) return m;
		}
		loaded = 1;
	}
	int r = sceUsbStart(PSP_USBBUS_DRIVERNAME, 0, 0);
	if (r < 0 && r != (int)PSP_USB_ERROR_ALREADY_DONE) return r;
	r = sceUsbStart(PSP_USBSTOR_DRIVERNAME, 0, 0);
	if (r < 0 && r != (int)PSP_USB_ERROR_ALREADY_DONE) return r;
	sceUsbstorBootSetCapacity(0x800000);
	return sceUsbActivate(USBSTOR_PID);
}

static void usb_off(void)
{
	sceUsbDeactivate(USBSTOR_PID);
	sceUsbStop(PSP_USBSTOR_DRIVERNAME, 0, 0);
	sceUsbStop(PSP_USBBUS_DRIVERNAME, 0, 0);
}

void usb_enter(void)
{
	error = 0;
	active = 0;
	/* No se exige detectar ARK antes: si falta, la carga de módulos falla
	   y se muestra el código real */
	/* La música lee de la Memory Stick: no puede sonar mientras la usa la PC */
	player_stop();
	int r = usb_on();
	if (r < 0) error = r;
	else active = 1;
}

void usb_update(const Input *in)
{
	if (!(in->pressed & PSP_CTRL_CIRCLE)) return;
	if (!active) {
		ui_go(SCREEN_HOME);
		return;
	}
	usb_off();
	if (sys_self()[0]) launch_self(sys_self());
	sys_running = 0;
}

static void usb_icon(float cx, float cy, uint32_t c)
{
	gfx_stroke(cx, cy - 22, cx, cy + 18, 2.5f, c);
	gfx_tri(cx - 6, cy - 18, cx + 6, cy - 18, cx, cy - 28, c);
	gfx_stroke(cx, cy + 4, cx - 12, cy - 6, 2.5f, c);
	gfx_stroke(cx, cy + 10, cx + 12, cy - 2, 2.5f, c);
	gfx_circle(cx - 12, cy - 8, 3.5f, c);
	gfx_rect(cx + 9, cy - 7, 6, 6, c);
	gfx_circle(cx, cy + 20, 4.5f, c);
}

void usb_draw(void)
{
	w_topbar();
	text_draw(18, 77, "USB connection", 1.1f, th.text, ALIGN_LEFT, 1);
	int st = active ? sceUsbGetState() : 0;
	int linked = st & PSP_USB_CONNECTION_ESTABLISHED, cable = st & PSP_USB_CABLE_CONNECTED;
	usb_icon(SCR_W / 2, 140, linked ? th.accent : th.dim);
	char buf[64];
	const char *title, *sub;
	if (error == ERR_NOT_LINKED) title = "ARK-4 isn't running", sub = "Open ARK-4 Loader first, then this shell";
	else if (error) {
		snprintf(buf, sizeof(buf), "Error %08X  \xc2\xb7  ARK %08X", error, sctrlHENGetVersion());
		title = "Couldn't start USB", sub = buf;
	} else if (linked) title = "Connected", sub = "Copy files from your computer, then press Circle";
	else if (cable) title = "Connecting...", sub = "Waiting for the computer";
	else title = "Plug in the USB cable", sub = "The Memory Stick will show up on your computer";
	text_draw(SCR_W / 2, 196, title, 0.75f, th.text, ALIGN_CENTER, 1);
	text_draw(SCR_W / 2, 214, sub, 0.5f, th.dim, ALIGN_CENTER, 0);
	w_bottombar(NULL, active ? "Exit USB mode" : "Back", NULL, NULL);
}

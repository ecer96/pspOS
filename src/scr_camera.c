/* Camera: la Go!Cam del puerto superior. Un hilo lee cada cuadro (ya viene
   en JPEG), lo decodifica a una de dos texturas y la interfaz muestra la
   última. ✕ guarda el JPEG tal cual en ms0:/PICTURE/CAMERA. */
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspctrl.h>
#include <pspusb.h>
#include <pspusbacc.h>
#include <pspusbcam.h>
#include <psputility.h>
#include <psputility_usbmodules.h>
#include <turbojpeg.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>
#include "ui.h"
#include "gfx.h"
#include "text.h"
#include "settings.h"
#include "widgets.h"

#define FRAME_MAX (256 * 1024)
#define SHOT_DIR "ms0:/PICTURE/CAMERA"

enum { CAM_OFF, CAM_WAITING, CAM_LIVE, CAM_ERROR };

static u8 work[68 * 1024] __attribute__((aligned(64)));
static u8 frame[FRAME_MAX] __attribute__((aligned(64)));
static u8 shot[FRAME_MAX];
static Tex tex[2];
static volatile int state, stop_req, shown = -1, shot_len, err;
static SceUID thid = -1;

static const char *drivers[] = { PSP_USBBUS_DRIVERNAME, PSP_USBACC_DRIVERNAME, PSP_USBCAM_DRIVERNAME,
                                 PSP_USBCAMMIC_DRIVERNAME };

static int cam_start(void)
{
	sceUtilityLoadUsbModule(PSP_USB_MODULE_ACC);
	sceUtilityLoadUsbModule(PSP_USB_MODULE_CAM);
	for (unsigned i = 0; i < sizeof(drivers) / sizeof(drivers[0]); i++) {
		int r = sceUsbStart(drivers[i], 0, 0);
		if (r < 0 && r != (int)PSP_USB_ERROR_ALREADY_DONE) return r;
	}
	return sceUsbActivate(PSP_USBCAM_PID);
}

static void cam_stop(void)
{
	sceUsbDeactivate(PSP_USBCAM_PID);
	for (int i = sizeof(drivers) / sizeof(drivers[0]) - 1; i >= 0; i--) sceUsbStop(drivers[i], 0, 0);
	sceUtilityUnloadUsbModule(PSP_USB_MODULE_CAM);
	sceUtilityUnloadUsbModule(PSP_USB_MODULE_ACC);
}

static int setup_video(void)
{
	PspUsbCamSetupVideoParam p;
	memset(&p, 0, sizeof(p));
	p.size = sizeof(p);
	p.resolution = PSP_USBCAM_RESOLUTION_480_272;
	p.framerate = PSP_USBCAM_FRAMERATE_30_FPS;
	p.wb = PSP_USBCAM_WB_AUTO;
	p.saturation = 125;
	p.brightness = 128;
	p.contrast = 64;
	p.effectmode = PSP_USBCAM_EFFECTMODE_NORMAL;
	p.framesize = FRAME_MAX;
	p.evlevel = PSP_USBCAM_EVLEVEL_0_0;
	int r = sceUsbCamSetupVideo(&p, work, sizeof(work));
	if (r < 0) return r;
	sceUsbCamAutoImageReverseSW(1);
	return sceUsbCamStartVideo();
}

static int thread(SceSize args, void *argp)
{
	int r = cam_start();
	if (r < 0) {
		err = r;
		state = CAM_ERROR;
		goto out;
	}
	state = CAM_WAITING;
	while (!stop_req && (sceUsbGetState() & 0xF) != PSP_USB_CONNECTION_ESTABLISHED) sceKernelDelayThread(50000);
	if (stop_req) goto stop;
	if ((r = setup_video()) < 0) {
		err = r;
		state = CAM_ERROR;
		goto stop;
	}
	state = CAM_LIVE;
	tjhandle tj = tjInitDecompress();
	for (int back = 0; !stop_req;) {
		int n = sceUsbCamReadVideoFrameBlocking(frame, FRAME_MAX);
		if (n <= 0) continue;
		/* Se descomprime directo a la textura que no se está mostrando */
		if (back == shown) back ^= 1;
		if (tj && !tjDecompress2(tj, frame, n, tex[back].data, SCR_W, 512 * 4, SCR_H, TJPF_RGBA, TJFLAG_FASTDCT)) {
			sceKernelDcacheWritebackRange(tex[back].data, 512 * SCR_H * 4);
			memcpy(shot, frame, n);
			shot_len = n;
			shown = back;
		}
	}
	if (tj) tjDestroy(tj);
	sceUsbCamStopVideo();
stop:
	cam_stop();
out:
	sceKernelExitDeleteThread(0);
	return 0;
}

void camera_enter(void)
{
	for (int i = 0; i < 2; i++)
		if (!tex[i].data) tex[i] = (Tex){ memalign(16, 512 * 512 * 4), 512, 512, SCR_W, SCR_H };
	shown = -1;
	shot_len = 0;
	err = 0;
	stop_req = 0;
	state = CAM_OFF;
	thid = sceKernelCreateThread("camera", thread, 0x18, 0x10000, PSP_THREAD_ATTR_USER, NULL);
	if (thid >= 0) sceKernelStartThread(thid, 0, NULL);
}

static void take_photo(void)
{
	if (!shot_len) return;
	sceIoMkdir("ms0:/PICTURE", 0777);
	sceIoMkdir(SHOT_DIR, 0777);
	char path[64];
	SceIoStat st;
	int i = 1;
	do snprintf(path, sizeof(path), SHOT_DIR "/IMG_%04d.JPG", i++);
	while (sceIoGetstat(path, &st) >= 0 && i < 10000);
	SceUID fd = sceIoOpen(path, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_TRUNC, 0777);
	if (fd < 0) {
		ui_toast("Couldn't save the photo");
		return;
	}
	sceIoWrite(fd, shot, shot_len);
	sceIoClose(fd);
	ui_toast(path + 12);
}

void camera_update(const Input *in)
{
	if (in->pressed & PSP_CTRL_CIRCLE) {
		stop_req = 1;
		/* El hilo apaga la cámara y el USB antes de salir */
		if (thid >= 0) sceKernelWaitThreadEnd(thid, NULL);
		thid = -1;
		ui_go(SCREEN_PHOTOS);
		return;
	}
	if ((in->pressed & PSP_CTRL_CROSS) && state == CAM_LIVE) take_photo();
}

void camera_draw(void)
{
	gfx_rect(0, 0, SCR_W, SCR_H, RGBA(0, 0, 0, 255));
	uint32_t white = RGBA(255, 255, 255, 255), dim = RGBA(255, 255, 255, 190);
	int s = state, f = shown;
	if (s == CAM_LIVE && f >= 0) {
		gfx_tex(&tex[f], 0, 0, SCR_W, SCR_H, white);
	} else {
		char buf[48];
		const char *title = "Starting camera...", *sub = "";
		if (s == CAM_WAITING) title = "Plug in the camera", sub = "Use the USB port on top of the PSP";
		if (s == CAM_ERROR) {
			snprintf(buf, sizeof(buf), "Error %08X", err);
			title = "Couldn't start the camera", sub = buf;
		}
		text_draw(SCR_W / 2, 130, title, 0.7f, white, ALIGN_CENTER, 1);
		text_draw(SCR_W / 2, 150, sub, 0.5f, dim, ALIGN_CENTER, 0);
	}
	uint32_t shade = RGBA(0, 0, 0, 150);
	gfx_vgradient(0, SCR_H - 40, SCR_W, 40, col_alpha(shade, 0), shade);
	float x = 18;
	if (s == CAM_LIVE) x = w_hint(x, 257, GLYPH_CROSS, "Take photo", dim);
	w_hint(x, 257, GLYPH_CIRCLE, "Back", dim);
}

/* Puente con los drivers del firmware: energía, reloj, botones, WLAN y
   arranque de otros programas. */
#include <pspkernel.h>
#include <pspctrl.h>
#include <psppower.h>
#include <psprtc.h>
#include <pspwlan.h>
#include <psploadexec.h>
#include <stdio.h>
#include <string.h>
#include "sys.h"

volatile int sys_running = 1;
static int cpu_mhz;

static int exit_cb(int a, int b, void *arg)
{
	sys_running = 0;
	return 0;
}

static int callback_thread(SceSize args, void *argp)
{
	int id = sceKernelCreateCallback("exit", exit_cb, NULL);
	sceKernelRegisterExitCallback(id);
	sceKernelSleepThreadCB();
	return 0;
}

void sys_init(void)
{
	int th = sceKernelCreateThread("callbacks", callback_thread, 0x11, 0xFA0, 0, 0);
	if (th >= 0) sceKernelStartThread(th, 0, 0);
	sys_set_cpu(333);
	sceCtrlSetSamplingCycle(0);
	sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
}

#define DIRS (PSP_CTRL_UP | PSP_CTRL_DOWN | PSP_CTRL_LEFT | PSP_CTRL_RIGHT)

void input_read(Input *in)
{
	static unsigned prev;
	static int hold;
	SceCtrlData pad;
	sceCtrlPeekBufferPositive(&pad, 1);
	unsigned b = pad.Buttons;
	if (pad.Lx < 40) b |= PSP_CTRL_LEFT;
	if (pad.Lx > 215) b |= PSP_CTRL_RIGHT;
	if (pad.Ly < 40) b |= PSP_CTRL_UP;
	if (pad.Ly > 215) b |= PSP_CTRL_DOWN;

	in->held = b;
	in->pressed = b & ~prev;
	/* Repetición al mantener una dirección */
	if ((b & DIRS) && (b & DIRS) == (prev & DIRS)) {
		if (++hold > 12 && hold % 3 == 0) in->pressed |= b & DIRS;
	} else {
		hold = 0;
	}
	prev = b;
}

void sys_set_cpu(int mhz)
{
	if (scePowerSetClockFrequency(mhz, mhz, mhz / 2) >= 0) cpu_mhz = mhz;
	else cpu_mhz = scePowerGetCpuClockFrequency();
}

int sys_cpu(void)
{
	return cpu_mhz;
}

int sys_battery(void)
{
	if (!scePowerIsBatteryExist()) return -1;
	return scePowerGetBatteryLifePercent();
}

int sys_charging(void)
{
	return scePowerIsBatteryCharging() > 0;
}

void sys_time(int *h, int *m)
{
	ScePspDateTime t;
	sceRtcGetCurrentClockLocalTime(&t);
	*h = t.hour;
	*m = t.minute;
}

int sys_wlan_switch(void)
{
	return sceWlanGetSwitchState() == 1;
}

static char self[192];

void sys_set_self(const char *path)
{
	snprintf(self, sizeof(self), "%s", path);
}

const char *sys_self(void)
{
	return self;
}

int sys_launch_eboot(const char *path)
{
	struct SceKernelLoadExecParam p;
	memset(&p, 0, sizeof(p));
	p.size = sizeof(p);
	p.args = strlen(path) + 1;
	p.argp = (void *)path;
	return sceKernelLoadExec(path, &p);
}

/* Reproductor MP3 con el decodificador por hardware (sceMp3) en un hilo
   propio; la música sigue sonando mientras se navega. */
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspaudio.h>
#include <pspmp3.h>
#include <psputility.h>
#include <string.h>
#include "player.h"
#include "music.h"
#include "radio.h"

enum { END, SWITCH };

static unsigned char mp3_buf[16 * 1024] __attribute__((aligned(64)));
static short pcm_buf[16 * (1152 / 2)] __attribute__((aligned(64)));
/* Varios búferes en rueda: el que suena se lee por DMA un rato después de
   entregarlo, y escribir encima de él sonaba como un zumbido */
#define OUT_SLOTS 4
static short out_buf[OUT_SLOTS][1152 * 2] __attribute__((aligned(64)));
static int out_slot;

static int queue[MAX_SONGS], queue_len, queue_pos;
static volatile int current = -1, paused, request = -1, stopping;
static volatile float elapsed;
static SceUID wake;
static int ready;

static int fill(SceUID fd, int h)
{
	SceUChar8 *dst;
	SceInt32 towrite, pos;
	if (sceMp3GetInfoToAddStreamData(h, &dst, &towrite, &pos) < 0) return -1;
	sceIoLseek32(fd, pos, PSP_SEEK_SET);
	int r = sceIoRead(fd, dst, towrite);
	if (r < 0) return -1;
	sceMp3NotifyAddStreamData(h, r);
	return r;
}

static void release_channel(void)
{
	while (sceAudioSRCChRelease() < 0) sceKernelDelayThread(1000);
}

static int play_file(const char *path)
{
	SceUID fd = sceIoOpen(path, PSP_O_RDONLY, 0);
	if (fd < 0) return END;
	SceMp3InitArg arg;
	memset(&arg, 0, sizeof(arg));
	arg.mp3StreamStart = 0;
	arg.mp3StreamEnd = sceIoLseek32(fd, 0, PSP_SEEK_END);
	arg.mp3Buf = mp3_buf;
	arg.mp3BufSize = sizeof(mp3_buf);
	arg.pcmBuf = (SceVoid *)pcm_buf;
	arg.pcmBufSize = sizeof(pcm_buf);

	int result = END, h = sceMp3ReserveMp3Handle(&arg);
	if (h < 0) goto done;
	fill(fd, h);
	if (sceMp3Init(h) < 0) goto release;
	sceMp3SetLoopNum(h, 0);
	int rate = sceMp3GetSamplingRate(h), chans = sceMp3GetMp3ChannelNum(h);
	int max = sceMp3GetMaxOutputSample(h);
	if (max <= 0 || max > 1152) max = 1152;
	if (sceAudioSRCChReserve(max, rate, 2) < 0) goto release;

	for (;;) {
		if (request >= 0 || stopping) {
			result = SWITCH;
			break;
		}
		if (paused) {
			sceKernelDelayThread(10000);
			continue;
		}
		if (sceMp3CheckStreamDataNeeded(h) > 0 && fill(fd, h) < 0) break;
		short *pcm, *out = out_buf[out_slot];
		out_slot = (out_slot + 1) % OUT_SLOTS;
		int bytes = sceMp3Decode(h, &pcm);
		if (bytes <= 0) break;
		int samples = bytes / (2 * chans);
		if (samples > max) samples = max;
		for (int i = 0; i < samples; i++) {
			out[i * 2] = pcm[i * chans];
			out[i * 2 + 1] = pcm[i * chans + chans - 1];
		}
		memset(out + samples * 2, 0, (max - samples) * 4);
		/* El audio se lee de la RAM, no de la caché del CPU */
		sceKernelDcacheWritebackRange(out, max * 4);
		sceAudioSRCOutputBlocking(PSP_AUDIO_VOLUME_MAX, out);
		elapsed = (float)sceMp3GetSumDecodedSample(h) / rate;
	}
	release_channel();
release:
	sceMp3ReleaseMp3Handle(h);
done:
	sceIoClose(fd);
	return result;
}

static int thread(SceSize args, void *argp)
{
	for (;;) {
		sceKernelWaitSema(wake, 1, NULL);
		while (request >= 0) {
			current = request;
			request = -1;
			elapsed = 0;
			if (play_file(songs[current].path) == SWITCH) continue;
			/* Terminó la canción: pasa a la siguiente de la lista */
			if (queue_pos + 1 < queue_len) request = queue[++queue_pos];
		}
		current = -1;
	}
	return 0;
}

static void start(void)
{
	if (ready) return;
	ready = 1;
	sceUtilityLoadModule(PSP_MODULE_AV_AVCODEC);
	sceUtilityLoadModule(PSP_MODULE_AV_MP3);
	sceMp3InitResource();
	wake = sceKernelCreateSema("player", 0, 0, 1, NULL);
	SceUID th = sceKernelCreateThread("player", thread, 0x12, 0x10000, PSP_THREAD_ATTR_USER, NULL);
	if (th >= 0) sceKernelStartThread(th, 0, NULL);
}

static void go(int pos)
{
	queue_pos = pos;
	paused = 0;
	request = queue[pos];
	/* Despertar de más es inofensivo: el hilo ve request < 0 y vuelve a esperar */
	sceKernelSignalSema(wake, 1);
}

void player_stop(void)
{
	if (!ready) return;
	queue_len = 0;
	request = -1;
	stopping = 1;
	for (int i = 0; i < 300 && current >= 0; i++) sceKernelDelayThread(10000);
	stopping = 0;
	paused = 0;
}

void player_play(const int *list, int n, int pos)
{
	if (n <= 0) return;
	radio_stop();
	start();
	memcpy(queue, list, n * sizeof(int));
	queue_len = n;
	go(pos);
}

void player_toggle(void)
{
	paused = !paused;
}

void player_next(void)
{
	if (queue_len && queue_pos + 1 < queue_len) go(queue_pos + 1);
}

void player_prev(void)
{
	if (!queue_len) return;
	/* Como en cualquier reproductor: si ya avanzó, reinicia la canción */
	go(elapsed > 3 || queue_pos == 0 ? queue_pos : queue_pos - 1);
}

int player_current(void)
{
	return current;
}

int player_paused(void)
{
	return paused;
}

float player_elapsed(void)
{
	return elapsed;
}

/* Reproductor MP4 con los decodificadores de la PSP: H.264 por sceMpeg
   (mpeg_vsh.prx, el que usa el XMB) y AAC por sceAudiocodec. Dos hilos:
   el de audio marca el reloj y el de video espera a su hora para mostrar
   cada cuadro. Basado en cómo lo hace PMPlayer (cooleyes). */
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspaudio.h>
#include <pspaudiocodec.h>
#include <pspmpeg.h>
#include <psputility.h>
#include <kubridge.h>
#include <malloc.h>
#include <stdio.h>
#include <string.h>
#include "video.h"
#include "mp4.h"
#include "player.h"
#include "radio.h"
#include "sys.h"

#define VBUF_MAX (512 * 1024)
#define FRAME_BYTES (512 * 288 * 4)
#define AAC_FRAME 1024
#define READ_WINDOW (256 * 1024)

typedef struct {
	void *sps;
	int sps_size;
	void *pps;
	int pps_size, nal_prefix_size;
	void *nal;
	int nal_size, mode;
} NalAu;

typedef struct {
	int unk0, unk1, width, height, unk[6];
} AvcInfo;

typedef struct {
	void *buffer[8];
	int unk[3];
} AvcYuv;

typedef struct {
	int unk0[4];
	AvcInfo *info;
	int unk1[6];
	AvcYuv *yuv;
	int unk2[12];
} AvcDetail;

typedef struct {
	int height, width, mode0, mode1;
	void *buffer[8];
} AvcCsc;

int sceMpegGetAvcNalAu(SceMpeg *mpeg, NalAu *nal, SceMpegAu *au);
int sceMpegAvcDecodeDetail2(SceMpeg *mpeg, AvcDetail **detail);
int sceMpegBaseCscAvc(void *dst, int unk, int width, AvcCsc *csc);

static Mp4 mp4;
static char path[256];
static Tex frames[2];
static void *ddrtop;
static SceUID vth = -1, ath = -1;
static volatile int state, error, stop_req, paused, shown = -1, seek_req = -1, audio_seek = -1, audio_done;
static volatile int frame_now;
static volatile unsigned long long played; /* muestras de audio que ya sonaron */
static unsigned long long t0, pause_at;
static VideoStats stats;
static int cpu_before;

int psposMeBoot(int type);

static const char *step = "";

static int start_prx(const char *file)
{
	SceUID m = kuKernelLoadModule(file, 0, NULL);
	if (m < 0) return m;
	int st, r = sceKernelStartModule(m, 0, NULL, &st, NULL);
	return r < 0 ? r : 0;
}

/* me.prx va junto al EBOOT del shell */
static int load_modules(void)
{
	static int loaded;
	if (loaded) return 0;
	char me[256];
	snprintf(me, sizeof(me), "%s", sys_self());
	char *slash = strrchr(me, '/');
	snprintf(slash ? slash + 1 : me, sizeof(me) - (slash ? slash + 1 - me : 0), "me.prx");
	int r;
	step = "me.prx";
	if ((r = start_prx(me)) < 0) return r;
	sceUtilityLoadModule(PSP_MODULE_AV_AVCODEC);
	step = "mpeg_vsh.prx";
	if ((r = start_prx("flash0:/kd/mpeg_vsh.prx")) < 0) return r;
	loaded = 1;
	return 0;
}

/* El Media Engine arranca en el modo del decodificador: Baseline usa el 4.
   Tiene que ir antes de abrir el AAC y el H.264. */
static int boot_me(void)
{
	static int booted = -1;
	int type = mp4.width > 480 ? 1 : mp4.profile == 0x42 ? 4 : 3;
	if (type == booted) return 0;
	step = "Media Engine";
	int r = psposMeBoot(type);
	if (r >= 0) booted = type;
	return r;
}

float video_clock(void)
{
	if (mp4.rate) return (float)played / mp4.rate;
	unsigned long long now = paused ? pause_at : sceKernelGetSystemTimeWide();
	return (now - t0) / 1000000.0f;
}

/* ---- audio ---- */

static int audio_thread(SceSize args, void *argp)
{
	static unsigned long codec[65] __attribute__((aligned(64)));
	/* Rueda de búferes: el que suena se sigue leyendo después de entregarlo */
	static short pcm[4][AAC_FRAME * 2] __attribute__((aligned(64)));
	int slot = 0;
	static unsigned char abuf[8192] __attribute__((aligned(64)));
	memset(codec, 0, sizeof(codec));
	void *work = NULL;
	Mp4Reader rd;
	memset(&rd, 0, sizeof(rd));
	if (mp4_reader_open(&rd, path, READ_WINDOW) < 0 || sceAudiocodecCheckNeedMem(codec, PSP_CODEC_AAC) < 0) goto out;
	work = memalign(64, codec[4]);
	if (!work) goto out;
	codec[3] = (unsigned long)work;
	codec[10] = mp4.rate;
	if (sceAudiocodecInit(codec, PSP_CODEC_AAC) < 0) goto out;
	if (sceAudioSRCChReserve(AAC_FRAME, mp4.rate, 2) < 0) goto out;

	/* Arranca junto con el video: si suena antes, el video nace atrasado */
	while (!stop_req && state == VIDEO_LOADING) sceKernelDelayThread(5000);
	for (int i = 0; !stop_req;) {
		if (audio_seek >= 0) {
			i = audio_seek;
			played = (unsigned long long)i * AAC_FRAME;
			audio_seek = -1;
		}
		if (paused || i >= mp4.a.count) {
			audio_done = i >= mp4.a.count;
			sceKernelDelayThread(10000);
			continue;
		}
		int n = mp4.a.size[i];
		if (n > (int)sizeof(abuf) || mp4_read(&rd, mp4.a.off[i], n, abuf) < 0) {
			i++;
			continue;
		}
		codec[6] = (unsigned long)abuf;
		codec[7] = n;
		short *out = pcm[slot];
		slot = (slot + 1) % 4;
		/* El decodificador escribe directo en la RAM: sin líneas viejas en la caché */
		sceKernelDcacheWritebackInvalidateRange(out, sizeof(pcm[0]));
		codec[8] = (unsigned long)out;
		codec[9] = sizeof(pcm[0]);
		if (sceAudiocodecDecode(codec, PSP_CODEC_AAC) < 0) {
			memset(out, 0, sizeof(pcm[0]));
			sceKernelDcacheWritebackRange(out, sizeof(pcm[0]));
		}
		sceAudioSRCOutputBlocking(PSP_AUDIO_VOLUME_MAX, out);
		played += AAC_FRAME;
		i++;
	}
	while (sceAudioSRCChRelease() < 0) sceKernelDelayThread(1000);
out:
	free(work);
	mp4_reader_close(&rd);
	sceKernelExitDeleteThread(0);
	return 0;
}

/* ---- video ---- */

static int seek_to(int frame)
{
	int k = mp4_key_before(&mp4, frame);
	if (mp4.rate) audio_seek = (int)(k / mp4.fps * mp4.rate / AAC_FRAME);
	else t0 = sceKernelGetSystemTimeWide() - (unsigned long long)(k / mp4.fps * 1000000.0f);
	return k;
}

static int video_thread(SceSize args, void *argp)
{
	SceMpeg mpeg;
	SceMpegRingbuffer ring;
	SceMpegAu *au = NULL;
	void *mbuf = NULL, *vbuf = NULL;
	int created = 0, r;
	Mp4Reader rd;
	memset(&rd, 0, sizeof(rd));

	step = "sceMpegInit";
	if ((r = sceMpegInit()) < 0) goto fail;
	int mode = mp4.width > 480 ? 5 : 4, size = sceMpegQueryMemSize(mode);
	if (!ddrtop) ddrtop = memalign(0x400000, 0x200000);
	mbuf = memalign(64, size);
	au = memalign(64, 64);
	vbuf = memalign(64, VBUF_MAX);
	int opened = mp4_reader_open(&rd, path, READ_WINDOW) >= 0;
	step = "memory";
	if (!ddrtop || !mbuf || !au || !vbuf || !opened) {
		r = -1;
		goto fini;
	}
	memset(&ring, 0, sizeof(ring));
	step = "sceMpegCreate";
	if ((r = sceMpegCreate(&mpeg, mbuf, size, &ring, 512, mode, (int)ddrtop)) < 0) goto fini;
	created = 1;
	memset(au, 0xFF, 64);
	step = "sceMpegInitAu";
	if ((r = sceMpegInitAu(&mpeg, (char *)ddrtop + 0x10000, au)) < 0) goto fini;

	NalAu nal = { mp4.sps, mp4.sps_len, mp4.pps, mp4.pps_len, mp4.nal_len, vbuf, 0, 3 };
	t0 = sceKernelGetSystemTimeWide();
	state = VIDEO_PLAYING;
	for (int f = 0, back = 0; !stop_req;) {
		if (seek_req >= 0) {
			f = seek_to(seek_req);
			seek_req = -1;
			nal.mode = 3;
		}
		if (f >= mp4.v.count) {
			if (!mp4.rate || audio_done) state = VIDEO_ENDED;
			sceKernelDelayThread(20000);
			continue;
		}
		int n = mp4.v.size[f];
		unsigned long long t = sceKernelGetSystemTimeWide();
		if (n > VBUF_MAX || mp4_read(&rd, mp4.v.off[f], n, vbuf) < 0) {
			f++;
			continue;
		}
		sceKernelDcacheWritebackRange(vbuf, n);
		nal.nal_size = n;
		SceInt32 pics = 0;
		AvcDetail *d = NULL;
		int e;
		if ((e = sceMpegGetAvcNalAu(&mpeg, &nal, au)) < 0 || (e = sceMpegAvcDecode(&mpeg, au, 512, 0, &pics)) < 0 ||
		    (e = sceMpegAvcDecodeDetail2(&mpeg, &d)) < 0) {
			stats.failed++;
			stats.last_err = e;
			f++;
			continue;
		}
		nal.mode = 0;
		float due = f / mp4.fps;
		frame_now = f++;
		/* Medidor de △: promedio de lectura + decodificación por cuadro */
		stats.decode_ms += ((sceKernelGetSystemTimeWide() - t) / 1000.0f - stats.decode_ms) * 0.1f;
		/* Si va atrasado más de dos cuadros no se convierte a RGB: se alcanza */
		if (pics <= 0 || !d || !d->info || !d->yuv) {
			stats.no_picture++;
			continue;
		}
		if (video_clock() > due + 2 / mp4.fps) {
			stats.skipped++;
			continue;
		}
		if (back == shown) back ^= 1;
		AvcCsc csc = { (d->info->height + 15) >> 4, (d->info->width + 15) >> 4, 0, 0 };
		memcpy(csc.buffer, d->yuv->buffer, sizeof(csc.buffer));
		sceKernelDcacheWritebackInvalidateRange(frames[back].data, FRAME_BYTES);
		if ((e = sceMpegBaseCscAvc(frames[back].data, 0, 512, &csc)) < 0) {
			stats.csc_failed++;
			stats.last_err = e;
			continue;
		}
		while (!stop_req && seek_req < 0 && (paused || video_clock() < due)) sceKernelDelayThread(2000);
		shown = back;
		stats.shown++;
	}
	r = 0;
fini:
	if (created) sceMpegDelete(&mpeg);
	sceMpegFinish();
fail:
	if (r < 0) {
		error = r;
		state = VIDEO_ERROR;
	}
	mp4_reader_close(&rd);
	free(vbuf);
	free(au);
	free(mbuf);
	sceKernelExitDeleteThread(0);
	return 0;
}

int video_open(const char *file)
{
	video_close();
	strncpy(path, file, sizeof(path) - 1);
	step = "MP4";
	int r = mp4_open(path, &mp4);
	if (r >= 0 && (r = load_modules()) >= 0) r = boot_me();
	if (r < 0) {
		state = VIDEO_ERROR;
		error = r;
		return r;
	}
	for (int i = 0; i < 2; i++)
		if (!frames[i].data) frames[i] = (Tex){ memalign(64, FRAME_BYTES), 512, 512, 0, 0 };
	frames[0].w = frames[1].w = mp4.width;
	frames[0].h = frames[1].h = mp4.height;
	/* El canal de audio es el mismo de la música y la radio */
	player_stop();
	radio_stop();
	stop_req = paused = audio_done = error = 0;
	seek_req = audio_seek = shown = -1;
	played = 0;
	frame_now = 0;
	state = VIDEO_LOADING;
	memset(&stats, 0, sizeof(stats));
	/* A 333 MHz alcanza para leer, convertir y dibujar 30 cuadros por segundo */
	cpu_before = sys_cpu();
	sys_set_cpu(333);
	vth = sceKernelCreateThread("video", video_thread, 0x14, 0x10000, PSP_THREAD_ATTR_USER, NULL);
	if (vth >= 0) sceKernelStartThread(vth, 0, NULL);
	if (mp4.rate) {
		ath = sceKernelCreateThread("video_audio", audio_thread, 0x12, 0x8000, PSP_THREAD_ATTR_USER, NULL);
		if (ath >= 0) sceKernelStartThread(ath, 0, NULL);
	}
	return 0;
}

void video_close(void)
{
	stop_req = 1;
	if (vth >= 0) sceKernelWaitThreadEnd(vth, NULL);
	if (ath >= 0) sceKernelWaitThreadEnd(ath, NULL);
	vth = ath = -1;
	if (state != VIDEO_ERROR) state = VIDEO_OFF;
	if (cpu_before) sys_set_cpu(cpu_before);
	cpu_before = 0;
	mp4_free(&mp4);
}

void video_toggle(void)
{
	if (!paused) pause_at = sceKernelGetSystemTimeWide();
	else if (!mp4.rate) t0 += sceKernelGetSystemTimeWide() - pause_at;
	paused = !paused;
}

void video_seek(float seconds)
{
	int f = (int)((video_clock() + seconds) * mp4.fps);
	if (f < 0) f = 0;
	if (f >= mp4.v.count) f = mp4.v.count - 1;
	/* Hacia adelante hay que caer en el siguiente cuadro clave, no en el anterior */
	if (seconds > 0)
		for (int i = 0; i < mp4.key_count; i++)
			if (mp4.keys[i] > frame_now) {
				if (mp4.keys[i] >= f) {
					f = mp4.keys[i];
					break;
				}
			}
	seek_req = f;
	audio_done = 0;
	if (state == VIDEO_ENDED) state = VIDEO_PLAYING;
}

int video_state(void) { return state; }
int video_error(void) { return error; }
const VideoStats *video_stats(void) { return &stats; }
const char *video_error_step(void) { return step; }
int video_paused(void) { return paused; }
float video_duration(void) { return mp4.duration; }
const Tex *video_frame(void) { return shown >= 0 ? &frames[shown] : NULL; }
void video_size(int *w, int *h) { *w = mp4.width, *h = mp4.height; }

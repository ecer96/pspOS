/* Radio por internet: streams MP3 por HTTP (SHOUTcast / Icecast). Un hilo
   recibe del socket a un búfer circular quitando los metadatos ICY y otro
   decodifica con sceMp3. La PSP no sabe HTTPS: solo sirven URLs http://. */
#include <pspkernel.h>
#include <pspiofilemgr.h>
#include <pspaudio.h>
#include <pspmp3.h>
#include <psputility.h>
#include <pspnet_apctl.h>
#include <pspnet_resolver.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "radio.h"
#include "player.h"
#include "net.h"

#define RING (128 * 1024)
#define PREBUFFER (24 * 1024)

Station stations[MAX_STATIONS];
int station_count;

static const char *defaults[][2] = {
	{ "Groove Salad", "http://ice1.somafm.com/groovesalad-128-mp3" },
	{ "Secret Agent", "http://ice1.somafm.com/secretagent-128-mp3" },
	{ "Drone Zone", "http://ice1.somafm.com/dronezone-128-mp3" },
	{ "Radio Paradise", "http://stream.radioparadise.com/mp3-128" },
	{ "Ambient Sleeping Pill", "http://radio.stereoscenic.com/asp-h" },
	{ "BBC World Service", "http://stream.live.vc.bbcmedia.co.uk/bbc_world_service" },
	{ "NPO Radio 2", "http://icecast.omroep.nl/radio2-bb-mp3" },
};

static uint8_t ring[RING];
static volatile unsigned head, tail; /* escribe el receptor, lee el decodificador */
static unsigned char mp3_buf[16 * 1024] __attribute__((aligned(64)));
static short pcm_buf[16 * (1152 / 2)] __attribute__((aligned(64)));
/* Varios búferes en rueda: el que suena se lee por DMA un rato después de
   entregarlo, y escribir encima de él sonaba como un zumbido */
#define OUT_SLOTS 4
static short out_buf[OUT_SLOTS][1152 * 2] __attribute__((aligned(64)));
static int out_slot;

static volatile int state, playing = -1, request = -1, busy, stop_req, sock = -1;
static char text[96];
static SceUID wake;

void radio_load(void)
{
	station_count = 0;
	for (unsigned i = 0; i < sizeof(defaults) / sizeof(defaults[0]); i++) {
		snprintf(stations[station_count].name, 48, "%s", defaults[i][0]);
		snprintf(stations[station_count++].url, 160, "%s", defaults[i][1]);
	}
	SceUID fd = sceIoOpen("ms0:/PSP/PSPOS/radio.txt", PSP_O_RDONLY, 0);
	if (fd < 0) return;
	static char buf[4096];
	int n = sceIoRead(fd, buf, sizeof(buf) - 1);
	sceIoClose(fd);
	buf[n > 0 ? n : 0] = 0;
	for (char *line = strtok(buf, "\r\n"); line && station_count < MAX_STATIONS; line = strtok(NULL, "\r\n")) {
		char *eq = strchr(line, '='), *url;
		if (line[0] == '#' || !eq) continue;
		*eq = 0;
		for (url = eq + 1; *url == ' '; url++) {}
		for (char *e = eq; e > line && e[-1] == ' '; e--) e[-1] = 0;
		snprintf(stations[station_count].name, 48, "%s", line);
		snprintf(stations[station_count++].url, 160, "%s", url);
	}
}

/* Abre http://host[:puerto]/ruta y deja el socket después de las cabeceras;
   sigue redirecciones a otras URL http */
static int http_open(const char *start, int *metaint)
{
	char url[256], host[96], path[200], req[400], hdr[2048];
	snprintf(url, sizeof(url), "%s", start);
	for (int hop = 0; hop < 4; hop++) {
		if (strncasecmp(url, "http://", 7)) return -1;
		const char *h = url + 7, *slash = strchr(h, '/');
		int hl = slash ? slash - h : (int)strlen(h), port = 80;
		snprintf(host, sizeof(host), "%.*s", hl, h);
		snprintf(path, sizeof(path), "%s", slash ? slash : "/");
		char *colon = strchr(host, ':');
		if (colon) *colon = 0, port = atoi(colon + 1);

		int rid;
		char rbuf[1024];
		struct in_addr addr;
		if (sceNetResolverCreate(&rid, rbuf, sizeof(rbuf)) < 0) return -1;
		int ok = sceNetResolverStartNtoA(rid, host, &addr, 3, 3) >= 0;
		sceNetResolverDelete(rid);
		if (!ok) return -2;

		int s = socket(AF_INET, SOCK_STREAM, 0);
		if (s < 0) return -1;
		struct sockaddr_in sa = { 0 };
		sa.sin_family = AF_INET;
		sa.sin_port = htons(port);
		sa.sin_addr = addr;
		struct timeval tv = { 8, 0 };
		setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
		if (connect(s, (struct sockaddr *)&sa, sizeof(sa)) < 0) {
			close(s);
			return -3;
		}
		int n = snprintf(req, sizeof(req),
		                 "GET %s HTTP/1.0\r\nHost: %s\r\nUser-Agent: PSPOS/1.0\r\nIcy-MetaData: 1\r\nAccept: */*\r\n\r\n",
		                 path, host);
		send(s, req, n, 0);
		/* Cabeceras byte a byte hasta la línea vacía */
		int len = 0;
		while (len < (int)sizeof(hdr) - 1 && recv(s, hdr + len, 1, 0) == 1) {
			len++;
			if (len >= 4 && !memcmp(hdr + len - 4, "\r\n\r\n", 4)) break;
		}
		hdr[len] = 0;
		int code = 0;
		char *sp = strchr(hdr, ' ');
		if (sp) code = atoi(sp + 1);
		*metaint = 0;
		for (char *l = strtok(hdr, "\r\n"); l; l = strtok(NULL, "\r\n")) {
			if (!strncasecmp(l, "icy-metaint:", 12)) *metaint = atoi(l + 12);
			if (!strncasecmp(l, "location:", 9) && (code == 301 || code == 302 || code == 307)) {
				char *v = l + 9;
				while (*v == ' ') v++;
				snprintf(url, sizeof(url), "%s", v);
			}
		}
		if (code == 200) return s;
		close(s);
		if (code != 301 && code != 302 && code != 307) return -4;
	}
	return -4;
}

static void meta_title(const char *m)
{
	const char *t = strstr(m, "StreamTitle='");
	if (!t) return;
	t += 13;
	const char *e = strstr(t, "';");
	int n = e ? e - t : (int)strlen(t);
	if (n > 0) snprintf(text, sizeof(text), "%.*s", n, t);
}

static int receiver(SceSize args, void *argp)
{
	int metaint = *(int *)argp, left = metaint;
	static uint8_t buf[4096], meta[4096 + 1];
	while (!stop_req) {
		int n = recv(sock, buf, sizeof(buf), 0);
		if (n <= 0) break;
		for (int i = 0; i < n;) {
			if (metaint && left == 0) {
				/* Bloque de metadatos: un byte con su tamaño / 16 y el texto */
				int mlen = buf[i++] * 16, got = 0;
				while (got < mlen) {
					int take = n - i < mlen - got ? n - i : mlen - got;
					memcpy(meta + got, buf + i, take);
					got += take;
					i += take;
					if (got < mlen) {
						n = recv(sock, buf, sizeof(buf), 0);
						if (n <= 0) goto out;
						i = 0;
					}
				}
				meta[mlen] = 0;
				meta_title((char *)meta);
				left = metaint;
				continue;
			}
			int take = n - i;
			if (metaint && take > left) take = left;
			while (RING - (head - tail) < (unsigned)take && !stop_req) sceKernelDelayThread(5000);
			for (int k = 0; k < take; k++) ring[(head + k) % RING] = buf[i + k];
			head += take;
			i += take;
			if (metaint) left -= take;
		}
	}
out:
	sceKernelExitDeleteThread(0);
	return 0;
}

static int ring_wait(unsigned want, int ms)
{
	for (; head - tail < want && ms > 0 && !stop_req; ms -= 10) sceKernelDelayThread(10000);
	return head - tail >= want;
}

/* Lleva la lectura al primer encabezado MP3 seguido de otro válido */
static int frame_len(const uint8_t *h)
{
	static const short br1[] = { 0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320 };
	static const short br2[] = { 0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160 };
	static const int sr[4][3] = { { 11025, 12000, 8000 }, { 0 }, { 22050, 24000, 16000 }, { 44100, 48000, 32000 } };
	if (h[0] != 0xFF || (h[1] & 0xE0) != 0xE0) return 0;
	int ver = h[1] >> 3 & 3, layer = h[1] >> 1 & 3, b = h[2] >> 4, s = h[2] >> 2 & 3;
	if (ver == 1 || layer != 1 || b == 0 || b == 15 || s == 3) return 0;
	return ver == 3 ? 144000 * br1[b] / sr[ver][s] + (h[2] >> 1 & 1) : 72000 * br2[b] / sr[ver][s] + (h[2] >> 1 & 1);
}

static int sync_stream(void)
{
	uint8_t h[4], h2[4];
	while (ring_wait(2048, 4000)) {
		for (int k = 0; k < 4; k++) h[k] = ring[(tail + k) % RING];
		int len = frame_len(h);
		if (len) {
			for (int k = 0; k < 4; k++) h2[k] = ring[(tail + len + k) % RING];
			if (frame_len(h2)) return 1;
		}
		tail++;
	}
	return 0;
}

static int fill(int h)
{
	SceUChar8 *dst;
	SceInt32 towrite, pos;
	if (sceMp3GetInfoToAddStreamData(h, &dst, &towrite, &pos) < 0) return -1;
	if (!ring_wait(1, 4000)) return -1;
	int n = head - tail;
	if (n > towrite) n = towrite;
	for (int k = 0; k < n; k++) dst[k] = ring[(tail + k) % RING];
	tail += n;
	sceMp3NotifyAddStreamData(h, n);
	return n;
}

static int fail(const char *msg)
{
	snprintf(text, sizeof(text), "%s", msg);
	state = RADIO_ERROR;
	return 0;
}

static int play_stream(const char *url)
{
	state = RADIO_WIFI;
	int st = 0;
	for (int ms = 0; ms < 25000 && !stop_req; ms += 100) {
		if (sceNetApctlGetState(&st) >= 0 && st == PSP_NET_APCTL_STATE_GOT_IP) break;
		sceKernelDelayThread(100000);
	}
	if (stop_req) return 0;
	if (st != PSP_NET_APCTL_STATE_GOT_IP) return fail("No Wi-Fi connection");
	sceNetResolverInit();

	state = RADIO_CONNECTING;
	static int metaint;
	head = tail = 0;
	sock = http_open(url, &metaint);
	if (sock < 0) return fail(sock == -2 ? "Couldn't find the server" : "The station didn't answer");
	SceUID th = sceKernelCreateThread("radio_rx", receiver, 0x14, 0x8000, PSP_THREAD_ATTR_USER, NULL);
	if (th < 0 || sceKernelStartThread(th, sizeof(int), &metaint) < 0) return fail("Couldn't start");

	state = RADIO_BUFFERING;
	if (!ring_wait(PREBUFFER, 15000) || !sync_stream()) return fail(stop_req ? "" : "No audio from the station");

	SceMp3InitArg arg = { 0 };
	arg.mp3StreamEnd = 0x7FFFFFFF;
	arg.mp3Buf = mp3_buf;
	arg.mp3BufSize = sizeof(mp3_buf);
	arg.pcmBuf = (SceVoid *)pcm_buf;
	arg.pcmBufSize = sizeof(pcm_buf);
	int h = sceMp3ReserveMp3Handle(&arg);
	if (h < 0) return fail("Audio decoder busy");
	fill(h);
	if (sceMp3Init(h) < 0) {
		sceMp3ReleaseMp3Handle(h);
		return fail("Unsupported stream");
	}
	int rate = sceMp3GetSamplingRate(h), chans = sceMp3GetMp3ChannelNum(h);
	int max = sceMp3GetMaxOutputSample(h);
	if (max <= 0 || max > 1152) max = 1152;
	if (sceAudioSRCChReserve(max, rate, 2) < 0) {
		sceMp3ReleaseMp3Handle(h);
		return fail("Audio is busy");
	}
	state = RADIO_PLAYING;
	while (!stop_req) {
		if (sceMp3CheckStreamDataNeeded(h) > 0 && fill(h) < 0) {
			fail("Connection lost");
			break;
		}
		short *pcm, *out = out_buf[out_slot];
		out_slot = (out_slot + 1) % OUT_SLOTS;
		int bytes = sceMp3Decode(h, &pcm);
		if (bytes <= 0) {
			fail("Connection lost");
			break;
		}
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
	}
	while (sceAudioSRCChRelease() < 0) sceKernelDelayThread(1000);
	sceMp3ReleaseMp3Handle(h);
	return 1;
}

static int thread(SceSize args, void *argp)
{
	for (;;) {
		sceKernelWaitSema(wake, 1, NULL);
		while (request >= 0) {
			busy = 1;
			playing = request;
			request = -1;
			stop_req = 0;
			text[0] = 0;
			play_stream(stations[playing].url);
			stop_req = 1;
			if (sock >= 0) close(sock);
			sock = -1;
			sceKernelDelayThread(50000); /* que el receptor vea stop_req y salga */
			/* Si falló se queda el error a la vista */
			if (request < 0 && state != RADIO_ERROR) state = RADIO_OFF, playing = -1;
		}
		busy = 0;
	}
	return 0;
}

void radio_play(int st)
{
	static int ready;
	if (st < 0 || st >= station_count) return;
	if (!ready) {
		ready = 1;
		sceUtilityLoadModule(PSP_MODULE_AV_AVCODEC);
		sceUtilityLoadModule(PSP_MODULE_AV_MP3);
		sceMp3InitResource();
		wake = sceKernelCreateSema("radio", 0, 0, 1, NULL);
		SceUID th = sceKernelCreateThread("radio", thread, 0x12, 0x10000, PSP_THREAD_ATTR_USER, NULL);
		if (th >= 0) sceKernelStartThread(th, 0, NULL);
	}
	player_stop();
	/* Sin red: conecta con la primera conexión guardada */
	if (net_state() != NET_CONNECTED && !(net_active() >= 0 && net_state() != NET_FAILED)) {
		net_load_profiles();
		if (net_profile_count) net_connect(0);
	}
	/* Corta la emisora anterior; el hilo toma la nueva al terminar */
	request = st;
	playing = st;
	state = RADIO_WIFI;
	stop_req = 1;
	if (sock >= 0) shutdown(sock, SHUT_RDWR);
	sceKernelSignalSema(wake, 1);
}

void radio_stop(void)
{
	request = -1;
	stop_req = 1;
	if (sock >= 0) shutdown(sock, SHUT_RDWR);
	/* Espera a que el hilo suelte el canal de audio */
	for (int i = 0; i < 300 && busy; i++) sceKernelDelayThread(10000);
	playing = -1;
	state = RADIO_OFF;
}

int radio_station(void)
{
	return playing;
}

int radio_state(void)
{
	return state;
}

const char *radio_text(void)
{
	return text;
}

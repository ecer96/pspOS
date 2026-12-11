/* Red: conexiones guardadas del sistema y conexión por punto de acceso.
   Los módulos de red se cargan la primera vez que hacen falta. */
#include <pspkernel.h>
#include <pspnet.h>
#include <pspnet_inet.h>
#include <pspnet_apctl.h>
#include <psputility.h>
#include <psputility_netmodules.h>
#include <psputility_netparam.h>
#include <pspwlan.h>
#include <stdio.h>
#include <string.h>
#include "net.h"
#include "lang.h"

NetAP net_nearby[MAX_NEARBY];
int net_nearby_count;
NetProfile net_profiles[MAX_PROFILES];
int net_profile_count;

static int ready, active = -1, failed, reached;
static int scan_pending, scan_seen;
static unsigned scan_start;

/* No vienen en el SDK; los stubs están en apctl_scan.S */
int sceNetApctlScanUser(void);
int sceNetApctlGetBSSDescIDListUser(unsigned *size, void *buf);
int sceNetApctlGetBSSDescEntryUser(int id, int info, void *out);
#define DESC_SSID 1
#define DESC_CHANNEL 3
#define DESC_STRENGTH 4

void net_load_profiles(void)
{
	net_profile_count = 0;
	netData d;
	/* Las conexiones van numeradas desde 1 y sin huecos */
	for (int i = 1; net_profile_count < MAX_PROFILES; i++) {
		if (sceUtilityCheckNetParam(i)) break;
		NetProfile *p = &net_profiles[net_profile_count++];
		memset(p, 0, sizeof(*p));
		if (!sceUtilityGetNetParam(i, PSP_NETPARAM_NAME, &d))
			snprintf(p->name, sizeof(p->name), "%s", d.asString);
		if (!sceUtilityGetNetParam(i, PSP_NETPARAM_SSID, &d))
			snprintf(p->ssid, sizeof(p->ssid), "%s", d.asString);
		if (!sceUtilityGetNetParam(i, PSP_NETPARAM_SECURE, &d)) p->secure = d.asUint;
		if (!sceUtilityGetNetParam(i, PSP_NETPARAM_IS_STATIC_IP, &d)) p->static_ip = d.asUint;
		if (!p->name[0]) snprintf(p->name, sizeof(p->name), tr("Connection %d"), i);
	}
}

static int net_up(void)
{
	if (ready) return 0;
	sceUtilityLoadNetModule(PSP_NET_MODULE_COMMON);
	sceUtilityLoadNetModule(PSP_NET_MODULE_INET);
	int r = sceNetInit(128 * 1024, 42, 4 * 1024, 42, 4 * 1024);
	if (r < 0) return r;
	if ((r = sceNetInetInit()) < 0 || (r = sceNetApctlInit(0x8000, 48)) < 0) {
		sceNetInetTerm();
		sceNetTerm();
		return r;
	}
	ready = 1;
	return 0;
}

int net_connect(int profile)
{
	if (profile < 0 || profile >= net_profile_count) return -1;
	int r = net_up();
	if (r < 0) return r;
	int state;
	if (!sceNetApctlGetState(&state) && state != PSP_NET_APCTL_STATE_DISCONNECTED) {
		sceNetApctlDisconnect();
		sceKernelDelayThread(200 * 1000);
	}
	if ((r = sceNetApctlConnect(profile + 1)) < 0) return r;
	active = profile;
	failed = reached = 0;
	return 0;
}

void net_disconnect(void)
{
	if (ready) sceNetApctlDisconnect();
	active = -1;
	failed = 0;
}

int net_active(void)
{
	return active;
}

int net_state(void)
{
	if (failed) return NET_FAILED;
	if (!ready || active < 0) return NET_OFF;
	int s;
	if (sceNetApctlGetState(&s) < 0) return NET_OFF;
	switch (s) {
	case PSP_NET_APCTL_STATE_SCANNING: reached = 1; return NET_SCANNING;
	case PSP_NET_APCTL_STATE_JOINING:
	case PSP_NET_APCTL_STATE_EAP_AUTH:
	case PSP_NET_APCTL_STATE_KEY_EXCHANGE: reached = 1; return NET_JOINING;
	case PSP_NET_APCTL_STATE_GETTING_IP: reached = 1; return NET_GETTING_IP;
	case PSP_NET_APCTL_STATE_GOT_IP: reached = 1; return NET_CONNECTED;
	}
	/* Volvió a desconectado después de intentarlo: falló o se cayó */
	if (reached) {
		failed = 1;
		return NET_FAILED;
	}
	return NET_SCANNING;
}

void net_info(NetInfo *out)
{
	memset(out, 0, sizeof(*out));
	SceNetApctlInfo i;
	if (!sceNetApctlGetInfo(PSP_NET_APCTL_INFO_SSID, &i))
		snprintf(out->ssid, sizeof(out->ssid), "%.32s", (char *)i.ssid);
	if (!sceNetApctlGetInfo(PSP_NET_APCTL_INFO_IP, &i)) snprintf(out->ip, sizeof(out->ip), "%s", i.ip);
	if (!sceNetApctlGetInfo(PSP_NET_APCTL_INFO_GATEWAY, &i))
		snprintf(out->gateway, sizeof(out->gateway), "%s", i.gateway);
	if (!sceNetApctlGetInfo(PSP_NET_APCTL_INFO_PRIMDNS, &i))
		snprintf(out->dns, sizeof(out->dns), "%s", i.primaryDns);
	if (!sceNetApctlGetInfo(PSP_NET_APCTL_INFO_STRENGTH, &i)) out->strength = i.strength;
	if (!sceNetApctlGetInfo(PSP_NET_APCTL_INFO_CHANNEL, &i)) out->channel = i.channel;
}

void net_mac(char *out, int n)
{
	uint8_t m[8];
	if (sceWlanGetEtherAddr(m) < 0) {
		snprintf(out, n, "-");
		return;
	}
	snprintf(out, n, "%02X:%02X:%02X:%02X:%02X:%02X", m[0], m[1], m[2], m[3], m[4], m[5]);
}

int net_scan(void)
{
	if (scan_pending) return 0;
	int r = net_up(), s;
	if (r < 0) return r;
	if (!sceNetApctlGetState(&s) && s != PSP_NET_APCTL_STATE_DISCONNECTED) return -1;
	if ((r = sceNetApctlScanUser()) < 0) return r;
	scan_pending = 1;
	scan_seen = 0;
	scan_start = sceKernelGetSystemTimeLow();
	return 0;
}

static void add_ap(int id)
{
	NetAP ap;
	char ssid[40] = "";
	unsigned char strength = 0, channel = 0;
	if (sceNetApctlGetBSSDescEntryUser(id, DESC_SSID, ssid) < 0 || !ssid[0]) return;
	sceNetApctlGetBSSDescEntryUser(id, DESC_STRENGTH, &strength);
	sceNetApctlGetBSSDescEntryUser(id, DESC_CHANNEL, &channel);
	snprintf(ap.ssid, sizeof(ap.ssid), "%.32s", ssid);
	ap.strength = strength;
	ap.channel = channel;
	ap.profile = -1;
	for (int i = 0; i < net_profile_count; i++)
		if (!strcmp(net_profiles[i].ssid, ap.ssid)) ap.profile = i;
	/* Varios puntos de acceso con el mismo nombre: queda el más fuerte */
	for (int i = 0; i < net_nearby_count; i++)
		if (!strcmp(net_nearby[i].ssid, ap.ssid)) {
			if (ap.strength > net_nearby[i].strength) net_nearby[i] = ap;
			return;
		}
	if (net_nearby_count < MAX_NEARBY) net_nearby[net_nearby_count++] = ap;
}

static void collect(void)
{
	static unsigned list[MAX_NEARBY * 4 * 2];
	unsigned size = sizeof(list);
	net_nearby_count = 0;
	if (sceNetApctlGetBSSDescIDListUser(&size, list) < 0) return;
	if (size > sizeof(list)) size = sizeof(list);
	/* Cada entrada: puntero a la siguiente y su id */
	for (unsigned i = 0; i + 1 < size / 4; i += 2) add_ap(list[i + 1]);
	for (int i = 1; i < net_nearby_count; i++)
		for (int j = i; j > 0 && net_nearby[j].strength > net_nearby[j - 1].strength; j--) {
			NetAP t = net_nearby[j];
			net_nearby[j] = net_nearby[j - 1];
			net_nearby[j - 1] = t;
		}
}

int net_scanning(void)
{
	if (!scan_pending) return 0;
	int s;
	if (sceNetApctlGetState(&s) < 0) s = PSP_NET_APCTL_STATE_DISCONNECTED;
	unsigned ms = (sceKernelGetSystemTimeLow() - scan_start) / 1000;
	if (s == PSP_NET_APCTL_STATE_SCANNING) scan_seen = 1;
	if (s == PSP_NET_APCTL_STATE_DISCONNECTED && (scan_seen || ms > 1500)) {
		collect();
		scan_pending = 0;
	} else if (ms > 15000) {
		scan_pending = 0;
	}
	return scan_pending;
}

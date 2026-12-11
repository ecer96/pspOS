#ifndef NET_H
#define NET_H

#define MAX_PROFILES 24

typedef struct {
	char name[48], ssid[36];
	int secure; /* 0 abierta, 1 WEP, 2 WPA */
	int static_ip;
} NetProfile;

enum { NET_OFF, NET_SCANNING, NET_JOINING, NET_GETTING_IP, NET_CONNECTED, NET_FAILED };

typedef struct {
	char ssid[36], ip[16], gateway[16], dns[16];
	int strength, channel;
} NetInfo;

#define MAX_NEARBY 32

typedef struct {
	char ssid[36];
	int strength, channel;
	int profile; /* conexión guardada con ese SSID, o -1 */
} NetAP;

extern NetAP net_nearby[MAX_NEARBY];
extern int net_nearby_count;
extern NetProfile net_profiles[MAX_PROFILES];
extern int net_profile_count;

/* Lee las conexiones guardadas en la PSP */
void net_load_profiles(void);
/* Conecta con el perfil (índice en net_profiles); < 0 si no se pudo empezar */
int net_connect(int profile);
void net_disconnect(void);
/* Estado NET_*; llamar cada cuadro para seguir la conexión */
int net_state(void);
/* Perfil conectado o conectándose; -1 si ninguno */
int net_active(void);
/* Datos de la conexión (solo con NET_CONNECTED) */
void net_info(NetInfo *out);
void net_mac(char *out, int n);
/* Busca redes cercanas (tarda unos segundos; solo sin conexión activa) */
int net_scan(void);
/* 1 mientras busca; al terminar llena net_nearby */
int net_scanning(void);

#endif

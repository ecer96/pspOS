#ifndef SYS_H
#define SYS_H

typedef struct {
	unsigned held, pressed;
} Input;

extern volatile int sys_running;

void sys_init(void);
void input_read(Input *in);

void sys_set_cpu(int mhz);
int sys_cpu(void);
int sys_battery(void);
int sys_charging(void);
void sys_time(int *h, int *m);
int sys_wlan_switch(void);
int sys_launch_eboot(const char *path);
/* Ruta del propio EBOOT (argv[0]) para poder volver a abrirlo */
void sys_set_self(const char *path);
const char *sys_self(void);

#endif

TARGET = me
OBJS = me.o me_core.o
CFLAGS = -O2 -G0 -Wall
BUILD_PRX = 1
PRX_EXPORTS = exports.exp
USE_KERNEL_LIBC = 1
USE_KERNEL_LIBS = 1
PSP_FW_VERSION = 660
LDFLAGS = -nostartfiles
LIBS = -lpspkernel

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak

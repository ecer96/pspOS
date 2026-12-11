TARGET = pspos
OBJS = src/main.o src/gfx.o src/gfx_frame.o src/text.o src/lang.o src/sys.o src/launch.o src/library.o src/iso.o \
       src/icons.o src/cover.o src/settings.o src/theme.o src/ui.o src/quick.o \
       src/widgets.o src/scr_home.o src/scr_games.o \
       src/image.o src/photos.o src/scr_photos.o src/net.o src/apctl_scan.o src/inet_imports.o src/scr_network.o src/scr_themes.o src/scr_usb.o src/scr_camera.o src/osk.o src/sysconf.o src/scr_system.o src/mp4.o src/video.o src/mpeg_avc.o src/pspos_kernel.o src/scr_video.o \
       src/music.o src/id3.o src/player.o src/radio.o src/music_panel.o src/scr_music.o

CFLAGS = -O2 -G0 -Wall -std=gnu11 $(EXTRA_CFLAGS)
LIBS = -lintrafont -lturbojpeg -lpng -lz -lpspgu -lpspgum -lpspsystemctrl_user -lpspkubridge -lpspusb -lpspusbcam -lpspusbstor -lpsppower -lpsprtc -lpspwlan -lpspnet_resolver -lpspnet -lpsputility -lpspreg -lpspmp3 -lpspmpegbase -lpspaudiocodec -lpspaudio -lm

EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = PSP OS
PSP_EBOOT_ICON = assets/ICON0.PNG

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak

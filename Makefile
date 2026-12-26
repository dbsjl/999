TARGET = VKVIDEO
OBJS = src/main.o

INCDIR =
CFLAGS = -O2 -G0 -Wall
CXXFLAGS = $(CFLAGS) -fno-exceptions -fno-rtti
ASFLAGS = $(CFLAGS)

BUILD_PRX = 1
EXTRA_TARGETS = EBOOT.PBP
PSP_FW_VERSION = 660
PSP_EBOOT_TITLE = VK Video PSP

LIBS = -lpsphttp -lpspnet_inet -lpspnet -lpsputility -lpspdebug -lpspdisplay -lpspctrl -lpspkernel -lpspsdk

PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak

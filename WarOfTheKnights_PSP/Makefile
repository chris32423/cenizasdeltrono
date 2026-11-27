TARGET = warofknights
OBJS = main.o
CFLAGS = -O2 -G0 -Wall
LIBS = -lpspgu -lpspgum -lpspdebug -lpspdisplay -lpspctrl -lm

BUILD_PRX = 1
EXTRA_TARGETS = EBOOT.PBP
PSP_FW_VERSION = 660

PSPSDK := $(shell psp-config --pspsdk-path)

include $(PSPSDK)/lib/build.mak

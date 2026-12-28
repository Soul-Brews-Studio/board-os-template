# Makes kernel8.img in the current folder. scripts/build says where Circle and this repository are: CIRCLEHOME, LAB
OBJS = main.o egg.o
LIBS = $(CIRCLEHOME)/lib/libcircle.a
VPATH = $(LAB)/src/bare:$(LAB)/src
C_STANDARD = -std=gnu11
# A fault of the processor of a Raspberry Pi 3, erratum 843419: the linker keeps away from it
LDFLAGS += --fix-cortex-a53-843419
include $(CIRCLEHOME)/Rules.mk
-include $(DEPS)

IOP_SRC_DIR = ./
IOP_INC_DIR = ./
IOP_OBJS_DIR = obj/
IOP_BIN = cdopt.irx
IOP_OBJS = cdopt.o engine.o analog.o imports.o
IOP_INCS += -I../src
IOP_CFLAGS += -DIOMANX_OLD_NAME_COMPATIBILITY=0 -DIOMANX_OLD_NAME_ADDDELDRV=0
all: $(IOP_BIN)
clean:
	rm -f $(IOP_BIN) $(IOP_OBJS)
include $(PS2SDK)/Defs.make
include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.iopglobal

# make            baut TRACKCARD.ELF (braucht ps2dev mit ps2sdk und gsKit)
# make test       Pruefprogramme am PC (nur gcc)
# make vorschau   Bilder der Oberflaeche am PC
EE_BIN = TRACKCARD.ELF
IRX = iomanX fileXio sio2man padman libsd mmceman cdopt
OBJ = main.o player.o texte.o ui.o assets.o draw_ps2.o
EE_OBJS = $(OBJ:%=src/%) $(IRX:%=src/%_irx.o)
EE_INCS = -Isrc -I$(PS2DEV)/gsKit/include
EE_LDFLAGS = -L$(PS2DEV)/gsKit/lib
EE_LIBS = -lgskit -ldmakit -ldebug -lpad -lfileXio -lpatches -lcdvd -lm
MMCEMAN_IRX ?= iop/mmceman.irx
HOSTCC ?= gcc
HF = -O1 -Isrc -Iiop -Wall -Wno-misleading-indentation -Wno-unused-variable

ifneq ($(filter test vorschau,$(MAKECMDGOALS)),)
test:
	mkdir -p build
	$(HOSTCC) $(HF) test/t_player.c src/player.c src/texte.c -o build/t_player
	$(HOSTCC) $(HF) test/t_engine.c iop/engine.c -o build/t_engine
	$(HOSTCC) $(HF) test/t_analog.c iop/analog.c -lm -o build/t_analog
	build/t_player && build/t_engine && build/t_analog
vorschau:
	mkdir -p build
	$(HOSTCC) $(HF) test/draw_pc.c src/ui.c src/texte.c src/player.c src/assets.c -lm -o build/vorschau
	cd build && ./vorschau
.PHONY: test vorschau
else
all: $(EE_BIN)

iop/cdopt.irx: iop/cdopt.c iop/engine.c iop/engine.h iop/analog.c iop/analog.h iop/filter.h src/cdopt.h
	$(MAKE) -C iop
src/mmceman_irx.c: $(MMCEMAN_IRX)
	bin2c $< $@ mmceman_irx
src/cdopt_irx.c: iop/cdopt.irx
	bin2c $< $@ cdopt_irx
src/%_irx.c: $(PS2SDK)/iop/irx/%.irx
	bin2c $< $@ $*_irx

src/main.o src/ui.o: src/version.h

clean:
	rm -f $(EE_BIN) $(EE_OBJS) $(IRX:%=src/%_irx.c)
	$(MAKE) -C iop clean

include $(PS2SDK)/samples/Makefile.pref
include $(PS2SDK)/samples/Makefile.eeglobal
endif

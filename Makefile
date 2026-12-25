# make            builds TRACKCARD.ELF (needs ps2dev with ps2sdk and gsKit)
# make test       logic tests on a PC (gcc only)
# make preview    renders the TV screens on a PC
EE_BIN = TRACKCARD.ELF
IRX = iomanX fileXio sio2man padman libsd mmceman cdopt
OBJ = main.o player.o resume.o disc_id.o strings.o ui.o card.o card_fonts.o settings.o assets.o draw_ps2.o
EE_OBJS = $(OBJ:%=src/%) $(IRX:%=src/%_irx.o)
EE_INCS = -Isrc -I$(PS2DEV)/gsKit/include
EE_LDFLAGS = -L$(PS2DEV)/gsKit/lib
EE_LIBS = -lgskit -ldmakit -ldebug -lpad -lfileXio -lpatches -lcdvd -lm
MMCEMAN_IRX ?= iop/mmceman.irx
HOSTCC ?= gcc
HF = -O1 -Isrc -Iiop -Wall -Wno-misleading-indentation -Wno-unused-variable

ifneq ($(filter test preview,$(MAKECMDGOALS)),)
test:
	mkdir -p build
	$(HOSTCC) $(HF) test/t_player.c src/player.c src/resume.c src/disc_id.c src/strings.c -o build/t_player
	$(HOSTCC) $(HF) test/t_engine.c iop/engine.c -o build/t_engine
	$(HOSTCC) $(HF) test/t_analog.c iop/analog.c -lm -o build/t_analog
	$(HOSTCC) $(HF) test/t_card.c src/card.c src/card_fonts.c -o build/t_card
	$(HOSTCC) $(HF) test/t_resume.c src/player.c src/resume.c src/disc_id.c -o build/t_resume
	$(HOSTCC) $(HF) test/t_settings.c src/settings.c -o build/t_settings
	cd build && ./t_settings && ./t_resume && ./t_player && ./t_engine && ./t_analog && ./t_card
preview:
	mkdir -p build
	$(HOSTCC) $(HF) test/draw_pc.c src/ui.c src/strings.c src/player.c src/resume.c src/disc_id.c src/assets.c -lm -o build/preview
	cd build && ./preview
.PHONY: test preview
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

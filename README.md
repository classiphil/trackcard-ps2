# TrackCard by classiphil

**Version 0.9.0 beta** · [Changes](CHANGELOG.md)

*Deutsche Fassung: [README.de.md](README.de.md)*

**An audio CD player for the PlayStation 2 that shows track and time on your memory
card's display.** Put a PSxMemCard Gen2 in the slot, insert a CD, and leave the TV off.

![Card display (rendered on a PC)](docs/card_display.png)

The optical output is special too: it bypasses the sound chip's 48 kHz mixer and gets
the signal straight from the CD signal processor, at the CD's own 44.1 kHz.

![Screen (rendered on a PC)](docs/screen.png)

## Features

- Track number and play time on the PSxMemCard Gen2 display (needs the modified card firmware, see [Set up the card display](#set-up-the-card-display))
- Shows track time, time left on the track or time left on the CD
- Runs without the card as well, then only with the picture on the TV
- Optical output directly from the CD chip, no resampling
- Continuous playback: the rest of the disc is read with one single command, so there are no gaps between tracks
- Clean digital silence on track changes, seeking and pause, so the DAC keeps a signal
- Analog output as well, converted to 48 kHz; can be switched off
- Repeat off / all / one, 10-second skip, CD-Extra data tracks are left out
- German or English, following the console's language setting; PAL and NTSC
- Screen dims after three minutes, SELECT turns the picture off

## Tested hardware

| Console | Board | Optical out | Card display |
|---|---|---|---|
| SCPH-50004 | GH-023 (V9) | works | PSxMemCard Gen2, works |

This is the only console it has been tried on. Other models may be wired
differently inside. Reports are welcome: please include model, board, DAC, and
whether music plays, clicks or stays silent.

The 44.1 kHz claim follows from the signal path in the service manual and from a
listening test in which the CD chip was the only possible source. It has not been
verified with a measuring device or by a bit-for-bit comparison.

## Set up the card display

The easy way: flash `sd2psx_1.5.2-text.uf2` from the release package, the same way
as any other sd2psXtd update. It was built for the PSxMemCard Gen2; do not use it on
other cards.

Technically, track and time on the card need a modified sd2psXtd 1.5.2 (variant `SD2PSX`). It adds the **unofficial** MMCE command `0x70`:

    8B 70 FF <length> <text, up to 64 characters, lines separated by \n> ... FF

The card returns to its normal picture five seconds after the last text. The
command is not part of the official protocol, and the number may be assigned to
something else in the future. Flashing is at your own risk; keep the original UF2.

    git clone --recursive -b 1.5.2 https://github.com/sd2psXtd/firmware
    cd firmware && git apply /path/to/this/project/firmware/sd2psXtd_1.5.2_text.patch

To build it yourself, continue as described there with `-DVARIANT=SD2PSX`.

## Use

1. Copy `TRACKCARD.ELF` from the release package to a USB stick and start it, for example with uLaunchELF.
2. In the console's system settings, "DIGITAL OUT (OPTICAL)" should be on.
3. Insert an audio CD. Playback starts by itself.

| Button | Function |
|---|---|
| Cross | play / pause |
| Square | stop |
| L1, L2 / R1, R2 | previous / next track |
| D-pad left / right | back / forward 10 s |
| Triangle | repeat |
| SELECT | picture off / on |
| START | exit |
| D-pad up | time shown: track time / track left / CD left (card and TV) |
| D-pad down | sound output: optical + analog (default) / optical only |
| Circle | read mode: continuous (default) or blocks, as a fallback |

The optical output is always active; D-pad down only adds or removes the analog copy.
The silence between tracks and in pause is sent at 48 kHz, the music at 44.1 kHz, so
the DAC switches rates at these points. Please report if yours clicks.

### Analog output

The optical path bypasses the sound chip's mixer, so the analog output gets its own
copy of the music: the I/O processor converts it to 48 kHz (8-tap polyphase filter,
fixed ratio 147/160). This does not alter the optical signal. Analog lags behind
optical by roughly 0.1 to 0.2 s, so do not listen to both at once, and it is cut off
slightly early when the disc or a repeated track ends. If it
drops out, the screen shows a counter.

**Status: the analog output has only been simulated on a PC so far, not yet heard on a console.**

## Protect the laser

Some later fat consoles (V9 to V12, SCPH-5000x) are known for laser failures that
people blame on the disc drive's driver chip. A PICfix is the usual protection.
This player cannot replace it.

## Build

Needs [ps2dev](https://github.com/ps2dev/ps2dev) including ps2sdk and gsKit.

    make            # TRACKCARD.ELF
    make test       # logic tests on a PC, gcc only
    make vorschau   # renders the screens on a PC

`iop/mmceman.irx` is a prebuilt [mmceman](https://github.com/ps2-mmce/mmceman)
(commit 7ce3d72b04) with `firmware/mmceman_set_text.patch`.
`src/assets.c` and `iop/filter.h` are generated:

    python3 tools/gen_assets.py assets/Montserrat-wght.ttf src
    python3 tools/gen_filter.py iop/filter.h

| Folder | Content |
|---|---|
| `src` | main program, player logic, user interface |
| `iop` | module that reads the disc and switches the optical output |
| `firmware` | patches for the memory card and its driver |
| `test` | tests and preview for the PC |

## How it works

Drive, CD signal processor (DOUT) → sound chip (DIN) → optical connector. The sound
chip has a switch, register `0xBF9007C0`, that connects its digital input to its
digital output. The player sets this switch and keeps the drive reading in CD-DA
mode at single speed.

## Credits

- [ps2dev](https://github.com/ps2dev) for the toolchain, ps2sdk and gsKit
- [sd2psXtd](https://github.com/sd2psXtd/firmware) for the memory card firmware
- [mmceman](https://github.com/ps2-mmce/mmceman) for the driver that talks to the card
- [PCSX2](https://github.com/PCSX2/pcsx2), whose source code helped to understand the sound chip and the disc drive

TrackCard was developed with AI assistance: most of the code was written by Claude
(Anthropic). Idea, direction and tests on real hardware by classiphil.

## Licenses

Own code: MIT (`LICENSE`). Third-party texts are in `LICENSES`: the patch for
sd2psXtd is a derivative of that project and is under GPL-3.0, mmceman is MIT,
ps2sdk and gsKit are Academic Free License 2.0, the Montserrat font is SIL OFL 1.1.
If you publish a modified firmware UF2, publish its source as well (GPL). Texts named
`firmware-*` belong to components inside that UF2, `newlib.txt` to the C library.

This project contains no Sony code, no BIOS, no games and no music. It does not copy
discs or bypass copy protection; it plays the audio CD in the drive.

Not affiliated with Sony, BitFunx or the sd2psXtd project. "PlayStation" is a
trademark of Sony Interactive Entertainment.

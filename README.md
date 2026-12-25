<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/logo/logo-dark.svg">
    <img src="docs/logo/logo-light.svg" alt="TrackCard" width="440">
  </picture>
</p>

# TrackCard by classiphil

**Your PS2 as a CD transport, your memory card as its display.**

TrackCard is an audio CD player for the PlayStation 2, designed for bit-perfect optical output to your DAC.

Version 0.9.61 beta · [Changelog](CHANGELOG.md) · [Deutsche Anleitung](README.de.md)

**[Download TrackCard 0.9.61 beta](https://github.com/classiphil/trackcard-ps2/releases/tag/v0.9.61-beta)**

![Photo: TrackCard running on a PlayStation 2, the memory card shows track 7 and the time left on the CD](docs/trackcard_on_ps2.jpg)

![Card display (rendered on a PC)](docs/card_display.png)

![Card display upright (rendered on a PC)](docs/card_upright.png)

Put a PSxMemCard Gen2 in the slot, insert a CD, and leave the TV off. The CD chip's
digital signal goes straight to the optical output at 44.1 kHz. It bypasses the sound
chip's 48 kHz mixer, so there is no resampling, no volume control and no mixing on the
way to your DAC.

**Important:** The card display only works with a modified card firmware, which is included in the download. See [Card display](#card-display).

![TV screen (rendered on a PC)](docs/screen.png)

![Start screen (rendered on a PC)](docs/screen_start.png)

## Features

- Track number and time on the memory card (needs the included card firmware), switchable between track time, track left and CD left
- Picture across or upright, for consoles that stand on their side
- Direct 44.1 kHz optical output, designed to be bit-perfect: no resampling, no mixing, no volume control
- Analog output as an extra, converted to 48 kHz
- No gaps between tracks
- Digital silence on pause and track changes
- Continues each CD where you left off, for the last 100 CDs
- Repeat all or one track, skip 10 seconds
- German and English, PAL and NTSC, chosen automatically
- Works without the card too, with the display on the TV only

## Quick start

You need a PS2 that can run homebrew, for example with FreeMcBoot or Funtuna, and uLaunchELF or wLaunchELF.

1. Download the release package and copy `TRACKCARD.ELF` to a USB stick.
2. In the console's system settings, turn on the optical digital output.
3. Start `TRACKCARD.ELF` and insert an audio CD. Playback starts by itself.
4. For the card display, flash the included card firmware to your PSxMemCard Gen2, see [Card display](#card-display).

## Controls

| Button | Function |
|---|---|
| Cross | play / pause |
| Square | stop |
| L1, L2 / R1, R2 | previous / next track |
| D-pad left / right | back / forward 10 seconds |
| D-pad up | track time / track left / CD left |
| D-pad down | optical + analog / optical only |
| Triangle | repeat off / all / one track |
| SELECT | picture off / on |
| START | exit |
| Circle | turn the picture on the card: across / upright |
| Circle, held for 2 seconds | fallback read mode, if a disc does not play continuously |

TrackCard remembers the sound output, kind of time, repeat mode, card orientation and read
mode in `TRACKCARD.CFG` on the memory card's SD card. This needs the card firmware below;
without it TrackCard always starts with the defaults. Delete the file to reset everything.

### Continue where you left off

When you insert a known CD, TrackCard asks on the TV and on the card: cross continues at the last
position, circle starts from the beginning. Without an answer it continues after 10 seconds, so
this works with the TV off as well. TrackCard remembers the
last 100 CDs in `TRACKCARD.POS` on the memory card's SD card, this also needs the card firmware.
The position is saved on pause, stop and exit, when the CD is removed, and every 30 seconds in
case the console is simply switched off. A CD that has played to its end starts from the
beginning next time, without a question.

CDs are recognised by their [MusicBrainz Disc ID](https://musicbrainz.org/doc/Disc_ID_Calculation),
which is calculated from the table of contents. Different pressings of an album can have
different IDs, and copies of the same CD share one.

## Card display

The PSxMemCard Gen2 needs a modified version of the sd2psXtd 1.5.2 firmware. It is in
the release package as `sd2psx_1.5.2-display.uf2`. Install it like any other sd2psXtd update. Its source is in the [firmware fork](https://github.com/classiphil/sd2psXtd-trackcard/tree/trackcard-display).

Versions before 0.9.2 used a different card firmware. Player and firmware must match, so
update both.

> **Flash at your own risk.** This file is only for the PSxMemCard Gen2. Back up your
> saves and keep the original firmware from the
> [sd2psXtd project](https://github.com/sd2psXtd/firmware) so you can go back.

You can remove and insert the card at any time. The picture returns by itself, and changes made in
the meantime are saved then. Wait a moment after pausing or changing a setting before you remove it.

The card shows its normal picture again a few seconds after TrackCard ends.

## Tested hardware

| Console | Board | Card | Optical | Analog |
|---|---|---|---|---|
| SCPH-50004 | GH-023 (V9) | PSxMemCard Gen2 | works | works |
| SCPH-90004 | unknown | PSxMemCard Gen2 | works | works |

This is a beta, tried on one fat and one slim console so far. The SCPH-90004 was started with Funtuna and wLaunchELF. Other models may be wired
differently inside. If you try one, please open an issue with your model, board, DAC and
what you hear.

## Good to know

- **Analog lags behind optical** by about 0.1 to 0.2 seconds. Do not listen to both at once.
- **The DAC switches rates** between music (44.1 kHz) and silence (48 kHz). Please report it if yours clicks.
- **Bit-perfect is the design goal, not yet a measured result.** The direct 44.1 kHz path
  follows from the service manual and from a listening test where the CD chip was the
  only possible source. A bit-by-bit comparison with a CD rip is still to be done.
- **Protect your laser.** Later fat consoles (V9 to V12) are known for laser failures. The
  usual protection is a PICfix. TrackCard does not replace it.

## How it works

    CD chip ──digital──► sound chip input ──pass-through──► optical output
       └────data──► I/O processor ──44.1 to 48 kHz──► sound chip mixer ──► analog output

Register `0xBF9007C0` of the sound chip can connect its digital input directly to its
digital output. TrackCard sets this switch and reads the disc at single speed with one
continuous CD-DA command.

The analog copy goes through an 8-tap polyphase filter with the fixed ratio 160/147. It
runs at the lowest priority, so the optical output always comes first.

TrackCard draws every pixel of the card's display itself, the card only shows the
picture. Changing the design therefore needs no new card firmware. This uses an
**unofficial** addition to the MMCE protocol, open to other homebrew as well:

| Packet | Function |
|---|---|
| `8B 70 FF 00 00 00 00 00 FF` | info: reply bytes 4 to 7 are version, width, height, pixel format |
| `8B 70 FF 01 <x> <page> <n> <n bytes> FF` | write pixels to a hidden buffer |
| `8B 70 FF 02 <seconds> FF` | show the hidden buffer for 1 to 255 seconds |
| `8B 70 FF 03 FF` | release the display |

In format 1, each byte is a column of 8 pixels, bit 0 on top, and `page` is y / 8. Only
changed areas have to be sent. Repeat the "show" packet before its time runs out,
otherwise the card returns to its normal screen. A button on the card does the same for
15 seconds.

sd2psXtd only answers after it has seen the standard memory card command `81 11` once. The console's
menu sends it at power-on. If your program does not use MCMAN, send it yourself for cards inserted later.

Command `0x70` is not part of the official protocol and may be assigned differently in the future.

## Building

You need [ps2dev](https://github.com/ps2dev/ps2dev) with ps2sdk and gsKit.

    make            # builds TRACKCARD.ELF
    make test       # logic tests on a PC, gcc only
    make preview    # renders the TV screens on a PC

| Folder | Content |
|---|---|
| `src` | main program, player logic, user interface |
| `iop` | disc reading, optical switch, analog conversion |
| `firmware` | patches for the card firmware and the card driver |
| `test`, `tools` | tests, generators for fonts, graphics, filter and logo |

`iop/mmceman.irx` is a prebuilt mmceman (commit `7ce3d72b04`) with
`firmware/mmceman_display.patch`.

To build the card firmware:

    git clone --recursive -b 1.5.2 https://github.com/sd2psXtd/firmware sd2psxtd
    cd sd2psxtd
    git apply /path/to/trackcard-ps2/firmware/sd2psXtd_1.5.2_display.patch

Then follow the sd2psXtd build instructions with `-DVARIANT=SD2PSX`.

## Credits

- [ps2dev](https://github.com/ps2dev): toolchain, ps2sdk and gsKit
- [sd2psXtd](https://github.com/sd2psXtd/firmware): memory card firmware
- [mmceman](https://github.com/ps2-mmce/mmceman): card driver
- [PCSX2](https://github.com/PCSX2/pcsx2): its source code helped to understand the sound chip and disc drive

TrackCard was developed with AI assistance: most of the code was written by Claude
(Anthropic). Idea, direction and tests on real hardware by classiphil.

## License

TrackCard's own code is under the [MIT License](LICENSE). The patch for sd2psXtd and the
modified card firmware are under GPL-3.0. Their source is the upstream tag `1.5.2` plus
the patch in this repository. License texts of all components are in [`LICENSES`](LICENSES).

This project contains no Sony code, no BIOS, no games and no music. It does not copy discs
or bypass copy protection. It is not affiliated with Sony, BitFunx or the sd2psXtd project.
"PlayStation" is a trademark of Sony Interactive Entertainment.

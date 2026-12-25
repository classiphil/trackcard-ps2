# Changelog

## 0.9.61 beta – 2026-12-25

- Fixed: without a memory card, the picture stuttered and buttons reacted late, because looking for the card blocked the console for 0.2 seconds each time. It now takes 5 milliseconds.
- No new card firmware needed, the one from 0.9.2 stays

## 0.9.6 beta – 2026-12-25

- The memory card can be removed and inserted while TrackCard is running: the picture comes back, and positions and settings from the meantime are saved
- No new card firmware needed, the one from 0.9.2 stays

## 0.9.5 beta – 2026-12-25

- Remembers where you left off for the last 100 CDs (`TRACKCARD.POS` on the card) and asks whether to continue there or start from the beginning. CDs are recognised by their MusicBrainz Disc ID.
- Upright picture on the memory card for consoles that stand on their side. Circle switches.
- All settings are remembered: sound output, kind of time, repeat, card orientation and read mode (`TRACKCARD.CFG` on the card)
- The fallback read mode is now on circle, held for two seconds
- TrackCard says so if it cannot save to the card
- No new card firmware needed, the one from 0.9.2 stays

Versions 0.9.3 and 0.9.4 were never published.

## 0.9.2 beta – 2026-12-25

- TrackCard now draws every pixel of the card's display itself. Design changes no longer need a new card firmware.
- **New card firmware required** (`sd2psx_1.5.2-display.uf2`). The old text command is gone.
- The protocol is documented in the README, so other homebrew can use the display too

## 0.9.1 beta – 2026-12-25

- TrackCard logo next to the name, and as a large picture until an audio CD plays
- New screenshots, logo files and a preview image for GitHub
- No changes to playback or to the memory card firmware

## 0.9.0 beta – 2026-12-24

First public version.

- Audio CD playback with the CD chip's digital signal passed directly to the optical output
- Track and time on the PSxMemCard Gen2 display (modified sd2psXtd 1.5.2)
- Selectable time: track time, track left, CD left
- Graphical interface in German and English, PAL and NTSC
- Digital silence on track changes, seeking and pause
- Analog output converted to 48 kHz, can be switched off

Known limits

- Tested on one console only (SCPH-50004, GH-023) with one card (PSxMemCard Gen2)
- Settings are not saved

# TrackCard by classiphil

**Version 0.9.0 beta** · [Änderungen](CHANGELOG.md)

*English version: [README.md](README.md)*

**Ein Audio-CD-Player für die PlayStation 2, der Titel und Zeit auf dem Display der
Speicherkarte anzeigt.** PSxMemCard Gen2 in den Schacht, CD einlegen, Fernseher auslassen.

![Kartendisplay (am PC gerendert)](docs/card_display.png)

Auch der optische Ausgang ist besonders: Er umgeht den 48-kHz-Mischer des Soundchips
und bekommt das Signal direkt vom CD-Chip, mit den 44,1 kHz der CD.

![Oberfläche (am PC gerendert)](docs/screen_de.png)

## Kartendisplay einrichten

Die Karte braucht eine angepasste Firmware, sd2psXtd 1.5.2 mit dem Patch aus dem
Ordner `firmware`. Sie ergänzt einen **inoffiziellen** Befehl, mit dem der Player
Text auf die Karte schickt. Fertig gebaut liegt sie als `sd2psx_1.5.2-text.uf2` im
Release-Paket, gedacht nur für die PSxMemCard Gen2. Bauanleitung und Einzelheiten stehen in
[README.md](README.md#set-up-the-card-display). Flashen auf eigene Gefahr, die
originale UF2-Datei bitte aufheben. Ohne diese Firmware läuft TrackCard auch, dann
aber nur mit der Anzeige auf dem Fernseher.

## Getestet

Bisher nur auf einer SCPH-50004 mit Platine GH-023 (V9) und einer PSxMemCard Gen2.
Andere Modelle können innen anders verschaltet sein. Rückmeldungen bitte mit
Modell, Platine und DAC.

Die 44,1 kHz ergeben sich aus dem Signalweg im Service-Manual und aus einem
Hörtest, bei dem nur der CD-Chip als Quelle infrage kam. Nachgemessen oder Bit für
Bit verglichen ist das nicht.

## Bedienung

`TRACKCARD.ELF` auf einen USB-Stick kopieren und zum Beispiel mit uLaunchELF
starten. In den Systemeinstellungen der Konsole sollte der optische
Digitalausgang eingeschaltet sein. Die Wiedergabe startet nach dem Einlegen von selbst.

| Taste | Funktion |
|---|---|
| Kreuz | Play / Pause |
| Quadrat | Stopp |
| L1, L2 / R1, R2 | Titel zurück / vor |
| Steuerkreuz links / rechts | 10 s zurück / vor |
| Dreieck | Wiederholen aus / alle / Titel |
| SELECT | Bild aus / an |
| START | Beenden |
| Steuerkreuz oben | Zeitanzeige: Titelzeit / Rest Titel / Rest CD (Karte und Fernseher) |
| Steuerkreuz unten | Tonausgang: Optik + Analog (Vorgabe) / nur Optik |
| Kreis | Lesemodus: durchgehend (Vorgabe) oder Blöcke als Reserve |

Die Sprache folgt der Einstellung der Konsole (Deutsch, sonst Englisch).

**Tonausgang:** Die Optik ist immer aktiv, Steuerkreuz unten schaltet nur die analoge
Kopie dazu oder weg. Bei Titelsprung und Pause sendet TrackCard digitale Stille.

**Analogausgang:** Er bekommt eine eigene, auf 48 kHz umgerechnete Kopie der Musik.
Das optische Signal ändert sich dadurch nicht. Analog läuft etwa 0,1 bis 0,2 s hinter
der Optik her. Bisher ist das nur am PC simuliert, noch nicht auf einer Konsole gehört.

**Laser:** Bei den Baureihen V9 bis V12 gelten Laserausfälle als bekannt. Der
übliche Schutz ist ein PICfix, dieser Player ersetzt ihn nicht.

## Dank

- [ps2dev](https://github.com/ps2dev) für Compiler, ps2sdk und gsKit
- [sd2psXtd](https://github.com/sd2psXtd/firmware) für die Firmware der Speicherkarte
- [mmceman](https://github.com/ps2-mmce/mmceman) für den Treiber, der mit der Karte spricht
- [PCSX2](https://github.com/PCSX2/pcsx2), dessen Quellcode geholfen hat, Soundchip und Laufwerk zu verstehen

TrackCard ist mit KI-Unterstützung entstanden: Den größten Teil des Codes hat Claude
(Anthropic) geschrieben. Idee, Vorgaben und Tests auf echter Hardware: classiphil.

## Weiteres

Bauen, Funktionsweise und Lizenzen: siehe [README.md](README.md).

Das Projekt enthält keinen Code von Sony, kein BIOS, keine Spiele und keine Musik. Es
kopiert keine CDs und umgeht keinen Kopierschutz.

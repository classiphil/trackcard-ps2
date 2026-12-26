<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/logo/logo-dark.svg">
    <img src="docs/logo/logo-light.svg" alt="TrackCard" width="440">
  </picture>
</p>

<h1 align="center">TrackCard by classiphil</h1>

<p align="center"><strong>Deine PS2 als CD-Laufwerk, deine Speicherkarte als Display.</strong><br>Ein Audio-CD-Player für die PlayStation 2, ausgelegt auf bitgenaue optische Ausgabe an deinen DAC.</p>

<p align="center">
  <a href="https://github.com/classiphil/trackcard-ps2/releases"><img src="https://img.shields.io/github/v/release/classiphil/trackcard-ps2?include_prereleases&label=release&color=7C8CFF" alt="Release"></a>
  <a href="#schnellstart"><img src="https://img.shields.io/badge/PlayStation%202-homebrew-22304F" alt="PlayStation 2 homebrew"></a>
  <a href="#funktionen"><img src="https://img.shields.io/badge/optical-44.1%20kHz%20direct-0A84C6" alt="Optischer Ausgang: 44,1 kHz direkt"></a>
  <a href="#lizenz"><img src="https://img.shields.io/badge/license-MIT%20%2B%20GPL--3.0-D65CE0" alt="Lizenz: MIT und GPL-3.0"></a>
</p>

<p align="center">
  <a href="https://github.com/classiphil/trackcard-ps2/releases/tag/v0.9.61-beta"><img src="https://img.shields.io/badge/Herunterladen-0.9.61%20beta-0A84C6?style=for-the-badge" alt="TrackCard 0.9.61 beta herunterladen" height="40"></a>
</p>

<p align="center">
  <a href="#schnellstart">Schnellstart</a> · <a href="#bedienung">Bedienung</a> · <a href="#kartendisplay">Kartendisplay</a> · <a href="#getestete-geräte">Getestete Geräte</a> · <a href="CHANGELOG.md">Änderungen</a> · <a href="README.md">English</a>
</p>

<table>
  <tr>
    <td rowspan="2" width="59%"><img src="docs/trackcard_on_ps2.jpg" alt="Foto: TrackCard auf einer PlayStation 2, die Speicherkarte zeigt Titel 7 und die Restzeit der CD"></td>
    <td width="41%"><img src="docs/screen_de.png" alt="Bild am Fernseher (am PC gerendert)"></td>
  </tr>
  <tr>
    <td><img src="docs/screen_start_de.png" alt="Startbild (am PC gerendert)"></td>
  </tr>
</table>

PSxMemCard Gen2 in den Schacht, CD einlegen, Fernseher auslassen. Das Digitalsignal des
CD-Chips geht mit 44,1 kHz direkt an den optischen Ausgang. Es umgeht den 48-kHz-Mischer
des Soundchips, also gibt es auf dem Weg zum DAC keine Umrechnung, keine
Lautstärkeregelung und keine Mischung.

> [!IMPORTANT]
> Die Anzeige auf der Karte funktioniert nur mit einer angepassten Karten-Firmware, die im Download enthalten ist. Alle anderen Funktionen der Karte bleiben erhalten. Siehe [Kartendisplay](#kartendisplay).

## Funktionen

<table>
  <tr>
    <td width="50%" valign="top"><strong>💿 Direkter optischer Ausgang mit 44,1 kHz</strong><br>Auf Bitgenauigkeit ausgelegt: keine Umrechnung, keine Mischung, keine Lautstärkeregelung</td>
    <td width="50%" valign="top"><strong>📟 Anzeige auf der Speicherkarte</strong><br>Titelnummer mit Titelzeit, Rest des Titels oder Rest der CD (benötigt die mitgelieferte Karten-Firmware)</td>
  </tr>
  <tr>
    <td width="50%" valign="top"><strong>🔄 Quer oder hochkant</strong><br>Das Kartenbild lässt sich für stehende Konsolen drehen</td>
    <td width="50%" valign="top"><strong>⏯️ Spielt dort weiter, wo du aufgehört hast</strong><br>Für die letzten 100 CDs</td>
  </tr>
  <tr>
    <td width="50%" valign="top"><strong>🎵 Keine Lücken zwischen den Titeln</strong><br>Digitale Stille bei Pause und Titelsprung</td>
    <td width="50%" valign="top"><strong>🔁 Wiederholen und springen</strong><br>Alles oder einen Titel wiederholen, 10 Sekunden springen</td>
  </tr>
  <tr>
    <td width="50%" valign="top"><strong>🎚️ Zusätzlich Analogton</strong><br>Auf 48 kHz umgerechnet</td>
    <td width="50%" valign="top"><strong>🌍 Deutsch und Englisch, PAL und NTSC</strong><br>Automatisch gewählt. Läuft auch ohne die Karte, dann nur mit der Anzeige am Fernseher</td>
  </tr>
</table>

## Schnellstart

Voraussetzung ist eine PS2, die Homebrew startet, zum Beispiel mit FreeMcBoot oder Funtuna und uLaunchELF oder wLaunchELF.

1. Release-Paket herunterladen und `TRACKCARD.ELF` auf einen USB-Stick kopieren.
2. In den Systemeinstellungen der Konsole den optischen Digitalausgang einschalten.
3. `TRACKCARD.ELF` starten und eine Audio-CD einlegen. Die Wiedergabe beginnt von selbst.
4. Für das Kartendisplay die mitgelieferte Karten-Firmware auf die PSxMemCard Gen2 flashen, siehe [Kartendisplay](#kartendisplay).

## Bedienung

| Taste | Funktion |
|---|---|
| Kreuz | Play / Pause |
| Quadrat | Stopp |
| L1, L2 / R1, R2 | Titel zurück / vor |
| Steuerkreuz links / rechts | 10 Sekunden zurück / vor |
| Steuerkreuz oben | Titelzeit / Rest Titel / Rest CD |
| Steuerkreuz unten | Optik + Analog / nur Optik |
| Dreieck | Wiederholen aus / alle / ein Titel |
| SELECT | Bild aus / an |
| START | Beenden |
| Kreis | Bild auf der Karte drehen: quer / hochkant |
| Kreis, 2 Sekunden halten | Reserve-Lesemodus, falls eine CD nicht durchgehend läuft |

TrackCard merkt sich Tonausgang, Zeitart, Wiederholung, Kartenausrichtung und Lesemodus in
`TRACKCARD.CFG` auf der SD-Karte der Speicherkarte. Dafür ist die Karten-Firmware (siehe unten)
nötig, sonst startet TrackCard immer mit den Vorgaben. Zum Zurücksetzen die Datei löschen.

### Weiterhören

Legst du eine bekannte CD ein, fragt TrackCard am Fernseher und auf der Karte nach: Kreuz spielt an
der letzten Stelle weiter, Kreis beginnt von vorn. Ohne Antwort geht es nach 10 Sekunden weiter, das
klappt also auch mit ausgeschaltetem Fernseher. TrackCard merkt sich die
letzten 100 CDs in `TRACKCARD.POS` auf der SD-Karte der Speicherkarte, auch dafür ist die
Karten-Firmware nötig. Gespeichert wird bei Pause, Stopp und Beenden, beim Herausnehmen der CD
und alle 30 Sekunden, falls die Konsole einfach ausgeschaltet wird. Eine zu Ende gespielte CD
beginnt beim nächsten Mal ohne Rückfrage von vorn.

Erkannt werden CDs an ihrer [MusicBrainz Disc ID](https://musicbrainz.org/doc/Disc_ID_Calculation),
berechnet aus dem Inhaltsverzeichnis. Verschiedene Pressungen eines Albums können
verschiedene Kennungen haben, Kopien derselben CD haben die gleiche.

## Kartendisplay

<p align="center">
  <img src="docs/card_display.png" alt="Kartendisplay (am PC gerendert)" width="48%">
  <img src="docs/card_upright_de.png" alt="Kartendisplay hochkant (am PC gerendert)" width="37%">
</p>

Die PSxMemCard Gen2 braucht eine angepasste Version der Firmware sd2psXtd 1.5.2. Sie liegt
als `sd2psx_1.5.2-display.uf2` im Release-Paket und wird wie jedes andere sd2psXtd-Update eingespielt. Der Quellcode liegt im [Firmware-Fork](https://github.com/classiphil/sd2psXtd-trackcard/tree/trackcard-display).

Vor 0.9.2 gab es eine andere Karten-Firmware. Player und Firmware müssen zusammenpassen,
also bitte beide aktualisieren.

> [!WARNING]
> **Flashen auf eigene Gefahr.** Die Datei ist nur für die PSxMemCard Gen2 gedacht. Sichere
> vorher deine Spielstände und hebe die originale Firmware vom
> [sd2psXtd-Projekt](https://github.com/sd2psXtd/firmware) auf, damit du zurück kannst.

Du kannst die Karte jederzeit entfernen und wieder einstecken. Das Bild kommt von selbst zurück, und
was sich inzwischen geändert hat, wird dann gespeichert. Warte nach Pause oder einer Umstellung
kurz, bevor du sie herausziehst.

Ein paar Sekunden nach dem Beenden von TrackCard zeigt die Karte wieder ihr normales Bild.

## Getestete Geräte

| Konsole | Platine | Karte | Optik | Analog |
|---|---|---|---|---|
| SCPH-50004 | GH-023 (V9) | PSxMemCard Gen2 | läuft | läuft |
| SCPH-90004 | unbekannt | PSxMemCard Gen2 | läuft | läuft |

TrackCard ist eine Beta und lief bisher auf einer Fat und einer Slim. Die SCPH-90004 wurde mit Funtuna und wLaunchELF gestartet. Andere Modelle können
innen anders verschaltet sein. Wenn du eines ausprobierst, eröffne bitte ein Issue mit
Modell, Platine, DAC und dem, was du hörst.

## Gut zu wissen

- **Analog kommt später als Optik**, etwa 0,1 bis 0,2 Sekunden. Beides gleichzeitig klingt wie ein Echo.
- **Der DAC schaltet um** zwischen Musik (44,1 kHz) und Stille (48 kHz). Falls deiner dabei knackt, melde es bitte.
- **Bitgenau ist das Ziel, noch kein Messergebnis.** Der direkte Weg mit 44,1 kHz ergibt sich
  aus dem Service-Manual und aus einem Hörtest, bei dem nur der CD-Chip als Quelle infrage
  kam. Ein bitweiser Vergleich mit einem CD-Rip steht noch aus.
- **Laser schützen:** Bei späten Fat-Modellen (V9 bis V12) sind Laserausfälle bekannt. Üblicher
  Schutz ist ein PICfix. TrackCard ersetzt ihn nicht.

Funktionsweise und Bauanleitung stehen in der [englischen Anleitung](README.md#how-it-works).

## Dank

- [ps2dev](https://github.com/ps2dev): Compiler, ps2sdk und gsKit
- [sd2psXtd](https://github.com/sd2psXtd/firmware): Firmware der Speicherkarte
- [mmceman](https://github.com/ps2-mmce/mmceman): Kartentreiber
- [PCSX2](https://github.com/PCSX2/pcsx2): Der Quellcode hat geholfen, Soundchip und Laufwerk zu verstehen

TrackCard ist mit KI-Unterstützung entstanden: Den größten Teil des Codes hat Claude
(Anthropic) geschrieben. Idee, Vorgaben und Tests auf echter Hardware: classiphil.

## Lizenz

Der eigene Code steht unter der [MIT-Lizenz](LICENSE). Der Patch für sd2psXtd und die
angepasste Karten-Firmware stehen unter GPL-3.0. Ihr Quellcode ist der Originalstand `1.5.2`
plus der Patch in diesem Projekt. Alle Lizenztexte liegen in [`LICENSES`](LICENSES).

Das Projekt enthält keinen Code von Sony, kein BIOS, keine Spiele und keine Musik. Es kopiert
keine CDs und umgeht keinen Kopierschutz. Es steht in keiner Verbindung zu Sony, BitFunx oder
dem sd2psXtd-Projekt. „PlayStation“ ist eine Marke von Sony Interactive Entertainment.

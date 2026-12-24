/* Alle Texte, deutsch und englisch, und der Text fuer das Kartendisplay */
#include <stdio.h>
#include "ui.h"

ui_t UI;

static const char *const worte[][2] = {
    [W_WDH_AUS] = {"Wiederholen aus", "Repeat off"},
    [W_WDH_ALLE] = {"Alle wiederholen", "Repeat all"},
    [W_WDH_EINS] = {"Titel wiederholen", "Repeat track"},
    [W_LES_DURCH] = {"Lesemodus: durchgehend", "Read mode: continuous"},
    [W_LES_BLOCK] = {"Lesemodus: Bl\xC3\xB6""cke", "Read mode: blocks"},
    [W_ANA_AN] = {"Ton: Optik + Analog", "Audio: optical + analog"},
    [W_ANA_AUS] = {"Ton: nur Optik", "Audio: optical only"},
};

const char *ui_wort(int i) { return worte[i][UI.sprache]; }

void ui_zeit_weiter(void)
{
    UI.zeit = (UI.zeit + 1) % 3;
    UI.zeit_bis = UI.ms + 1500;
}

int ui_zeit_sekunden(int art)
{
    int s = art == 2 ? P.t[P.anzahl - 1].ende - P.pos : art == 1 ? P.t[P.akt].ende - P.pos : P.pos - P.t[P.akt].start;
    return s < 0 ? 0 : s / 75;
}

void ui_kartentext(char *z, int platz)
{
    static const char *const wdh[][2] = {{"WDH AUS", "RPT OFF"}, {"WDH ALLE", "RPT ALL"}, {"WDH EINS", "RPT ONE"}};
    static const char *const meld[][2] = {{"KEINE CD", "NO DISC"}, {"LESE CD", "READING"}, {"DATEN-CD", "DATA CD"}};
    static const char *const zeit[][2] = {{"TITELZEIT", "TRACK TIME"}, {"REST TITEL", "TRACK LEFT"}, {"REST CD", "CD LEFT"}};
    static const char *const vorn[] = {"", "-", "CD -"};
    const char *vor = "";
    char oben[24];
    int s, l = UI.sprache;
    (void)platz;
    if (P.zustand < Z_STOPP) {
        sprintf(z, "%s\n--:--", meld[P.zustand == Z_LEER ? 0 : P.zustand == Z_LADEN ? 1 : 2][l]);
        return;
    }
    if (P.zustand == Z_STOPP && P.akt == 0 && P.pos == P.t[0].start) {
        s = (P.t[P.anzahl - 1].ende - P.t[0].start) / 75;
        sprintf(oben, l == S_DE ? "%d TITEL" : P.anzahl == 1 ? "%d TRACK" : "%d TRACKS", P.anzahl);
    } else {
        s = ui_zeit_sekunden(UI.zeit);
        vor = vorn[UI.zeit];
        sprintf(oben, "%s %02d", P.zustand == Z_PAUSE ? "PAUSE" : l == S_DE ? "TITEL" : "TRACK", P.t[P.akt].nr);
    }
    sprintf(z, "%s\n%s%02d:%02d", (int)(UI.zeit_bis - UI.ms) > 0 ? zeit[UI.zeit][l] : P.zeige_wdh ? wdh[P.wdh][l] : oben, vor, s / 60, s % 60);
}

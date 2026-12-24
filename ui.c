#include "ui.h"
#include <stdio.h>
#include <string.h>
#include "assets.h"
#include "draw.h"
#include "version.h"

#define C_BLAU  0x5CC8FF
#define C_WEISS 0xF2F5FB
#define C_GRAU  0x9AA6BD
#define C_DUNKEL 0x56617A
#define C_FELD  0x1D2740
#define UI_HF F_KLEIN

static const glyph_t *glyphe(int f, unsigned int c)
{
    const font_t *s = &schriften[f];
    int i;
    for (i = 0; i < s->zahl; i++)
        if (glyphen[s->start + i].code == c)
            return &glyphen[s->start + i];
    return 0;
}

/* Ziffern gleich breit, damit Zeiten nicht zappeln. x<0-Trick: farbe -1 misst nur */
static float text(int f, float x, float y, const char *t, farbe_t farbe, int alpha, int zeichnen)
{
    static float zb[3];
    float x0 = x;
    const unsigned char *p = (const unsigned char *)t;
    if (!zb[f]) {
        int d;
        for (d = '0'; d <= '9'; d++) {
            const glyph_t *g = glyphe(f, d);
            if (g && g->adv16 / 16.0f > zb[f])
                zb[f] = g->adv16 / 16.0f;
        }
    }
    while (*p) {
        unsigned int c = *p++;
        const glyph_t *g;
        float adv, ein = 0;
        if (c >= 0xE0 && p[0] && p[1]) {
            c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63);
            p += 2;
        } else if (c >= 0xC0 && *p) {
            c = (c & 31) << 6 | (*p++ & 63);
        }
        g = glyphe(f, c);
        if (!g)
            continue;
        adv = g->adv16 / 16.0f;
        if (c >= '0' && c <= '9') {
            ein = (zb[f] - adv) / 2;
            adv = zb[f];
        }
        if (zeichnen && g->w)
            d_atlas((int)(x + ein + g->ox + 0.5f), (int)(y + g->oy + 0.5f), g->w, g->h, g->u, g->v, farbe, alpha);
        x += adv;
    }
    return x - x0;
}
static float breite(int f, const char *t) { return text(f, 0, 0, t, 0, 0, 0); }
/* y ist die Mitte der Grossbuchstaben */
static float links(int f, float x, float y, const char *t, farbe_t c) { return text(f, x, y + schriften[f].kap / 2.0f, t, c, DECKEND, 1); }
static void rechts(int f, float x, float y, const char *t, farbe_t c) { links(f, x - breite(f, t), y, t, c); }
static void mitte(int f, float x, float y, const char *t, farbe_t c) { links(f, x - breite(f, t) / 2, y, t, c); }

/* Rechteck mit weich wirkenden Ecken */
static void feld(float x, float y, float w, float h, farbe_t c, int a)
{
    d_rechteck(x + 2, y, w - 4, 2, c, a);
    d_rechteck(x, y + 2, w, h - 4, c, a);
    d_rechteck(x + 2, y + h - 2, w - 4, 2, c, a);
}

static void zeit(char *z, int sekt)
{
    if (sekt < 0)
        sekt = 0;
    sprintf(z, "%02d:%02d", sekt / 75 / 60, sekt / 75 % 60);
}

static float taste(float x, float y, const char *kappe, const char *was)
{
    float b = breite(F_KLEIN, kappe) + 14;
    if (b < 24)
        b = 24;
    feld(x, y - 11, b, 22, C_FELD, DECKEND);
    mitte(F_KLEIN, x + b / 2, y, kappe, C_BLAU);
    return x + b + 7 + links(F_KLEIN, x + b + 7, y, was, C_GRAU) + 14;
}

/* Steuerkreuz: 0 links, 1 rechts, 2 unten, 3 oben */
static float pfeil(float x, float y, int r)
{
    float m = x + 12;
    feld(x, y - 11, 24, 22, C_FELD, DECKEND);
    if (r == 0)
        d_dreieck(m + 4, y - 6, m + 4, y + 6, m - 5, y, C_BLAU, DECKEND);
    else if (r == 1)
        d_dreieck(m - 4, y - 6, m + 5, y, m - 4, y + 6, C_BLAU, DECKEND);
    else if (r == 3)
        d_dreieck(m, y - 5, m + 6, y + 4, m - 6, y + 4, C_BLAU, DECKEND);
    else
        d_dreieck(m - 6, y - 4, m + 6, y - 4, m, y + 5, C_BLAU, DECKEND);
    return x + 24;
}

/* Symboltasten selbst gezeichnet: 0 Kreuz, 1 Quadrat, 2 Dreieck, 3 Kreis */
static float symbol(float x, float y, int s, const char *was)
{
    float m = x + 12;
    int i;
    feld(x, y - 11, 24, 22, C_FELD, DECKEND);
    if (s == 0) {
        for (i = -5; i < 5; i++) {
            d_rechteck(m + i - .5f, y + i, 2, 1, C_BLAU, DECKEND);
            d_rechteck(m - i - 1.5f, y + i, 2, 1, C_BLAU, DECKEND);
        }
    } else if (s == 1) {
        d_rechteck(m - 5, y - 5, 10, 10, C_BLAU, DECKEND);
        d_rechteck(m - 3, y - 3, 6, 6, C_FELD, DECKEND);
    } else if (s == 2) {
        d_dreieck(m, y - 6, m + 7, y + 6, m - 7, y + 6, C_BLAU, DECKEND);
        d_dreieck(m, y - 2, m + 3.5f, y + 4, m - 3.5f, y + 4, C_FELD, DECKEND);
    }
    return x + 24 + 7 + links(F_KLEIN, x + 31, y, was, C_GRAU) + 14;
}

static void zustandssymbol(float x, float y)
{
    if (P.zustand == Z_SPIELT)
        d_dreieck(x, y - 8, x + 14, y, x, y + 8, C_BLAU, DECKEND);
    else if (P.zustand == Z_PAUSE) {
        d_rechteck(x, y - 8, 5, 16, C_BLAU, DECKEND);
        d_rechteck(x + 9, y - 8, 5, 16, C_BLAU, DECKEND);
    } else
        d_rechteck(x, y - 7, 14, 14, C_GRAU, DECKEND);
}

void ui_hinweis(const char *t)
{
    strncpy(UI.hinweis, t, sizeof(UI.hinweis) - 1);
    UI.hinweis_bis = UI.ms + 2200;
}

void ui_zeichnen(const cdo_status_t *s)
{
    const int de = UI.sprache == S_DE;
    char a[24], b[24], z[64];
    int i, hat_disc = P.zustand >= Z_LADEN;
    float x, y;

    if (UI.dunkel) {
        d_rechteck(0, 0, 640, 448, 0, DECKEND);
        return;
    }
    d_verlauf(0, 0, 640, 448, 0x18223A, 0x070A12);

    /* Kopf */
    x = 36 + links(F_TEXT, 36, 40, "TrackCard", C_WEISS);
    links(F_KLEIN, x + 9, 42, "by classiphil", C_GRAU);
    {
        const char *t = "44,1 kHz \xC2\xB7 Optik direkt", *t2 = "44.1 kHz \xC2\xB7 optical direct";
        float w = breite(F_KLEIN, de ? t : t2) + 24;
        feld(604 - w, 28, w, 24, 0x17354A, DECKEND);
        mitte(F_KLEIN, 604 - w / 2, 40, de ? t : t2, C_BLAU);
    }
    d_rechteck(36, 62, 568, 2, C_FELD, DECKEND);

    /* Disc */
    if (hat_disc) {
        d_disc(150, 184, 106, DECKEND);
        d_label(150, 184, 41, UI.winkel, DECKEND);
    } else {
        d_disc(150, 184, 106, 18);
    }

    if (P.zustand < Z_STOPP) {
        const char *t = P.zustand == Z_LEER ? (de ? "Bitte Audio-CD einlegen" : "Please insert an audio CD")
                      : P.zustand == Z_LADEN ? (de ? "CD wird gelesen \xE2\x80\x93" : "Reading disc \xE2\x80\x93")
                                             : (de ? "Das ist keine Audio-CD" : "This is not an audio CD");
        if (P.zustand == Z_LADEN) /* Gedankenstrich weglassen */
            t = de ? "CD wird gelesen ..." : "Reading disc ...";
        links(F_TEXT, 292, 170, t, C_WEISS);
        links(F_KLEIN, 292, 200, de ? "Wiedergabe startet von selbst" : "Playback starts automatically", C_GRAU);
    } else {
        const titel_t *t = &P.t[P.akt];
        int gesamt = t->ende - t->start, im = P.pos - t->start, von = P.t[0].start, bis = P.t[P.anzahl - 1].ende;
        float f = gesamt > 0 ? (float)im / gesamt : 0;
        f = f < 0 ? 0 : f > 1 ? 1 : f;

        zustandssymbol(294, 96);
        sprintf(z, de ? "Titel %d von %d" : "Track %d of %d", t->nr, P.t[P.anzahl - 1].nr);
        links(F_TEXT, 320, 96, z, C_WEISS);
        /* gross die gewaehlte Zeit, klein daneben die andere Titelzeit */
        i = ui_zeit_sekunden(UI.zeit);
        sprintf(z, "%s%02d:%02d", UI.zeit ? "-" : "", i / 60, i % 60);
        links(F_GROSS, 290, 152, z, C_WEISS);
        i = ui_zeit_sekunden(!UI.zeit);
        sprintf(z, "%s%02d:%02d", UI.zeit ? "" : "-", i / 60, i % 60);
        rechts(F_TEXT, 604, 167, z, C_GRAU);
        {
            static const char *const art[][2] = {{"Titelzeit", "Track time"}, {"Rest Titel", "Track left"}, {"Rest CD", "CD left"}};
            rechts(F_KLEIN, 604, 96, art[UI.zeit][UI.sprache], C_BLAU);
        }

        feld(292, 200, 312, 10, C_FELD, DECKEND);
        if (f > 0.012f)
            feld(292, 200, 312 * f, 10, C_BLAU, DECKEND);
        zeit(a, P.pos - von);
        zeit(b, bis - von);
        sprintf(z, "%s / %s", a, b);
        links(F_KLEIN, 292, 232, z, C_GRAU);
        rechts(F_KLEIN, 604, 232, ui_wort(W_WDH_AUS + P.wdh), P.wdh ? C_BLAU : C_DUNKEL);
        if (P.fehler)
            links(F_KLEIN, 292, 258, de ? "Lesefehler \xE2\x80\x93 bitte CD reinigen" : "Read error \xE2\x80\x93 please clean the disc", 0xFFB45C);
        else if (s->neustarts) {
            sprintf(z, de ? "Lesen neu angesetzt: %u" : "Read restarts: %u", s->neustarts);
            links(F_KLEIN, 292, 258, z, C_DUNKEL);
        } else if (s->ana_luecken) {
            sprintf(z, de ? "Analogton: %u Aussetzer" : "Analog audio: %u dropouts", s->ana_luecken);
            links(F_KLEIN, 292, 258, z, C_DUNKEL);
        }

        /* Titelkalender: 20 Felder je Zeile, zwei Zeilen je Seite */
        {
            int seite = P.akt / 40 * 40;
            for (i = 0; i < 40 && seite + i < P.anzahl; i++) {
                int n = seite + i, akt = n == P.akt;
                x = 36 + (i % 20) * 28.5f;
                y = (P.anzahl > 20 ? 297 : 311) + i / 20 * 29;
                feld(x, y, 25, 26, akt ? C_BLAU : C_FELD, n < P.akt ? 70 : DECKEND);
                sprintf(a, "%d", P.t[n].nr);
                mitte(F_KLEIN, x + 12.5f, y + 13, a, akt ? 0x07101C : n < P.akt ? C_DUNKEL : C_WEISS);
            }
        }
    }

    /* Bedienung */
    d_rechteck(36, 362, 568, 2, C_FELD, DECKEND);
    x = symbol(36, 380, 0, "Play/Pause");
    x = symbol(x, 380, 1, de ? "Stopp" : "Stop");
    x = symbol(x, 380, 2, de ? "Wiederholen" : "Repeat");
    x = taste(x, 380, "L", "");
    taste(x - 18, 380, "R", de ? "Titel" : "Track");
    x = pfeil(36, 404, 0);
    x = pfeil(x + 3, 404, 1) + 7;
    x += links(F_KLEIN, x, 404, de ? "10 Sekunden" : "10 seconds", C_GRAU) + 14;
    x = taste(x, 404, "SELECT", de ? "Bild aus" : "Screen off");
    x = taste(x, 404, "START", de ? "Beenden" : "Exit");
    /* Tonausgang: die Optik laeuft immer, analog kommt dazu; Zustand hervorgehoben */
    x = pfeil(36, 428, 2) + 7;
    x += links(F_KLEIN, x, 428, de ? "Nur Optik" : "Optical only", s->analog ? C_DUNKEL : C_BLAU) + 8;
    x += links(F_KLEIN, x, 428, "/", C_DUNKEL) + 8;
    x += links(F_KLEIN, x, 428, de ? "Optik + Analog" : "Optical + analog", s->analog ? C_BLAU : C_DUNKEL) + 14;
    x = pfeil(x, 428, 3) + 7;
    links(F_KLEIN, x, 428, de ? "Zeitart" : "Time", C_GRAU);
    rechts(F_KLEIN, 604, 428, "v" VERSION, C_DUNKEL);

    /* Hinweis */
    if ((int)(UI.hinweis_bis - UI.ms) > 0 && UI.hinweis[0]) {
        float w = breite(UI_HF, UI.hinweis) + 32;
        feld(448 - w / 2, 246, w, 32, 0x24507A, DECKEND);
        mitte(UI_HF, 448, 262, UI.hinweis, C_WEISS);
    }
    if (UI.gedimmt)
        d_rechteck(0, 0, 640, 448, 0, 88);
}

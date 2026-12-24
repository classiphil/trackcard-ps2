#include "player.h"
#include <string.h>

player_t P;
static unsigned int seq, t_ziel, t_laden, t_pause;
static unsigned int t_wdh;
static int bis_jetzt;
static int warten; /* Sprung vorgemerkt, wird nach kurzer Tastenruhe ausgefuehrt */

static int bcd(int v) { return (v >> 4) * 10 + (v & 15); }
static int msf(const unsigned char *p) { return (bcd(p[0]) * 60 + bcd(p[1])) * 75 + bcd(p[2]) - 150; }

int toc_lesen(const unsigned char *toc, titel_t *t)
{
    int erster = bcd(toc[7]), letzter = bcd(toc[17]), aus = msf(toc + 27), i, n = 0;
    int zahl = letzter - erster + 1;
    if (erster < 1 || letzter > 99 || zahl < 1 || aus <= 0)
        return 0;
    for (i = 0; i < zahl; i++) {
        const unsigned char *e = toc + 30 + 10 * i;
        int start = msf(e + 7), ende = i + 1 < zahl ? msf(e + 17) : aus;
        if (e[0] & 0x40)
            continue; /* Datentitel */
        if (i + 1 < zahl && (e[10] & 0x40) && i + 2 == zahl && ende - start > 11400)
            ende -= 11400; /* CD-Extra: Luecke zur Datensitzung */
        if (ende <= start || start < 0)
            continue;
        t[n].nr = erster + i;
        t[n].start = start;
        t[n].ende = ende;
        n++;
    }
    return n;
}

/* Ende des zusammenhaengenden Audiobereichs ab Titel i */
static int bereich(int i)
{
    if (P.wdh == W_EINER)
        return P.t[i].ende;
    while (i + 1 < P.anzahl && P.t[i + 1].start == P.t[i].ende)
        i++;
    return P.t[i].ende;
}

static void titel_aus_pos(void)
{
    int i;
    for (i = 0; i < P.anzahl; i++)
        if (P.pos < P.t[i].ende)
            break;
    P.akt = i < P.anzahl ? i : P.anzahl - 1;
}

static void spiele(int pos)
{
    int vor;
    P.pos = pos;
    titel_aus_pos();
    /* 40 ms Vorlauf (stumm), aber nie in einen Datentitel hinein */
    vor = pos - 3 >= P.t[P.akt].start || (P.akt > 0 && P.t[P.akt - 1].ende == P.t[P.akt].start) ? 3 : 0;
    seq = hw_play(pos, bereich(P.akt), vor);
    bis_jetzt = bereich(P.akt);
    P.zustand = Z_SPIELT;
    P.fehler = 0;
    warten = 0;
}

static void gehe(int pos, unsigned int ms)
{
    P.pos = pos;
    titel_aus_pos();
    if (P.zustand == Z_SPIELT) {
        warten = 1;
        t_ziel = ms + 350;
    }
}

static void stopp(void)
{
    seq = hw_stop();
    P.zustand = Z_STOPP;
    P.akt = 0;
    P.pos = P.anzahl ? P.t[0].start : 0;
    warten = 0;
}

static int cdda(unsigned int typ) { return typ == 0xFD || typ == 0x11 || typ == 0x13; }

void player_schritt(int k, const cdo_status_t *s, unsigned int ms)
{
    static unsigned char toc[2128] __attribute__((aligned(64)));

    /* Disc weg oder gewechselt? */
    if (P.zustand >= Z_FALSCH && (s->typ < 0x10 || (P.zustand >= Z_STOPP && !cdda(s->typ)))) {
        if (P.zustand >= Z_STOPP)
            seq = hw_pause();
        P.zustand = Z_LEER;
        P.anzahl = 0;
        warten = 0;
    }
    if (P.zustand == Z_LEER && s->typ != 0) {
        P.zustand = Z_LADEN;
        t_laden = ms + 500;
    }
    if (P.zustand == Z_LADEN) {
        if (s->typ == 0) {
            P.zustand = Z_LEER;
        } else if (s->typ >= 0x10 && !cdda(s->typ)) {
            P.zustand = Z_FALSCH;
        } else if (cdda(s->typ) && (int)(ms - t_laden) >= 0) {
            memset(toc, 0, sizeof(toc));
            P.anzahl = hw_toc(toc) ? toc_lesen(toc, P.t) : 0;
            if (P.anzahl)
                spiele(P.t[0].start); /* wie ein Autoradio: gleich losspielen */
            else
                t_laden = ms + 1000;
        }
        return;
    }
    if (P.zustand < Z_STOPP) {
        return;
    }

    if (P.zeige_wdh && (int)(ms - t_wdh) >= 0)
        P.zeige_wdh = 0;

    /* Position und Ende */
    if (P.zustand == Z_SPIELT && !warten && s->seq == seq) {
        P.pos = s->lbn;
        titel_aus_pos();
        if (!s->aktiv && s->fertig) {
            int aus_fehler = s->fertig == 2;
            if (aus_fehler) {
                stopp();
                P.fehler = 1;
            } else if (P.wdh == W_EINER) {
                /* P.pos steht genau auf dem Ende: das gehoert zum Folgetitel */
                int i;
                for (i = 0; i < P.anzahl && P.t[i].ende != P.pos; i++) {}
                spiele(P.t[i < P.anzahl ? i : P.akt].start);
            } else if (P.pos < P.t[P.anzahl - 1].start) {
                spiele(P.t[P.akt].start); /* hinter einem Datentitel weiter */
            } else if (P.wdh == W_ALLE) {
                spiele(P.t[0].start);
            } else {
                stopp();
            }
        }
    }

    if (k & T_WDH) {
        P.wdh = (P.wdh + 1) % 3;
        P.zeige_wdh = 1;
        t_wdh = ms + 1500;
        if (P.zustand == Z_SPIELT && !warten && bereich(P.akt) != bis_jetzt)
            spiele(P.pos); /* nur wenn sich der Endpunkt wirklich aendert */
    }
    if (k & T_VOR) {
        if (P.akt + 1 < P.anzahl)
            gehe(P.t[P.akt + 1].start, ms);
        else if (P.wdh == W_ALLE)
            gehe(P.t[0].start, ms);
    }
    if (k & T_ZURUECK) {
        if (P.pos - P.t[P.akt].start > 3 * 75 || P.akt == 0)
            gehe(P.t[P.akt].start, ms);
        else
            gehe(P.t[P.akt - 1].start, ms);
    }
    if (k & T_VOR10) {
        int z = P.pos + 750;
        if (z < P.t[P.akt].ende)
            gehe(z, ms);
        else if (P.akt + 1 < P.anzahl)
            gehe(P.t[P.akt + 1].start, ms);
    }
    if (k & T_ZUR10) {
        int z = P.pos - 750;
        gehe(z > P.t[P.akt].start ? z : P.t[P.akt].start, ms);
    }
    if (k & T_STOP)
        stopp();
    if (k & T_PLAY) {
        if (P.zustand == Z_SPIELT) {
            seq = hw_pause();
            P.zustand = Z_PAUSE;
            warten = 0;
            t_pause = ms;
        } else if (P.zustand == Z_PAUSE) {
            /* 1/3 s zurueck: der DAC braucht einen Moment zum Einrasten */
            int z = P.pos - 25;
            spiele(z > P.t[P.akt].start ? z : P.t[P.akt].start);
        } else {
            spiele(P.pos);
        }
    }
    if (warten && (int)(ms - t_ziel) >= 0)
        spiele(P.pos);
    /* Nach drei Minuten Pause den Motor abstellen, die Stelle bleibt gemerkt */
    if (P.zustand == Z_PAUSE && t_pause && ms - t_pause > 180000) {
        hw_stop();
        t_pause = 0;
    }
}

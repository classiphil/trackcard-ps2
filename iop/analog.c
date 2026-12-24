#include "analog.h"
#include "filter.h"

#define SEKTOR 588
#define VORLAUF_BLOECKE 13
#define ERSTFUELLUNG 2588 /* Eingangswerte fuer die ersten 11 Bloecke */
#define BAND (3 * SEKTOR / 2)

void ana_neu(ana_t *z)
{
    static unsigned int start = 10 * SEKTOR;
    if (z->bereit == 2 && start < 40 * SEKTOR) /* nach Aussetzer: mehr Vorrat */
        start += 6 * SEKTOR;
    z->start = start;
    z->phase = 0;
    z->mittel = 0;
    z->korr = 0;
    z->laeuft = 0;
    z->bereit = 0;
}

static inline short grenze(int v)
{
    v >>= 14;
    return v > 32767 ? 32767 : v < -32768 ? -32768 : v;
}

/* Ein Wort im Ring = links (unten) und rechts (oben): spart Speicherzugriffe */
static void block(ana_t *z, short *aus, const unsigned int *ring, unsigned int laenge)
{
    unsigned int i = z->rp % laenge, phase = z->phase, n, rand[16], k;
    for (n = 0; n < 256; n++) {
        const unsigned int *e = ring + i;
        const short *c = filter[phase];
        int l = 0, r = 0;
        if (i + 8 > laenge) { /* ueber das Ringende hinweg */
            for (k = 0; k < 8; k++)
                rand[k] = ring[(i + k) % laenge];
            e = rand;
        }
#define T(k) { int w = e[k], f = c[k]; l += (short)w * f; r += (w >> 16) * f; }
        T(0) T(1) T(2) T(3) T(4) T(5) T(6) T(7)
        aus[n] = grenze(l);
        aus[n + 256] = grenze(r);
        phase += F_SCHRITT;
        if ((n & 15) == 0)
            phase += z->korr;
        if (phase >= F_PHASEN) {
            phase -= F_PHASEN;
            z->rp++;
            if (++i == laenge)
                i = 0;
        }
    }
    z->phase = phase;
}

int ana_fuellen(ana_t *z, short aus[][512], const unsigned int *ring, unsigned int laenge,
                unsigned int (*da)(void), int (*spielt)(void))
{
    int abstand, ziel;
    if (!z->bereit) {
        z->bereit = 1;
    }
    if (!z->laeuft) {
        if ((int)(da() - z->rp) < (int)z->start)
            return 0;
        z->w = (spielt() + 2) % ANA_BLOECKE;
        z->mittel = (z->start - ERSTFUELLUNG) * 16;
        z->laeuft = 1;
    }
    ziel = z->start - ERSTFUELLUNG;
    for (;;) {
        int vorrat = da() - z->rp, k;
        abstand = (z->w - spielt()) & (ANA_BLOECKE - 1);
        if (abstand < 1 || abstand > VORLAUF_BLOECKE) { /* ueberholt */
            for (k = 0; k < ANA_BLOECKE * 512; k++)
                aus[0][k] = 0;
            z->bereit = 2;
            ana_neu(z);
            z->bereit = 1;
            return 1;
        }
        if (abstand == VORLAUF_BLOECKE || vorrat < 260)
            return 0;
        if (vorrat > ziel + ERSTFUELLUNG + 30 * SEKTOR) { /* weit zurueckgefallen */
            z->rp += vorrat - ziel;
            z->mittel = ziel * 16;
            return 1;
        }
        block(z, aus[z->w], ring, laenge);
        z->w = (z->w + 1) & (ANA_BLOECKE - 1);
        if (abstand < VORLAUF_BLOECKE - 2)
            continue; /* waehrend des Auffuellens nicht mitteln */
        /* Laufen CD und Soundchip nicht exakt gleich, das Tempo um 0,04 % aendern */
        z->mittel += (vorrat * 16 - z->mittel) / 64;
        if (z->mittel > (ziel + BAND) * 16)
            z->korr = 1;
        else if (z->mittel < (ziel - BAND) * 16)
            z->korr = -1;
        else if ((z->korr > 0 && z->mittel < ziel * 16) || (z->korr < 0 && z->mittel > ziel * 16))
            z->korr = 0;
    }
}

/* Leselogik: haelt den CD-DSP in Echtzeit am Laufen. Die Tondaten gehen
 * direkt vom DSP auf die Optikbuchse, der Datenstrom hier speist nur den
 * Analogton (analog.c) und wird sonst verworfen.
 * Alle Hardwarezugriffe laufen ueber hw_*, damit die Logik am PC testbar ist. */
#include "engine.h"

volatile cdo_status_t st;
static volatile unsigned int soll_seq, soll_lbn, soll_ende, soll_was, soll_vor; /* was: 0 nichts, 1 play, 2 pause, 3 stop */
unsigned int eng_blocksekt = 16;

#define CHUNK 16
#define STILLSTAND_MS 9000

void eng_befehl(unsigned int was, unsigned int lbn, unsigned int ende, unsigned int vorlauf)
{
    int s = hw_sperren();
    soll_was = was;
    soll_lbn = lbn;
    soll_ende = ende;
    soll_vor = vorlauf <= lbn ? vorlauf : 0;
    soll_seq++;
    st.seq = soll_seq;
    st.aktiv = was == 1;
    st.fertig = 0;
    if (was == 1)
        st.lbn = lbn;
    hw_entsperren(s);
}

static int bereit_warten(unsigned int ms)
{
    unsigned int t;
    for (t = 0; t < ms; t += 2) {
        if (hw_bereit())
            return 1;
        hw_warte_ms(2);
    }
    return hw_bereit();
}

/* Beim Anhalten wiederholt der DSP seinen letzten Pufferinhalt endlos.
 * Deshalb: erst stumm, dann abbrechen; laut erst, wenn neue Daten laufen. */
static void abbrechen(void)
{
    hw_stumm(1);
    if (!hw_bereit())
        hw_abbruch();
    hw_dma_stop();
    bereit_warten(4000);
}

/* Liest [lbn, ende) mit einem Befehl. 1 = Ende erreicht, 0 = neuer Auftrag,
 * -1 = Fehler/Stillstand (st.lbn zeigt, wie weit wir kamen) */
static int lesen(unsigned int seq, unsigned int lbn, unsigned int ende, unsigned int chunk, unsigned int vor)
{
    unsigned int rest, im_dma, laut = 0, still = 0, letzter = ~0u, t;
    unsigned int ziel = lbn;

    hw_stumm(1);
    lbn -= vor;
    rest = ende - lbn;
    if (!bereit_warten(8000)) {
        abbrechen();
        return -1;
    }
    /* Erstes Stueck klein halten, damit wir den Musikbeginn sofort merken */
    im_dma = vor + 1 < rest ? vor + 1 : rest;
    hw_dma_start(im_dma, 1); /* beginnt am Anfang des Ringpuffers */
    hw_lesen(lbn, rest);
    /* Der Befehl braucht einen Moment, bis das Laufwerk "beschaeftigt" meldet */
    for (t = 0; t < 40 && hw_bereit() && !hw_dma_fertig(); t++)
        hw_warte_ms(1);

    for (;;) {
        unsigned int offen;
        if (seq != soll_seq) {
            abbrechen();
            return 0;
        }
        if (hw_dma_fertig()) {
            lbn += im_dma;
            rest -= im_dma;
            if (lbn >= ziel)
                st.lbn = lbn;
            if (!laut && rest) {
                hw_stumm(0);
                laut = 1;
            }
            if (!rest) {
                hw_stumm(1);
                if (!bereit_warten(2000))
                    abbrechen();
                return 1;
            }
            im_dma = rest < chunk ? rest : chunk;
            if (im_dma > hw_dma_platz()) /* nicht ueber das Ringende hinaus */
                im_dma = hw_dma_platz();
            hw_dma_start(im_dma, 0);
            still = 0;
            letzter = ~0u;
            continue;
        }
        offen = hw_dma_rest();
        if (offen <= im_dma)
            st.lbn = lbn + (im_dma - offen) > ziel ? lbn + (im_dma - offen) : ziel;
        if (offen != letzter) {
            letzter = offen;
            still = 0;
        }
        if (hw_bereit()) {
            /* Befehl vorzeitig zu Ende; dem DMA noch kurz Zeit geben */
            hw_warte_ms(4);
            if (hw_dma_fertig())
                continue;
            hw_stumm(1);
            st.fehler = hw_fehler();
            hw_dma_stop();
            return -1;
        }
        if (still > STILLSTAND_MS) {
            st.fehler = 0x1FF;
            abbrechen();
            return -1;
        }
        hw_warte_ms(2);
        still += 2;
    }
}

void eng_schritt(void)
{
    static unsigned int erledigt;
    unsigned int seq, lbn, ende, was, vor, pleiten = 0;
    int s = hw_sperren();
    seq = soll_seq; lbn = soll_lbn; ende = soll_ende; was = soll_was; vor = soll_vor;
    hw_entsperren(s);

    st.typ = hw_typ();
    st.laufwerk = hw_laufwerk();
    if (seq == erledigt) {
        hw_warte_ms(5);
        return;
    }
    erledigt = seq;
    if (was == 3 || was == 2) {
        if (was == 3 && bereit_warten(4000))
            hw_motor_aus();
        return;
    }
    while (lbn < ende && seq == soll_seq) {
        unsigned int bis = ende, start = lbn;
        int r;
        if (st.modus && ende - lbn > eng_blocksekt)
            bis = lbn + eng_blocksekt;
        r = lesen(seq, lbn, bis, st.modus ? eng_blocksekt : CHUNK, vor);
        vor = 0;
        if (r == 0)
            return;
        if (seq != soll_seq)
            return;
        lbn = st.lbn;
        if (r > 0) {
            lbn = bis;
            pleiten = 0;
            continue;
        }
        st.neustarts++;
        st.typ = hw_typ();
        st.laufwerk = hw_laufwerk();
        if (st.typ < 0x10) /* Disc weg: aufhoeren */
            break;
        pleiten = lbn > start + 75 ? 1 : pleiten + 1;
        if (pleiten == 3) {
            /* Durchgehendes Lesen kommt gar nicht erst in Gang: Reservemodus.
             * Nach echter Lesestelle dagegen eine Sekunde ueberspringen. */
            if (!st.modus && lbn == start && st.fehler == 0x1FF)
                st.modus = 1;
            else
                lbn += 75;
        } else if (pleiten > 8) {
            break;
        } else if (pleiten > 3) {
            lbn += 75 * pleiten;
        }
        hw_warte_ms(50);
    }
    s = hw_sperren();
    if (seq == soll_seq) {
        st.aktiv = 0;
        st.fertig = lbn >= ende ? 1 : 2;
    }
    hw_entsperren(s);
}

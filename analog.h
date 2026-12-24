#ifndef ANALOG_H
#define ANALOG_H
/* Umrechnung 44,1 -> 48 kHz fuer den Analogausgang, ohne Hardwarezugriffe */
#define ANA_BLOECKE 16   /* je 256 Abtastwerte = 5,3 ms */
#define ANA_MIN_RING 64  /* Sektoren */
typedef struct {
    unsigned int rp;     /* naechster Eingangswert, gezaehlt ab Beginn des Lesebefehls */
    unsigned int phase;  /* 0..159 */
    unsigned int start;  /* Vorrat vor dem Loslaufen, waechst nach Aussetzern */
    int mittel;          /* gemittelter Vorrat * 16 */
    int korr;            /* -1/0/+1: Tempo minimal anpassen */
    int w;               /* naechster zu schreibender Block */
    int bereit, laeuft;
} ana_t;
void ana_neu(ana_t *z);
/* Fuellt freie Bloecke (256 links, dann 256 rechts). 1 = es gab einen Aussetzer */
int ana_fuellen(ana_t *z, short aus[][512], const unsigned int *ring, unsigned int ringlaenge,
                unsigned int (*da)(void), int (*spielt)(void));
#endif

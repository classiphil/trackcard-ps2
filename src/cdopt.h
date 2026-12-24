#ifndef CDOPT_H
#define CDOPT_H
/* devctl-Befehle an "cdo:" */
#define CDO_INIT   1 /* -> Sektoren pro Block (Reservemodus) oder <0 */
#define CDO_WEG    2 /* arg[0]: 1 = CD-Chip direkt auf Optik, 0 = normal */
#define CDO_PLAY   3 /* arg[0] = erster Sektor, arg[1] = Ende (exklusiv), arg[2] = Vorlauf in Sektoren (stumm) */
#define CDO_PAUSE  4 /* Lesen abbrechen, Disc dreht weiter */
#define CDO_STOP   5 /* Lesen abbrechen, Motor aus */
#define CDO_STATUS 6 /* buf: cdo_status_t */
#define CDO_MODUS  7 /* arg[0]: 0 = durchgehend, 1 = Bloecke */
#define CDO_ANALOG 9 /* arg[0]: 1 = Musik zusaetzlich auf 48 kHz umrechnen und analog ausgeben */
typedef struct {
    unsigned int seq;      /* zaehlt mit jedem PLAY/PAUSE/STOP hoch */
    unsigned int aktiv;    /* 1 = spielt */
    unsigned int fertig;   /* 1 = Ende des Bereichs erreicht */
    unsigned int lbn;      /* aktueller Sektor */
    unsigned int modus;    /* 0 = durchgehend, 1 = Bloecke */
    unsigned int neustarts, fehler; /* Lesewiederholungen, letzter Fehlercode */
    unsigned int typ, laufwerk;     /* Disc-Typ, Laufwerksstatus */
    unsigned int analog, ana_luecken; /* Analogton an, Aussetzer dabei */
} cdo_status_t;
#endif

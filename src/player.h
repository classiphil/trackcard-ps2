#ifndef PLAYER_H
#define PLAYER_H
#include "cdopt.h"
enum { T_PLAY = 1, T_STOP = 2, T_VOR = 4, T_ZURUECK = 8, T_VOR10 = 16, T_ZUR10 = 32, T_WDH = 64 };
enum { Z_LEER, Z_LADEN, Z_FALSCH, Z_STOPP, Z_SPIELT, Z_PAUSE };
enum { W_AUS, W_ALLE, W_EINER };
typedef struct { int nr, start, ende; } titel_t;
typedef struct {
    int zustand, anzahl, akt, wdh;
    int pos;          /* Sektor */
    titel_t t[99];
    int zeige_wdh;    /* kurz nach dem Umschalten der Wiederholung */
    int fehler;       /* 1 = Wiedergabe wegen Lesefehlern beendet */
} player_t;
extern player_t P;
int toc_lesen(const unsigned char *toc, titel_t *t);
void player_schritt(int tasten, const cdo_status_t *s, unsigned int ms);
/* vom Hauptprogramm bzw. Test bereitgestellt */
unsigned int hw_play(int von, int bis, int vorlauf); /* -> seq */
unsigned int hw_pause(void);
unsigned int hw_stop(void);
int hw_toc(unsigned char *toc); /* 1 = ok */
#endif

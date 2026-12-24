#ifndef UI_H
#define UI_H
#include "player.h"
enum { S_DE, S_EN };
typedef struct {
    int sprache, dunkel, gedimmt;
    int karte;            /* 1 = Karte mit Textanzeige gefunden */
    unsigned int ms;      /* laufende Zeit */
    unsigned int hinweis_bis;
    char hinweis[48];
    int zeit;             /* 0 = Titelzeit, 1 = Rest Titel, 2 = Rest CD */
    unsigned int zeit_bis; /* so lange zeigt die Karte, was gewaehlt wurde */
    float winkel;
} ui_t;
extern ui_t UI;
void ui_zeichnen(const cdo_status_t *s);
void ui_zeit_weiter(void); /* naechste Zeitart */
int ui_zeit_sekunden(int art);
void ui_hinweis(const char *text);
void ui_kartentext(char *ziel, int gross); /* Text fuer das Kartendisplay */
const char *ui_wort(int de_en_index);
enum { W_WDH_AUS, W_WDH_ALLE, W_WDH_EINS, W_LES_DURCH, W_LES_BLOCK, W_ANA_AN, W_ANA_AUS };
#endif

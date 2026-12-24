#ifndef ENGINE_H
#define ENGINE_H
#include "cdopt.h"
extern volatile cdo_status_t st;
extern unsigned int eng_blocksekt;
void eng_befehl(unsigned int was, unsigned int lbn, unsigned int ende, unsigned int vorlauf);
void eng_schritt(void);
int hw_sperren(void);
void hw_entsperren(int s);
void hw_warte_ms(unsigned int ms);
int hw_bereit(void);
int hw_fehler(void);
int hw_typ(void);
int hw_laufwerk(void);
void hw_abbruch(void);
void hw_lesen(unsigned int lbn, unsigned int sektoren);
void hw_dma_start(unsigned int sektoren, int neu); /* neu: vor einem Befehl */
unsigned int hw_dma_platz(void); /* Sektoren bis zum Ende des Ringpuffers */
void hw_dma_stop(void);
int hw_dma_fertig(void);
unsigned int hw_dma_rest(void); /* noch offene Sektoren, aufgerundet */
void hw_motor_aus(void);
void hw_stumm(int an);
#endif

/* Simuliertes Laufwerk: 1 Sektor = 13,33 ms, Zeit laeuft nur in hw_warte_ms */
#include <assert.h>
#include <stdio.h>
#include "engine.h"
static double jetzt, puffer_s; static int busy, dma, drest; static unsigned pos, rest; static double seek;
static int fehlstelle = -1, fehl_n, haenger, typ = 0xFD, motor = 1, tot; static double luecke_max, voll_seit; static int ueberlauf, befehle;
static int stumm=1,umsch,falsch,falsch_max;static double stream_seit=-1,spaet_max;static unsigned bcr; static void (*haken)(void);
int hw_sperren(void){return 0;} void hw_entsperren(int s){(void)s;}
static void tick(void){ /* 1 ms */
  jetzt+=1; if(!busy) goto d;
  if(tot) goto d;
  if(seek>0){seek-=1; goto d;}
  static double phase; phase+=1/13.3333;
  if(phase>=1){phase-=1;
    if((int)pos==fehlstelle&&fehl_n>0){fehl_n--;busy=0;goto d;}
    if(rest){ if(puffer_s>=8){ueberlauf++;} else {puffer_s++;pos++;rest--;} } }
 d: while(dma&&bcr&&puffer_s>=1){puffer_s--;bcr--;} if(dma&&!bcr)dma=0;
  if(busy&&!tot&&!rest&&puffer_s<1&&!dma)busy=0; (void)drest;(void)luecke_max;(void)voll_seit;}
static void pruefe(void){/* laut nur, wenn wirklich neue Daten laufen */ if(!stumm&&!(busy&&seek<=0&&!tot)){if(++falsch>falsch_max)falsch_max=falsch;}else falsch=0;if(busy&&seek<=0){if(stream_seit<0)stream_seit=jetzt;}else stream_seit=-1;}
void hw_warte_ms(unsigned m){while(m--){tick();pruefe();} if(haken)haken();}
int hw_bereit(void){return !busy;} int hw_fehler(void){return 0x30;} int hw_typ(void){return typ;} int hw_laufwerk(void){return 6;}
void hw_abbruch(void){assert(stumm);busy=0;puffer_s=0;} void hw_lesen(unsigned l,unsigned n){assert(!busy);busy=1;pos=l;rest=n;seek=300;puffer_s=0;befehle++; if(haenger&&!st.modus)tot=1; else tot=0;}
static unsigned ringp; unsigned hw_dma_platz(void){return eng_blocksekt-ringp;}
void hw_dma_start(unsigned n,int neu){if(neu)ringp=0;assert(ringp+n<=eng_blocksekt);ringp=(ringp+n)%eng_blocksekt;assert(n&&n*49<65536);bcr=n;dma=1;} void hw_dma_stop(void){dma=0;} int hw_dma_fertig(void){return !dma;} unsigned hw_dma_rest(void){return bcr;}
void hw_motor_aus(void){motor=0;}
void hw_stumm(int an){if(an!=stumm){umsch++;stumm=an;if(!an){double d=jetzt-stream_seit;if(d>spaet_max)spaet_max=d;}}}
#define VOR 3
static double t_bef; static unsigned nbef;
static void h_skip(void){ if(nbef==0&&jetzt-t_bef>5000){nbef=1;eng_befehl(1,50000,50200,VOR);} }
static void h_pause(void){ if(nbef==0&&jetzt-t_bef>5000){nbef=1;eng_befehl(2,0,0,VOR);} }
static unsigned vor; static void h_mono(void){assert(st.lbn>=vor);vor=st.lbn;}
int main(void){
  eng_blocksekt=440;
  /* 1: ganze CD, ein Befehl, nie Ueberlauf, Echtzeit */
  haken=h_mono; eng_befehl(1,0,330000,VOR);eng_schritt(); assert(umsch==2&&st.fertig==1&&!st.aktiv&&st.lbn==330000&&befehle==1&&ueberlauf==0&&st.neustarts==0);
  printf("ganze CD: %.1f min, Befehle %d, Abweichung %.0f ms\n",jetzt/60000,befehle,jetzt-330000*13.3333);
  /* 2: Sprung mitten drin */
  haken=h_skip;nbef=0;t_bef=jetzt;eng_befehl(1,100,300000,VOR);eng_schritt();assert(st.aktiv);eng_schritt();assert(st.lbn==50200&&st.fertig==1);
  /* 3: Pause haelt Position */
  haken=h_pause;nbef=0;t_bef=jetzt;eng_befehl(1,1000,300000,VOR);eng_schritt();unsigned p=st.lbn;assert(p>1300&&p<1420&&!st.aktiv&&!busy);eng_schritt();assert(st.lbn==p&&motor==1);
  /* 4: Stopp */ haken=0;eng_befehl(3,0,0,VOR);eng_schritt();assert(motor==0);
  /* 5: voruebergehender Lesefehler: setzt dort fort */
  fehlstelle=2000;fehl_n=2;st.neustarts=0;eng_befehl(1,1500,3000,VOR);eng_schritt();assert(st.fertig==1&&st.lbn==3000&&st.neustarts==2&&st.modus==0);
  /* 6: dauerhafte Fehlstelle: wird uebersprungen */
  fehl_n=1000;eng_befehl(1,1500,3000,VOR);eng_schritt();assert(st.fertig==1&&st.modus==0);
  fehlstelle=-1;
  /* 7: durchgehendes Lesen startet nie -> Reservemodus */
  haenger=1;eng_befehl(1,500,3000,VOR);eng_schritt();assert(st.modus==1&&st.fertig==1&&st.lbn==3000);haenger=0;
  /* 8: Disc entnommen */ st.modus=0;typ=0;fehlstelle=700;fehl_n=9;eng_befehl(1,500,3000,VOR);eng_schritt();assert(st.fertig==2&&!st.aktiv);
  printf("Schleife hoerbar max %d ms, Freigabe max %.0f ms nach Datenbeginn, Umschaltungen %d\n",falsch_max,spaet_max,umsch);assert(falsch_max<=8&&spaet_max<=70&&stumm);puts("Leselogik ok");}

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "player.h"
#include "ui.h"
static unsigned char T[2128]; static cdo_status_t S; static int von,bis,plays,pausen,stops; static unsigned ms;
static int B(int v){return v/10*16+v%10;} static void put(unsigned char*p,int s){s+=150;p[0]=B(s/4500);p[1]=B(s/75%60);p[2]=B(s%75);}
static int vl;unsigned hw_play(int a,int b,int v){vl=v;assert(b>a&&a-v>=0);von=a;bis=b;plays++;S.seq++;S.aktiv=1;S.fertig=0;S.lbn=a;return S.seq;}
unsigned hw_pause(void){pausen++;S.aktiv=0;S.fertig=0;return ++S.seq;} unsigned hw_stop(void){stops++;S.aktiv=0;S.fertig=0;return ++S.seq;}
int hw_toc(unsigned char*t){memcpy(t,T,2064);return 1;}
static void mk(int n,const int*st,const int*d,int aus){memset(T,0,sizeof T);T[7]=1;T[17]=B(n);put(T+27,aus);for(int i=0;i<n;i++){T[30+10*i]=d[i]?0x41:1;put(T+37+10*i,st[i]);}}
static void lauf(int k,int dauer){player_schritt(k,&S,ms);for(int i=0;i<dauer;i+=20){ms+=20;static int f;f+=3;if(!S.aktiv)f=0;while(f>=2&&S.aktiv){f-=2;if((int)S.lbn<bis)S.lbn++;if((int)S.lbn==bis){S.aktiv=0;S.fertig=1;}}player_schritt(0,&S,ms);}}
static void is(const char*t){char K[40];ui_kartentext(K,0);if(strcmp(K,t)){fprintf(stderr,"soll [%s] ist [%s] ms %u\n",t,K,ms);assert(0);}}
int main(void){int st[]={0,15000,30000,60000},a[]={0,0,0,0},x[]={0,0,0,1},m[]={1,0,0,0};
 titel_t t[99]; mk(4,st,x,80000);assert(toc_lesen(T,t)==3&&t[2].ende==60000-11400); mk(4,st,m,80000);assert(toc_lesen(T,t)==3&&t[0].nr==2);
 mk(4,st,a,80000); lauf(0,100);is("KEINE CD\n--:--"); S.typ=1;lauf(0,1000);is("LESE CD\n--:--"); S.typ=0xFD;lauf(0,10020);
 assert(P.zustand==Z_SPIELT&&von==0&&bis==80000&&plays==1);is("TITEL 01\n00:10");
 lauf(0,190000+1500);is("TITEL 02\n00:01");assert(plays==1); /* Titelwechsel ohne neuen Befehl */
 lauf(T_PLAY,1000);is("PAUSE 02\n00:01");int p=P.pos;lauf(T_PLAY,0);assert(von==p-25);
 lauf(T_VOR,100);lauf(T_VOR,100);is("TITEL 04\n00:00");int q=plays;lauf(0,400);assert(plays==q+1&&von==60000); /* zwei Tastendruecke, ein Sprung */
 lauf(T_VOR,500);assert(P.akt==3); lauf(T_ZURUECK,500);assert(P.akt==2); lauf(0,5000);lauf(T_ZURUECK,500);assert(P.akt==2&&von==30000);
 lauf(T_VOR10,500);assert(von>=30750);lauf(T_ZUR10,500);assert(von>=30000&&von<30200);
 q=plays;lauf(T_WDH,100);is("WDH ALLE\n00:00");assert(plays==q);lauf(0,1600);is("TITEL 03\n00:02");lauf(T_WDH,100);assert(P.wdh==W_EINER&&bis==60000);q=plays;lauf(0,402000);assert(plays==q+1&&von==30000&&P.akt==2);
 lauf(T_WDH,50);assert(P.wdh==0&&bis==80000);lauf(T_VOR,1000);lauf(0,268000);assert(P.zustand==Z_STOPP&&stops==1);is("4 TITEL\n17:46");
 lauf(T_PLAY,0);assert(von==0);lauf(T_WDH,0);lauf(0,1068000+500);assert(P.zustand==Z_SPIELT&&von==0); /* alles wiederholen */
 lauf(T_PLAY,0);q=stops;lauf(0,181000);assert(stops==q+1&&P.zustand==Z_PAUSE);p=P.pos;lauf(T_PLAY,0);assert(von==p-25);
 S.aktiv=0;S.fertig=2;lauf(0,20);assert(P.zustand==Z_STOPP&&P.fehler);
 lauf(T_VOR,20);is("TITEL 02\n00:00");lauf(T_PLAY,0);assert(von==15000);
 S.typ=0;lauf(0,20);is("KEINE CD\n--:--");S.typ=0x12;lauf(0,60);is("DATEN-CD\n--:--");lauf(T_PLAY|T_VOR,60);S.typ=0;lauf(0,40);S.typ=0xFD;lauf(0,700);assert(P.zustand==Z_SPIELT&&P.akt==0);
 /* Zeitarten */
 { char K[40]; memset(&P,0,sizeof P); P.zustand=Z_SPIELT; P.anzahl=2; P.t[0]=(titel_t){1,0,75*200}; P.t[1]=(titel_t){2,75*200,75*500}; P.pos=75*230; P.akt=1; UI.ms=10000;
 ui_kartentext(K,0); assert(!strcmp(K,"TITEL 02\n00:30")); ui_zeit_weiter(); ui_kartentext(K,0); assert(!strcmp(K,"REST TITEL\n-04:30"));
 UI.ms+=1600; ui_kartentext(K,0); assert(!strcmp(K,"TITEL 02\n-04:30")); P.pos=75*20; P.akt=0; ui_zeit_weiter(); UI.ms+=1600; ui_kartentext(K,0); assert(!strcmp(K,"TITEL 01\nCD -08:00")); ui_zeit_weiter(); assert(UI.zeit==0); }
 puts("Bedienlogik ok");}

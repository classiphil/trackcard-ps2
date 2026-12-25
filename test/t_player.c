#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "player.h"
#include "ui.h"
static unsigned char T[2128]; static cdo_status_t S; static int from,to,plays,pauses,stops; static unsigned ms;
static int B(int v){return v/10*16+v%10;} static void put(unsigned char*p,int s){s+=150;p[0]=B(s/4500);p[1]=B(s/75%60);p[2]=B(s%75);}
static int vl;unsigned hw_play(int a,int b,int v){vl=v;assert(b>a&&a-v>=0);from=a;to=b;plays++;S.seq++;S.active=1;S.finished=0;S.lbn=a;return S.seq;}
unsigned hw_pause(void){pauses++;S.active=0;S.finished=0;return ++S.seq;} unsigned hw_stop(void){stops++;S.active=0;S.finished=0;return ++S.seq;}
int hw_toc(unsigned char*t){memcpy(t,T,2064);return 1;}
static void mk(int n,const int*st,const int*d,int leadout){memset(T,0,sizeof T);T[7]=1;T[17]=B(n);put(T+27,leadout);for(int i=0;i<n;i++){T[30+10*i]=d[i]?0x41:1;put(T+37+10*i,st[i]);}}
static void run(int k,int duration){player_step(k,&S,ms);for(int i=0;i<duration;i+=20){ms+=20;static int f;f+=3;if(!S.active)f=0;while(f>=2&&S.active){f-=2;if((int)S.lbn<to)S.lbn++;if((int)S.lbn==to){S.active=0;S.finished=1;}}player_step(0,&S,ms);}}
static void is(const char*t){char K[40];ui_card_text(K,0);if(strcmp(K,t)){fprintf(stderr,"expected [%s] got [%s] ms %u\n",t,K,ms);assert(0);}}
int main(void){int st[]={0,15000,30000,60000},a[]={0,0,0,0},x[]={0,0,0,1},m[]={1,0,0,0};
 track_t t[99]; mk(4,st,x,80000);assert(toc_parse(T,t)==3&&t[2].end==60000-11400); mk(4,st,m,80000);assert(toc_parse(T,t)==3&&t[0].number==2);
 mk(4,st,a,80000); run(0,100);is("KEINE CD\n--:--"); S.type=1;run(0,1000);is("LESE CD\n--:--"); S.type=0xFD;run(0,10020);
 assert(P.state==ST_PLAYING&&from==0&&to==80000&&plays==1);is("TITEL 01\n00:10");
 run(0,190000+1500);is("TITEL 02\n00:01");assert(plays==1); /* track change without a new command */
 run(T_PLAY,1000);is("PAUSE 02\n00:01");int p=P.pos;run(T_PLAY,0);assert(from==p-25);
 run(T_NEXT,100);run(T_NEXT,100);is("TITEL 04\n00:00");int q=plays;run(0,400);assert(plays==q+1&&from==60000); /* two key presses, one jump */
 run(T_NEXT,500);assert(P.cur==3); run(T_PREV,500);assert(P.cur==2); run(0,5000);run(T_PREV,500);assert(P.cur==2&&from==30000);
 run(T_FWD10,500);assert(from>=30750);run(T_BACK10,500);assert(from>=30000&&from<30200);
 q=plays;run(T_REPEAT,100);is("WDH ALLE\n00:00");assert(plays==q);run(0,1600);is("TITEL 03\n00:02");run(T_REPEAT,100);assert(P.repeat==R_ONE&&to==60000);q=plays;run(0,402000);assert(plays==q+1&&from==30000&&P.cur==2);
 run(T_REPEAT,50);assert(P.repeat==0&&to==80000);run(T_NEXT,1000);run(0,268000);assert(P.state==ST_STOPPED&&stops==1);is("4 TITEL\n17:46");
 run(T_PLAY,0);assert(from==0);run(T_REPEAT,0);run(0,1068000+500);assert(P.state==ST_PLAYING&&from==0); /* repeat all */
 run(T_PLAY,0);q=stops;run(0,181000);assert(stops==q+1&&P.state==ST_PAUSED);p=P.pos;run(T_PLAY,0);assert(from==p-25);
 S.active=0;S.finished=2;run(0,20);assert(P.state==ST_STOPPED&&P.error);
 run(T_NEXT,20);is("TITEL 02\n00:00");run(T_PLAY,0);assert(from==15000);
 S.type=0;run(0,20);is("KEINE CD\n--:--");S.type=0x12;run(0,60);is("DATEN-CD\n--:--");run(T_PLAY|T_NEXT,60);S.type=0;run(0,40);S.type=0xFD;run(0,700);assert(P.state==ST_PLAYING&&P.cur==0);
 /* kinds of time */
 { char K[40]; memset(&P,0,sizeof P); P.state=ST_PLAYING; P.count=2; P.t[0]=(track_t){1,0,75*200}; P.t[1]=(track_t){2,75*200,75*500}; P.pos=75*230; P.cur=1; UI.ms=10000;
 ui_card_text(K,0); assert(!strcmp(K,"TITEL 02\n00:30")); ui_next_time(); ui_card_text(K,0); assert(!strcmp(K,"REST TITEL\n-04:30"));
 UI.ms+=1600; ui_card_text(K,0); assert(!strcmp(K,"TITEL 02\n-04:30")); P.pos=75*20; P.cur=0; ui_next_time(); UI.ms+=1600; ui_card_text(K,0); assert(!strcmp(K,"TITEL 01\nCD -08:00")); ui_next_time(); assert(UI.time_mode==0); }
 /* upright display */
 { card_lines_t c; UI.time_mode=2; P.state=ST_PLAYING; P.show_repeat=0; P.cur=1; P.pos=75*230; ui_card_lines(&c); assert(!strcmp(c.top,"TITEL")&&!strcmp(c.number,"02")&&!strcmp(c.below,"REST CD")&&!strcmp(c.time,"04:30"));
 P.state=ST_PAUSED; UI.time_mode=0; UI.language=S_EN; ui_card_lines(&c); assert(!strcmp(c.top,"PAUSE")&&!strcmp(c.below,"TIME")&&!strcmp(c.time,"00:30"));
 P.state=ST_STOPPED; P.cur=0; P.pos=0; ui_card_lines(&c); assert(!strcmp(c.number,"2")&&!strcmp(c.below,"TRACKS")&&!strcmp(c.time,"08:20")); P.state=ST_EMPTY; ui_card_lines(&c); assert(!c.number[0]&&!strcmp(c.top,"NO")); UI.language=S_DE; }
 puts("player logic ok");}

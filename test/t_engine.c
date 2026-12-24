/* Simulated drive: 1 sector = 13.33 ms, time only passes in hw_wait_ms */
#include <assert.h>
#include <stdio.h>
#include "engine.h"
static double now, buffered; static int busy, dma, drest; static unsigned pos, remaining; static double seek;
static int bad_spot = -1, bad_n, hang, type = 0xFD, motor = 1, dead; static double gap_max, full_since; static int overflow, commands;
static int muted=1,switches,wrong,wrong_max;static double stream_since=-1,late_max;static unsigned bcr; static void (*hook)(void);
int hw_lock(void){return 0;} void hw_unlock(int s){(void)s;}
static void tick(void){ /* 1 ms */
  now+=1; if(!busy) goto d;
  if(dead) goto d;
  if(seek>0){seek-=1; goto d;}
  static double phase; phase+=1/13.3333;
  if(phase>=1){phase-=1;
    if((int)pos==bad_spot&&bad_n>0){bad_n--;busy=0;goto d;}
    if(remaining){ if(buffered>=8){overflow++;} else {buffered++;pos++;remaining--;} } }
 d: while(dma&&bcr&&buffered>=1){buffered--;bcr--;} if(dma&&!bcr)dma=0;
  if(busy&&!dead&&!remaining&&buffered<1&&!dma)busy=0; (void)drest;(void)gap_max;(void)full_since;}
static void check(void){/* audible only while new data is really running */ if(!muted&&!(busy&&seek<=0&&!dead)){if(++wrong>wrong_max)wrong_max=wrong;}else wrong=0;if(busy&&seek<=0){if(stream_since<0)stream_since=now;}else stream_since=-1;}
void hw_wait_ms(unsigned m){while(m--){tick();check();} if(hook)hook();}
int hw_ready(void){return !busy;} int hw_error(void){return 0x30;} int hw_type(void){return type;} int hw_drive(void){return 6;}
void hw_abort(void){assert(muted);busy=0;buffered=0;} void hw_read(unsigned l,unsigned n){assert(!busy);busy=1;pos=l;remaining=n;seek=300;buffered=0;commands++; if(hang&&!st.mode)dead=1; else dead=0;}
static unsigned ringp; unsigned hw_dma_room(void){return eng_block_sectors-ringp;}
void hw_dma_start(unsigned n,int fresh){if(fresh)ringp=0;assert(ringp+n<=eng_block_sectors);ringp=(ringp+n)%eng_block_sectors;assert(n&&n*49<65536);bcr=n;dma=1;} void hw_dma_stop(void){dma=0;} int hw_dma_done(void){return !dma;} unsigned hw_dma_left(void){return bcr;}
void hw_motor_off(void){motor=0;}
void hw_mute(int on){if(on!=muted){switches++;muted=on;if(!on){double d=now-stream_since;if(d>late_max)late_max=d;}}}
#define PREROLL 3
static double t_cmd; static unsigned n_cmd;
static void h_skip(void){ if(n_cmd==0&&now-t_cmd>5000){n_cmd=1;eng_command(1,50000,50200,PREROLL);} }
static void h_pause(void){ if(n_cmd==0&&now-t_cmd>5000){n_cmd=1;eng_command(2,0,0,PREROLL);} }
static unsigned prev_lbn; static void h_mono(void){assert(st.lbn>=prev_lbn);prev_lbn=st.lbn;}
int main(void){
  eng_block_sectors=440;
  /* 1: whole CD, one command, never an overflow, real time */
  hook=h_mono; eng_command(1,0,330000,PREROLL);eng_step(); assert(switches==2&&st.finished==1&&!st.active&&st.lbn==330000&&commands==1&&overflow==0&&st.restarts==0);
  printf("whole CD: %.1f min, commands %d, deviation %.0f ms\n",now/60000,commands,now-330000*13.3333);
  /* 2: jump in the middle */
  hook=h_skip;n_cmd=0;t_cmd=now;eng_command(1,100,300000,PREROLL);eng_step();assert(st.active);eng_step();assert(st.lbn==50200&&st.finished==1);
  /* 3: pause keeps the position */
  hook=h_pause;n_cmd=0;t_cmd=now;eng_command(1,1000,300000,PREROLL);eng_step();unsigned p=st.lbn;assert(p>1300&&p<1420&&!st.active&&!busy);eng_step();assert(st.lbn==p&&motor==1);
  /* 4: stop */ hook=0;eng_command(3,0,0,PREROLL);eng_step();assert(motor==0);
  /* 5: temporary read error: resumes there */
  bad_spot=2000;bad_n=2;st.restarts=0;eng_command(1,1500,3000,PREROLL);eng_step();assert(st.finished==1&&st.lbn==3000&&st.restarts==2&&st.mode==0);
  /* 6: permanent bad spot: is skipped */
  bad_n=1000;eng_command(1,1500,3000,PREROLL);eng_step();assert(st.finished==1&&st.mode==0);
  bad_spot=-1;
  /* 7: continuous reading never starts -> fallback mode */
  hang=1;eng_command(1,500,3000,PREROLL);eng_step();assert(st.mode==1&&st.finished==1&&st.lbn==3000);hang=0;
  /* 8: disc removed */ st.mode=0;type=0;bad_spot=700;bad_n=9;eng_command(1,500,3000,PREROLL);eng_step();assert(st.finished==2&&!st.active);
  printf("loop audible max %d ms, unmuted max %.0f ms after data start, switches %d\n",wrong_max,late_max,switches);assert(wrong_max<=8&&late_max<=70&&muted);puts("read logic ok");}

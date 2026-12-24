#ifndef PLAYER_H
#define PLAYER_H
#include "cdopt.h"
enum { T_PLAY = 1, T_STOP = 2, T_NEXT = 4, T_PREV = 8, T_FWD10 = 16, T_BACK10 = 32, T_REPEAT = 64 };
enum { ST_EMPTY, ST_LOADING, ST_NOT_AUDIO, ST_STOPPED, ST_PLAYING, ST_PAUSED };
enum { R_OFF, R_ALL, R_ONE };
typedef struct { int number, start, end; } track_t;
typedef struct {
    int state, count, cur, repeat;
    int pos;          /* sector */
    track_t t[99];
    int show_repeat;    /* just after changing the repeat mode */
    int error;       /* 1 = playback stopped by read errors */
} player_t;
extern player_t P;
int toc_parse(const unsigned char *toc, track_t *t);
void player_step(int keys, const cdo_status_t *s, unsigned int ms);
/* provided by the main program or the test */
unsigned int hw_play(int from, int to, int lead_in); /* -> seq */
unsigned int hw_pause(void);
unsigned int hw_stop(void);
int hw_toc(unsigned char *toc); /* 1 = ok */
#endif

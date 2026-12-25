/* Disc ID and saved positions, with a simulated drive and memory card */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "player.h"
#include "resume.h"
static unsigned char T[2128]; static cdo_status_t S; static int from, to, writes; static unsigned ms; static char file[RESUME_FILE];
static int B(int v) { return v / 10 * 16 + v % 10; }
static void put(unsigned char *p, int s) { s += 150; p[0] = B(s / 4500); p[1] = B(s / 75 % 60); p[2] = B(s % 75); }
unsigned hw_play(int a, int b, int v) { (void)v; from = a; to = b; S.active = 1; S.finished = 0; S.lbn = a; return ++S.seq; }
unsigned hw_pause(void) { S.active = 0; S.finished = 0; return ++S.seq; }
unsigned hw_stop(void) { return hw_pause(); }
int hw_toc(unsigned char *t) { memcpy(t, T, 2064); return 1; }
static void cd(int n, const int *start, int data_last, int leadout) { int i; memset(T, 0, sizeof T); T[7] = 1; T[17] = B(n); put(T + 27, leadout); for (i = 0; i < n; i++) { T[30 + 10 * i] = i == n - 1 && data_last ? 0x41 : 1; put(T + 37 + 10 * i, start[i]); } }
static void save(int slot) { if (slot >= 0) { writes++; resume_line(slot, file + slot * RESUME_LINE); } }
static void run(int k, int duration) { int i; player_step(k, &S, ms); save(resume_step(k, ms)); for (i = 0; i < duration; i += 40) { ms += 40; if (S.active && (int)(S.lbn += 3) >= to) { S.lbn = to; S.active = 0; S.finished = 1; } player_step(0, &S, ms); save(resume_step(0, ms)); } }
static void restart(void) { memset(&P, 0, sizeof P); S.type = 0; S.active = 0; run(0, 100); resume_read(file, RESUME_FILE); } /* the list only comes from the file */
int main(void) {
    static const int mb[] = {0, 15213, 32164, 46442, 63264, 80339}, two[] = {0, 20000}, ce[] = {0, 20000, 60000};
    unsigned off[100] = {95462, 150, 15363, 32314, 46592, 63414, 80489}; char id[DISC_ID_SIZE], a[40], b[40]; int i, p;
    disc_id(id, 1, 6, off); assert(!strcmp(id, "49HHV7Eb8UKF3aQiNmu1GR8vKTY-")); /* example from the MusicBrainz documentation */
    cd(6, mb, 0, 95312); toc_id(T, id); assert(!strcmp(id, "49HHV7Eb8UKF3aQiNmu1GR8vKTY-"));
    cd(3, ce, 1, 90000); toc_id(T, a); cd(2, two, 0, 60000 - 11400); toc_id(T, b); assert(!strcmp(a, b)); /* CD Extra: only the audio part counts */
    /* list: 100 CDs, the oldest one makes room */
    resume_read(file, 0); memset(file, ' ', sizeof file);
    for (i = 0; i < 130; i++) { sprintf(a, "%027d-", i); save(resume_put(a, i * 100)); if (i == 60) { sprintf(b, "%027d-", 3); save(resume_put(b, 777)); } }
    resume_read(file, RESUME_FILE); sprintf(a, "%027d-", 3); assert(resume_find(a) == 777); sprintf(a, "%027d-", 30); assert(resume_find(a) == -1); sprintf(a, "%027d-", 31); assert(resume_find(a) == 3100); sprintf(a, "%027d-", 129); assert(resume_find(a) == 12900);
    for (i = 0; i < RESUME_FILE; i += 7) { char bad[RESUME_FILE]; memcpy(bad, file, sizeof bad); bad[i] = i % 3 ? 'x' : 0; resume_read(bad, RESUME_FILE - i % 100); } /* damaged files */
    /* card inserted while running: file and unsaved positions come together */
    memset(file, ' ', sizeof file); resume_read(file, RESUME_FILE); for (i = 0; i < 100; i++) { sprintf(a, "%027d-", i); save(resume_put(a, i)); resume_written(-1); }
    sprintf(a, "%027d-", 50); resume_put(a, 5000); sprintf(b, "%027d-", 200); resume_put(b, 2000); assert(resume_reload(file, RESUME_FILE) == 1);
    assert(resume_find(a) == 5000 && resume_find(b) == 2000); sprintf(a, "%027d-", 0); assert(resume_find(a) == -1); sprintf(a, "%027d-", 1); assert(resume_find(a) == 1); resume_written(-1); assert(resume_reload(file, RESUME_FILE) == 0 && resume_find(b) == -1);
    /* playing */
    memset(file, ' ', sizeof file); resume_read(file, RESUME_FILE); writes = 0; restart();
    cd(6, mb, 0, 95312); S.type = 0xFD; run(0, 1000); assert(from == 0 && P.state == ST_PLAYING);
    run(0, 300000); assert(writes == 9 || writes == 10); p = P.pos; /* every 30 s */
    restart(); S.type = 0xFD; from = -1; run(0, 600); assert(P.state == ST_ASK && from == -1 && P.cur == 1); run(0, 5000); assert(P.state == ST_ASK && P.ask_left == 5); run(T_PLAY, 0); assert(P.state == ST_PLAYING && from <= p && from > p - 32 * 75); /* switched off, answer: continue */
    run(T_NEXT, 5000); run(T_PLAY, 100); p = P.pos; i = writes; run(0, 60000); assert(writes == i); /* pause: written once */
    restart(); S.type = 0xFD; run(0, 600); assert(P.state == ST_ASK); run(0, 10000); assert(P.state == ST_PLAYING && from == p - 25 && P.cur == 2); /* no answer */
    run(0, 7000); p = P.pos; run(T_STOP, 1000); assert(P.pos == 0); restart(); S.type = 0xFD; run(0, 600); run(T_PLAY, 0); assert(from >= p - 30 && from <= p); /* stop */
    run(0, 9000); p = P.pos; S.type = 0; run(0, 500); /* another CD in between */
    cd(2, two, 0, 50000); S.type = 0xFD; run(0, 20000); assert(P.t[1].start == 20000 && P.state == ST_PLAYING); S.type = 0; run(0, 500);
    cd(6, mb, 0, 95312); S.type = 0xFD; run(0, 600); assert(P.state == ST_ASK); S.type = 0; run(0, 500); assert(P.state == ST_EMPTY); S.type = 0xFD; run(0, 600); run(T_PLAY, 0); assert(from >= p - 30 && from <= p); /* CD removed, also while asking */
    p = P.pos; save(resume_exit()); restart(); S.type = 0xFD; run(0, 600); run(T_PLAY, 0); assert(from == p - 25); /* START */
    restart(); S.type = 0xFD; run(0, 600); run(T_NEXT | T_REPEAT, 40); assert(P.state == ST_ASK); run(T_RESTART, 0); assert(P.state == ST_PLAYING && from == 0); run(0, 60000); p = P.pos; restart(); S.type = 0xFD; run(0, 600); run(T_PLAY, 0); assert(from > p - 32 * 75 && from <= p); /* from the beginning */
    run(0, 1400000); assert(P.state == ST_STOPPED); restart(); S.type = 0xFD; run(0, 600); assert(from == 0 && P.state == ST_PLAYING); /* played to the end */
    puts("disc id and positions ok"); return 0; }

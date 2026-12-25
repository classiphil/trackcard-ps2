#include "player.h"
#include <string.h>
#include "resume.h"

player_t P;
#define ASK_MS 10000
static unsigned int seq, t_jump, t_load, t_pause, t_ask;
static unsigned int t_repeat;
static int current_end;
static int jump_pending; /* jump requested, done after a short pause in key presses */

static int bcd(int v) { return (v >> 4) * 10 + (v & 15); }
static int msf(const unsigned char *p) { return (bcd(p[0]) * 60 + bcd(p[1])) * 75 + bcd(p[2]) - 150; }

int toc_parse(const unsigned char *toc, track_t *t)
{
    int first = bcd(toc[7]), last = bcd(toc[17]), leadout = msf(toc + 27), i, n = 0;
    int n_tracks = last - first + 1;
    if (first < 1 || last > 99 || n_tracks < 1 || leadout <= 0)
        return 0;
    for (i = 0; i < n_tracks; i++) {
        const unsigned char *e = toc + 30 + 10 * i;
        int start = msf(e + 7), end = i + 1 < n_tracks ? msf(e + 17) : leadout;
        if (e[0] & 0x40)
            continue; /* data track */
        if (i + 1 < n_tracks && (e[10] & 0x40) && i + 2 == n_tracks && end - start > 11400)
            end -= 11400; /* CD Extra: gap before the data session */
        if (end <= start || start < 0)
            continue;
        t[n].number = first + i;
        t[n].start = start;
        t[n].end = end;
        n++;
    }
    return n;
}

/* Data tracks at the end do not count, as in CD Extra */
void toc_id(const unsigned char *toc, char *id)
{
    unsigned int offsets[100] = {0};
    int first = bcd(toc[7]), last = bcd(toc[17]), i;
    offsets[0] = msf(toc + 27) + 150;
    while (last > first && (toc[30 + 10 * (last - first)] & 0x40)) {
        offsets[0] = msf(toc + 37 + 10 * (last - first)) + 150 - 11400;
        last--;
    }
    for (i = first; i <= last; i++)
        offsets[i] = msf(toc + 37 + 10 * (i - first)) + 150;
    disc_id(id, first, last, offsets);
}

/* Where playback of this CD ended last time, or -1. Not right at the start or the end */
static int last_position(void)
{
    int pos = resume_find(P.id) - 25, i;
    for (i = 0; i < P.count; i++)
        if (pos >= P.t[i].start && pos < P.t[i].end && pos > P.t[0].start + 10 * 75 && pos < P.t[P.count - 1].end - 10 * 75)
            return pos;
    return -1;
}

/* End of the continuous audio range starting at track i */
static int range_end(int i)
{
    if (P.repeat == R_ONE)
        return P.t[i].end;
    while (i + 1 < P.count && P.t[i + 1].start == P.t[i].end)
        i++;
    return P.t[i].end;
}

static void track_from_pos(void)
{
    int i;
    for (i = 0; i < P.count; i++)
        if (P.pos < P.t[i].end)
            break;
    P.cur = i < P.count ? i : P.count - 1;
}

static void play_from(int pos)
{
    int preroll;
    P.pos = pos;
    track_from_pos();
    /* 40 ms lead-in (muted), but never into a data track */
    preroll = pos - 3 >= P.t[P.cur].start || (P.cur > 0 && P.t[P.cur - 1].end == P.t[P.cur].start) ? 3 : 0;
    seq = hw_play(pos, range_end(P.cur), preroll);
    current_end = range_end(P.cur);
    P.state = ST_PLAYING;
    P.error = 0;
    jump_pending = 0;
}

static void go_to(int pos, unsigned int ms)
{
    P.pos = pos;
    track_from_pos();
    if (P.state == ST_PLAYING) {
        jump_pending = 1;
        t_jump = ms + 350;
    }
}

static void stop_playback(void)
{
    seq = hw_stop();
    P.state = ST_STOPPED;
    P.cur = 0;
    P.pos = P.count ? P.t[0].start : 0;
    jump_pending = 0;
}

static int cdda(unsigned int type) { return type == 0xFD || type == 0x11 || type == 0x13; }

void player_step(int k, const cdo_status_t *s, unsigned int ms)
{
    static unsigned char toc[2128] __attribute__((aligned(64)));

    /* Disc removed or changed? */
    if (P.state >= ST_NOT_AUDIO && (s->type < 0x10 || (P.state >= ST_ASK && !cdda(s->type)))) {
        if (P.state >= ST_STOPPED)
            seq = hw_pause();
        P.state = ST_EMPTY;
        P.count = 0;
        jump_pending = 0;
    }
    if (P.state == ST_EMPTY && s->type != 0) {
        P.state = ST_LOADING;
        t_load = ms + 500;
    }
    if (P.state == ST_LOADING) {
        if (s->type == 0) {
            P.state = ST_EMPTY;
        } else if (s->type >= 0x10 && !cdda(s->type)) {
            P.state = ST_NOT_AUDIO;
        } else if (cdda(s->type) && (int)(ms - t_load) >= 0) {
            memset(toc, 0, sizeof(toc));
            P.count = hw_toc(toc) ? toc_parse(toc, P.t) : 0;
            if (P.count) {
                toc_id(toc, P.id);
                P.pos = last_position();
                if (P.pos >= 0) {
                    track_from_pos();
                    P.state = ST_ASK;
                    P.ask_left = ASK_MS / 1000;
                    t_ask = ms + ASK_MS;
                } else {
                    play_from(P.t[0].start); /* like a car stereo: start right away */
                }
            } else {
                t_load = ms + 1000;
            }
        }
        return;
    }
    if (P.state == ST_ASK) {
        int left = (int)(t_ask - ms);
        P.ask_left = (left + 999) / 1000;
        if (k & (T_RESTART | T_STOP))
            play_from(P.t[0].start);
        else if ((k & T_PLAY) || left <= 0) /* no answer: continue, the TV may be off */
            play_from(P.pos);
        return;
    }
    if (P.state < ST_STOPPED)
        return;

    if (P.show_repeat && (int)(ms - t_repeat) >= 0)
        P.show_repeat = 0;

    /* Position and end */
    if (P.state == ST_PLAYING && !jump_pending && s->seq == seq) {
        P.pos = s->lbn;
        track_from_pos();
        if (!s->active && s->finished) {
            int by_error = s->finished == 2;
            if (by_error) {
                stop_playback();
                P.error = 1;
            } else if (P.repeat == R_ONE) {
                /* P.pos is exactly at the end, which already belongs to the next track */
                int i;
                for (i = 0; i < P.count && P.t[i].end != P.pos; i++) {}
                play_from(P.t[i < P.count ? i : P.cur].start);
            } else if (P.pos < P.t[P.count - 1].start) {
                play_from(P.t[P.cur].start); /* continue after a data track */
            } else if (P.repeat == R_ALL) {
                play_from(P.t[0].start);
            } else {
                stop_playback();
            }
        }
    }

    if (k & T_REPEAT) {
        P.repeat = (P.repeat + 1) % 3;
        P.show_repeat = 1;
        t_repeat = ms + 1500;
        if (P.state == ST_PLAYING && !jump_pending && range_end(P.cur) != current_end)
            play_from(P.pos); /* only if the end point really changes */
    }
    if (k & T_NEXT) {
        if (P.cur + 1 < P.count)
            go_to(P.t[P.cur + 1].start, ms);
        else if (P.repeat == R_ALL)
            go_to(P.t[0].start, ms);
    }
    if (k & T_PREV) {
        if (P.pos - P.t[P.cur].start > 3 * 75 || P.cur == 0)
            go_to(P.t[P.cur].start, ms);
        else
            go_to(P.t[P.cur - 1].start, ms);
    }
    if (k & T_FWD10) {
        int z = P.pos + 750;
        if (z < P.t[P.cur].end)
            go_to(z, ms);
        else if (P.cur + 1 < P.count)
            go_to(P.t[P.cur + 1].start, ms);
    }
    if (k & T_BACK10) {
        int z = P.pos - 750;
        go_to(z > P.t[P.cur].start ? z : P.t[P.cur].start, ms);
    }
    if (k & T_STOP)
        stop_playback();
    if (k & T_PLAY) {
        if (P.state == ST_PLAYING) {
            seq = hw_pause();
            P.state = ST_PAUSED;
            jump_pending = 0;
            t_pause = ms;
        } else if (P.state == ST_PAUSED) {
            /* 1/3 s back: the DAC needs a moment to lock */
            int z = P.pos - 25;
            play_from(z > P.t[P.cur].start ? z : P.t[P.cur].start);
        } else {
            play_from(P.pos);
        }
    }
    if (jump_pending && (int)(ms - t_jump) >= 0)
        play_from(P.pos);
    /* Stop the motor after three minutes of pause, the position is kept */
    if (P.state == ST_PAUSED && t_pause && ms - t_pause > 180000) {
        hw_stop();
        t_pause = 0;
    }
}

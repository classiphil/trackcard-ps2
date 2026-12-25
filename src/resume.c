#include "resume.h"
#include <stdio.h>
#include <string.h>
#include "player.h"

#define EVERY_MS 30000 /* in case the console is simply switched off */

static struct { char id[DISC_ID_SIZE]; int pos; unsigned int used; int unsaved; } disc[RESUME_DISCS];

static int number(const char *t, int n)
{
    int v = 0;
    while (n--) {
        if (*t < '0' || *t > '9')
            return -1;
        v = v * 10 + *t++ - '0';
    }
    return v;
}

void resume_read(const char *t, int len)
{
    int i;
    memset(disc, 0, sizeof(disc));
    for (i = 0; i < RESUME_DISCS && (i + 1) * RESUME_LINE <= len; i++, t += RESUME_LINE) {
        int pos = number(t + 29, 6), used = number(t + 36, 7);
        if (t[0] == ' ' || t[27] != '-' || t[28] != ' ' || t[35] != ' ' || pos < 0 || used <= 0 || memchr(t, 0, 28))
            continue;
        memcpy(disc[i].id, t, 28);
        disc[i].pos = pos;
        disc[i].used = used;
    }
}

void resume_line(int i, char *line)
{
    char t[RESUME_LINE + 16];
    if (disc[i].used)
        sprintf(t, "%28s %06d %07u\n", disc[i].id, disc[i].pos, disc[i].used);
    else
        sprintf(t, "%*s\n", RESUME_LINE - 1, "");
    memcpy(line, t, RESUME_LINE);
}

static int slot(const char *id)
{
    int i;
    for (i = 0; i < RESUME_DISCS; i++)
        if (disc[i].used && !strcmp(disc[i].id, id))
            return i;
    return -1;
}

int resume_find(const char *id)
{
    int i = slot(id);
    return i < 0 ? -1 : disc[i].pos;
}

int resume_put(const char *id, int pos)
{
    int i, s = slot(id), oldest = 0;
    unsigned int newest = 0;
    for (i = 0; i < RESUME_DISCS; i++) {
        if (disc[i].used > newest)
            newest = disc[i].used;
        if (disc[i].used < disc[oldest].used)
            oldest = i;
    }
    if (s < 0) {
        s = oldest;
        strcpy(disc[s].id, id);
        disc[s].used = 0;
    }
    if (disc[s].used < newest || newest == 0)
        disc[s].used = newest + 1;
    disc[s].pos = pos;
    disc[s].unsaved = 1;
    return s;
}

void resume_written(int s)
{
    int i;
    for (i = 0; i < RESUME_DISCS; i++)
        if (s < 0 || i == s)
            disc[i].unsaved = 0;
}

int resume_reload(const char *t, int len)
{
    static struct { char id[DISC_ID_SIZE]; int pos; unsigned int used; } mine[RESUME_DISCS], x;
    int i, j, n = 0;
    for (i = 0; i < RESUME_DISCS; i++) {
        if (!disc[i].used || !disc[i].unsaved)
            continue;
        strcpy(x.id, disc[i].id);
        x.pos = disc[i].pos;
        x.used = disc[i].used;
        for (j = n++; j > 0 && mine[j - 1].used > x.used; j--) /* oldest first */
            mine[j] = mine[j - 1];
        mine[j] = x;
    }
    resume_read(t, len);
    for (i = 0; i < n; i++)
        resume_put(mine[i].id, mine[i].pos);
    return n > 0;
}

static char id[DISC_ID_SIZE];
static int running, paused, last; /* CD in use, last known position */

static int put(int pos)
{
    return resume_find(id) == pos ? -1 : resume_put(id, pos);
}

int resume_step(int keys, unsigned int ms)
{
    static unsigned int t_save;
    int now = P.state == ST_PLAYING || P.state == ST_PAUSED, s = -1;
    if (running && !now) {
        /* played to the end: start from the beginning next time. Otherwise (stop,
         * disc removed, read error) keep the last position */
        s = put(P.state == ST_STOPPED && !(keys & T_STOP) && !P.error ? 0 : last);
    } else if (now) {
        if (!running) {
            strcpy(id, P.id);
            t_save = ms;
        }
        last = P.pos;
        if ((P.state == ST_PAUSED && !paused) || (P.state == ST_PLAYING && ms - t_save >= EVERY_MS)) {
            s = put(last);
            t_save = ms;
        }
    }
    running = now;
    paused = P.state == ST_PAUSED;
    return s;
}

int resume_exit(void) { return running ? put(last) : -1; }

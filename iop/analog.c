#include "analog.h"
#include "filter.h"

#define SECTOR 588
#define LEAD_BLOCKS 13
#define INITIAL_FILL 2588 /* input samples for the first 11 blocks */
#define DEADBAND (3 * SECTOR / 2)

void ana_reset(ana_t *z)
{
    static unsigned int start = 10 * SECTOR;
    if (z->ready == 2 && start < 40 * SECTOR) /* after a dropout: keep more in reserve */
        start += 6 * SECTOR;
    z->start = start;
    z->phase = 0;
    z->average = 0;
    z->trim = 0;
    z->running = 0;
    z->ready = 0;
}

static inline short clamp16(int v)
{
    v >>= 14;
    return v > 32767 ? 32767 : v < -32768 ? -32768 : v;
}

/* One word in the ring = left (low) and right (high): saves memory accesses */
static void block(ana_t *z, short *dst, const unsigned int *ring, unsigned int length)
{
    unsigned int i = z->rp % length, phase = z->phase, n, wrap[16], k;
    for (n = 0; n < 256; n++) {
        const unsigned int *e = ring + i;
        const short *c = filter[phase];
        int l = 0, r = 0;
        if (i + 8 > length) { /* across the end of the ring */
            for (k = 0; k < 8; k++)
                wrap[k] = ring[(i + k) % length];
            e = wrap;
        }
#define T(k) { int w = e[k], f = c[k]; l += (short)w * f; r += (w >> 16) * f; }
        T(0) T(1) T(2) T(3) T(4) T(5) T(6) T(7)
        dst[n] = clamp16(l);
        dst[n + 256] = clamp16(r);
        phase += F_STEP;
        if ((n & 15) == 0)
            phase += z->trim;
        if (phase >= F_PHASES) {
            phase -= F_PHASES;
            z->rp++;
            if (++i == length)
                i = 0;
        }
    }
    z->phase = phase;
}

int ana_fill(ana_t *z, short dst[][512], const unsigned int *ring, unsigned int length,
                unsigned int (*available)(void), int (*play_block)(void))
{
    int distance, target;
    if (!z->ready) {
        z->ready = 1;
    }
    if (!z->running) {
        if ((int)(available() - z->rp) < (int)z->start)
            return 0;
        z->w = (play_block() + 2) % ANA_BLOCKS;
        z->average = (z->start - INITIAL_FILL) * 16;
        z->running = 1;
    }
    target = z->start - INITIAL_FILL;
    for (;;) {
        int fill = available() - z->rp, k;
        distance = (z->w - play_block()) & (ANA_BLOCKS - 1);
        if (distance < 1 || distance > LEAD_BLOCKS) { /* playback caught up with us */
            for (k = 0; k < ANA_BLOCKS * 512; k++)
                dst[0][k] = 0;
            z->ready = 2;
            ana_reset(z);
            z->ready = 1;
            return 1;
        }
        if (distance == LEAD_BLOCKS || fill < 260)
            return 0;
        if (fill > target + INITIAL_FILL + 30 * SECTOR) { /* fallen far behind */
            z->rp += fill - target;
            z->average = target * 16;
            return 1;
        }
        block(z, dst[z->w], ring, length);
        z->w = (z->w + 1) & (ANA_BLOCKS - 1);
        if (distance < LEAD_BLOCKS - 2)
            continue; /* do not average while filling up */
        /* If CD and sound chip do not run at exactly the same speed, change the tempo by 0.04 % */
        z->average += (fill * 16 - z->average) / 64;
        if (z->average > (target + DEADBAND) * 16)
            z->trim = 1;
        else if (z->average < (target - DEADBAND) * 16)
            z->trim = -1;
        else if ((z->trim > 0 && z->average < target * 16) || (z->trim < 0 && z->average > target * 16))
            z->trim = 0;
    }
}

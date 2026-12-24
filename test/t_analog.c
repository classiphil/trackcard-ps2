/* Analog audio with a simulated drive and sound chip: quality, clock drift, dropouts */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "analog.h"
#define RING (580 * 588)
static unsigned ring[RING]; static short dst[16][512];
static double t, ppm; static unsigned written; static int step, stall; static double unused_f;
static double f0 = 997;
static unsigned available(void) { /* arriving samples, in bursts depending on the test */
    double s = t < stall ? 0 : (t - stall) * 44.1 * (1 + ppm * 1e-6); unsigned n = s; return n / step * step; }
static void feed(void) { unsigned n = available(); for (; written < n; written++) { int l = lrint(28000 * sin(2 * M_PI * f0 * written / 44100)), r = lrint(9000 * cos(2 * M_PI * 3 * f0 * written / 44100)); ring[written % RING] = (l & 0xffff) | (unsigned)r << 16; } }
static int play_block(void) { return (int)(t * 48 / 256) % 16; }
static double run(double p, int g, double seconds, int jitter, int *dropouts) {
    ana_t z; static short L[48000 * 700]; long n = 0; int last = -1, on = 0; *dropouts = 0; memset(dst, 0, sizeof dst); memset(&z, 0, sizeof z);
    t = 0; ppm = p; step = g; written = 0; ana_reset(&z); z.rp = 0;
    double next_call = 0; srand(1);
    for (t = 0; t < seconds * 1000; t += 0.25) { feed();
        if (t >= next_call) { *dropouts += ana_fill(&z, dst, ring, RING, available, play_block); next_call = t + 4 + rand() % (jitter + 1); if (z.running && !on) { on = 1; last = play_block(); } }
        int b = play_block(); if (on && b != last) { memcpy(L + n, dst[last], 512); n += 256; last = b; } }
    /* distortion, piece by piece against the best-fitting sine */
    double worst = -200; for (long s = 48000; s + 480 < n; s += 480) { double best = 1e9; for (int d = -5; d <= 5; d++) { double w = 2 * M_PI * f0 / 48000 * (1 + d * 100e-6), a = 0, b = 0, cc = 0, ss = 0, cs = 0, e = 0; for (int i = 0; i < 480; i++) { double c = cos(w * i), si = sin(w * i), y = L[s + i]; a += y * si; b += y * c; ss += si * si; cc += c * c; cs += c * si; } double D = ss * cc - cs * cs, A = (a * cc - b * cs) / D, B = (b * ss - a * cs) / D; for (int i = 0; i < 480; i++) { double y = L[s + i] - A * sin(w * i) - B * cos(w * i); e += y * y; } e = 10 * log10(e / ((A * A + B * B) / 2 * 480)); if (e < best) best = e; } if (best > worst) worst = best; }
    printf("%5.0f ppm, bursts %5d, jitter up to %2d ms: SNR %.0f dB, dropouts %d\n", p, g, jitter, -worst, *dropouts); return -worst; }
int main(void) { int a;
    double q = run(0, 12, 60, 2, &a); assert(a == 0 && q > 55);
    q = run(150, 588, 600, 10, &a); assert(a == 0 && q > 45);
    q = run(-150, 588, 600, 10, &a); assert(a == 0 && q > 45);
    q = run(300, 1764, 300, 30, &a); assert(a == 0);
    run(0, 9408, 60, 5, &a); assert(a <= 3); /* progress only visible every 16 sectors: reserve grows, then no more dropouts */
    puts("analog audio ok"); return 0; }

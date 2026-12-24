/* Analogton mit simuliertem Laufwerk und Soundchip: Klangguete, Gangabweichung, Aussetzer */
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "analog.h"
#define RING (580 * 588)
static unsigned ring[RING]; static short aus[16][512];
static double t, ppm; static unsigned gesch; static int grob, stau; static double fkt;
static double f0 = 997;
static unsigned da(void) { /* ankommende Werte, je nach Test stossweise */
    double s = t < stau ? 0 : (t - stau) * 44.1 * (1 + ppm * 1e-6); unsigned n = s; return n / grob * grob; }
static void daten(void) { unsigned n = da(); for (; gesch < n; gesch++) { int l = lrint(28000 * sin(2 * M_PI * f0 * gesch / 44100)), r = lrint(9000 * cos(2 * M_PI * 3 * f0 * gesch / 44100)); ring[gesch % RING] = (l & 0xffff) | (unsigned)r << 16; } }
static int spielt(void) { return (int)(t * 48 / 256) % 16; }
static double lauf(double p, int g, double sek, int verzug, int *luecken) {
    ana_t z; static short L[48000 * 700]; long n = 0; int letzter = -1, an = 0; *luecken = 0; memset(aus, 0, sizeof aus); memset(&z, 0, sizeof z);
    t = 0; ppm = p; grob = g; gesch = 0; ana_neu(&z); z.rp = 0;
    double naechst = 0; srand(1);
    for (t = 0; t < sek * 1000; t += 0.25) { daten();
        if (t >= naechst) { *luecken += ana_fuellen(&z, aus, ring, RING, da, spielt); naechst = t + 4 + rand() % (verzug + 1); if (z.laeuft && !an) { an = 1; letzter = spielt(); } }
        int b = spielt(); if (an && b != letzter) { memcpy(L + n, aus[letzter], 512); n += 256; letzter = b; } }
    /* Verzerrung stueckweise gegen den besten Sinus */
    double schlimm = -200; for (long s = 48000; s + 480 < n; s += 480) { double best = 1e9; for (int d = -5; d <= 5; d++) { double w = 2 * M_PI * f0 / 48000 * (1 + d * 100e-6), a = 0, b = 0, cc = 0, ss = 0, cs = 0, e = 0; for (int i = 0; i < 480; i++) { double c = cos(w * i), si = sin(w * i), y = L[s + i]; a += y * si; b += y * c; ss += si * si; cc += c * c; cs += c * si; } double D = ss * cc - cs * cs, A = (a * cc - b * cs) / D, B = (b * ss - a * cs) / D; for (int i = 0; i < 480; i++) { double y = L[s + i] - A * sin(w * i) - B * cos(w * i); e += y * y; } e = 10 * log10(e / ((A * A + B * B) / 2 * 480)); if (e < best) best = e; } if (best > schlimm) schlimm = best; }
    printf("%5.0f ppm, Stoesse %5d, Verzug bis %2d ms: Stoerabstand %.0f dB, Aussetzer %d\n", p, g, verzug, -schlimm, *luecken); return -schlimm; }
int main(void) { int a;
    double q = lauf(0, 12, 60, 2, &a); assert(a == 0 && q > 55);
    q = lauf(150, 588, 600, 10, &a); assert(a == 0 && q > 45);
    q = lauf(-150, 588, 600, 10, &a); assert(a == 0 && q > 45);
    q = lauf(300, 1764, 300, 30, &a); assert(a == 0);
    lauf(0, 9408, 60, 5, &a); assert(a <= 3); /* Fortschritt nur alle 16 Sektoren sichtbar: Vorrat waechst, dann Ruhe */
    puts("Analogton ok"); return 0; }

/* PC-Rueckseite der Zeichenschicht: rechnet wie der GS (bilinear, Alpha 0..128) */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "assets.h"
#include "draw.h"
#include "ui.h"
static unsigned char fb[448][640][3];
static void px(int x, int y, int r, int g, int b, float a) {
    if (x < 0 || y < 0 || x >= 640 || y >= 448) return;
    int c[3] = {r, g, b}; if (a > 1) a = 1;
    for (int i = 0; i < 3; i++) { float v = c[i] * a + fb[y][x][i] * (1 - a); fb[y][x][i] = v > 255 ? 255 : v; }
}
#define RGB(f) (f) >> 16 & 255, (f) >> 8 & 255, (f) & 255
void d_verlauf(float x, float y, float w, float h, farbe_t o, farbe_t u) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { float t = j / h; int c[3]; for (int k = 0; k < 3; k++) { int s = 16 - 8 * k; c[k] = (o >> s & 255) * (1 - t) + (u >> s & 255) * t; } px(x + i, y + j, c[0], c[1], c[2], 1); }
}
void d_rechteck(float x, float y, float w, float h, farbe_t f, int a) {
    for (int j = ceilf(y - .5f); j < y + h - .5f; j++) for (int i = ceilf(x - .5f); i < x + w - .5f; i++) px(i, j, RGB(f), a / 128.f);
}
void d_atlas(float x, float y, float w, float h, float u, float v, farbe_t f, int a) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) px(x + i, y + j, RGB(f), atlas[((int)v + j) * ATLAS_W + (int)u + i] / 255.f * a / 128);
}
static void bild(const unsigned *t, int n, float mx, float my, float r, float w, int al) {
    for (int y = my - r - 1; y <= my + r + 1; y++) for (int x = mx - r - 1; x <= mx + r + 1; x++) {
        float dx = x + .5f - mx, dy = y + .5f - my, u = (dx * cosf(w) + dy * sinf(w)) / r, v = (-dx * sinf(w) + dy * cosf(w)) / r;
        u = (u + 1) / 2 * n - .5f; v = (v + 1) / 2 * n - .5f; if (u < 0 || v < 0 || u >= n - 1 || v >= n - 1) continue;
        int iu = u, iv = v; float fu = u - iu, fv = v - iv, c[4] = {0};
        for (int k = 0; k < 4; k++) { unsigned p = t[(iv + (k >> 1)) * n + iu + (k & 1)]; float g = ((k & 1) ? fu : 1 - fu) * ((k >> 1) ? fv : 1 - fv); for (int q = 0; q < 4; q++) c[q] += (p >> 8 * q & 255) * g; }
        px(x, y, c[0], c[1], c[2], c[3] / 128 * al / 128);
    }
}
void d_disc(float mx, float my, float r, int a) { bild(disc_bild, DISC_N, mx, my, r, 0, a); }
void d_label(float mx, float my, float r, float w, int a) { bild(label_bild, LABEL_N, mx, my, r, w, a); }
void d_dreieck(float x1, float y1, float x2, float y2, float x3, float y3, farbe_t f, int a) {
    for (int y = 0; y < 448; y++) for (int x = 0; x < 640; x++) { float X = x + .5f, Y = y + .5f;
        float p = (x2 - x1) * (Y - y1) - (y2 - y1) * (X - x1), q = (x3 - x2) * (Y - y2) - (y3 - y2) * (X - x2), r = (x1 - x3) * (Y - y3) - (y1 - y3) * (X - x3);
        if ((p >= 0 && q >= 0 && r >= 0) || (p <= 0 && q <= 0 && r <= 0)) px(x, y, RGB(f), a / 128.f); }
}
static void speichern(const char *n) { FILE *f = fopen(n, "wb"); fprintf(f, "P6 640 448 255\n"); fwrite(fb, 1, sizeof(fb), f); fclose(f); }
unsigned hw_play(int a, int b, int c) { (void)a; (void)b; (void)c; return 0; } unsigned hw_pause(void) { return 0; } unsigned hw_stop(void) { return 0; } int hw_toc(unsigned char *t) { (void)t; return 0; }
static void cd(int n) { int p = 0; P.anzahl = n; for (int i = 0; i < n; i++) { P.t[i].nr = i + 1; P.t[i].start = p; p += (170 + (i * 47) % 160) * 75; P.t[i].ende = p; } }
int main(void) {
    cdo_status_t s = {0}; UI.ms = 100000;
    P.zustand = Z_LEER; ui_zeichnen(&s); speichern("1.ppm");
    cd(12); P.zustand = Z_SPIELT; P.akt = 2; P.pos = P.t[2].start + 161 * 75; UI.winkel = .5f; ui_zeichnen(&s); speichern("2.ppm");
    cd(33); P.zustand = Z_PAUSE; P.akt = 21; P.pos = P.t[21].start + 75 * 11; P.wdh = 1; UI.sprache = S_EN; ui_hinweis(ui_wort(W_ANA_AN)); s.analog = 1; ui_zeichnen(&s); speichern("3.ppm");
    cd(20); UI.hinweis_bis = 0; UI.sprache = S_DE; P.zustand = Z_STOPP; P.akt = 0; P.pos = 0; P.wdh = 2; P.fehler = 1; UI.gedimmt = 0; ui_zeichnen(&s); speichern("4.ppm");
    return 0;
}

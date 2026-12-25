/* PC back end of the drawing layer: calculates like the GS (bilinear, alpha 0..128) */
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
void d_gradient(float x, float y, float w, float h, color_t o, color_t u) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) { float t = j / h; int c[3]; for (int k = 0; k < 3; k++) { int s = 16 - 8 * k; c[k] = (o >> s & 255) * (1 - t) + (u >> s & 255) * t; } px(x + i, y + j, c[0], c[1], c[2], 1); }
}
void d_rect(float x, float y, float w, float h, color_t f, int a) {
    for (int j = ceilf(y - .5f); j < y + h - .5f; j++) for (int i = ceilf(x - .5f); i < x + w - .5f; i++) px(i, j, RGB(f), a / 128.f);
}
void d_atlas(float x, float y, float w, float h, float u, float v, color_t f, int a) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) px(x + i, y + j, RGB(f), atlas[((int)v + j) * ATLAS_W + (int)u + i] / 255.f * a / 128);
}
static void draw_image(const unsigned *t, int n, float mx, float my, float r, float w, int al) {
    for (int y = my - r - 1; y <= my + r + 1; y++) for (int x = mx - r - 1; x <= mx + r + 1; x++) {
        float dx = x + .5f - mx, dy = y + .5f - my, u = (dx * cosf(w) + dy * sinf(w)) / r, v = (-dx * sinf(w) + dy * cosf(w)) / r;
        u = (u + 1) / 2 * n - .5f; v = (v + 1) / 2 * n - .5f; if (u < 0 || v < 0 || u >= n - 1 || v >= n - 1) continue;
        int iu = u, iv = v; float fu = u - iu, fv = v - iv, c[4] = {0};
        for (int k = 0; k < 4; k++) { unsigned p = t[(iv + (k >> 1)) * n + iu + (k & 1)]; float g = ((k & 1) ? fu : 1 - fu) * ((k >> 1) ? fv : 1 - fv); for (int q = 0; q < 4; q++) c[q] += (p >> 8 * q & 255) * g; }
        px(x, y, c[0], c[1], c[2], c[3] / 128 * al / 128);
    }
}
void d_disc(float mx, float my, float r, int a) { draw_image(disc_image, DISC_N, mx, my, r, 0, a); }
void d_logo(float mx, float my, float r) { if (r < 40) draw_image(logo_small, LOGO_SMALL_N, mx, my, r, 0, OPAQUE); else draw_image(logo_big, LOGO_BIG_N, mx, my, r, 0, OPAQUE); }
void d_label(float mx, float my, float r, float w, int a) { draw_image(label_image, LABEL_N, mx, my, r, w, a); }
void d_triangle(float x1, float y1, float x2, float y2, float x3, float y3, color_t f, int a) {
    for (int y = 0; y < 448; y++) for (int x = 0; x < 640; x++) { float X = x + .5f, Y = y + .5f;
        float p = (x2 - x1) * (Y - y1) - (y2 - y1) * (X - x1), q = (x3 - x2) * (Y - y2) - (y3 - y2) * (X - x2), r = (x1 - x3) * (Y - y3) - (y1 - y3) * (X - x3);
        if ((p >= 0 && q >= 0 && r >= 0) || (p <= 0 && q <= 0 && r <= 0)) px(x, y, RGB(f), a / 128.f); }
}
static void save(const char *n) { FILE *f = fopen(n, "wb"); fprintf(f, "P6 640 448 255\n"); fwrite(fb, 1, sizeof(fb), f); fclose(f); }
unsigned hw_play(int a, int b, int c) { (void)a; (void)b; (void)c; return 0; } unsigned hw_pause(void) { return 0; } unsigned hw_stop(void) { return 0; } int hw_toc(unsigned char *t) { (void)t; return 0; }
static void cd(int n) { int p = 0; P.count = n; for (int i = 0; i < n; i++) { P.t[i].number = i + 1; P.t[i].start = p; p += (170 + (i * 47) % 160) * 75; P.t[i].end = p; } }
int main(void) {
    cdo_status_t s = {0}; UI.ms = 100000;
    P.state = ST_EMPTY; ui_draw(&s); save("1.ppm");
    cd(12); P.state = ST_PLAYING; P.cur = 2; P.pos = P.t[2].start + 161 * 75; UI.angle = .5f; ui_draw(&s); save("2.ppm");
    cd(33); P.state = ST_PAUSED; P.cur = 21; P.pos = P.t[21].start + 75 * 11; P.repeat = 1; UI.language = S_EN; ui_hint(ui_word(W_ANALOG_ON)); s.analog = 1; ui_draw(&s); save("3.ppm");
    cd(20); UI.hint_until = 0; UI.language = S_DE; P.state = ST_STOPPED; P.cur = 0; P.pos = 0; P.repeat = 2; P.error = 1; UI.dimmed = 0; ui_draw(&s); save("4.ppm");
    return 0;
}

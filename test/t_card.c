/* Card display with a simulated card: protocol, changed areas, errors, layout */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "card.h"
static unsigned char hidden[1024], front[1024]; static int seconds, packets, bytes, broken;
#ifdef REAL_FIRMWARE /* the original code of the card firmware */
#include <stdint.h>
#include <stdbool.h>
int fw_packet(const uint8_t *p, int len, uint8_t *reply); bool ps2_mmceman_display_get(uint8_t *f, uint8_t *s);
static int card_side(const unsigned char *a, int n, unsigned char *r) { uint8_t p[200] = {0x8B, 0x70, 0xFF}, q[16], s; memcpy(p + 3, a, n); n += 3; if (!a[0]) while (n < 8) p[n++] = 0; p[n++] = 0xFF;
    int used = fw_packet(p, n, q); assert(used == n - 1 && q[1] == 0xAA); if (r) memcpy(r, q + 4, 4); if (ps2_mmceman_display_get(front, &s)) seconds = s; return 0; }
#else
static int card_side(const unsigned char *a, int n, unsigned char *r) {
    if (a[0] == 0) { assert(n == 1 && r); r[0] = 1; r[1] = 128; r[2] = 64; r[3] = 1; }
    else if (a[0] == 1) { assert(n == 4 + a[3] && a[3] > 0 && a[1] + a[3] <= 128 && a[2] < 8); memcpy(hidden + a[2] * 128 + a[1], a + 4, a[3]); }
    else if (a[0] == 2) { assert(n == 2 && a[1]); memcpy(front, hidden, 1024); seconds = a[1]; }
    else { assert(a[0] == 3 && n == 1); seconds = 0; }
    return 0; }
#endif
int card_packet(const unsigned char *a, int n, unsigned char *r) { packets++; bytes += n + 4; if (broken) return -1; return card_side(a, n, r); }
static void same(void) { int x, y; for (y = 0; y < 64; y++) for (x = 0; x < 128; x++) assert((front[y / 8 * 128 + x] >> (y & 7) & 1) == card_get(x, y)); }
static void save(const char *name) { int x, y; FILE *f = fopen(name, "wb"); if (!f) return; fprintf(f, "P5 128 64 255\n"); for (y = 0; y < 64; y++) for (x = 0; x < 128; x++) fputc(card_get(x, y) * 255, f); fclose(f); }
static void picture(const char *name, const char *t) { card_layout(t); save(name); }
int main(void) {
    static const char *const T[] = {"TITEL 03\n02:41", "TITEL 03\nCD -39:14", "REST TITEL\n-01:43", "WEITER 07?\nX JA  O NEIN", "TRACK TIME\n02:41", "RESUME 07?\nX YES  O NO", "KEINE CD\n--:--", "TRACK 22\nCD -78:44"};
    int i, max = 0; char s[40], n[20];
    assert(card_probe());
    card_layout("TITEL 01\n00:00"); assert(card_send(0, 5) == 0 && packets == 1 + 8 + 1 && seconds == 5); same();
    packets = bytes = 0; assert(card_send(0, 5) == 0 && packets == 1); /* nothing new: only keep it alive */
    for (i = 1; i < 600; i++) { sprintf(s, "TITEL 01\n%02d:%02d", i / 60, i % 60); card_layout(s); bytes = 0; assert(card_send(0, 5) == 0); same(); if (bytes > max) max = bytes; }
    for (i = 0; i < 8; i++) { card_layout(T[i]); assert(card_send(i & 1, 5) == 0); same(); sprintf(n, "card%d.pgm", i); picture(n, T[i]); }
    for (i = 0; i < 5000; i++) { card_pixel(i * 7919 % 128, i * 104729 % 64, i % 3 != 0); if (i % 50 == 0) { assert(card_send(0, 5) == 0); same(); } } /* every single pixel */
    { static const char *const U[][4] = {{"TITEL", "03", "ZEIT", "02:41"}, {"TITEL", "07", "REST", "01:43"}, {"WEITER?", "07", "X JA", "O NEIN"}, {"PAUSE", "12", "ZEIT", "00:09"}, {"WDH ALLE", "03", "ZEIT", "02:41"}, {"CD", "12", "TITEL", "48:35"}, {"KEINE", "", "CD", "--:--"}, {"READING", "", "", "--:--"}, {"TRACK", "22", "CD LEFT", "78:44"}, {"RESUME?", "08", "X YES", "O NO"}};
      for (i = 0; i < 10; i++) { card_layout_upright(U[i][0], U[i][1], U[i][2], U[i][3]); assert(card_send(0, 5) == 0); same(); sprintf(n, "up%d.pgm", i); save(n); }
      for (i = 0, max = 0; i < 600; i++) { sprintf(s, "%02d:%02d", i / 60, i % 60); card_layout_upright("TITEL", "03", "ZEIT", s); bytes = 0; assert(card_send(0, 5) == 0); same(); if (i && bytes > max) max = bytes; }
      card_upright(1); card_clear(); card_pixel(0, 0, 1); assert(card_get(127, 0)); card_pixel(63, 127, 1); assert(card_get(0, 63)); card_pixel(64, 0, 1); card_pixel(0, 128, 1); card_upright(0); }
    broken = 1; card_layout("A\nB"); assert(card_send(0, 5) != 0); broken = 0; memset(hidden, 0x55, 1024); packets = 0; assert(card_send(0, 5) == 0 && packets == 9); same(); /* after an error: everything again */
    assert(card_release() == 0 && seconds == 0);
    printf("card display ok (a second takes at most %d bytes)\n", max); return 0; }

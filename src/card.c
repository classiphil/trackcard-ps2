#include "card.h"
#include <string.h>

/* One byte is 8 pixels below each other, bit 0 on top - the format of the display */
static unsigned char picture[CARD_PAGES][CARD_W], sent[CARD_PAGES][CARD_W];
static int upright, width = CARD_W, height = CARD_H;
static int sent_ok; /* sent[] matches what the card has */

enum { INFO, WRITE, SHOW, RELEASE };

void card_clear(void) { memset(picture, 0, sizeof(picture)); }

void card_upright(int on)
{
    upright = on;
    width = on ? CARD_H : CARD_W;
    height = on ? CARD_W : CARD_H;
}

void card_pixel(int x, int y, int on)
{
    if (x < 0 || y < 0 || x >= width || y >= height)
        return;
    if (upright) { /* the right edge of the display is on top */
        int t = x;
        x = CARD_W - 1 - y;
        y = t;
    }
    if (on)
        picture[y / 8][x] |= 1 << (y & 7);
    else
        picture[y / 8][x] &= ~(1 << (y & 7));
}

int card_get(int x, int y) { return picture[y / 8][x] >> (y & 7) & 1; }

void card_rect(int x, int y, int w, int h, int on)
{
    int i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            card_pixel(x + i, y + j, on);
}

static const card_glyph_t *glyph(int font, char c)
{
    int i = c - card_fonts[font].first;
    return &card_glyphs[card_fonts[font].start + (i >= 0 && i < card_fonts[font].count ? i : 0)];
}

/* All digits get the same width so that a running clock does not wobble */
static int digit_width(int font)
{
    int c, w = 0;
    for (c = '0'; c <= '9'; c++)
        if (glyph(font, c)->adv > w)
            w = glyph(font, c)->adv;
    return w;
}

static int text(int font, int x, int y, const char *s, int visible)
{
    int x0 = x, digit = digit_width(font);
    for (; *s; s++) {
        const card_glyph_t *g = glyph(font, *s);
        int adv = *s >= '0' && *s <= '9' ? digit : g->adv, i, j, n = 0;
        if (visible)
            for (j = 0; j < g->h; j++)
                for (i = 0; i < g->w; i++, n++)
                    if (card_bits[g->offset + n / 8] >> (7 - n % 8) & 1)
                        card_pixel(x + (adv - g->adv) / 2 + g->ox + i, y + g->oy + j, 1);
        x += adv;
    }
    return x - x0;
}

int card_text_width(int font, const char *s) { return text(font, 0, 0, s, 0); }
int card_text(int font, int x, int baseline, const char *s) { return text(font, x, baseline, s, 1); }

void card_layout(const char *t)
{
    char line[2][32] = {"", ""};
    int i, l = 0, n = 0, f;
    for (; *t; t++) {
        if (*t == '\n' && l == 0) {
            l = 1;
            n = 0;
        } else if (n < 31) {
            line[l][n++] = *t;
        }
    }
    card_upright(0);
    for (f = 0; f < CARD_TEXT_FONTS - 1; f++)
        if (card_text_width(f, line[0]) <= CARD_W && card_text_width(f, line[1]) <= CARD_W)
            break;
    card_clear();
    for (i = 0; i < 2; i++)
        card_text(f, (CARD_W - card_text_width(f, line[i])) / 2, i * 32 + 16 + card_fonts[f].cap / 2, line[i]);
}

/* Centred line around the height y, in the largest font from "font" on that fits */
static void centred(int font, int y, const char *s)
{
    while (font < CARD_TEXT_FONTS - 1 && card_text_width(font, s) > width - 2)
        font++;
    card_text(font, (width - card_text_width(font, s)) / 2, y + card_fonts[font].cap / 2, s);
}

void card_layout_upright(const char *top, const char *number, const char *below, const char *time)
{
    card_upright(1);
    card_clear();
    if (*number) {
        centred(7, 12, top);
        centred(CARD_NUMBER, 42, number);
        centred(7, 82, below);
    } else { /* message */
        centred(4, 30, top);
        centred(4, 56, below);
    }
    centred(*time >= 'A' ? 7 : 4, 106, time); /* a word instead of a time: small like the label */
}

int card_probe(void)
{
    static const unsigned char arg[1] = {INFO};
    unsigned char r[4] = {0, 0, 0, 0};
    sent_ok = 0;
    return card_packet(arg, 1, r) == 0 && r[0] == 1 && r[1] == CARD_W && r[2] == CARD_H && r[3] == 1;
}

int card_send(int all, int seconds)
{
    unsigned char arg[4 + CARD_W];
    int p, a, b;
    if (all)
        sent_ok = 0;
    for (p = 0; p < CARD_PAGES; p++) {
        a = 0;
        b = CARD_W;
        if (sent_ok) { /* only the part of the row that has changed */
            while (a < b && picture[p][a] == sent[p][a])
                a++;
            while (b > a && picture[p][b - 1] == sent[p][b - 1])
                b--;
        }
        if (a == b)
            continue;
        arg[0] = WRITE;
        arg[1] = a;
        arg[2] = p;
        arg[3] = b - a;
        memcpy(arg + 4, picture[p] + a, b - a);
        if (card_packet(arg, 4 + b - a, 0) != 0) {
            sent_ok = 0;
            return -1;
        }
    }
    memcpy(sent, picture, sizeof(sent));
    sent_ok = 1;
    arg[0] = SHOW;
    arg[1] = seconds;
    if (card_packet(arg, 2, 0) != 0) {
        sent_ok = 0;
        return -1;
    }
    return 0;
}

int card_release(void)
{
    static const unsigned char arg[1] = {RELEASE};
    return card_packet(arg, 1, 0);
}

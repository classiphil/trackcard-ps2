#include "ui.h"
#include <stdio.h>
#include <string.h>
#include "assets.h"
#include "draw.h"
#include "version.h"

#define C_BLUE  0x5CC8FF
#define C_WHITE 0xF2F5FB
#define C_GREY  0x9AA6BD
#define C_DIM 0x56617A
#define C_BOX  0x1D2740
#define F_HINT F_SMALL

static const glyph_t *find_glyph(int f, unsigned int c)
{
    const font_t *s = &fonts[f];
    int i;
    for (i = 0; i < s->n_glyphs; i++)
        if (glyphs[s->start + i].code == c)
            return &glyphs[s->start + i];
    return 0;
}

/* All digits get the same width so that times do not wobble. visible = 0 only measures */
static float text(int f, float x, float y, const char *t, color_t color, int alpha, int visible)
{
    static float digit_w[3];
    float x0 = x;
    const unsigned char *p = (const unsigned char *)t;
    if (!digit_w[f]) {
        int d;
        for (d = '0'; d <= '9'; d++) {
            const glyph_t *g = find_glyph(f, d);
            if (g && g->adv16 / 16.0f > digit_w[f])
                digit_w[f] = g->adv16 / 16.0f;
        }
    }
    while (*p) {
        unsigned int c = *p++;
        const glyph_t *g;
        float adv, inset = 0;
        if (c >= 0xE0 && p[0] && p[1]) {
            c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63);
            p += 2;
        } else if (c >= 0xC0 && *p) {
            c = (c & 31) << 6 | (*p++ & 63);
        }
        g = find_glyph(f, c);
        if (!g)
            continue;
        adv = g->adv16 / 16.0f;
        if (c >= '0' && c <= '9') {
            inset = (digit_w[f] - adv) / 2;
            adv = digit_w[f];
        }
        if (visible && g->w)
            d_atlas((int)(x + inset + g->ox + 0.5f), (int)(y + g->oy + 0.5f), g->w, g->h, g->u, g->v, color, alpha);
        x += adv;
    }
    return x - x0;
}
static float text_width(int f, const char *t) { return text(f, 0, 0, t, 0, 0, 0); }
/* y is the middle of the capital letters */
static float text_left(int f, float x, float y, const char *t, color_t c) { return text(f, x, y + fonts[f].cap / 2.0f, t, c, OPAQUE, 1); }
static void text_right(int f, float x, float y, const char *t, color_t c) { text_left(f, x - text_width(f, t), y, t, c); }
static void text_center(int f, float x, float y, const char *t, color_t c) { text_left(f, x - text_width(f, t) / 2, y, t, c); }

/* Rectangle with softened corners */
static void box(float x, float y, float w, float h, color_t c, int a)
{
    d_rect(x + 2, y, w - 4, 2, c, a);
    d_rect(x, y + 2, w, h - 4, c, a);
    d_rect(x + 2, y + h - 2, w - 4, 2, c, a);
}

static void format_time(char *z, int cd_frames)
{
    if (cd_frames < 0)
        cd_frames = 0;
    sprintf(z, "%02d:%02d", cd_frames / 75 / 60, cd_frames / 75 % 60);
}

static float key_hint(float x, float y, const char *keycap, const char *label)
{
    float b = text_width(F_SMALL, keycap) + 14;
    if (b < 24)
        b = 24;
    box(x, y - 11, b, 22, C_BOX, OPAQUE);
    text_center(F_SMALL, x + b / 2, y, keycap, C_BLUE);
    return x + b + 7 + text_left(F_SMALL, x + b + 7, y, label, C_GREY) + 14;
}

/* D-pad: 0 left, 1 right, 2 down, 3 up */
static float dpad_key(float x, float y, int r)
{
    float m = x + 12;
    box(x, y - 11, 24, 22, C_BOX, OPAQUE);
    if (r == 0)
        d_triangle(m + 4, y - 6, m + 4, y + 6, m - 5, y, C_BLUE, OPAQUE);
    else if (r == 1)
        d_triangle(m - 4, y - 6, m + 5, y, m - 4, y + 6, C_BLUE, OPAQUE);
    else if (r == 3)
        d_triangle(m, y - 5, m + 6, y + 4, m - 6, y + 4, C_BLUE, OPAQUE);
    else
        d_triangle(m - 6, y - 4, m + 6, y - 4, m, y + 5, C_BLUE, OPAQUE);
    return x + 24;
}

/* Button symbols, drawn here: 0 cross, 1 square, 2 triangle, 3 circle */
static float symbol(float x, float y, int s, const char *label)
{
    float m = x + 12;
    int i;
    box(x, y - 11, 24, 22, C_BOX, OPAQUE);
    if (s == 0) {
        for (i = -5; i < 5; i++) {
            d_rect(m + i - .5f, y + i, 2, 1, C_BLUE, OPAQUE);
            d_rect(m - i - 1.5f, y + i, 2, 1, C_BLUE, OPAQUE);
        }
    } else if (s == 1) {
        d_rect(m - 5, y - 5, 10, 10, C_BLUE, OPAQUE);
        d_rect(m - 3, y - 3, 6, 6, C_BOX, OPAQUE);
    } else if (s == 2) {
        d_triangle(m, y - 6, m + 7, y + 6, m - 7, y + 6, C_BLUE, OPAQUE);
        d_triangle(m, y - 2, m + 3.5f, y + 4, m - 3.5f, y + 4, C_BOX, OPAQUE);
    } else {
        for (i = 0; i < 6; i++) { /* half widths of the rows of a ring */
            static const char out[] = {2, 4, 5, 5, 6, 6}, in[] = {0, 0, 2, 3, 4, 4};
            d_rect(m - out[i], y - 6 + i, out[i] * 2, 1, C_BLUE, OPAQUE);
            d_rect(m - out[i], y + 5 - i, out[i] * 2, 1, C_BLUE, OPAQUE);
            if (in[i]) {
                d_rect(m - in[i], y - 6 + i, in[i] * 2, 1, C_BOX, OPAQUE);
                d_rect(m - in[i], y + 5 - i, in[i] * 2, 1, C_BOX, OPAQUE);
            }
        }
    }
    return x + 24 + 7 + text_left(F_SMALL, x + 31, y, label, C_GREY) + 14;
}

static void state_icon(float x, float y)
{
    if (P.state == ST_PLAYING)
        d_triangle(x, y - 8, x + 14, y, x, y + 8, C_BLUE, OPAQUE);
    else if (P.state == ST_PAUSED) {
        d_rect(x, y - 8, 5, 16, C_BLUE, OPAQUE);
        d_rect(x + 9, y - 8, 5, 16, C_BLUE, OPAQUE);
    } else
        d_rect(x, y - 7, 14, 14, C_GREY, OPAQUE);
}

void ui_hint(const char *t)
{
    strncpy(UI.hint, t, sizeof(UI.hint) - 1);
    UI.hint_until = UI.ms + 2200;
}

void ui_draw(const cdo_status_t *s)
{
    const int de = UI.language == S_DE;
    char a[24], b[24], z[64];
    int i, has_disc = P.state >= ST_STOPPED;
    float x, y;

    if (UI.dark) {
        d_rect(0, 0, 640, 448, 0, OPAQUE);
        return;
    }
    d_gradient(0, 0, 640, 448, 0x18223A, 0x070A12);

    /* Header */
    d_logo(52, 39, 18);
    x = 78 + text_left(F_TEXT, 78, 40, "TrackCard", C_WHITE);
    text_left(F_SMALL, x + 9, 42, "by classiphil", C_GREY);
    {
        const char *t = "44,1 kHz \xC2\xB7 Optik direkt", *t2 = "44.1 kHz \xC2\xB7 optical direct";
        float w = text_width(F_SMALL, de ? t : t2) + 24;
        box(604 - w, 28, w, 24, 0x17354A, OPAQUE);
        text_center(F_SMALL, 604 - w / 2, 40, de ? t : t2, C_BLUE);
    }
    d_rect(36, 62, 568, 2, C_BOX, OPAQUE);

    /* Disc */
    if (has_disc) {
        d_disc(150, 184, 106, OPAQUE);
        d_label(150, 184, 41, UI.angle, OPAQUE);
    } else {
        d_logo(152, 186, 104);
    }

    if (P.state == ST_ASK) { /* known CD */
        int at = (P.pos - P.t[P.cur].start) / 75;
        text_left(F_TEXT, 292, 130, de ? "Weiterspielen?" : "Continue?", C_WHITE);
        sprintf(z, de ? "Zuletzt: Titel %d, %02d:%02d" : "Last time: track %d, %02d:%02d", P.t[P.cur].number, at / 60, at % 60);
        text_left(F_SMALL, 292, 160, z, C_GREY);
        symbol(292, 196, 0, de ? "Weiter" : "Continue");
        symbol(292, 226, 3, de ? "Von vorn" : "From the beginning");
        sprintf(z, de ? "Automatisch weiter in %d s" : "Continues by itself in %d s", P.ask_left);
        text_left(F_SMALL, 292, 262, z, C_DIM);
    } else if (P.state < ST_STOPPED) {
        const char *t = P.state == ST_EMPTY ? (de ? "Bitte Audio-CD einlegen" : "Please insert an audio CD")
                      : P.state == ST_LOADING ? (de ? "CD wird gelesen \xE2\x80\x93" : "Reading disc \xE2\x80\x93")
                                             : (de ? "Das ist keine Audio-CD" : "This is not an audio CD");
        if (P.state == ST_LOADING) /* use plain dots instead of the dash */
            t = de ? "CD wird gelesen ..." : "Reading disc ...";
        text_left(F_TEXT, 292, 170, t, C_WHITE);
        text_left(F_SMALL, 292, 200, de ? "Wiedergabe startet von selbst" : "Playback starts automatically", C_GREY);
    } else {
        const track_t *t = &P.t[P.cur];
        int total = t->end - t->start, im = P.pos - t->start, from = P.t[0].start, to = P.t[P.count - 1].end;
        float f = total > 0 ? (float)im / total : 0;
        f = f < 0 ? 0 : f > 1 ? 1 : f;

        state_icon(294, 96);
        sprintf(z, de ? "Titel %d von %d" : "Track %d of %d", t->number, P.t[P.count - 1].number);
        text_left(F_TEXT, 320, 96, z, C_WHITE);
        /* large: the selected time, small next to it: the other track time */
        i = ui_time_seconds(UI.time_mode);
        sprintf(z, "%s%02d:%02d", UI.time_mode ? "-" : "", i / 60, i % 60);
        text_left(F_LARGE, 290, 152, z, C_WHITE);
        i = ui_time_seconds(!UI.time_mode);
        sprintf(z, "%s%02d:%02d", UI.time_mode ? "" : "-", i / 60, i % 60);
        text_right(F_TEXT, 604, 167, z, C_GREY);
        {
            static const char *const kind[][2] = {{"Titelzeit", "Track time"}, {"Rest Titel", "Track left"}, {"Rest CD", "CD left"}};
            text_right(F_SMALL, 604, 96, kind[UI.time_mode][UI.language], C_BLUE);
        }

        box(292, 200, 312, 10, C_BOX, OPAQUE);
        if (f > 0.012f)
            box(292, 200, 312 * f, 10, C_BLUE, OPAQUE);
        format_time(a, P.pos - from);
        format_time(b, to - from);
        sprintf(z, "%s / %s", a, b);
        text_left(F_SMALL, 292, 232, z, C_GREY);
        text_right(F_SMALL, 604, 232, ui_word(W_REPEAT_OFF + P.repeat), P.repeat ? C_BLUE : C_DIM);
        if (P.error)
            text_left(F_SMALL, 292, 258, de ? "Lesefehler \xE2\x80\x93 bitte CD reinigen" : "Read error \xE2\x80\x93 please clean the disc", 0xFFB45C);
        else if (s->restarts) {
            sprintf(z, de ? "Lesen neu angesetzt: %u" : "Read restarts: %u", s->restarts);
            text_left(F_SMALL, 292, 258, z, C_DIM);
        } else if (s->ana_dropouts) {
            sprintf(z, de ? "Analogton: %u Aussetzer" : "Analog audio: %u dropouts", s->ana_dropouts);
            text_left(F_SMALL, 292, 258, z, C_DIM);
        }

        /* Track calendar: 20 boxes per row, two rows per page */
        {
            int page = P.cur / 40 * 40;
            for (i = 0; i < 40 && page + i < P.count; i++) {
                int n = page + i, cur = n == P.cur;
                x = 36 + (i % 20) * 28.5f;
                y = (P.count > 20 ? 297 : 311) + i / 20 * 29;
                box(x, y, 25, 26, cur ? C_BLUE : C_BOX, n < P.cur ? 70 : OPAQUE);
                sprintf(a, "%d", P.t[n].number);
                text_center(F_SMALL, x + 12.5f, y + 13, a, cur ? 0x07101C : n < P.cur ? C_DIM : C_WHITE);
            }
        }
    }

    /* Controls */
    d_rect(36, 362, 568, 2, C_BOX, OPAQUE);
    x = symbol(36, 380, 0, "Play/Pause");
    x = symbol(x, 380, 1, de ? "Stopp" : "Stop");
    x = symbol(x, 380, 2, de ? "Wiederholen" : "Repeat");
    x = key_hint(x, 380, "L", "");
    key_hint(x - 18, 380, "R", de ? "Titel" : "Track");
    x = dpad_key(36, 404, 0);
    x = dpad_key(x + 3, 404, 1) + 7;
    x += text_left(F_SMALL, x, 404, "10 s", C_GREY) + 14;
    x = key_hint(x, 404, "SELECT", de ? "Bild aus" : "Screen off");
    x = key_hint(x, 404, "START", de ? "Beenden" : "Exit");
    symbol(x, 404, 3, de ? "Karte" : "Card");
    /* Sound output: optical is always on, analog is added; current state highlighted */
    x = dpad_key(36, 428, 2) + 7;
    x += text_left(F_SMALL, x, 428, de ? "Nur Optik" : "Optical only", s->analog ? C_DIM : C_BLUE) + 8;
    x += text_left(F_SMALL, x, 428, "/", C_DIM) + 8;
    x += text_left(F_SMALL, x, 428, de ? "Optik + Analog" : "Optical + analog", s->analog ? C_BLUE : C_DIM) + 14;
    x = dpad_key(x, 428, 3) + 7;
    text_left(F_SMALL, x, 428, de ? "Zeitart" : "Time", C_GREY);
    text_right(F_SMALL, 604, 428, "v" VERSION, C_DIM);

    /* Hint */
    if ((int)(UI.hint_until - UI.ms) > 0 && UI.hint[0]) {
        float w = text_width(F_HINT, UI.hint) + 32;
        box(448 - w / 2, 246, w, 32, 0x24507A, OPAQUE);
        text_center(F_HINT, 448, 262, UI.hint, C_WHITE);
    }
    if (UI.dimmed)
        d_rect(0, 0, 640, 448, 0, 88);
}

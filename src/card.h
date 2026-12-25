#ifndef TRACKCARD_CARD_H
#define TRACKCARD_CARD_H
/* Picture for the memory card's display. TrackCard draws every pixel itself, the
 * card only shows it. A change of the design therefore needs no new firmware.
 * No PS2 specifics in here, so it also runs in the tests on a PC. */
#define CARD_W 128
#define CARD_H 64
#define CARD_PAGES (CARD_H / 8)

/* Drawing, (0,0) is the top left corner as the viewer sees it. Upright is for a
 * console that stands on its side: 64 wide, 128 high */
void card_upright(int on);
void card_clear(void);
void card_pixel(int x, int y, int on);
void card_rect(int x, int y, int w, int h, int on);
int card_text_width(int font, const char *s);
int card_text(int font, int x, int baseline, const char *s); /* returns the width */
int card_get(int x, int y);

/* Layout across: two centred lines in the same size, separated by '\n', as large as fits */
void card_layout(const char *text);
/* Layout upright: small label, large number, small label, medium time.
 * An empty number gives the two labels more room, for messages */
void card_layout_upright(const char *top, const char *number, const char *below, const char *time);

/* Display */
int card_probe(void);             /* 1 = there is a display that we can use */
int card_send(int all, int seconds); /* sends what has changed (or everything) and shows it, 0 = ok */
int card_release(void);           /* the card shows its own screen again */
/* Provided by the main program or the test: one MMCE display packet, 0 = ok */
int card_packet(const unsigned char *arg, int len, unsigned char *reply);

#define CARD_FONTS 11
#define CARD_TEXT_FONTS 10 /* 0 = largest, ASCII 32..95 */
#define CARD_NUMBER 10     /* digits only */
typedef struct { unsigned short offset; unsigned char w, h; signed char ox, oy; unsigned char adv; } card_glyph_t;
typedef struct { unsigned char size; unsigned short start; unsigned char cap, first, count; } card_font_t;
extern const card_glyph_t card_glyphs[];
extern const card_font_t card_fonts[];
extern const unsigned char card_bits[];
#endif

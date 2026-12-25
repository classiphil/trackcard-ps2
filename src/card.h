#ifndef TRACKCARD_CARD_H
#define TRACKCARD_CARD_H
/* Picture for the memory card's display. TrackCard draws every pixel itself, the
 * card only shows it. A change of the design therefore needs no new firmware.
 * No PS2 specifics in here, so it also runs in the tests on a PC. */
#define CARD_W 128
#define CARD_H 64
#define CARD_PAGES (CARD_H / 8)

/* Drawing, (0,0) is the top left corner */
void card_clear(void);
void card_pixel(int x, int y, int on);
void card_rect(int x, int y, int w, int h, int on);
int card_text_width(int font, const char *s);
int card_text(int font, int x, int baseline, const char *s); /* returns the width */
int card_get(int x, int y);

/* Layout: two centred lines in the same size, separated by '\n', as large as fits */
void card_layout(const char *text);

/* Display */
int card_probe(void);             /* 1 = there is a display that we can use */
int card_send(int all, int seconds); /* sends what has changed (or everything) and shows it, 0 = ok */
int card_release(void);           /* the card shows its own screen again */
/* Provided by the main program or the test: one MMCE display packet, 0 = ok */
int card_packet(const unsigned char *arg, int len, unsigned char *reply);

#define CARD_FONTS 8 /* 0 = largest */
typedef struct { unsigned short offset; unsigned char w, h; signed char ox, oy; unsigned char adv; } card_glyph_t;
typedef struct { unsigned char size; unsigned short start; unsigned char cap; } card_font_t;
extern const card_glyph_t card_glyphs[]; /* ASCII 32..95 for each font */
extern const card_font_t card_fonts[];
extern const unsigned char card_bits[];
#endif

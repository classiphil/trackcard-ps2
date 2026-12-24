/* erzeugt von tools/gen_assets.py */
#ifndef ASSETS_H
#define ASSETS_H
#define ATLAS_W 512
#define ATLAS_H 256
#define DISC_N 256
#define LABEL_N 128
enum { F_KLEIN, F_TEXT, F_GROSS };
typedef struct { unsigned short code, u, v; unsigned char w, h; signed char ox, oy; unsigned short adv16; } glyph_t;
typedef struct { short start, zahl, oben, unten, kap; } font_t;
extern const glyph_t glyphen[];
extern const font_t schriften[];
extern unsigned char atlas[];
extern unsigned int disc_bild[], label_bild[];
#endif

#ifndef DRAW_H
#define DRAW_H
/* Kleine Zeichenschicht: draw_ps2.c (gsKit) auf der Konsole, test/draw_pc.c fuer
 * Vorschaubilder am PC. Koordinaten immer 640x448, Farben 0xRRGGBB, Alpha 0..128 */
typedef unsigned int farbe_t;
#define DECKEND 128
void d_verlauf(float x, float y, float w, float h, farbe_t oben, farbe_t unten);
void d_rechteck(float x, float y, float w, float h, farbe_t f, int alpha);
void d_atlas(float x, float y, float w, float h, float u, float v, farbe_t f, int alpha); /* 1:1 aus dem Schriftatlas */
void d_disc(float mx, float my, float r, int alpha);
void d_label(float mx, float my, float r, float winkel, int alpha);
void d_dreieck(float x1, float y1, float x2, float y2, float x3, float y3, farbe_t f, int alpha);
#endif

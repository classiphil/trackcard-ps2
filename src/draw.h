#ifndef DRAW_H
#define DRAW_H
/* Small drawing layer: draw_ps2.c (gsKit) on the console, test/draw_pc.c for
 * preview images on a PC. Coordinates are always 640x448, colours 0xRRGGBB, alpha 0..128 */
typedef unsigned int color_t;
#define OPAQUE 128
void d_gradient(float x, float y, float w, float h, color_t top, color_t bottom);
void d_rect(float x, float y, float w, float h, color_t f, int alpha);
void d_atlas(float x, float y, float w, float h, float u, float v, color_t f, int alpha); /* 1:1 from the font atlas */
void d_disc(float mx, float my, float r, int alpha);
void d_logo(float mx, float my, float r); /* large or small version, depending on r */
void d_label(float mx, float my, float r, float angle, int alpha);
void d_triangle(float x1, float y1, float x2, float y2, float x3, float y3, color_t f, int alpha);
#endif

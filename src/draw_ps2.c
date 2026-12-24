/* Zeichenschicht fuer die PS2 (gsKit) */
#include <dmaKit.h>
#include <gsKit.h>
#include <kernel.h>
#include <math.h>
#include <string.h>
#include "assets.h"
#include "draw.h"
#include "draw_ps2.h"

static GSGLOBAL *gs;
static GSTEXTURE t_atlas, t_disc, t_label;
static unsigned int clut[256] __attribute__((aligned(128)));
static float oy, asp; /* Bildversatz (PAL), Ausgleich fuer nicht quadratische Pixel */

static u64 farbe(farbe_t f, int a)
{
    return GS_SETREG_RGBAQ(f >> 16 & 255, f >> 8 & 255, f & 255, a, 0);
}
/* Texturfarbe: 0x80 = unveraendert */
#define TEXWEISS(a) GS_SETREG_RGBAQ(0x80, 0x80, 0x80, a, 0)

static int textur(GSTEXTURE *t, void *daten, int w, int h, int psm, int filter)
{
    int gr = psm == GS_PSM_T8 ? w * h : w * h * 4;
    memset(t, 0, sizeof(*t));
    t->Width = w;
    t->Height = h;
    t->PSM = psm;
    t->Mem = daten;
    t->Filter = filter;
    t->Vram = gsKit_vram_alloc(gs, gsKit_texture_size(w, h, psm), GSKIT_ALLOC_USERBUFFER);
    if (t->Vram == GSKIT_ALLOC_ERROR)
        return 0;
    SyncDCache(daten, (char *)daten + gr);
    if (psm == GS_PSM_T8) {
        t->ClutPSM = GS_PSM_CT32;
        t->Clut = (u32 *)clut;
        t->VramClut = gsKit_vram_alloc(gs, gsKit_texture_size(16, 16, GS_PSM_CT32), GSKIT_ALLOC_USERBUFFER);
        if (t->VramClut == GSKIT_ALLOC_ERROR)
            return 0;
        SyncDCache(clut, (char *)clut + sizeof(clut));
    }
    gsKit_texture_upload(gs, t);
    return 1;
}

int draw_start(void)
{
    int i;
    gs = gsKit_init_global(); /* waehlt PAL oder NTSC nach Konsole */
    gs->PSM = GS_PSM_CT24;
    gs->ZBuffering = GS_SETTING_OFF;
    gs->DoubleBuffering = GS_SETTING_ON;
    gs->PrimAlphaEnable = GS_SETTING_ON;
    gs->PrimAAEnable = GS_SETTING_OFF;
    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC, D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
    dmaKit_chan_init(DMA_CHANNEL_GIF);
    gsKit_init_screen(gs);
    gsKit_mode_switch(gs, GS_ONESHOT);
    gsKit_set_test(gs, GS_ZTEST_OFF);
    gsKit_set_primalpha(gs, GS_SETREG_ALPHA(0, 1, 0, 1, 0), 0);
    gsKit_set_clamp(gs, GS_CMODE_CLAMP);
    oy = gs->Height > 448 ? (gs->Height - 448) / 2 : -8; /* NTSC: Abstand zum unteren Bildrand */
    asp = 640.0f / (gs->Height * 4.0f / 3.0f);
    /* Palette: 0x80, die Textfarbe wirkt dadurch unveraendert, mit steigendem Alpha, in der Speicherordnung des GS (CSM1) */
    for (i = 0; i < 256; i++)
        clut[(i & ~0x18) | (i & 8) << 1 | (i & 16) >> 1] = 0x808080u | (unsigned int)((i + 1) / 2) << 24;
    return textur(&t_atlas, atlas, ATLAS_W, ATLAS_H, GS_PSM_T8, GS_FILTER_NEAREST)
        && textur(&t_disc, disc_bild, DISC_N, DISC_N, GS_PSM_CT32, GS_FILTER_LINEAR)
        && textur(&t_label, label_bild, LABEL_N, LABEL_N, GS_PSM_CT32, GS_FILTER_LINEAR);
}

void draw_beginn(void) { gsKit_clear(gs, GS_SETREG_RGBAQ(0, 0, 0, 0x80, 0)); }

void draw_ende(void)
{
    gsKit_queue_exec(gs);
    gsKit_sync_flip(gs);
}

/* Flaechen ueber das ganze Bild decken bei PAL auch den Rand ab */
static void voll(float *y, float *h)
{
    if (*y == 0 && *h == 448) {
        *y = -oy;
        *h = gs->Height;
    }
}

void d_verlauf(float x, float y, float w, float h, farbe_t o, farbe_t u)
{
    voll(&y, &h);
    y += oy;
    gsKit_prim_quad_gouraud_3d(gs, x, y, 0, x + w, y, 0, x, y + h, 0, x + w, y + h, 0, farbe(o, DECKEND), farbe(o, DECKEND), farbe(u, DECKEND), farbe(u, DECKEND));
}

void d_rechteck(float x, float y, float w, float h, farbe_t f, int a)
{
    voll(&y, &h);
    y += oy;
    gsKit_prim_sprite(gs, x, y, x + w, y + h, 0, farbe(f, a));
}

void d_atlas(float x, float y, float w, float h, float u, float v, farbe_t f, int a)
{
    y += oy;
    gsKit_prim_sprite_texture_3d(gs, &t_atlas, x, y, 0, u, v, x + w, y + h, 0, u + w, v + h,
                                 farbe(f, a));
}

static void bild(GSTEXTURE *t, float mx, float my, float r, float w, int a)
{
    float c = cosf(w) * r, s = sinf(w) * r, n = t->Width;
    my += oy;
    gsKit_prim_quad_texture_3d(gs, t,
                               mx + (-c + s) * asp, my - s - c, 0, 0, 0,
                               mx + (c + s) * asp, my + s - c, 0, n, 0,
                               mx + (-c - s) * asp, my - s + c, 0, 0, n,
                               mx + (c - s) * asp, my + s + c, 0, n, n, TEXWEISS(a));
}
void d_disc(float mx, float my, float r, int a) { bild(&t_disc, mx, my, r, 0, a); }
void d_label(float mx, float my, float r, float w, int a) { bild(&t_label, mx, my, r, w, a); }

void d_dreieck(float x1, float y1, float x2, float y2, float x3, float y3, farbe_t f, int a)
{
    gsKit_prim_triangle(gs, x1, y1 + oy, x2, y2 + oy, x3, y3 + oy, 0, farbe(f, a));
}

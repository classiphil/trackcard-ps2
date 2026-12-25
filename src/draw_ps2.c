/* Drawing layer for the PS2 (gsKit) */
#include <dmaKit.h>
#include <gsKit.h>
#include <kernel.h>
#include <math.h>
#include <string.h>
#include "assets.h"
#include "draw.h"
#include "draw_ps2.h"

static GSGLOBAL *gs;
static GSTEXTURE t_atlas, t_disc, t_label, t_logo, t_logo_small;
static unsigned int clut[256] __attribute__((aligned(128)));
static float oy, asp; /* vertical offset (PAL), correction for non-square pixels */

static u64 color(color_t f, int a)
{
    return GS_SETREG_RGBAQ(f >> 16 & 255, f >> 8 & 255, f & 255, a, 0);
}
/* texture colour: 0x80 = unchanged */
#define TEX_WHITE(a) GS_SETREG_RGBAQ(0x80, 0x80, 0x80, a, 0)

static int make_texture(GSTEXTURE *t, void *feed, int w, int h, int psm, int filter)
{
    int bytes = psm == GS_PSM_T8 ? w * h : w * h * 4;
    memset(t, 0, sizeof(*t));
    t->Width = w;
    t->Height = h;
    t->PSM = psm;
    t->Mem = feed;
    t->Filter = filter;
    t->Vram = gsKit_vram_alloc(gs, gsKit_texture_size(w, h, psm), GSKIT_ALLOC_USERBUFFER);
    if (t->Vram == GSKIT_ALLOC_ERROR)
        return 0;
    SyncDCache(feed, (char *)feed + bytes);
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
    gs = gsKit_init_global(); /* picks PAL or NTSC to match the console */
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
    oy = gs->Height > 448 ? (gs->Height - 448) / 2 : -8; /* NTSC: keep clear of the bottom edge */
    asp = 640.0f / (gs->Height * 4.0f / 3.0f);
    /* Palette: 0x80, so the text colour is used as is, with rising alpha, in the GS memory order (CSM1) */
    for (i = 0; i < 256; i++)
        clut[(i & ~0x18) | (i & 8) << 1 | (i & 16) >> 1] = 0x808080u | (unsigned int)((i + 1) / 2) << 24;
    return make_texture(&t_atlas, atlas, ATLAS_W, ATLAS_H, GS_PSM_T8, GS_FILTER_NEAREST)
        && make_texture(&t_disc, disc_image, DISC_N, DISC_N, GS_PSM_CT32, GS_FILTER_LINEAR)
        && make_texture(&t_logo, logo_big, LOGO_BIG_N, LOGO_BIG_N, GS_PSM_CT32, GS_FILTER_LINEAR)
        && make_texture(&t_logo_small, logo_small, LOGO_SMALL_N, LOGO_SMALL_N, GS_PSM_CT32, GS_FILTER_LINEAR)
        && make_texture(&t_label, label_image, LABEL_N, LABEL_N, GS_PSM_CT32, GS_FILTER_LINEAR);
}

void draw_begin(void) { gsKit_clear(gs, GS_SETREG_RGBAQ(0, 0, 0, 0x80, 0)); }

void draw_end(void)
{
    gsKit_queue_exec(gs);
    gsKit_sync_flip(gs);
}

/* Full-screen areas also cover the border on PAL */
static void cover_screen(float *y, float *h)
{
    if (*y == 0 && *h == 448) {
        *y = -oy;
        *h = gs->Height;
    }
}

void d_gradient(float x, float y, float w, float h, color_t o, color_t u)
{
    cover_screen(&y, &h);
    y += oy;
    gsKit_prim_quad_gouraud_3d(gs, x, y, 0, x + w, y, 0, x, y + h, 0, x + w, y + h, 0, color(o, OPAQUE), color(o, OPAQUE), color(u, OPAQUE), color(u, OPAQUE));
}

void d_rect(float x, float y, float w, float h, color_t f, int a)
{
    cover_screen(&y, &h);
    y += oy;
    gsKit_prim_sprite(gs, x, y, x + w, y + h, 0, color(f, a));
}

void d_atlas(float x, float y, float w, float h, float u, float v, color_t f, int a)
{
    y += oy;
    gsKit_prim_sprite_texture_3d(gs, &t_atlas, x, y, 0, u, v, x + w, y + h, 0, u + w, v + h,
                                 color(f, a));
}

static void draw_image(GSTEXTURE *t, float mx, float my, float r, float w, int a)
{
    float c = cosf(w) * r, s = sinf(w) * r, n = t->Width;
    my += oy;
    gsKit_prim_quad_texture_3d(gs, t,
                               mx + (-c + s) * asp, my - s - c, 0, 0, 0,
                               mx + (c + s) * asp, my + s - c, 0, n, 0,
                               mx + (-c - s) * asp, my - s + c, 0, 0, n,
                               mx + (c - s) * asp, my + s + c, 0, n, n, TEX_WHITE(a));
}
void d_disc(float mx, float my, float r, int a) { draw_image(&t_disc, mx, my, r, 0, a); }
void d_logo(float mx, float my, float r) { draw_image(r < 40 ? &t_logo_small : &t_logo, mx, my, r, 0, OPAQUE); }
void d_label(float mx, float my, float r, float w, int a) { draw_image(&t_label, mx, my, r, w, a); }

void d_triangle(float x1, float y1, float x2, float y2, float x3, float y3, color_t f, int a)
{
    gsKit_prim_triangle(gs, x1, y1 + oy, x2, y2 + oy, x3, y3 + oy, 0, color(f, a));
}

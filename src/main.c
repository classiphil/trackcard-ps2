/* TrackCard - CD player for the PS2: the CD chip feeds 44.1 kHz straight to the
 * optical output, track and time appear on the memory card's display. */
#define NEWLIB_PORT_AWARE
#include <debug.h>
#include <delaythread.h>
#include <fileXio_rpc.h>
#include <iopcontrol.h>
#include <iopheap.h>
#include <kernel.h>
#include <libcdvd.h>
#include <libpad.h>
#include <loadfile.h>
#include <sbv_patches.h>
#include <sifrpc.h>
#include <stdio.h>
#include <string.h>
#include <osd_config.h>
#include <timer.h>
#include "card.h"
#include "draw_ps2.h"
#include "ui.h"
#include "version.h"

#define IRX(n) extern unsigned char n##_irx[]; extern unsigned int size_##n##_irx
IRX(iomanX);
IRX(fileXio);
IRX(sio2man);
IRX(padman);
IRX(mmceman);
IRX(libsd);
IRX(cdopt);

#define MMCE_CMD_DISPLAY 0x70

static char padbuf[256] __attribute__((aligned(64)));
static union { cdo_status_t s; char room[128]; } u __attribute__((aligned(64)));
static int card = -1, card_errors;

/* If something essential is missing, show a plain text screen instead of the UI */
static void text_screen(void)
{
    static int shown;
    if (shown)
        return;
    shown = 1;
    init_scr();
    scr_setCursor(0);
    scr_printf("\n  TrackCard %s\n\n", VERSION);
}

static void fail(void)
{
    text_screen();
    scr_printf("\n  Cannot start / Start nicht moeglich.\n");
    SleepThread();
}

static int load_irx(const char *name, void *irx, unsigned int size)
{
    int ret = 0;
    int id = SifExecModuleBuffer(irx, size, 0, NULL, &ret);
    int ok = id >= 0 && ret != 1;
    if (!ok) {
        text_screen();
        scr_printf("  %s: id %d, ret %d\n", name, id, ret);
    }
    return ok;
}

static int pressed(void)
{
    struct padButtonStatus b;
    static int old = 0;
    int fresh, now, z = padGetState(0, 0);
    if (z != PAD_STATE_STABLE && z != PAD_STATE_FINDCTP1)
        return 0;
    if (padRead(0, 0, &b) == 0)
        return 0;
    now = 0xffff ^ b.btns;
    fresh = now & ~old;
    old = now;
    return fresh;
}

static int cdo(int cmd, unsigned int a, unsigned int b, unsigned int c)
{
    unsigned int arg[3] = {a, b, c};
    return fileXioDevctl("cdo:", cmd, arg, sizeof(arg), NULL, 0);
}

unsigned int hw_play(int from, int to, int lead_in) { return cdo(CDO_PLAY, from, to, lead_in); }
unsigned int hw_pause(void) { return cdo(CDO_PAUSE, 0, 0, 0); }
unsigned int hw_stop(void) { return cdo(CDO_STOP, 0, 0, 0); }

int hw_toc(unsigned char *toc)
{
    u32 x;
    sceCdTrayReq(SCECdTrayCheck, &x);
    if (sceCdDiskReady(1) != SCECdComplete)
        return 0;
    if (!sceCdGetToc(toc))
        return 0;
    return sceCdGetError() == SCECdErNO;
}

int card_packet(const unsigned char *arg, int len, unsigned char *reply)
{
    static const char *dev[] = {"mmce0:", "mmce1:"};
    static unsigned char out[136] __attribute__((aligned(64))), in[64] __attribute__((aligned(64)));
    if (card < 0)
        return -1;
    memcpy(out, arg, len);
    if (fileXioDevctl(dev[card], MMCE_CMD_DISPLAY, out, len, in, reply ? 4 : 0) != 0)
        return -1;
    if (reply)
        memcpy(reply, in, 4);
    return 0;
}

/* Looks for a card whose display we can control */
static void card_find(void)
{
    for (card = 0; card < 2; card++)
        if (card_probe())
            return;
    card = -1;
}

static void card_show(int all)
{
    if (card < 0)
        return;
    if (card_send(all, 5) == 0)
        card_errors = 0;
    else if (++card_errors >= 5)
        card = -1; /* card removed: stop waiting for it */
}

static unsigned int clock_ms(void) { return (unsigned int)(GetTimerSystemTime() / (kBUSCLK / 1000)); }

static void draw_frame(void)
{
    draw_begin();
    ui_draw(&u.s);
    draw_end();
}

int main(void)
{
    int ok = 1, r;
    unsigned int t_card = 0, t_all = 0, t_key, prev_ms;
    char old[40] = "", fresh[40];

    SifInitRpc(0);
    while (!SifIopReset("", 0)) {}
    while (!SifIopSync()) {}
    SifInitRpc(0);
    SifInitIopHeap();
    SifLoadFileInit();
    sbv_patch_enable_lmb();

    UI.language = configGetLanguage() == LANGUAGE_GERMAN ? S_DE : S_EN;
    P.state = ST_LOADING;
    if (!draw_start()) {
        text_screen();
        scr_printf("  gsKit: VRAM\n");
        fail();
    }
    draw_frame();
    draw_frame();

    ok &= load_irx("iomanX", iomanX_irx, size_iomanX_irx);
    ok &= load_irx("fileXio", fileXio_irx, size_fileXio_irx);
    ok &= load_irx("sio2man", sio2man_irx, size_sio2man_irx);
    ok &= load_irx("mmceman", mmceman_irx, size_mmceman_irx);
    ok &= load_irx("padman", padman_irx, size_padman_irx);
    ok &= load_irx("libsd", libsd_irx, size_libsd_irx);
    ok &= load_irx("cdopt", cdopt_irx, size_cdopt_irx);
    if (!ok)
        fail();
    fileXioInit();
    padInit(0);
    padPortOpen(0, 0, padbuf);
    card_find();
    sceCdInit(SCECdINIT);
    r = cdo(CDO_INIT, 0, 0, 0);
    if (r <= 0) {
        text_screen();
        scr_printf("  cdopt: %d\n", r);
        fail();
    }
    cdo(CDO_ROUTE, 1, 0, 0);
    P.state = ST_EMPTY;
    t_key = prev_ms = clock_ms();

    for (;;) {
        unsigned int ms = clock_ms();
        int k = pressed(), t = 0;

        UI.ms = ms;
        if (k)
            t_key = ms;
        UI.dimmed = ms - t_key > 180000; /* burn-in protection after three minutes */
        if (k & PAD_START) {
            hw_stop();
            card_release();
            DelayThread(500000);
            cdo(CDO_ROUTE, 0, 0, 0);
            Exit(0);
        }
        if (k & PAD_SELECT)
            UI.dark = !UI.dark;
        if (k & PAD_CROSS) t |= T_PLAY;
        if (k & PAD_SQUARE) t |= T_STOP;
        if (k & (PAD_R1 | PAD_R2)) t |= T_NEXT;
        if (k & (PAD_L1 | PAD_L2)) t |= T_PREV;
        if (k & PAD_RIGHT) t |= T_FWD10;
        if (k & PAD_LEFT) t |= T_BACK10;
        if (k & PAD_TRIANGLE) t |= T_REPEAT;
        if (k & PAD_UP)
            ui_next_time();
        if (k & PAD_DOWN) {
            int on = cdo(CDO_ANALOG, !u.s.analog, 0, 0);
            ui_hint(ui_word(on > 0 ? W_ANALOG_ON : W_ANALOG_OFF));
        }

        if (fileXioDevctl("cdo:", CDO_STATUS, NULL, 0, &u, sizeof(u)) == 0)
            player_step(t, &u.s, ms);
        if (k & PAD_CIRCLE) {
            cdo(CDO_MODE, !u.s.mode, 0, 0);
            ui_hint(ui_word(u.s.mode ? W_READ_CONTINUOUS : W_READ_BLOCKS));
            if (P.state == ST_PLAYING) { /* start again at the same position */
                player_step(T_PLAY, &u.s, ms);
                player_step(T_PLAY, &u.s, ms);
            }
        }

        ui_card_text(fresh, sizeof(fresh));
        if (strcmp(old, fresh) || ms - t_card > 1500) { /* repeated, or the card returns to its own screen */
            int all = ms - t_all > 10000;
            strcpy(old, fresh);
            card_layout(fresh);
            card_show(all);
            t_card = ms;
            if (all)
                t_all = ms;
        }
        if (P.state == ST_PLAYING)
            UI.angle += (ms - prev_ms) * 0.0012f;
        if (UI.angle > 6.2831853f)
            UI.angle -= 6.2831853f;
        prev_ms = ms;
        draw_frame(); /* waits for vertical blank: 50 or 60 passes per second */
    }
}

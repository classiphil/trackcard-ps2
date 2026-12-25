/* TrackCard - CD player for the PS2: the CD chip feeds 44.1 kHz straight to the
 * optical output, track and time appear on the memory card's display. */
#define NEWLIB_PORT_AWARE
#include <debug.h>
#include <delaythread.h>
#include <fileXio_rpc.h>
#include <io_common.h>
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
#include "resume.h"
#include "settings.h"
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

static int pad_now; /* buttons held at the moment */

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
    pad_now = now;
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

/* The settings are kept in a small text file on the memory card's SD card.
 * Without it everything works too, TrackCard then starts with the defaults. */
static settings_t set, set_saved;
static const char *const settings_file[] = {"mmce0:/TRACKCARD.CFG", "mmce1:/TRACKCARD.CFG"};

static void save_failed(void) { ui_hint(ui_word(W_NOT_SAVED)); }

static void settings_load(void)
{
    static char b[SETTINGS_SIZE + 64] __attribute__((aligned(64)));
    int f, n;
    set = settings_default;
    if (card >= 0 && (f = fileXioOpen(settings_file[card], FIO_O_RDONLY)) >= 0) {
        n = fileXioLseek(f, 0, SEEK_END); /* never ask for more than there is */
        if (n > SETTINGS_SIZE)
            n = SETTINGS_SIZE;
        if (n > 0 && fileXioLseek(f, 0, SEEK_SET) == 0 && fileXioRead(f, b, n) == n) {
            b[n] = 0;
            settings_read(&set, b);
        }
        fileXioClose(f);
    }
    set_saved = set;
}

static void settings_save(void)
{
    static char b[SETTINGS_SIZE] __attribute__((aligned(64)));
    int f;
    if (memcmp(&set, &set_saved, sizeof(set)) == 0)
        return;
    set_saved = set; /* only one attempt for each change */
    if (card < 0)
        return;
    memset(b, '\n', sizeof(b)); /* always the same size, the rest are empty lines */
    b[settings_write(b, &set)] = '\n';
    if ((f = fileXioOpen(settings_file[card], FIO_O_WRONLY | FIO_O_CREAT, 0666)) < 0) {
        save_failed();
        return;
    }
    if (fileXioWrite(f, b, sizeof(b)) != sizeof(b))
        save_failed();
    fileXioClose(f);
}

/* Positions of the CDs played last, see resume.h */
static const char *const resume_file[] = {"mmce0:/TRACKCARD.POS", "mmce1:/TRACKCARD.POS"};
static int resume_file_ok; /* exists and is complete, so single lines can be replaced */

static void resume_load(void)
{
    static char b[RESUME_FILE + 64] __attribute__((aligned(64)));
    int f, n;
    if (card < 0 || (f = fileXioOpen(resume_file[card], FIO_O_RDONLY)) < 0)
        return;
    n = fileXioLseek(f, 0, SEEK_END);
    if (n == RESUME_FILE && fileXioLseek(f, 0, SEEK_SET) == 0 && fileXioRead(f, b, n) == n) {
        resume_file_ok = 1;
        resume_read(b, n);
    }
    fileXioClose(f);
}

static void resume_save(int slot)
{
    static char b[RESUME_FILE] __attribute__((aligned(64)));
    int f, i;
    if (slot < 0 || card < 0)
        return;
    if (resume_file_ok) {
        if ((f = fileXioOpen(resume_file[card], FIO_O_WRONLY)) < 0) {
            resume_file_ok = 0; /* gone: create it again next time */
            save_failed();
            return;
        }
        resume_line(slot, b);
        if (fileXioLseek(f, slot * RESUME_LINE, SEEK_SET) != slot * RESUME_LINE || fileXioWrite(f, b, RESUME_LINE) != RESUME_LINE)
            save_failed();
    } else {
        if ((f = fileXioOpen(resume_file[card], FIO_O_WRONLY | FIO_O_CREAT | FIO_O_TRUNC, 0666)) < 0) {
            save_failed();
            return;
        }
        for (i = 0; i < RESUME_DISCS; i++)
            resume_line(i, b + i * RESUME_LINE);
        resume_file_ok = fileXioWrite(f, b, RESUME_FILE) == RESUME_FILE;
        if (!resume_file_ok)
            save_failed();
    }
    fileXioClose(f);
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
    unsigned int t_card = 0, t_all = 0, t_circle = 0, t_key, prev_ms;
    int turned = 0, asking;
    static union { char text[40]; card_lines_t l; } old, fresh; /* starts as zeros */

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
    settings_load();
    resume_load();
    sceCdInit(SCECdINIT);
    r = cdo(CDO_INIT, 0, 0, 0);
    if (r <= 0) {
        text_screen();
        scr_printf("  cdopt: %d\n", r);
        fail();
    }
    cdo(CDO_ROUTE, 1, 0, 0);
    cdo(CDO_ANALOG, set.analog, 0, 0);
    cdo(CDO_MODE, set.blocks, 0, 0);
    UI.time_mode = set.time;
    P.repeat = set.repeat;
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
            settings_save();
            resume_save(resume_exit());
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
        asking = P.state == ST_ASK;
        if (asking && (k & PAD_CIRCLE))
            t |= T_RESTART;
        if (k & PAD_UP)
            ui_next_time();
        if (k & PAD_DOWN) {
            set.analog = cdo(CDO_ANALOG, !u.s.analog, 0, 0) > 0;
            ui_hint(ui_word(set.analog ? W_ANALOG_ON : W_ANALOG_OFF));
        }

        if (fileXioDevctl("cdo:", CDO_STATUS, NULL, 0, &u, sizeof(u)) == 0)
            player_step(t, &u.s, ms);
        resume_save(resume_step(t, ms));
        /* circle: short = turn the card's picture, held for 2 s = read mode */
        if ((k & PAD_CIRCLE) && !asking)
            t_circle = ms | 1;
        if (t_circle && (int)(ms - t_circle) > 2000) {
            t_circle = 0;
            set.blocks = !u.s.mode;
            cdo(CDO_MODE, set.blocks, 0, 0);
            ui_hint(ui_word(u.s.mode ? W_READ_CONTINUOUS : W_READ_BLOCKS));
            if (P.state == ST_PLAYING) { /* start again at the same position */
                player_step(T_PLAY, &u.s, ms);
                player_step(T_PLAY, &u.s, ms);
            }
        } else if (t_circle && !(pad_now & PAD_CIRCLE)) {
            t_circle = 0;
            set.upright = !set.upright;
            turned = 1;
            ui_hint(ui_word(set.upright ? W_CARD_UPRIGHT : W_CARD_ACROSS));
        }

        if (set.upright)
            ui_card_lines(&fresh.l);
        else
            ui_card_text(fresh.text, sizeof(fresh.text));
        if (turned || memcmp(&old, &fresh, sizeof(old)) || ms - t_card > 1500) { /* repeated, or the card returns to its own screen */
            int all = ms - t_all > 10000;
            turned = 0;
            old = fresh;
            if (set.upright)
                card_layout_upright(fresh.l.top, fresh.l.number, fresh.l.below, fresh.l.time);
            else
                card_layout(fresh.text);
            card_show(all);
            t_card = ms;
            if (all)
                t_all = ms;
        }
        /* save two seconds after the last key press, so that trying things out writes only once */
        set.time = UI.time_mode;
        set.repeat = P.repeat;
        if (ms - t_key > 2000)
            settings_save();

        if (P.state == ST_PLAYING)
            UI.angle += (ms - prev_ms) * 0.0012f;
        if (UI.angle > 6.2831853f)
            UI.angle -= 6.2831853f;
        prev_ms = ms;
        draw_frame(); /* waits for vertical blank: 50 or 60 passes per second */
    }
}

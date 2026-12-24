/* TrackCard - CD-Player fuer die PS2: Der CD-Chip gibt 44,1 kHz direkt auf die
 * Optikbuchse, Titel und Zeit stehen auf dem Display der Speicherkarte. */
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

#define MMCE_CMD_PING     0x01
#define MMCE_CMD_SET_TEXT 0x70

static char padbuf[256] __attribute__((aligned(64)));
static union { cdo_status_t s; char platz[128]; } u __attribute__((aligned(64)));
static int karte = -1, kartenfehler;

/* Fehlt etwas Wichtiges, erscheint statt der Oberflaeche ein einfacher Textschirm */
static void textschirm(void)
{
    static int da;
    if (da)
        return;
    da = 1;
    init_scr();
    scr_setCursor(0);
    scr_printf("\n  TrackCard %s\n\n", VERSION);
}

static void ende_mit_text(void)
{
    textschirm();
    scr_printf("\n  Start nicht moeglich / cannot start.\n");
    SleepThread();
}

static int lade(const char *name, void *irx, unsigned int size)
{
    int ret = 0;
    int id = SifExecModuleBuffer(irx, size, 0, NULL, &ret);
    int ok = id >= 0 && ret != 1;
    if (!ok) {
        textschirm();
        scr_printf("  %s: id %d, ret %d\n", name, id, ret);
    }
    return ok;
}

static int gedrueckt(void)
{
    struct padButtonStatus b;
    static int alt = 0;
    int neu, jetzt, z = padGetState(0, 0);
    if (z != PAD_STATE_STABLE && z != PAD_STATE_FINDCTP1)
        return 0;
    if (padRead(0, 0, &b) == 0)
        return 0;
    jetzt = 0xffff ^ b.btns;
    neu = jetzt & ~alt;
    alt = jetzt;
    return neu;
}

static int cdo(int cmd, unsigned int a, unsigned int b, unsigned int c)
{
    unsigned int arg[3] = {a, b, c};
    return fileXioDevctl("cdo:", cmd, arg, sizeof(arg), NULL, 0);
}

unsigned int hw_play(int von, int bis, int vorlauf) { return cdo(CDO_PLAY, von, bis, vorlauf); }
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

static void kartentext(const char *t)
{
    static const char *dev[] = {"mmce0:", "mmce1:"};
    if (karte < 0)
        return;
    if (fileXioDevctl(dev[karte], MMCE_CMD_SET_TEXT, (void *)t, strlen(t) + 1, NULL, 0) == 0)
        kartenfehler = 0;
    else if (++kartenfehler >= 5)
        karte = -1; /* Karte gezogen: nicht weiter darauf warten */
}

static unsigned int uhr_ms(void) { return (unsigned int)(GetTimerSystemTime() / (kBUSCLK / 1000)); }

static void zeichne(void)
{
    draw_beginn();
    ui_zeichnen(&u.s);
    draw_ende();
}

int main(void)
{
    int ok = 1, i, r;
    unsigned int t_text = 0, t_taste, vorher;
    char alt[40] = "", neu[40];

    SifInitRpc(0);
    while (!SifIopReset("", 0)) {}
    while (!SifIopSync()) {}
    SifInitRpc(0);
    SifInitIopHeap();
    SifLoadFileInit();
    sbv_patch_enable_lmb();

    UI.sprache = configGetLanguage() == LANGUAGE_GERMAN ? S_DE : S_EN;
    P.zustand = Z_LADEN;
    if (!draw_start()) {
        textschirm();
        scr_printf("  gsKit: VRAM\n");
        ende_mit_text();
    }
    zeichne();
    zeichne();

    ok &= lade("iomanX", iomanX_irx, size_iomanX_irx);
    ok &= lade("fileXio", fileXio_irx, size_fileXio_irx);
    ok &= lade("sio2man", sio2man_irx, size_sio2man_irx);
    ok &= lade("mmceman", mmceman_irx, size_mmceman_irx);
    ok &= lade("padman", padman_irx, size_padman_irx);
    ok &= lade("libsd", libsd_irx, size_libsd_irx);
    ok &= lade("cdopt", cdopt_irx, size_cdopt_irx);
    if (!ok)
        ende_mit_text();
    fileXioInit();
    padInit(0);
    padPortOpen(0, 0, padbuf);
    for (i = 0; i < 2 && karte < 0; i++)
        if (fileXioDevctl(i ? "mmce1:" : "mmce0:", MMCE_CMD_PING, NULL, 0, NULL, 0) >= 0)
            karte = i;
    sceCdInit(SCECdINIT);
    r = cdo(CDO_INIT, 0, 0, 0);
    if (r <= 0) {
        textschirm();
        scr_printf("  cdopt: %d\n", r);
        ende_mit_text();
    }
    cdo(CDO_WEG, 1, 0, 0);
    P.zustand = Z_LEER;
    t_taste = vorher = uhr_ms();

    for (;;) {
        unsigned int ms = uhr_ms();
        int k = gedrueckt(), t = 0;

        UI.ms = ms;
        if (k)
            t_taste = ms;
        UI.gedimmt = ms - t_taste > 180000; /* Einbrennschutz nach drei Minuten */
        if (k & PAD_START) {
            hw_stop();
            kartentext("");
            DelayThread(500000);
            cdo(CDO_WEG, 0, 0, 0);
            Exit(0);
        }
        if (k & PAD_SELECT)
            UI.dunkel = !UI.dunkel;
        if (k & PAD_CROSS) t |= T_PLAY;
        if (k & PAD_SQUARE) t |= T_STOP;
        if (k & (PAD_R1 | PAD_R2)) t |= T_VOR;
        if (k & (PAD_L1 | PAD_L2)) t |= T_ZURUECK;
        if (k & PAD_RIGHT) t |= T_VOR10;
        if (k & PAD_LEFT) t |= T_ZUR10;
        if (k & PAD_TRIANGLE) t |= T_WDH;
        if (k & PAD_UP)
            ui_zeit_weiter();
        if (k & PAD_DOWN) {
            int an = cdo(CDO_ANALOG, !u.s.analog, 0, 0);
            ui_hinweis(ui_wort(an > 0 ? W_ANA_AN : W_ANA_AUS));
        }

        if (fileXioDevctl("cdo:", CDO_STATUS, NULL, 0, &u, sizeof(u)) == 0)
            player_schritt(t, &u.s, ms);
        if (k & PAD_CIRCLE) {
            cdo(CDO_MODUS, !u.s.modus, 0, 0);
            ui_hinweis(ui_wort(u.s.modus ? W_LES_DURCH : W_LES_BLOCK));
            if (P.zustand == Z_SPIELT) { /* an gleicher Stelle neu ansetzen */
                player_schritt(T_PLAY, &u.s, ms);
                player_schritt(T_PLAY, &u.s, ms);
            }
        }

        ui_kartentext(neu, sizeof(neu));
        if (strcmp(alt, neu) || ms - t_text > 1500) {
            strcpy(alt, neu);
            kartentext(neu);
            t_text = ms;
        }
        if (P.zustand == Z_SPIELT)
            UI.winkel += (ms - vorher) * 0.0012f;
        if (UI.winkel > 6.2831853f)
            UI.winkel -= 6.2831853f;
        vorher = ms;
        zeichne(); /* wartet auf den Bildwechsel: 50 bzw. 60 Durchlaeufe je Sekunde */
    }
}

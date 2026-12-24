#include <cdvdman.h>
#include <dmacman.h>
#include <intrman.h>
#include <iomanX.h>
#include <irx.h>
#include <libsd.h>
#include <loadcore.h>
#include <sysclib.h>
#include <sysmem.h>
#include <thbase.h>
#include "analog.h"
#include "engine.h"

IRX_ID("cdopt", 1, 0);

#define SPU(o) (*(volatile u16 *)(0xBF900000 + (o)))
#define CDR(o) (*(volatile u8 *)(0xBF402000 + (o)))
#define SEKTOR 2352
#define WORTE  12 /* pro DMA-Block, 49 Bloecke = 1 Sektor */

static void *puffer;
static unsigned int ring_pos, dma_basis, dma_sekt, dma_adr;

int hw_sperren(void) { int s; CpuSuspendIntr(&s); return s; }
void hw_entsperren(int s) { CpuResumeIntr(s); }
void hw_warte_ms(unsigned int ms) { DelayThread(ms * 1000); }
int hw_bereit(void) { return (CDR(0x05) & 0xC0) == 0x40; }
int hw_fehler(void) { return CDR(0x06); }
int hw_typ(void) { return CDR(0x0F); }
int hw_laufwerk(void) { return CDR(0x0A); }
void hw_abbruch(void) { CDR(0x07) = 1; }

void hw_dma_stop(void)
{
    dmac_ch_set_chcr(3, 0);
    dmac_ch_get_chcr(3);
}

void hw_dma_start(unsigned int n, int neu)
{
    int alt, s;
    if (neu)
        DisableIntr(IOP_IRQ_DMA_CDVD, &alt); /* wir fragen selbst ab */
    hw_dma_stop();
    if (neu)
        CDR(0x06) = 140; /* 2352-Byte-Sektoren */
    CpuSuspendIntr(&s);
    if (neu) {
        ring_pos = 0;
        dma_basis = 0;
    } else {
        dma_basis += dma_sekt * 588;
    }
    dma_sekt = n;
    dma_adr = ((u32)puffer & 0x1FFFFFFF) + ring_pos * SEKTOR;
    ring_pos = (ring_pos + n) % eng_blocksekt;
    dmac_ch_set_madr(3, dma_adr);
    dmac_ch_set_bcr(3, ((n * 49) << 16) | WORTE);
    dmac_ch_set_chcr(3, 0x41000200);
    dmac_ch_get_chcr(3);
    CpuResumeIntr(s);
}

unsigned int hw_dma_platz(void) { return eng_blocksekt - ring_pos; }

/* Bisher angekommene Abtastwerte seit Beginn des Lesebefehls */
static unsigned int angekommen(void)
{
    unsigned int n, m, voll;
    int s;
    CpuSuspendIntr(&s);
    voll = dma_sekt * 588;
    if (dmac_ch_get_chcr(3) & 0x01000000) {
        n = (dma_sekt * 49 - (dmac_ch_get_bcr(3) >> 16)) * WORTE;
        m = (dmac_ch_get_madr(3) & 0x1FFFFFFF) - dma_adr;
        m = m / 4 <= voll ? m / 4 : 0;
        if (n > voll || n < m)
            n = m;
        n = n > 2 * WORTE ? n - 2 * WORTE : 0; /* Rest kann noch unterwegs sein */
    } else {
        n = voll;
    }
    n += dma_basis;
    CpuResumeIntr(s);
    return n;
}

int hw_dma_fertig(void) { return (dmac_ch_get_chcr(3) & 0x01000000) == 0; }
unsigned int hw_dma_rest(void) { return ((dmac_ch_get_bcr(3) >> 16) + 48) / 49; }

void hw_lesen(unsigned int lbn, unsigned int n)
{
    int i, s;
    u8 p[11];
    for (i = 0; i < 4; i++) {
        p[i] = lbn >> (8 * i);
        p[4 + i] = n >> (8 * i);
    }
    p[8] = 8; /* Leseversuche */
    p[9] = 1; /* 1x = Echtzeit */
    p[10] = 0; /* 2352 Byte */
    CpuSuspendIntr(&s);
    for (i = 0; i < 11; i++)
        CDR(0x05) = p[i];
    CDR(0x04) = 0x07; /* ReadCDDA */
    CpuResumeIntr(s);
}

void hw_motor_aus(void) { sceCdStop(); }

/* 7C0: 0x08 = Digitaleingang vom CD-Chip durchreichen, 0x20 = eigenes PCM.
 * Direkt in einem Schreibzugriff, damit kein Zwischenzustand hoerbar wird. */
static int weg_an, ist_stumm = 1;

/* ---- Analogton: SPU2-Kern 1 spielt aus einer Endlosschleife von 16 Bloecken.
 * Der Thread hat niedrige Prioritaet, das Lesen und die Optik gehen vor. */
#define AB ANA_BLOECKE
static short ausgabe[AB][512] __attribute__((aligned(64)));
static volatile unsigned int ana_gen, ana_start; /* gen zaehlt mit jeder Stummschaltung */
static volatile int ana_erlaubt;

static void ana_laut(int an)
{
    sceSdSetParam(1 | SD_PARAM_BVOLL, an ? 0x7fff : 0);
    sceSdSetParam(1 | SD_PARAM_BVOLR, an ? 0x7fff : 0);
}

static int ana_spielt(void)
{
    u32 a = sceSdBlockTransStatus(1, 0) & 0xFFFFFF, b = (u32)ausgabe & 0xFFFFFF;
    return a < b ? 0 : ((a - b) / 1024) % AB;
}

static void ana_thread(void *arg)
{
    ana_t z;
    unsigned int gen = ~0u;
    int s, offen = 0;
    (void)arg;
    memset(&z, 0, sizeof(z));
    for (;;) {
        unsigned int g = ana_gen;
        if (g != gen) { /* neue Stelle: alten Ton aus der Schleife nehmen */
            memset(ausgabe, 0, sizeof(ausgabe));
            ana_neu(&z);
            offen = 0;
            gen = g;
        }
        if (!st.analog || !ana_erlaubt || g != ana_gen) {
            DelayThread(5000);
            continue;
        }
        if (!z.bereit)
            z.rp = ana_start;
        s = ana_fuellen(&z, ausgabe, (const unsigned int *)puffer, eng_blocksekt * 588, angekommen, ana_spielt);
        if (s && g == ana_gen)
            st.ana_luecken++;
        if (z.laeuft && !offen) {
            CpuSuspendIntr(&s);
            if (g == ana_gen && st.analog) {
                ana_laut(1);
                offen = 1;
            }
            CpuResumeIntr(s);
        }
        DelayThread(4000);
    }
}

static void ausgang(void)
{
    if (!weg_an || ist_stumm) {
        /* erst den Analogton weg: bei Stummschaltung liegt der Mischer auf der Optik */
        int s;
        CpuSuspendIntr(&s);
        ana_erlaubt = 0;
        ana_gen++;
        ana_laut(0);
        CpuResumeIntr(s);
        DelayThread(100);
    }
    if (!weg_an)
        return;
    if (ist_stumm) {
        SPU(0x7C0) = 0xC032; /* digitale Stille, der DAC behaelt ein Signal */
        sceSdSetParam(1 | SD_PARAM_AVOLL, 0);
        sceSdSetParam(1 | SD_PARAM_AVOLR, 0);
    } else {
        SPU(0x7C0) = 0xC01A;
        sceSdSetParam(1 | SD_PARAM_AVOLL, 0x7fff);
        sceSdSetParam(1 | SD_PARAM_AVOLR, 0x7fff);
    }
}

void hw_stumm(int an)
{
    if (an == ist_stumm)
        return;
    ist_stumm = an;
    if (!an) {
        /* der letzte fertige Sektor ist der erste hoerbare */
        ana_start = dma_basis + (dma_sekt - 1) * 588;
        ana_erlaubt = 1;
    }
    ausgang();
}

static void arbeiter(void *arg)
{
    (void)arg;
    for (;;)
        eng_schritt();
}

static int ana_da;
static int start_init(void)
{
    iop_thread_t t;
    u32 frei;
    int id;
    if (puffer)
        return eng_blocksekt;
    if (sceSdInit(0) < 0)
        return -1;
    sceSdSetParam(0 | SD_PARAM_BVOLL, 0);
    sceSdSetParam(0 | SD_PARAM_BVOLR, 0);
    sceSdSetParam(1 | SD_PARAM_BVOLL, 0);
    sceSdSetParam(1 | SD_PARAM_BVOLR, 0);
    sceSdSetParam(1 | SD_PARAM_AVOLL, 0x7fff);
    sceSdSetParam(1 | SD_PARAM_AVOLR, 0x7fff);
    sceSdSetParam(1 | SD_PARAM_MVOLL, 0x3fff);
    sceSdSetParam(1 | SD_PARAM_MVOLR, 0x3fff);
    frei = QueryMaxFreeMemSize();
    if (frei < 0x20000 + 16 * SEKTOR)
        return -2;
    eng_blocksekt = (frei - 0x20000) / SEKTOR;
    if (eng_blocksekt > 1300) /* DMA-Zaehler hat 16 Bit */
        eng_blocksekt = 1300;
    puffer = AllocSysMemory(ALLOC_FIRST, eng_blocksekt * SEKTOR, NULL);
    if (!puffer)
        return -3;
    t.attr = TH_C;
    t.option = 0;
    t.thread = arbeiter;
    t.stacksize = 0x1000;
    t.priority = 0x1A; /* kurz und selten aktiv, muss aber puenktlich sein */
    id = CreateThread(&t);
    if (id < 0)
        return -4;
    StartThread(id, NULL);
    /* Analogton: gelingt der Start nicht, bleibt er einfach aus */
    t.thread = ana_thread;
    t.priority = 0x7A; /* alles andere geht vor */
    if (eng_blocksekt >= ANA_MIN_RING && (id = CreateThread(&t)) >= 0
        && sceSdBlockTrans(1, SD_TRANS_WRITE | SD_TRANS_LOOP, (u8 *)ausgabe, sizeof(ausgabe), 0) >= 0) {
        ana_da = 1;
        st.analog = 1;
        StartThread(id, NULL);
    }
    return eng_blocksekt;
}

static int devctl(iomanX_iop_file_t *f, const char *name, int cmd, void *arg, unsigned int al, void *buf, unsigned int bl)
{
    u32 *a = arg;
    (void)f; (void)name; (void)al;
    switch (cmd) {
        case CDO_INIT:
            return start_init();
        case CDO_WEG: {
            u8 in = 1, out[16];
            weg_an = 0;
            SPU(0x7C0) = 0xC012;
            if (a[0]) {
                memset(out, 0, sizeof(out));
                sceCdApplySCmd(0x14, &in, 1, out); /* Digital-Out des DSP an */
            }
            /* setzt Kanalstatus (CD, keine Kopiersperre) und laesst den Ausgang aus */
            sceSdSetCoreAttr(SD_CORE_SPDIF_MODE, 2);
            if (a[0]) {
                weg_an = 1;
                ausgang();
            } else {
                SPU(0x7C0) = 0xC032;
            }
            return 0;
        }
        case CDO_PLAY:
            eng_befehl(1, a[0], a[1], a[2]);
            return st.seq;
        case CDO_PAUSE:
            eng_befehl(2, 0, 0, 0);
            return st.seq;
        case CDO_STOP:
            eng_befehl(3, 0, 0, 0);
            return st.seq;
        case CDO_MODUS:
            st.modus = a[0];
            return 0;
        case CDO_ANALOG: {
            int s;
            CpuSuspendIntr(&s);
            st.analog = a[0] && ana_da;
            ana_gen++;
            ana_laut(0);
            if (!ist_stumm) /* mitten im Lied: bei den neuesten Daten einsteigen */
                ana_start = dma_basis;
            CpuResumeIntr(s);
            return st.analog;
        }
        case CDO_STATUS: {
            int s;
            if (bl < sizeof(st))
                return -1;
            CpuSuspendIntr(&s);
            memcpy(buf, (void *)&st, sizeof(st));
            CpuResumeIntr(s);
            return 0;
        }
    }
    return -1;
}

static int nix(void) { return 0; }
#define N ((void *)nix)
static iomanX_iop_device_ops_t ops = {
    N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N,
    N, N, N, N, N, N, devctl, N, N, N};
static iomanX_iop_device_t dev = {"cdo", IOP_DT_FS | IOP_DT_FSEXT, 1, "CD direkt auf Optik", &ops};

int _start(int argc, char *argv[])
{
    (void)argc; (void)argv;
    return iomanX_AddDrv(&dev) < 0 ? MODULE_NO_RESIDENT_END : MODULE_RESIDENT_END;
}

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
#define SECTOR 2352
#define WORDS  12 /* per DMA block, 49 blocks = 1 sector */

static void *dma_buf;
static unsigned int ring_pos, dma_base, dma_sectors, dma_addr;

int hw_lock(void) { int s; CpuSuspendIntr(&s); return s; }
void hw_unlock(int s) { CpuResumeIntr(s); }
void hw_wait_ms(unsigned int ms) { DelayThread(ms * 1000); }
int hw_ready(void) { return (CDR(0x05) & 0xC0) == 0x40; }
int hw_error(void) { return CDR(0x06); }
int hw_type(void) { return CDR(0x0F); }
int hw_drive(void) { return CDR(0x0A); }
void hw_abort(void) { CDR(0x07) = 1; }

void hw_dma_stop(void)
{
    dmac_ch_set_chcr(3, 0);
    dmac_ch_get_chcr(3);
}

void hw_dma_start(unsigned int n, int fresh)
{
    int old, s;
    if (fresh)
        DisableIntr(IOP_IRQ_DMA_CDVD, &old); /* we poll instead */
    hw_dma_stop();
    if (fresh)
        CDR(0x06) = 140; /* 2352-byte sectors */
    CpuSuspendIntr(&s);
    if (fresh) {
        ring_pos = 0;
        dma_base = 0;
    } else {
        dma_base += dma_sectors * 588;
    }
    dma_sectors = n;
    dma_addr = ((u32)dma_buf & 0x1FFFFFFF) + ring_pos * SECTOR;
    ring_pos = (ring_pos + n) % eng_block_sectors;
    dmac_ch_set_madr(3, dma_addr);
    dmac_ch_set_bcr(3, ((n * 49) << 16) | WORDS);
    dmac_ch_set_chcr(3, 0x41000200);
    dmac_ch_get_chcr(3);
    CpuResumeIntr(s);
}

unsigned int hw_dma_room(void) { return eng_block_sectors - ring_pos; }

/* Samples received since the start of the read command */
static unsigned int samples_arrived(void)
{
    unsigned int n, m, full;
    int s;
    CpuSuspendIntr(&s);
    full = dma_sectors * 588;
    if (dmac_ch_get_chcr(3) & 0x01000000) {
        n = (dma_sectors * 49 - (dmac_ch_get_bcr(3) >> 16)) * WORDS;
        m = (dmac_ch_get_madr(3) & 0x1FFFFFFF) - dma_addr;
        m = m / 4 <= full ? m / 4 : 0;
        if (n > full || n < m)
            n = m;
        n = n > 2 * WORDS ? n - 2 * WORDS : 0; /* the rest may still be on its way */
    } else {
        n = full;
    }
    n += dma_base;
    CpuResumeIntr(s);
    return n;
}

int hw_dma_done(void) { return (dmac_ch_get_chcr(3) & 0x01000000) == 0; }
unsigned int hw_dma_left(void) { return ((dmac_ch_get_bcr(3) >> 16) + 48) / 49; }

void hw_read(unsigned int lbn, unsigned int n)
{
    int i, s;
    u8 p[11];
    for (i = 0; i < 4; i++) {
        p[i] = lbn >> (8 * i);
        p[4 + i] = n >> (8 * i);
    }
    p[8] = 8; /* read attempts */
    p[9] = 1; /* 1x = real time */
    p[10] = 0; /* 2352 bytes */
    CpuSuspendIntr(&s);
    for (i = 0; i < 11; i++)
        CDR(0x05) = p[i];
    CDR(0x04) = 0x07; /* ReadCDDA */
    CpuResumeIntr(s);
}

void hw_motor_off(void) { sceCdStop(); }

/* 7C0: 0x08 = pass through the digital input from the CD chip, 0x20 = own PCM.
 * Written in one access so that no intermediate state can be heard. */
static int routed, is_muted = 1;

/* ---- Analog audio: SPU2 core 1 plays from an endless loop of 16 blocks.
 * The thread has low priority, reading and the optical output come first. */
#define ANA_N ANA_BLOCKS
static short ana_buf[ANA_N][512] __attribute__((aligned(64)));
static volatile unsigned int ana_gen, ana_start; /* gen counts up with every mute */
static volatile int ana_allowed;

static void ana_volume(int on)
{
    sceSdSetParam(1 | SD_PARAM_BVOLL, on ? 0x7fff : 0);
    sceSdSetParam(1 | SD_PARAM_BVOLR, on ? 0x7fff : 0);
}

static int ana_play_block(void)
{
    u32 a = sceSdBlockTransStatus(1, 0) & 0xFFFFFF, b = (u32)ana_buf & 0xFFFFFF;
    return a < b ? 0 : ((a - b) / 1024) % ANA_N;
}

static void ana_thread(void *arg)
{
    ana_t z;
    unsigned int gen = ~0u;
    int s, opened = 0;
    (void)arg;
    memset(&z, 0, sizeof(z));
    for (;;) {
        unsigned int g = ana_gen;
        if (g != gen) { /* new position: remove old audio from the loop */
            memset(ana_buf, 0, sizeof(ana_buf));
            ana_reset(&z);
            opened = 0;
            gen = g;
        }
        if (!st.analog || !ana_allowed || g != ana_gen) {
            DelayThread(5000);
            continue;
        }
        if (!z.ready)
            z.rp = ana_start;
        s = ana_fill(&z, ana_buf, (const unsigned int *)dma_buf, eng_block_sectors * 588, samples_arrived, ana_play_block);
        if (s && g == ana_gen)
            st.ana_dropouts++;
        if (z.running && !opened) {
            CpuSuspendIntr(&s);
            if (g == ana_gen && st.analog) {
                ana_volume(1);
                opened = 1;
            }
            CpuResumeIntr(s);
        }
        DelayThread(4000);
    }
}

static void apply_output(void)
{
    if (!routed || is_muted) {
        /* analog off first: while muted, the mixer is connected to the optical output */
        int s;
        CpuSuspendIntr(&s);
        ana_allowed = 0;
        ana_gen++;
        ana_volume(0);
        CpuResumeIntr(s);
        DelayThread(100);
    }
    if (!routed)
        return;
    if (is_muted) {
        SPU(0x7C0) = 0xC032; /* digital silence, the DAC keeps a signal */
        sceSdSetParam(1 | SD_PARAM_AVOLL, 0);
        sceSdSetParam(1 | SD_PARAM_AVOLR, 0);
    } else {
        SPU(0x7C0) = 0xC01A;
        sceSdSetParam(1 | SD_PARAM_AVOLL, 0x7fff);
        sceSdSetParam(1 | SD_PARAM_AVOLR, 0x7fff);
    }
}

void hw_mute(int on)
{
    if (on == is_muted)
        return;
    is_muted = on;
    if (!on) {
        /* the last finished sector is the first audible one */
        ana_start = dma_base + (dma_sectors - 1) * 588;
        ana_allowed = 1;
    }
    apply_output();
}

static void worker(void *arg)
{
    (void)arg;
    for (;;)
        eng_step();
}

static int ana_available;
static int start_init(void)
{
    iop_thread_t t;
    u32 free_mem;
    int id;
    if (dma_buf)
        return eng_block_sectors;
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
    free_mem = QueryMaxFreeMemSize();
    if (free_mem < 0x20000 + 16 * SECTOR)
        return -2;
    eng_block_sectors = (free_mem - 0x20000) / SECTOR;
    if (eng_block_sectors > 1300) /* the DMA counter has 16 bits */
        eng_block_sectors = 1300;
    dma_buf = AllocSysMemory(ALLOC_FIRST, eng_block_sectors * SECTOR, NULL);
    if (!dma_buf)
        return -3;
    t.attr = TH_C;
    t.option = 0;
    t.thread = worker;
    t.stacksize = 0x1000;
    t.priority = 0x1A; /* active briefly and rarely, but has to be on time */
    id = CreateThread(&t);
    if (id < 0)
        return -4;
    StartThread(id, NULL);
    /* Analog audio: if it cannot start, it simply stays off */
    t.thread = ana_thread;
    t.priority = 0x7A; /* everything else comes first */
    if (eng_block_sectors >= ANA_MIN_RING && (id = CreateThread(&t)) >= 0
        && sceSdBlockTrans(1, SD_TRANS_WRITE | SD_TRANS_LOOP, (u8 *)ana_buf, sizeof(ana_buf), 0) >= 0) {
        ana_available = 1;
        st.analog = 1;
        StartThread(id, NULL);
    }
    return eng_block_sectors;
}

static int devctl(iomanX_iop_file_t *f, const char *name, int cmd, void *arg, unsigned int al, void *buf, unsigned int bl)
{
    u32 *a = arg;
    (void)f; (void)name; (void)al;
    switch (cmd) {
        case CDO_INIT:
            return start_init();
        case CDO_ROUTE: {
            u8 in = 1, out[16];
            routed = 0;
            SPU(0x7C0) = 0xC012;
            if (a[0]) {
                memset(out, 0, sizeof(out));
                sceCdApplySCmd(0x14, &in, 1, out); /* digital out of the DSP on */
            }
            /* sets the channel status (CD, no copy bit) and leaves the output off */
            sceSdSetCoreAttr(SD_CORE_SPDIF_MODE, 2);
            if (a[0]) {
                routed = 1;
                apply_output();
            } else {
                SPU(0x7C0) = 0xC032;
            }
            return 0;
        }
        case CDO_PLAY:
            eng_command(1, a[0], a[1], a[2]);
            return st.seq;
        case CDO_PAUSE:
            eng_command(2, 0, 0, 0);
            return st.seq;
        case CDO_STOP:
            eng_command(3, 0, 0, 0);
            return st.seq;
        case CDO_MODE:
            st.mode = a[0];
            return 0;
        case CDO_ANALOG: {
            int s;
            CpuSuspendIntr(&s);
            st.analog = a[0] && ana_available;
            ana_gen++;
            ana_volume(0);
            if (!is_muted) /* in the middle of a song: join at the newest data */
                ana_start = dma_base;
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

static int unused_op(void) { return 0; }
#define N ((void *)unused_op)
static iomanX_iop_device_ops_t ops = {
    N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N,
    N, N, N, N, N, N, devctl, N, N, N};
static iomanX_iop_device_t dev = {"cdo", IOP_DT_FS | IOP_DT_FSEXT, 1, "CD digital out to optical", &ops};

int _start(int argc, char *argv[])
{
    (void)argc; (void)argv;
    return iomanX_AddDrv(&dev) < 0 ? MODULE_NO_RESIDENT_END : MODULE_RESIDENT_END;
}

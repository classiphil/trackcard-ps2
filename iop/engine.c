/* Read logic: keeps the CD DSP running in real time. The audio goes straight from
 * the DSP to the optical output, the data stream here only feeds the analog
 * output (analog.c) and is otherwise discarded.
 * All hardware access goes through hw_*, so the logic can be tested on a PC. */
#include "engine.h"

volatile cdo_status_t st;
static volatile unsigned int want_seq, want_lbn, want_end, want_cmd, want_preroll; /* cmd: 0 nothing, 1 play, 2 pause, 3 stop */
unsigned int eng_block_sectors = 16;

#define CHUNK 16
#define STALL_MS 9000

void eng_command(unsigned int cmd, unsigned int lbn, unsigned int end, unsigned int lead_in)
{
    int s = hw_lock();
    want_cmd = cmd;
    want_lbn = lbn;
    want_end = end;
    want_preroll = lead_in <= lbn ? lead_in : 0;
    want_seq++;
    st.seq = want_seq;
    st.active = cmd == 1;
    st.finished = 0;
    if (cmd == 1)
        st.lbn = lbn;
    hw_unlock(s);
}

static int wait_ready(unsigned int ms)
{
    unsigned int t;
    for (t = 0; t < ms; t += 2) {
        if (hw_ready())
            return 1;
        hw_wait_ms(2);
    }
    return hw_ready();
}

/* When stopped, the DSP repeats its last buffer forever.
 * So mute first, then abort; unmute only once new data is running. */
static void abort_read(void)
{
    hw_mute(1);
    if (!hw_ready())
        hw_abort();
    hw_dma_stop();
    wait_ready(4000);
}

/* Reads [lbn, end) with one command. 1 = end reached, 0 = new job,
 * -1 = error or stall (st.lbn tells how far we got) */
static int read_range(unsigned int seq, unsigned int lbn, unsigned int end, unsigned int chunk, unsigned int preroll)
{
    unsigned int remaining, im_dma, audible = 0, still = 0, last = ~0u, t;
    unsigned int target = lbn;

    hw_mute(1);
    lbn -= preroll;
    remaining = end - lbn;
    if (!wait_ready(8000)) {
        abort_read();
        return -1;
    }
    /* Keep the first piece short to notice the start of the music right away */
    im_dma = preroll + 1 < remaining ? preroll + 1 : remaining;
    hw_dma_start(im_dma, 1); /* starts at the beginning of the ring buffer */
    hw_read(lbn, remaining);
    /* It takes a moment until the drive reports "busy" */
    for (t = 0; t < 40 && hw_ready() && !hw_dma_done(); t++)
        hw_wait_ms(1);

    for (;;) {
        unsigned int pending;
        if (seq != want_seq) {
            abort_read();
            return 0;
        }
        if (hw_dma_done()) {
            lbn += im_dma;
            remaining -= im_dma;
            if (lbn >= target)
                st.lbn = lbn;
            if (!audible && remaining) {
                hw_mute(0);
                audible = 1;
            }
            if (!remaining) {
                hw_mute(1);
                if (!wait_ready(2000))
                    abort_read();
                return 1;
            }
            im_dma = remaining < chunk ? remaining : chunk;
            if (im_dma > hw_dma_room()) /* not past the end of the ring */
                im_dma = hw_dma_room();
            hw_dma_start(im_dma, 0);
            still = 0;
            last = ~0u;
            continue;
        }
        pending = hw_dma_left();
        if (pending <= im_dma)
            st.lbn = lbn + (im_dma - pending) > target ? lbn + (im_dma - pending) : target;
        if (pending != last) {
            last = pending;
            still = 0;
        }
        if (hw_ready()) {
            /* Command ended early; give the DMA a little more time */
            hw_wait_ms(4);
            if (hw_dma_done())
                continue;
            hw_mute(1);
            st.error = hw_error();
            hw_dma_stop();
            return -1;
        }
        if (still > STALL_MS) {
            st.error = 0x1FF;
            abort_read();
            return -1;
        }
        hw_wait_ms(2);
        still += 2;
    }
}

void eng_step(void)
{
    static unsigned int done;
    unsigned int seq, lbn, end, cmd, preroll, failures = 0;
    int s = hw_lock();
    seq = want_seq; lbn = want_lbn; end = want_end; cmd = want_cmd; preroll = want_preroll;
    hw_unlock(s);

    st.type = hw_type();
    st.drive = hw_drive();
    if (seq == done) {
        hw_wait_ms(5);
        return;
    }
    done = seq;
    if (cmd == 3 || cmd == 2) {
        if (cmd == 3 && wait_ready(4000))
            hw_motor_off();
        return;
    }
    while (lbn < end && seq == want_seq) {
        unsigned int to = end, start = lbn;
        int r;
        if (st.mode && end - lbn > eng_block_sectors)
            to = lbn + eng_block_sectors;
        r = read_range(seq, lbn, to, st.mode ? eng_block_sectors : CHUNK, preroll);
        preroll = 0;
        if (r == 0)
            return;
        if (seq != want_seq)
            return;
        lbn = st.lbn;
        if (r > 0) {
            lbn = to;
            failures = 0;
            continue;
        }
        st.restarts++;
        st.type = hw_type();
        st.drive = hw_drive();
        if (st.type < 0x10) /* disc removed: give up */
            break;
        failures = lbn > start + 75 ? 1 : failures + 1;
        if (failures == 3) {
            /* Continuous reading does not even start: use the fallback mode.
             * At a genuinely bad spot, skip one second instead. */
            if (!st.mode && lbn == start && st.error == 0x1FF)
                st.mode = 1;
            else
                lbn += 75;
        } else if (failures > 8) {
            break;
        } else if (failures > 3) {
            lbn += 75 * failures;
        }
        hw_wait_ms(50);
    }
    s = hw_lock();
    if (seq == want_seq) {
        st.active = 0;
        st.finished = lbn >= end ? 1 : 2;
    }
    hw_unlock(s);
}

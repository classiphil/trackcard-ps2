#ifndef ANALOG_H
#define ANALOG_H
/* Conversion from 44.1 to 48 kHz for the analog output, no hardware access */
#define ANA_BLOCKS 16   /* 256 samples each = 5.3 ms */
#define ANA_MIN_RING 64  /* sectors */
typedef struct {
    unsigned int rp;     /* next input sample, counted from the start of the read command */
    unsigned int phase;  /* 0..159 */
    unsigned int start;  /* reserve before starting, grows after dropouts */
    int average;          /* averaged reserve * 16 */
    int trim;            /* -1/0/+1: adjust the tempo very slightly */
    int w;               /* next block to write */
    int ready, running;
} ana_t;
void ana_reset(ana_t *z);
/* Fills free blocks (256 left, then 256 right). 1 = there was a dropout */
int ana_fill(ana_t *z, short dst[][512], const unsigned int *ring, unsigned int ring_len,
                unsigned int (*available)(void), int (*play_block)(void));
#endif

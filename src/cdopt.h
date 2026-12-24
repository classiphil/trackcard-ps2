#ifndef CDOPT_H
#define CDOPT_H
/* devctl commands for "cdo:" */
#define CDO_INIT   1 /* -> sectors per block (fallback mode) or <0 */
#define CDO_ROUTE    2 /* arg[0]: 1 = CD chip straight to optical, 0 = normal */
#define CDO_PLAY   3 /* arg[0] = first sector, arg[1] = end (exclusive), arg[2] = muted lead-in in sectors */
#define CDO_PAUSE  4 /* stop reading, disc keeps spinning */
#define CDO_STOP   5 /* stop reading, motor off */
#define CDO_STATUS 6 /* buf: cdo_status_t */
#define CDO_MODE  7 /* arg[0]: 0 = continuous, 1 = blocks */
#define CDO_ANALOG 9 /* arg[0]: 1 = also convert the music to 48 kHz for the analog output */
typedef struct {
    unsigned int seq;      /* counts up with every PLAY/PAUSE/STOP */
    unsigned int active;    /* 1 = playing */
    unsigned int finished;   /* 1 = end of range reached, 2 = stopped by read errors */
    unsigned int lbn;      /* current sector */
    unsigned int mode;    /* 0 = continuous, 1 = blocks */
    unsigned int restarts, error; /* read restarts, last error code */
    unsigned int type, drive;     /* disc type, drive status */
    unsigned int analog, ana_dropouts; /* analog audio on, dropouts so far */
} cdo_status_t;
#endif

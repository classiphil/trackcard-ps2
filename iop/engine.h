#ifndef ENGINE_H
#define ENGINE_H
#include "cdopt.h"
extern volatile cdo_status_t st;
extern unsigned int eng_block_sectors;
void eng_command(unsigned int cmd, unsigned int lbn, unsigned int end, unsigned int lead_in);
void eng_step(void);
int hw_lock(void);
void hw_unlock(int s);
void hw_wait_ms(unsigned int ms);
int hw_ready(void);
int hw_error(void);
int hw_type(void);
int hw_drive(void);
void hw_abort(void);
void hw_read(unsigned int lbn, unsigned int sectors);
void hw_dma_start(unsigned int sectors, int fresh); /* fresh: before a new command */
unsigned int hw_dma_room(void); /* sectors up to the end of the ring buffer */
void hw_dma_stop(void);
int hw_dma_done(void);
unsigned int hw_dma_left(void); /* sectors still pending, rounded up */
void hw_motor_off(void);
void hw_mute(int on);
#endif

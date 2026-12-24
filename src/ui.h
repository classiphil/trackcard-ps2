#ifndef UI_H
#define UI_H
#include "player.h"
enum { S_DE, S_EN };
typedef struct {
    int language, dark, dimmed;
    int card;            /* 1 = card with text display found */
    unsigned int ms;      /* running clock */
    unsigned int hint_until;
    char hint[48];
    int time_mode;             /* 0 = track time, 1 = track left, 2 = CD left */
    unsigned int time_until; /* until then the card shows which time was selected */
    float angle;
} ui_t;
extern ui_t UI;
void ui_draw(const cdo_status_t *s);
void ui_next_time(void); /* next kind of time */
int ui_time_seconds(int kind);
void ui_hint(const char *text);
void ui_card_text(char *target, int large); /* text for the card display */
const char *ui_word(int index);
enum { W_REPEAT_OFF, W_REPEAT_ALL, W_REPEAT_ONE, W_READ_CONTINUOUS, W_READ_BLOCKS, W_ANALOG_ON, W_ANALOG_OFF };
#endif

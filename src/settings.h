#ifndef SETTINGS_H
#define SETTINGS_H
/* Everything the user can set. Kept as readable text: one "name=number" per line */
typedef struct {
    int upright; /* 1 = upright picture on the memory card */
    int analog;  /* 1 = optical + analog, 0 = optical only */
    int time;    /* 0 = track time, 1 = track left, 2 = CD left */
    int repeat;  /* 0 = off, 1 = all, 2 = one track */
    int blocks;  /* 1 = fallback read mode */
} settings_t;
#define SETTINGS_SIZE 128
extern const settings_t settings_default;
int settings_write(char *text, const settings_t *s);  /* returns the length */
void settings_read(settings_t *s, const char *text);  /* unknown names and wrong values are ignored */
#endif

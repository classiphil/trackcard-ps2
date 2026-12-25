/* Settings file: round trip, old, damaged and foreign files */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "settings.h"
int main(void) {
    char t[SETTINGS_SIZE]; int i, n; settings_t a, b;
    for (i = 0; i < 72; i++) { a = (settings_t){i & 1, i >> 1 & 1, i / 4 % 3, i / 12 % 3, i / 36}; n = settings_write(t, &a); assert(n == (int)strlen(t) && n < SETTINGS_SIZE); b = settings_default; settings_read(&b, t); assert(!memcmp(&a, &b, sizeof a)); }
    b = settings_default; settings_read(&b, ""); assert(!memcmp(&b, &settings_default, sizeof b));
    settings_read(&b, "upright=1\n"); assert(b.upright == 1 && b.analog == 1);
    b = settings_default; settings_read(&b, "time=9\nrepeat=\nanalog=0\r\nnew=5\nupright=11\nblocks=x\ntime=2"); assert(b.time == 2 && !b.repeat && !b.analog && !b.upright && !b.blocks);
    { char f[SETTINGS_SIZE + 1]; memset(f, '\n', SETTINGS_SIZE); f[SETTINGS_SIZE] = 0; a = (settings_t){1, 0, 2, 1, 0}; f[settings_write(f, &a)] = '\n'; assert(strlen(f) == SETTINGS_SIZE); b = settings_default; settings_read(&b, f); assert(!memcmp(&a, &b, sizeof a)); } /* padded as on the card */
    puts("settings ok"); return 0; }

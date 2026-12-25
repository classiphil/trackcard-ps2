#include "settings.h"
#include <stdio.h>
#include <string.h>

const settings_t settings_default = {0, 1, 0, 0, 0};

static const struct { const char *name; int offset, max; } entries[] = {
    {"upright", 0, 1}, {"analog", 1, 1}, {"time", 2, 2}, {"repeat", 3, 2}, {"blocks", 4, 1},
};
#define ENTRIES ((int)(sizeof(entries) / sizeof(entries[0])))

int settings_write(char *t, const settings_t *s)
{
    int i, n = 0;
    for (i = 0; i < ENTRIES; i++)
        n += sprintf(t + n, "%s=%d\n", entries[i].name, ((const int *)s)[entries[i].offset]);
    return n;
}

void settings_read(settings_t *s, const char *t)
{
    while (*t) {
        int i;
        for (i = 0; i < ENTRIES; i++) {
            int l = strlen(entries[i].name);
            if (!strncmp(t, entries[i].name, l) && t[l] == '=' && t[l + 1] >= '0' && t[l + 1] <= '0' + entries[i].max
                && (t[l + 2] == '\n' || t[l + 2] == '\r' || t[l + 2] == 0))
                ((int *)s)[entries[i].offset] = t[l + 1] - '0';
        }
        while (*t && *t != '\n')
            t++;
        if (*t)
            t++;
    }
}

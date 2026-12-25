#ifndef RESUME_H
#define RESUME_H
/* Remembers where playback of a CD ended. A list of the CDs played last, kept as
 * a text file with lines of a fixed length: disc ID, sector, counter. A new
 * position overwrites only its own line, so the file never changes its size. */
#define RESUME_DISCS 100
#define RESUME_LINE 44
#define RESUME_FILE (RESUME_DISCS * RESUME_LINE)
void resume_read(const char *text, int len); /* the whole file, anything invalid is ignored */
/* The same when a card is inserted while running: positions that have not been
 * written yet are added. Returns 1 if the file has to be written again */
int resume_reload(const char *text, int len);
void resume_written(int slot);               /* tell that a slot is safely on the card, -1 = all */
void resume_line(int slot, char *line);      /* RESUME_LINE characters, without an end of string */
int resume_find(const char *id);             /* sector or -1 */
int resume_put(const char *id, int pos);     /* returns the slot, the oldest CD makes room */
/* Call after every player_step(). Returns the slot to be written or -1 */
int resume_step(int keys, unsigned int ms);
int resume_exit(void);                       /* the same when the program ends */
#endif

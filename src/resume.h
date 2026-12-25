#ifndef RESUME_H
#define RESUME_H
/* Remembers where playback of a CD ended. A list of the CDs played last, kept as
 * a text file with lines of a fixed length: disc ID, sector, counter. A new
 * position overwrites only its own line, so the file never changes its size. */
#define RESUME_DISCS 100
#define RESUME_LINE 44
#define RESUME_FILE (RESUME_DISCS * RESUME_LINE)
void resume_read(const char *text, int len); /* the whole file, anything invalid is ignored */
void resume_line(int slot, char *line);      /* RESUME_LINE characters, without an end of string */
int resume_find(const char *id);             /* sector or -1 */
int resume_put(const char *id, int pos);     /* returns the slot, the oldest CD makes room */
/* Call after every player_step(). Returns the slot to be written or -1 */
int resume_step(int keys, unsigned int ms);
int resume_exit(void);                       /* the same when the program ends */
#endif

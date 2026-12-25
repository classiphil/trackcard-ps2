#ifndef DISC_ID_H
#define DISC_ID_H
#define DISC_ID_SIZE 29 /* 28 characters and the end of the string */
/* MusicBrainz Disc ID. offsets[0] = lead-out, offsets[1..99] = tracks, all
 * including the 150 sectors of lead-in, unused ones are 0 */
void disc_id(char id[DISC_ID_SIZE], int first, int last, const unsigned int offsets[100]);
#endif

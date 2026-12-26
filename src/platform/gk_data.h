/*
 * gk_data.h -- What ships with the game: on a Mac a resource of its file,
 * elsewhere the same bytes as a file "TYPE-128" in the folder `data` beside
 * the program or in GAMEKIT_DATA.
 */
#ifndef GK_DATA_H
#define GK_DATA_H

/* Four letters as a Mac has them, without a constant of several letters. */
#define GK_TYPE(a, b, c, d) \
    ((unsigned long)(a) << 24 | (unsigned long)(b) << 16 | \
     (unsigned long)(c) << 8 | (unsigned long)(d))

/* At an even address, and it stays there; 0: it is not there or there is no room. The
 * same twice is the same memory, and one Free gives it back for all who have it: what
 * gk_sound or gk_tune loaded is theirs to free. */
unsigned char *GkData_Load(unsigned long type, short id, long *size);
void GkData_Free(unsigned char *bytes);

#endif

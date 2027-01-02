/*
 * gk_record.h -- Settings, scores and names that stay from evening to evening: numbers of 0
 * to 65,535, one after the other in a file of gk_file.h. Of gk_extra.
 *
 *   static unsigned short sKept[15];
 *   static const GkNumbers kKept[] = {
 *       { 3, 0, 9999, 0 },                     sKept[0] to [2]: three scores
 *       { 1, 1, 5, 2 },                        sKept[3]: the level, 1 to 5; 2 in a new game
 *       { 11, ' ', 126, 0 },                   sKept[4] to [14]: a name, a letter in each
       { 0, 0, 0, 0 }                         the end
 *   };
 *   static const GkRecord kRecord = { "Ball Scores", 1, kKept };
 *
 *   GkRecord_Read(&kRecord, GK_NUMBERS(sKept));
 */
#ifndef GK_RECORD_H
#define GK_RECORD_H

/* `many` numbers in a row that are alike: from `least` to `most`, and `start` in a new game */
typedef struct { unsigned short many, least, most, start; } GkNumbers;

typedef struct {
    const char *file;           /* as for GkFile_Write */
    short version;              /* another one when the same numbers mean something else */
    const GkNumbers *of;        /* the last row has 0 for `many` */
} GkRecord;

#define GK_NOT_SAVED "Not saved. Is the disk full or locked?"     /* for GkFile_Write too */
#define GK_RECORD_MOST 250      /* numbers in all */

/* An array and how many it holds; with a pointer it does not compile. */
#define GK_NUMBERS(array) (array), (long)(sizeof(array) / sizeof((array)[0]) \
    / sizeof(char[__builtin_types_compatible_p(__typeof__(array), __typeof__(&(array)[0])) ? -1 : 1]))

/* After GkFile_Open. 1: the numbers are those that were saved. 0: they are all at their
 * `start`, for there is no file, or it is damaged, or it was saved with another version or
 * count of numbers. A number outside its limits is at its `start` too. */
int GkRecord_Read(const GkRecord *r, unsigned short *number, long many);
/* 0: they are not saved: tell the player so on the screen, in these words. It is always 0 when
 * the rows and the array do not have the same count, or more than GK_RECORD_MOST. */
int GkRecord_Write(const GkRecord *r, const unsigned short *number, long many) __attribute__((warn_unused_result));

#endif

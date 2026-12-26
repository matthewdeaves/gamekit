/*
 * gk_text.h -- Text into a field of fixed size, never past its end: a sentence one
 * letter too long in a message made other Macs refuse it, and no test on a PC saw that.
 */
#ifndef GK_TEXT_H
#define GK_TEXT_H

/* A field and its size, for the calls below: GkText_Copy(GK_FIELD(m.notice), words).
 * It must be an array of char; with a pointer it does not compile. */
#define GK_FIELD(field) (field), (long)(sizeof(field) \
    / sizeof(char[__builtin_types_compatible_p(__typeof__(field), char[]) ? 1 : -1]))

/* `size` is 1 or more, and a 0 always ends the text. 1: all of it is there. 0: it was cut. */
int GkText_Copy(char *to, long size, const char *from);
int GkText_Add(char *to, long size, const char *from);
/* A number that does not fit is left out: a part of it would be another number. */
int GkText_Add_Number(char *to, long size, long n);
/* As sprintf, of which it knows %s, %d, %ld, %c and %%. Where something is cut it stops. */
int GkText_Form(char *to, long size, const char *form, ...)
    __attribute__((format(printf, 3, 4)));
/* So many texts were cut since the program began: a test goes over every sentence with
 * the longest names, and this stays 0. */
long GkText_Cut(void);

#endif

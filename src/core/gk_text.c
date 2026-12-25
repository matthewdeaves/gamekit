/* gk_text.c -- see gk_text.h. */
#include <string.h>
#include "gk_text.h"

#define DIGITS 21               /* of 64 bits, with a sign and the end */

int GkText_Copy(char *to, long size, const char *from)
{
    *to = 0;
    return GkText_Add(to, size, from);
}

int GkText_Add(char *to, long size, const char *from)
{
    const char *last = to + size - 1;

    while (to < last && *to) to++;
    while (to < last && *from) *to++ = *from++;
    *to = 0;
    return !*from;
}

int GkText_Add_Number(char *to, long size, long n)
{
    char digits[DIGITS];
    char *at = digits + DIGITS - 1;
    unsigned long left = n < 0 ? 0UL - (unsigned long)n : (unsigned long)n;

    *at = 0;
    do *--at = (char)('0' + left % 10); while ((left /= 10) != 0);
    if (n < 0) *--at = '-';
    if ((long)(strlen(to) + strlen(at)) >= size) return 0;
    return GkText_Add(to, size, at);
}

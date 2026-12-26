/* gk_text.c -- see gk_text.h. GkText_Form after Tiny Thunder's src/rules/text.c. */
#include <stdarg.h>
#include <string.h>
#include "gk_text.h"

#define DIGITS 21               /* of 64 bits, with a sign and the end */

static long sCut;

long GkText_Cut(void) { return sCut; }

/* Where the text ends now; NULL: it was cut */
static char *Put(char *at, const char *last, const char *from)
{
    while (at < last && *from) *at++ = *from++;
    *at = 0;
    if (!*from) return at;
    sCut++;
    return NULL;
}

static char *Put_Number(char *at, const char *last, long n)
{
    char digits[DIGITS];
    char *first = digits + DIGITS - 1;
    unsigned long left = n < 0 ? 0UL - (unsigned long)n : (unsigned long)n;     /* mull-ignore: cxx_lt_to_le, 0 is 0 */

    *first = 0;
    do *--first = (char)('0' + left % 10); while ((left /= 10) != 0);
    if (n < 0) *--first = '-';
    if (digits + DIGITS - 1 - first > last - at) at = NULL, sCut++;
    return at ? Put(at, last, first) : NULL;
}

/* Where its text ends, also of a field without an end: Put gives it one */
static char *End(char *to, const char *last)
{
    while (to < last && *to) to++;
    return to;
}

int GkText_Copy(char *to, long size, const char *from)
{
    return Put(to, to + size - 1, from) != NULL;
}

int GkText_Add(char *to, long size, const char *from)
{
    return Put(End(to, to + size - 1), to + size - 1, from) != NULL;
}

/* 0 is none, and nothing is put */
static char *Put_Letter(char *at, const char *last, char c)
{
    if (at < last || !c) {              /* mull-ignore: cxx_lt_to_le, the sanitizer stops */
        *at = c;
        at += c != 0;
        *at = 0;
        return at;
    }
    sCut++;
    return NULL;
}

/* One value of a form, how[0] says which; NULL: it was cut, or is none that we know */
static char *Put_Value(char *at, const char *last, const char *how, va_list *all)
{
    switch (how[0]) {
    case 's': return Put(at, last, va_arg(*all, const char *));
    case 'd': return Put_Number(at, last, va_arg(*all, int));
    case 'l':
        if (how[1] != 'd') break;
        return Put_Number(at, last, va_arg(*all, long));
    case 'c': return Put_Letter(at, last, (char)va_arg(*all, int));
    case '%': return Put_Letter(at, last, '%');
    default:  break;
    }
    sCut++;
    return NULL;
}

int GkText_Form(char *to, long size, const char *form, ...)
{
    const char *last = to + size - 1;
    va_list all;

    *to = 0;
    va_start(all, form);
    while (*form) {
        if (*form == '%') {
            to = Put_Value(to, last, ++form, &all);
            form += *form == 'l';       /* and its d */
        } else {
            to = Put_Letter(to, last, *form);
        }
        form++;
        if (!to) break;
    }
    va_end(all);                        /* leave-out: nothing with GCC, but C wants it */
    return to != NULL;
}

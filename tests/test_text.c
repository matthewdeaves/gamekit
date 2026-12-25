/* test_text.c -- Text into fields, up to the last letter and not one further. */
#include <limits.h>
#include <string.h>
#include "check.h"
#include "gk_text.h"

/* As in a message: what stands behind the field is another's */
static struct { char before, field[8], after[4]; } s;

static int Is(const char *want)
{
    return !strcmp(s.field, want) && s.before == '#' && !memcmp(s.after, "####", 4);
}

static void Texts(void)
{
    CHECK(GkText_Copy(GK_FIELD(s.field), "Anna") == 1 && Is("Anna"));
    CHECK(GkText_Add(GK_FIELD(s.field), "bel") == 1 && Is("Annabel"));
    CHECK(GkText_Add(GK_FIELD(s.field), "") == 1 && Is("Annabel"));
    CHECK(GkText_Add(GK_FIELD(s.field), "l") == 0 && Is("Annabel"));
    CHECK(GkText_Copy(GK_FIELD(s.field), "Evanders") == 0 && Is("Evander"));
    CHECK(GkText_Copy(GK_FIELD(s.field), "") == 1 && Is(""));
    CHECK(GkText_Copy(s.field, 1, "A") == 0 && Is(""));
    memset(s.field, 'x', sizeof(s.field));      /* it had no end */
    CHECK(GkText_Add(GK_FIELD(s.field), "y") == 0 && Is("xxxxxxx"));
}

static int With(const char *before, long n, const char *want)
{
    const int all = strcmp(before, want) != 0;

    GkText_Copy(GK_FIELD(s.field), before);
    return GkText_Add_Number(GK_FIELD(s.field), n) == all && Is(want);
}

static void Numbers(void)
{
    char most[24] = "";

    CHECK(With("", 0, "0"));
    CHECK(With("a ", -109, "a -109"));
    CHECK(With("abc", 1234, "abc1234"));
    CHECK(With("abcd", 1234, "abcd"));        /* not 123 */
    CHECK(With("", LONG_MAX, ""));
    CHECK(GkText_Add_Number(GK_FIELD(most), LONG_MIN) == 1);
    CHECK(!strcmp(most, LONG_MAX > 2147483647L ? "-9223372036854775808" : "-2147483648"));
}

TESTS(Text)
{
#ifdef A_POINTER                        /* must not compile: cmake/tests.cmake */
    char *to = s.field;

    CHECK(GkText_Copy(GK_FIELD(to), ""));
#endif
    memset(&s, '#', sizeof(s));
    Texts();
    Numbers();
}

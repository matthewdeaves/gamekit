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
    CHECK(GkText_Add(GK_FIELD(s.field), "l") == 0 && Is("Annabel") && GkText_Cut() == 1);
    CHECK(GkText_Copy(GK_FIELD(s.field), "Evanders") == 0 && Is("Evander"));
    CHECK(GkText_Copy(GK_FIELD(s.field), "") == 1 && Is(""));
    CHECK(GkText_Copy(s.field, 1, "A") == 0 && Is(""));
    memset(s.field, 'x', sizeof(s.field));      /* it had no end */
    CHECK(GkText_Add(GK_FIELD(s.field), "y") == 0 && Is("xxxxxxx"));
}

static int With(const char *before, long n, const char *want)
{
    const int all = strcmp(before, want) != 0;

    return GkText_Form(GK_FIELD(s.field), "%s%ld", before, n) == all && Is(want);
}

static void Numbers(void)
{
    char most[24];

    CHECK(With("", 0, "0"));
    CHECK(With("a ", -109, "a -109"));
    CHECK(With("abc", 1234, "abc1234"));
    CHECK(With("abcd", 1234, "abcd"));        /* not 123 */
    CHECK(With("", LONG_MAX, ""));
    CHECK(GkText_Form(GK_FIELD(most), "%ld", LONG_MIN) == 1);
    CHECK(!strcmp(most, LONG_MAX > 2147483647L ? "-9223372036854775808" : "-2147483648"));
}

static void Forms(void)
{
    char line[40];
    long cut = GkText_Cut();

    CHECK(GkText_Form(GK_FIELD(line), "%s: %d of %ld%%, %c", "Anna", -5, 70000L, 'x') == 1);
    CHECK(!strcmp(line, "Anna: -5 of 70000%, x"));
    CHECK(GkText_Form(GK_FIELD(s.field), "%s", "") == 1 && Is(""));
    CHECK(GkText_Form(GK_FIELD(s.field), "a%cb%c", 0, 'c') == 1 && Is("abc"));       /* no letter */
    CHECK(GkText_Form(GK_FIELD(s.field), "abcdefg") == 1 && Is("abcdefg"));
    CHECK(GkText_Cut() == cut);
    CHECK(GkText_Form(GK_FIELD(s.field), "abcdefgh") == 0 && Is("abcdefg"));
    CHECK(GkText_Form(GK_FIELD(s.field), "%s of 9", "Evander") == 0 && Is("Evander"));
    CHECK(GkText_Form(GK_FIELD(s.field), "%d of %d", 123, 45) == 0 && Is("123 of "));
    CHECK(GkText_Form(GK_FIELD(s.field), "%s%d.", "abcde", 123) == 0 && Is("abcde"));
    CHECK(GkText_Cut() == cut + 4);
}

/* What the compiler cannot see, from a table: it stops and says so */
static void Unknown(void)
{
    static const char *const kWrong[] = { "a%x", "a%", "a%lx", "a%lu", "a%l" };
    const long cut = GkText_Cut();
    int i;

    for (i = 0; i < 5; i++)             /* the sanitizer minds what is read behind the last */
        CHECK(GkText_Form(GK_FIELD(s.field), kWrong[i], 5L) == 0 && Is("a"));
    CHECK(GkText_Cut() == cut + 5);
}

/* Whatever was in the field: it has an end, and nothing old is left, also where a number
 * did not fit */
static void Old_Field(void)
{
    char field[4];

    memset(field, 'x', sizeof(field));
    CHECK(!GkText_Add(GK_FIELD(field), "5") && !strcmp(field, "xxx"));
    CHECK(!GkText_Form(GK_FIELD(field), "%d", 1234) && !field[0]);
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
    Forms();
    Unknown();
    Old_Field();
}

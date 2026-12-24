/* test_name.c -- Names tidied and told apart. */
#include <string.h>
#include "check.h"
#include "gk_name.h"

static int Tidy(const char *from, int size, int last, const char *want)
{
    char out[16];
    int n;

    memset(out, '#', sizeof(out));
    n = GkName_Tidy(out, size, from, (int)strlen(from), last);
    return !strcmp(out, want) && n == (int)strlen(want) && out[size] == '#';
}

static int Numbered(const char *name, int size, int place, const char *want)
{
    char out[16];

    memset(out, '#', sizeof(out));
    GkName_Number(out, size, name, place);
    return !strcmp(out, want) && out[size] == '#';
}

/* Only the letters it was given, and nothing before the buffer. */
static void Edges(void)
{
    char out[8] = " ######";

    CHECK(GkName_Tidy(out + 1, 6, "Annabel", 4, GK_ASCII) == 4);
    CHECK(!strcmp(out, " Anna"));
    CHECK(GkName_Tidy(out + 1, 6, "", 0, GK_ASCII) == 0);
}

TESTS(Name)
{
    Edges();
    CHECK(Tidy("Anna", 12, GK_ASCII, "Anna"));
    CHECK(Tidy("  Anna B  ", 12, GK_ASCII, "Anna B"));
    CHECK(Tidy("Anna", 4, GK_ASCII, "Ann"));
    CHECK(Tidy("Ann B", 5, GK_ASCII, "Ann"));       /* no space at the end */
    CHECK(Tidy("A\tn\x7F~", 12, GK_ASCII, "An~"));
    CHECK(Tidy("Jos\x8E", 12, GK_ASCII, "Jos"));
    CHECK(Tidy("Jos\x8E\xFF", 12, GK_MAC_ROMAN, "Jos\x8E\xFF"));
    CHECK(Tidy("A\x7F", 12, GK_MAC_ROMAN, "A"));
    CHECK(Tidy("   ", 12, GK_ASCII, ""));
    CHECK(Tidy("", 12, GK_ASCII, ""));

    CHECK(Numbered("Anna", 12, 1, "Anna"));
    CHECK(Numbered("Anna", 12, 0, "Anna"));
    CHECK(Numbered("Anna", 12, 2, "Anna 2"));
    CHECK(Numbered("Anna", 12, 9, "Anna 9"));
    CHECK(Numbered("Anna", 12, 10, "Anna 9"));
    CHECK(Numbered("Annabel", 6, 1, "Annab"));
    CHECK(Numbered("Annabel", 6, 3, "Ann 3"));
    CHECK(Numbered("Ann", 6, 3, "Ann 3"));
}

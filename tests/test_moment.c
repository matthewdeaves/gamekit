/* test_moment.c -- A card's time, on a quick and on a slow Mac. */
#include "check.h"
#include "gk_moment.h"

/* How many pictures a moment of 120 ticks has, when each takes so long and the first longer */
static int Pictures(int each, int first, unsigned long now)
{
    GkMoment m;
    int n = 0;

    GkMoment_Begin(&m, 120);
    now += (unsigned long)first;
    while (GkMoment_Left(&m, now, 15) > 0) {
        n++;
        now += (unsigned long)each;
    }
    return n;
}

TESTS(Moment)
{
    GkMoment none = { 0, 0, 0 }, m;

    CHECK(GkMoment_Left(&none, 500, 15) == 0);
    CHECK(Pictures(1, 1, 0) == 120);
    CHECK(Pictures(1, 300, 0) == 120);          /* the first took long: nothing is lost */
    CHECK(Pictures(15, 15, 0) == 8);
    CHECK(Pictures(90, 400, 0) == 8);           /* a slow Mac shows each step */
    CHECK(Pictures(7, 0, 0xFFFFFFF0UL) == 18);  /* the clock begins again at 0 */
    GkMoment_Begin(&m, 30);
    CHECK(GkMoment_Left(&m, 100, 15) == 30 && GkMoment_Left(&m, 110, 15) == 20);
    CHECK(GkMoment_Left(&m, 110, 15) == 20 && GkMoment_Left(&m, 200, 15) == 5);
    GkMoment_Begin(&m, 30);                     /* another one in its place */
    CHECK(GkMoment_Left(&m, 900, 15) == 30);
}

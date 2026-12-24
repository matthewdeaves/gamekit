/* test_voice.c -- Who is cut off for whom. */
#include "check.h"
#include "gk_voice.h"

TESTS(Voice)
{
    GkVoice v[3] = { { 0, -1 }, { 0, -1 }, { 0, -1 } };
    unsigned long now = (unsigned long)-5;      /* the clock wraps on the way */

    CHECK(GkVoice_Take(v, 0, 9, now, 1) == -1);
    CHECK(GkVoice_Take(v, 3, 4, now, 20) == 0);
    CHECK(v[0].rank == 4 && v[0].end == 15);
    CHECK(GkVoice_Take(v, 3, 6, now, 10) == 1);
    CHECK(GkVoice_Take(v, 3, 4, now, 12) == 2);
    CHECK(GkVoice_Take(v, 3, 3, now, 5) == -1); /* less than all */
    CHECK(v[2].rank == 4 && v[2].end == 7);
    CHECK(GkVoice_Take(v, 3, 4, now, 30) == 2); /* of two equals the one nearer its end */
    CHECK(GkVoice_Take(v, 3, 5, now, 30) == 0); /* and of equals, not the 6 */
    CHECK(GkVoice_Take(v, 3, 1, now + 9, 5) == -1);
    CHECK(GkVoice_Take(v, 3, 1, now + 10, 5) == 1);     /* silent from its end on */
    CHECK(GkVoice_Take(v, 1, 5, now, 5) == 0);
}

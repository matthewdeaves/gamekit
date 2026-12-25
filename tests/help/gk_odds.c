/* gk_odds.c -- see gk_odds.h. From Deep Ping tests/test_balance.c and Battle Clans
 * tools/habits.c, for the gameplay judge. */
#include <string.h>
#include "gk_odds.h"

/* Three standard deviations of a share, in percent, are 300 * sqrt((seats - 1) / n). */
static long Enough(short seats, short within)
{
    return (90000L * (seats - 1) + (long)within * within - 1) / ((long)within * within);
}

void GkOdds_Run(GkOdds *o, GkOddsRound play, short seats, short habit, short within)
{
    const long enough = Enough(seats, within);

    memset(o, 0, sizeof(*o));
    o->seats = seats;
    o->within = within;
    /* to the end of a turn: each map is played from every seat */
    while (o->rounds % seats || (o->rounds - o->drawn < enough && o->rounds < 4 * enough)) {
        const short who = (short)(o->rounds % seats);
        const int won = play((unsigned long)(o->rounds / seats + 1), seats, who, habit);

        o->rounds++;
        if (won < 0) {
            o->drawn++;
            continue;
        }
        o->seat[won]++;
        o->wins += won == who;
    }
}

static short Share(const GkOdds *o, long wins)
{
    const long decided = o->rounds - o->drawn;

    return (short)(decided ? wins * o->seats * 100 / decided : 0);
}

short GkOdds_Share(const GkOdds *o) { return Share(o, o->wins); }
short GkOdds_Seat(const GkOdds *o, short seat) { return Share(o, o->seat[seat]); }

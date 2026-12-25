/* test_help.c -- The help for other programs' tests: what a habit is worth. */
#include "check.h"
#include "gk_odds.h"

/* A game of dice: each seat draws a lot, the one with a habit has `habit` lots. Below
 * 0 nobody ever wins; at 0 seat 0 always does. */
static long sPlayed, sOrder;

static int Dice(unsigned long seed, short seats, short who, short habit)
{
    int lot;

    sOrder += seed != (unsigned long)(sPlayed / seats + 1) || who != sPlayed % seats;
    sPlayed++;
    if (habit <= 0) return habit;
    if (Roll(3) == 0) return -1;
    lot = Roll(seats - 1 + habit);
    if (lot < habit) return who;
    return (who + 1 + lot - habit) % seats;
}

static void Odds(void)
{
    static GkOdds odds;
    int i;

    GkOdds_Run(&odds, Dice, 2, 1, 5);
    CHECK(sOrder == 0 && odds.rounds - odds.drawn >= 3600 && odds.rounds - odds.drawn <= 3601);
    CHECK(odds.rounds == sPlayed && odds.rounds % 2 == 0 && odds.drawn > 1500);
    CHECK(GkOdds_Share(&odds) > 100 - odds.within && GkOdds_Share(&odds) < 100 + odds.within);
    sPlayed = 0;
    GkOdds_Run(&odds, Dice, 4, 2, 10);          /* two lots of five: 160 */
    CHECK(sOrder == 0 && odds.rounds - odds.drawn >= 2700 && odds.rounds - odds.drawn < 2704);
    CHECK(GkOdds_Share(&odds) > 150 && GkOdds_Share(&odds) < 170);
    for (i = 0; i < 4; i++) CHECK(GkOdds_Seat(&odds, (short)i) > 90 && GkOdds_Seat(&odds, (short)i) < 110);
}

static void Odds_At_The_Ends(void)
{
    static GkOdds odds;

    sPlayed = 0;
    GkOdds_Run(&odds, Dice, 3, 0, 30);          /* the first seat wins it */
    CHECK(odds.rounds == 201 && !odds.drawn && GkOdds_Share(&odds) == 100);
    CHECK(GkOdds_Seat(&odds, 0) == 300 && GkOdds_Seat(&odds, 1) == 0);
    sPlayed = 0;
    GkOdds_Run(&odds, Dice, 2, -1, 30);
    CHECK(odds.rounds == 400 && odds.drawn == 400 && GkOdds_Share(&odds) == 0);
}

TESTS(Help)
{
    Odds();
    Odds_At_The_Ends();
}

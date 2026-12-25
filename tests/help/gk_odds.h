/*
 * gk_odds.h -- Does a habit beat play, or one seat the others? One player with a
 * habit sits in every seat in turn, on the same maps, among players who play as the
 * game's own do; and so often that chance is no excuse. For tests, not for a game.
 *
 *   static int Round(unsigned long seed, short seats, short who, short habit) { ... }
 *
 *   GkOdds_Run(&odds, Round, 2, ALWAYS_FIRES, 5);
 *   CHECK(GkOdds_Share(&odds) <= 95 + odds.within);
 */
#ifndef GK_ODDS_H
#define GK_ODDS_H

#define GK_ODDS_SEATS 16

/* Plays one: the seat that won, or -1: nobody. `who` has the habit; the seed alone
 * says all that is left to chance. */
typedef int (*GkOddsRound)(unsigned long seed, short seats, short who, short habit);

typedef struct {
    long rounds, drawn;
    long wins;                  /* of the one with the habit */
    long seat[GK_ODDS_SEATS];   /* of each seat, whoever sat there */
    short seats, within;
} GkOdds;

/* So many rounds that chance moves a share by more than `within` points only once in
 * 700 times: 3,600 for two seats within 5, 2,700 for four within 10. Drawn ones do not
 * count for that, but after four times as many it ends all the same. */
void GkOdds_Run(GkOdds *o, GkOddsRound play, short seats, short habit, short within);

/* Wins in percent of a fair share: 100 is one round of two in a duel, one of four
 * among four. Of the habit; and of a seat, which must be near 100 without a habit. */
short GkOdds_Share(const GkOdds *o);
short GkOdds_Seat(const GkOdds *o, short seat);

#endif

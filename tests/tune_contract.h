/*
 * tune_contract.h -- What gk_tune.h says, played to every machine's own player: a
 * test with a pretended loudspeaker includes it. Before that it says which pieces to
 * take, LOOPS and ENDS, that one's ENDS_TICKS, MISSING and a FIGURE, and has
 *   Loudest(ticks)   time goes on by so many; the loudest that was heard in it
 *   Open_Tunes()     GkTune_Open, and all is ready to play; 0: it is not
 */
#ifndef TUNE_CONTRACT_H
#define TUNE_CONTRACT_H

#include "check.h"
#include "given.h"
#include "gk_tune.h"

/* What a call does is heard within 16 ticks. */
static int Silence_Comes(void)
{
    (void)Loudest(16);
    return Loudest(32) == 0;
}

static int Is_Heard(void)
{
    (void)Loudest(16);
    return Loudest(32) > 0;
}

/* The first four ticks of a piece, with the layers and the beginning that were said */
static int Start_Of(short piece)
{
    GkTune_Play(GK_SILENCE, 0);
    (void)Loudest(16);
    GkTune_Play(piece, 0);
    return Loudest(4);
}

/* Said before the first Open, and between a Close and the next */
static void Said_Before(void)
{
    int all, one;

    GkTune_On(0);
    GkTune_Layers(0);
    CHECK(Open_Tunes() && GkTune_Why()[0] == 0);
    GkTune_Play(LOOPS, 0);
    CHECK(Silence_Comes() && !GkTune_Figure(FIGURE));
    GkTune_On(1);
    CHECK(Is_Heard());
    one = Start_Of(LOOPS);
    GkTune_Layers(-1);
    all = Start_Of(LOOPS);
    CHECK(one > 0 && one != all);
    GkTune_Layers(0);
    GkTune_Close();
    CHECK(Open_Tunes() && Start_Of(LOOPS) == one);
    GkTune_Layers(-1);
    CHECK(Start_Of(LOOPS) == all);
    GkTune_On(0);
    GkTune_Play(LOOPS, 0);
    GkTune_Close();                             /* what was asked for goes with it */
    CHECK(Open_Tunes());
    GkTune_On(1);
    CHECK(Silence_Comes());
}

/* A break is for what sounds, not for the piece after it. */
static void Break_Ends_With_It(void)
{
    GkTune_Play(LOOPS, 0);
    CHECK(Is_Heard());
    GkTune_Break(6000);
    CHECK(Silence_Comes());
    GkTune_Play(LOOPS, 0);
    CHECK(Is_Heard());
    GkTune_Play(GK_SILENCE, 0);
    CHECK(Silence_Comes());
    GkTune_Break(6000);
    GkTune_Play(LOOPS, 0);
    CHECK(Is_Heard());
    GkTune_Break(20);
    (void)Loudest(40);
    CHECK(Is_Heard());
}

static void Off_And_On(void)
{
    GkTune_On(0);
    CHECK(Silence_Comes() && !GkTune_Figure(FIGURE));
    GkTune_On(1);
    CHECK(Is_Heard());                          /* the same goes on */
    GkTune_On(0);
    (void)Loudest(16);
    GkTune_Play(ENDS, 6000);                    /* nothing sounds that could fade */
    GkTune_On(1);
    CHECK(Loudest(24) > 0);
    (void)Loudest(ENDS_TICKS);
    CHECK(Silence_Comes());
    GkTune_Play(LOOPS, 0);
    GkTune_On(0);
    GkTune_Play(GK_SILENCE, 0);
    GkTune_On(1);
    CHECK(Silence_Comes());
}

static void Fades_And_Ends(void)
{
    GkTune_Play(LOOPS, 0);
    CHECK(Is_Heard());
    GkTune_Play(GK_SILENCE, 60);
    CHECK(Loudest(32) > 0);
    (void)Loudest(32);
    CHECK(Silence_Comes() && !GkTune_Figure(FIGURE));
    GkTune_Play(LOOPS, 0);
    CHECK(Is_Heard() && GkTune_Figure(FIGURE) && !GkTune_Figure(-1));
    (void)Loudest(32);                          /* a PC lets the figure ring out */
    GkTune_Play(MISSING, 0);
    CHECK(Silence_Comes());
    GkTune_Play(ENDS, 0);
    CHECK(Loudest(16) > 0);
    (void)Loudest(ENDS_TICKS);
    CHECK(Silence_Comes());
}

/* With no music at all each call does nothing. */
static void Closed_Is_Silent(void)
{
    GkTune_Close();
    GkTune_Play(LOOPS, 0);
    GkTune_On(1);
    GkTune_Break(3);
    GkTune_Volume(100);
    CHECK(!GkTune_Figure(FIGURE));
    GkTune_Close();
}

/* No numbers but those that the header names */
static void Given(void)
{
    CHECK(Stops(GkTune_Volume, -1) && Stops(GkTune_Volume, 101) && Stops(GkTune_Break, -1));
    CHECK(!Stops(GkTune_Volume, 0) && !Stops(GkTune_Break, 0) && !Stops(GkTune_Volume, 100));
}

static void Contract(void)
{
    Given();
    Said_Before();
    Break_Ends_With_It();
    Off_And_On();
    Fades_And_Ends();
    Closed_Is_Silent();
}

#endif

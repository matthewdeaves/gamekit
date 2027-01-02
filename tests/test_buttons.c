/* test_buttons.c -- Buttons under a hand and under keys. */
#include <string.h>
#include "check.h"
#include "gk_buttons.h"

enum { GO = 5, MORE, LEAVE };
static const GkButton kPage[4] = {
    { 10, 10, 50, 20, GO }, { 10, 40, 50, 20, 0 }, { 10, 70, 50, 20, LEAVE }, { 50, 20, 50, 20, MORE }
};
static GkButtons sPage;

static short Mouse(int what, int x, int y)
{
    GkEvent e;

    memset(&e, 0, sizeof(e));
    e.what = (short)what;
    e.x = (short)x;
    e.y = (short)y;
    return GkButtons_Take(&sPage, &e);
}

static short Key(int key, int held, int again)
{
    GkEvent e;

    memset(&e, 0, sizeof(e));
    e.what = GK_KEY;
    e.key = (unsigned char)key;
    e.held = (unsigned char)held;
    e.again = (unsigned char)again;
    return GkButtons_Take(&sPage, &e);
}

static int Clicked(int x, int y)
{
    CHECK(Mouse(GK_PRESS, x, y) == 0);
    return Mouse(GK_RELEASE, x, y);
}

static void Pressed(void)
{
    CHECK(Clicked(10, 10) == GO && Clicked(59, 19) == GO && Clicked(49, 29) == GO);
    CHECK(!Clicked(9, 10) && !Clicked(10, 9) && !Clicked(49, 30) && !Clicked(60, 15));
    CHECK(Clicked(55, 25) == MORE);             /* it lies over the first */
    CHECK(!Clicked(20, 50));                    /* off */
    CHECK(!Mouse(GK_RELEASE, 20, 80));          /* pressed elsewhere */
    CHECK(Clicked(20, 80) == LEAVE);
    CHECK(!Mouse(GK_RELEASE, 20, 80));          /* once */
}

/* Off it and on it again, before he lets go */
static void Slides(void)
{
    (void)Mouse(GK_PRESS, 20, 80);
    CHECK(GK_BUTTON_DOWN(&sPage, 2) && !GK_BUTTON_DOWN(&sPage, 0));
    CHECK(!Mouse(GK_MOVE, 20, 15) && !GK_BUTTON_DOWN(&sPage, 2) && !GK_BUTTON_DOWN(&sPage, 0));
    CHECK(!Mouse(GK_MOVE, 20, 81) && GK_BUTTON_DOWN(&sPage, 2));
    CHECK(Mouse(GK_RELEASE, 20, 81) == LEAVE && !GK_BUTTON_DOWN(&sPage, 2));
    (void)Mouse(GK_PRESS, 20, 80);
    CHECK(!Mouse(GK_RELEASE, 20, 15));          /* the hand went on, with no word of it */
    CHECK(!Mouse(GK_MOVE, 20, 80) && !GK_BUTTON_DOWN(&sPage, 2));
    (void)Mouse(GK_PRESS, 20, 80);              /* down again at once */
    CHECK(GK_BUTTON_DOWN(&sPage, 2));
    (void)Mouse(GK_PRESS, 200, 200);            /* let go in another program */
    CHECK(!Mouse(GK_RELEASE, 20, 80));
    (void)Mouse(GK_PRESS, 20, 15);
    CHECK(!Mouse(GK_RELEASE, 200, 200));        /* off the first */
}

static void Keys(void)
{
    CHECK(!Key(GK_RETURN, 0, 0));               /* none is chosen */
    CHECK(!Key(GK_TAB, 0, 0) && sPage.chosen == 0);
    CHECK(!Key(GK_DOWN, 0, 0) && sPage.chosen == 2);        /* past the one that is off */
    CHECK(!Key(GK_RIGHT, 0, 1) && sPage.chosen == 3);
    CHECK(!Key(GK_TAB, 0, 0) && sPage.chosen == 0);
    CHECK(!Key(GK_UP, 0, 0) && sPage.chosen == 3);
    CHECK(!Key(GK_LEFT, 0, 0) && sPage.chosen == 2);
    CHECK(!Key(GK_TAB, GK_SHIFT, 0) && sPage.chosen == 0);
    CHECK(Key(GK_RETURN, 0, 0) == GO && Key(GK_ENTER, 0, 0) == GO && Key(' ', 0, 0) == GO);
    CHECK(!Key(GK_RETURN, 0, 1) && !Key('x', 0, 0));        /* held from the page before */
    GkButtons_Open(&sPage, kPage, 4, -1);
    CHECK(!Key(GK_UP, 0, 0) && sPage.chosen == 3);
    GkButtons_Open(&sPage, kPage + 1, 1, -1);
    CHECK(!Key(GK_TAB, 0, 0) && sPage.chosen == -1 && !Key(GK_RETURN, 0, 0));
    GkButtons_Open(&sPage, kPage, 0, -1);                   /* a list that is empty tonight */
    CHECK(!Key(GK_TAB, 0, 0) && sPage.chosen == -1);
}

/* A page begins while the mouse is down on the one before. */
static void Opened_Again(void)
{
    GkButtons_Open(&sPage, kPage, 4, -1);
    (void)Mouse(GK_PRESS, 20, 15);
    GkButtons_Open(&sPage, kPage, 4, -1);
    CHECK(!GK_BUTTON_DOWN(&sPage, 0) && !Mouse(GK_RELEASE, 20, 15));
}

TESTS(Buttons)
{
    GkButtons_Open(&sPage, kPage, 4, -1);
    Pressed();
    Slides();
    Keys();
    Opened_Again();
}

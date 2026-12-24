/* test_dirty.c -- Whatever changed is in the list, and the list stays within
 * the picture and its length. */
#include "check.h"
#include "gk_dirty.h"

#define WIDE 128
#define HIGH 60

static GkDirty sList;

static void Clear(void)
{
    sList.n = 0;
    sList.w = WIDE;
    sList.h = HIGH;
}

static int Is(int i, int x, int y, int w, int h)
{
    const GkArea *a = &sList.a[i];

    return a->x == x && a->y == y && a->w == w && a->h == h;
}

static int Holds(int x, int y)
{
    int i;

    for (i = 0; i < sList.n; i++) {
        const GkArea *a = &sList.a[i];

        if (x >= a->x && x < a->x + a->w && y >= a->y && y < a->y + a->h)
            return 1;
    }
    return 0;
}

static void Cut(void)
{
    Clear();
    GkDirty_Add(&sList, 17, 5, 1, 1);
    CHECK(sList.n == 1 && Is(0, 16, 5, 16, 1));
    Clear();
    GkDirty_Add(&sList, -5, -3, 21, 10);
    CHECK(sList.n == 1 && Is(0, 0, 0, 16, 7));
    Clear();
    GkDirty_Add(&sList, 120, 55, 30, 10);
    CHECK(sList.n == 1 && Is(0, 112, 55, 16, 5));
    Clear();
    GkDirty_Add(&sList, 0, 0, WIDE, HIGH);
    CHECK(sList.n == 1 && Is(0, 0, 0, WIDE, HIGH));
    Clear();
    GkDirty_Add(&sList, WIDE, 0, 5, 5);
    GkDirty_Add(&sList, 0, HIGH, 5, 5);
    GkDirty_Add(&sList, -9, 0, 9, 5);
    GkDirty_Add(&sList, 0, -9, 5, 9);
    GkDirty_Add(&sList, 5, 5, 0, 5);
    GkDirty_Add(&sList, 5, 5, 5, 0);
    GkDirty_Add(&sList, 32760, 0, 100, 5);
    GkDirty_Add(&sList, 0, 32760, 5, 100);
    GkDirty_Add(&sList, -32760, 0, -100, 5);
    GkDirty_Add(&sList, 0, -32760, 5, -100);
    CHECK(sList.n == 0);
    GkDirty_Add(&sList, 0, 0, 32767, 32767);
    CHECK(sList.n == 1 && Is(0, 0, 0, WIDE, HIGH));
    Clear();
    GkDirty_Add(&sList, 40, 20, 32760, 32760);
    CHECK(sList.n == 1 && Is(0, 32, 20, WIDE - 32, HIGH - 20));
}

/* 8 pixels apart become one, 9 do not; up, down and to both sides. */
static void Neighbours(void)
{
    Clear();
    GkDirty_Add(&sList, 48, 20, 16, 4);
    GkDirty_Add(&sList, 48, 32, 16, 4);
    CHECK(sList.n == 1 && Is(0, 48, 20, 16, 16));
    GkDirty_Add(&sList, 48, 8, 16, 4);
    CHECK(sList.n == 1 && Is(0, 48, 8, 16, 28));
    GkDirty_Add(&sList, 64, 10, 16, 4);
    CHECK(sList.n == 1 && Is(0, 48, 8, 32, 28));
    GkDirty_Add(&sList, 32, 10, 16, 4);
    CHECK(sList.n == 1 && Is(0, 32, 8, 48, 28));
    GkDirty_Add(&sList, 32, 45, 16, 4);
    CHECK(sList.n == 2 && Is(1, 32, 45, 16, 4));
    GkDirty_Add(&sList, 96, 10, 16, 4);
    CHECK(sList.n == 3);
    GkDirty_Add(&sList, 0, 10, 16, 4);
    CHECK(sList.n == 4 && Is(0, 32, 8, 48, 28));
}

/* Only the last four are looked at; the last takes all when it is full. */
static void Many(void)
{
    int i;

    Clear();
    sList.h = 10000;
    for (i = 0; i < 5; i++) GkDirty_Add(&sList, 0, (short)(i * 20), 16, 4);
    GkDirty_Add(&sList, 0, 20, 16, 5);
    CHECK(sList.n == 5 && Is(1, 0, 20, 16, 5));
    GkDirty_Add(&sList, 0, 0, 16, 4);
    CHECK(sList.n == 6);
    for (i = 6; i < GK_DIRTY_MOST + 3; i++)
        GkDirty_Add(&sList, 0, (short)(i * 20), 16, 4);
    CHECK(sList.n == GK_DIRTY_MOST);
    CHECK(Is(GK_DIRTY_MOST - 1, 0, (GK_DIRTY_MOST - 1) * 20, 16, 64));
}

static void At_Random(void)
{
    int n, i, x, y, w, h, lost;

    for (n = 0; n < 3000 / FEWER; n++) {
        Clear();
        for (i = 0, lost = 0; i < 20; i++) {
            x = Roll(160) - 16;
            y = Roll(80) - 10;
            w = 1 + Roll(20);
            h = 1 + Roll(10);
            GkDirty_Add(&sList, (short)x, (short)y, (short)w, (short)h);
            for (; w > 0; w -= 5) {
                int px = x + w - 1, py = y + h - 1;

                if (px >= 0 && py >= 0 && px < WIDE && py < HIGH)
                    lost += !Holds(px, py);
            }
        }
        CHECK(!lost);
    }
}

TESTS(Dirty)
{
    Cut();
    Neighbours();
    Many();
    At_Random();
}

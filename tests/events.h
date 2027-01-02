/*
 * events.h -- What is true of an event on every machine, for the tests of both
 * platforms; and a Mac's key codes once more, by letter, against slips in their
 * tables.
 */
#ifndef EVENTS_H
#define EVENTS_H

#include <string.h>
#include "check.h"
#include "gk_input.h"

/* The letters a to z, then the digits 0 to 9 */
static const unsigned char kCodeOf[36] = {
    0x00, 0x0B, 0x08, 0x02, 0x0E, 0x03, 0x05, 0x04, 0x22, 0x26, 0x28, 0x25, 0x2E,
    0x2D, 0x1F, 0x23, 0x0C, 0x0F, 0x01, 0x11, 0x20, 0x09, 0x0D, 0x07, 0x10, 0x06,
    0x1D, 0x12, 0x13, 0x14, 0x15, 0x17, 0x16, 0x1A, 0x1C, 0x19
};

/* The next event, taken into a struct full of rubbish: only the fields that
 * gk_input.h names for it may then hold anything, besides held and when. */
static int Take_One(GkEvent *e, int flags)
{
    GkEvent want;

    memset(e, 0xEE, sizeof(*e));
    if (!GkInput_Next(e, flags)) return 0;
    memset(&want, 0, sizeof(want));
    want.what = e->what;
    want.held = e->held;
    want.when = e->when;
    switch (e->what) {
    case GK_KEY:
        want.key = e->key;
        want.code = e->code;
        want.again = e->again;
        break;
    case GK_PRESS:
    case GK_RELEASE:
    case GK_MOVE:
        want.x = e->x;
        want.y = e->y;
        break;
    case GK_MENU:
    case GK_QUIT:               /* a Mac's is chosen from a menu */
        want.menu = e->menu;
        want.item = e->item;
        break;
    }
    CHECK(!memcmp(e, &want, sizeof(want)));
    CHECK((e->held & ~(GK_SHIFT | GK_OPTION)) == 0);
    return 1;
}

#endif

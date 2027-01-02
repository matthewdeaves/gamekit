/* gk_buttons.c -- see gk_buttons.h. Out of a submarine hunt and a game of chess: whoever
 * slides off a button before he lets go has not pressed it. */
#include "gk_buttons.h"

void GkButtons_Open(GkButtons *b, const GkButton *button, short count, short chosen)
{
    b->button = button;
    b->count = count;
    b->chosen = chosen;
    b->held = -1;                       /* mull-ignore: cxx_assign_const, all below 0 are none */
}

static int Inside(const GkButton *a, const GkEvent *e)
{
    return a->id && e->x >= a->x && e->x < a->x + a->w && e->y >= a->y && e->y < a->y + a->h;
}

/* The last one in the list lies on top. */
static void Press(GkButtons *b, const GkEvent *e)
{
    short i;

    b->held = -1;       /* its release may have gone elsewhere; mull-ignore: cxx_assign_const, as above */
    for (i = 0; i < b->count; i++)      /* mull-ignore: cxx_lt_to_le, the sanitizer stops */
        if (Inside(&b->button[i], e)) b->held = i;
    b->in = 1;
}

static short Let_Go(GkButtons *b)
{
    const short i = b->held;

    b->held = -1;                       /* mull-ignore: cxx_assign_const, as above */
    return (short)(i >= 0 && b->in ? b->button[i].id : 0);
}

/* The next one that is on, round and round */
static void Choose(GkButtons *b, short step)
{
    const short first = (short)(step > 0 ? b->count - 1 : 0);   /* mull-ignore: cxx_gt_to_ge, no step is 0 */
    const short from = b->chosen >= 0 ? b->chosen : first;
    short at = from;

    if (b->count == 0) return;
    do {
        at = (short)((at + step + b->count) % b->count);
        if (b->button[at].id) b->chosen = at;
    } while (b->chosen != at && at != from);
}

static short Key(GkButtons *b, const GkEvent *e)
{
    switch (e->key) {
    case GK_TAB:
        Choose(b, (short)(e->held & GK_SHIFT ? -1 : 1));
        break;
    case GK_RIGHT: case GK_DOWN:
        Choose(b, 1);
        break;
    case GK_LEFT: case GK_UP:
        Choose(b, -1);
        break;
    case GK_RETURN: case GK_ENTER: case ' ':
        return (short)(b->chosen >= 0 && !e->again ? b->button[b->chosen].id : 0);
    }
    return 0;
}

short GkButtons_Take(GkButtons *b, const GkEvent *e)
{
    if (e->what == GK_KEY) return Key(b, e);
    if (e->what == GK_PRESS) Press(b, e);
    if (b->held >= 0 && (e->what == GK_MOVE || e->what == GK_RELEASE)) b->in = (short)Inside(&b->button[b->held], e);
    return (short)(e->what == GK_RELEASE ? Let_Go(b) : 0);
}

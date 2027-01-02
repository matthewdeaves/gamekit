/* gk_event.h -- One thing that the player or the system did, as gk_input.h gives it. Apart
 * from it, for what takes events and knows no machine. */
#ifndef GK_EVENT_H
#define GK_EVENT_H

enum {
    GK_KEY = 1,                 /* key, code, held, again */
    GK_PRESS, GK_RELEASE,       /* the mouse's button: x, y, held */
    GK_MOVE,                    /* x, y */
    GK_MENU,                    /* menu, item; also by a key with Command */
    GK_AWAY, GK_BACK,           /* another program came in front, and went. Of a desk accessory
                                   System 6 alone tells nothing: GkScreen_Covered does */
    GK_REDRAW,                  /* the picture is lost: draw all of it */
    GK_QUIT                     /* end the program at once, from wherever it is,
                                   and ask nothing first: Quit in the File menu,
                                   its item with the key Q, or the Mac is being shut down; on
                                   a PC the window was closed */
};

/* `key` is the letter as typed, or one of these; 0: another key, as F1, Home or an
 * accent, which `code` tells apart: any key is a GK_KEY. ` is Esc: some Macs have none.
 * With Option or Control a Mac gives another letter or 0, a PC the plain one.
 * On a PC Ctrl-Q or Cmd-Q is GK_QUIT, and Alt-Return, which gives no event,
 * changes between a window and the whole screen. */
enum {
    GK_ENTER = 3, GK_DELETE = 8, GK_TAB = 9, GK_RETURN = 13, GK_ESC = 27,
    GK_LEFT = 28, GK_RIGHT, GK_UP, GK_DOWN
};
enum { GK_SHIFT = 1, GK_OPTION = 2 };   /* `held`; Control counts as Option */

typedef struct {
    short what;
    short x, y;                 /* in the picture's pixels; of a press, a release and a
                                   move also below 0 or past w and h: look before
                                   they become an index. y < 0 may be the menu bar */
    unsigned char key;          /* with Option a digit is still that digit */
    unsigned char code;         /* the key itself, a GK_CODE_ */
    unsigned char held, again;  /* again: it is only being held */
    short menu, item;
    unsigned long when;         /* GkTime_Ticks then: a key may have waited */
} GkEvent;

/* A Mac's numbers of its keys, for `code` and GK_IS_DOWN */
#define GK_CODE_SPACE 0x31
#define GK_CODE_LEFT  0x7B
#define GK_CODE_RIGHT 0x7C
#define GK_CODE_DOWN  0x7D
#define GK_CODE_UP    0x7E
#define GK_CODE_NONE  0x7F      /* a PC's key that no Mac has: never down */

#endif

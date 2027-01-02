/*
 * gk_input.h -- What the player and the system did, one event at a time, and
 * which keys are down. Call it from the game's loop alone, while gk_screen is
 * open: a click is a place in its picture, or outside it where the screen is larger.
 */
#ifndef GK_INPUT_H
#define GK_INPUT_H

enum {
    GK_KEY = 1,                 /* key, code, held, again */
    GK_PRESS, GK_RELEASE,       /* the mouse's button: x, y, held */
    GK_MOVE,                    /* x, y */
    GK_MENU,                    /* menu, item; also by a key with Command */
    GK_AWAY, GK_BACK,           /* another program came in front, and went. Of a desk accessory
                                   System 6 alone tells nothing: GkScreen_Covered does */
    GK_REDRAW,                  /* the picture is lost: draw all of it */
    GK_QUIT                     /* a PC's window was closed; on a classic Mac
                                   Quit is an item of the game's own menu */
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
    unsigned char code;         /* the key itself, as below, or GK_CODE_NONE */
    unsigned char held, again;  /* again: it is only being held */
    short menu, item;
    unsigned long when;         /* GkTime_Ticks then: a key may have waited */
} GkEvent;

/* Call it until it is 0, nothing more happened, in every pass of the game's loop.
 * GK_BUSY, in play: no repeated keys, and a Mac's system is asked only when a
 * key or a click waits, or twice a second: each time gives other programs some
 * 20 ms on a Mac SE. Without it a pass may wait for a tick, and then a program
 * leaves the machine to others: so while the picture is covered, always.
 * Where a colour Mac's menu bar is away, it comes without GK_BUSY when the
 * pointer, if shown, touches the upper edge.
 * GK_MOUSE: GK_MOVE and GK_RELEASE are wanted too, not only GK_PRESS.
 * Choices on a page come from GK_KEY, never from GkInput_Keys: of two taps during one
 * slow picture that shows nothing. */
enum { GK_BUSY = 1, GK_MOUSE = 2 };
int GkInput_Next(GkEvent *e, int flags);
/* 1: a key or a click waits for it. Gives no time away: to break off a slow picture. */
int GkInput_Waits(void);

/* While the player holds a menu, a pop-up or a window he drags, a Mac's system keeps the
 * program, and after some seconds the others in a network take it for gone. `work` is then
 * called again and again; it hears and answers the network, draws nothing and asks for no
 * events. 0 ends that: a game that asks the Mac for its events itself gives 0 when another
 * program comes in front, and `work` when it is back. Not looked after:
 * another program that comes in front by itself while GkApp_Say waits. A PC never calls it. */
void GkInput_Meanwhile(void (*work)(void));

/* The keys that are down now, a bit for each of a Mac's key codes; none while
 * another program is in front. Without the system's leave: as fast as it gets. The
 * arrows of a Mac Plus, which have codes of their own there, come as these. */
typedef unsigned char GkKeys[16];
void GkInput_Keys(GkKeys keys);
#define GK_IS_DOWN(keys, code) ((keys)[(code) >> 3] >> ((code) & 7) & 1)
#define GK_CODE_SPACE 0x31
#define GK_CODE_LEFT  0x7B
#define GK_CODE_RIGHT 0x7C
#define GK_CODE_DOWN  0x7D
#define GK_CODE_UP    0x7E
#define GK_CODE_NONE  0x7F      /* a PC's key that no Mac has: never down */

#endif

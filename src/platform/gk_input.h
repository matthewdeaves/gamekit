/*
 * gk_input.h -- What the player and the system did, one event at a time, and
 * which keys are down.
 */
#ifndef GK_INPUT_H
#define GK_INPUT_H

enum {
    GK_KEY = 1,                 /* key, code, held, again */
    GK_PRESS, GK_RELEASE,       /* the mouse's button: x, y, held */
    GK_MOVE,                    /* x, y; y < 0 may be the menu bar */
    GK_MENU,                    /* menu, item; also by a key with Command */
    GK_AWAY, GK_BACK,           /* another program came in front, and went */
    GK_REDRAW,                  /* the picture is lost: draw all of it */
    GK_QUIT                     /* the system asks for it */
};

/* `key` is the letter as typed, or one of these */
enum {
    GK_ENTER = 3, GK_DELETE = 8, GK_TAB = 9, GK_RETURN = 13, GK_ESC = 27,
    GK_LEFT = 28, GK_RIGHT, GK_UP, GK_DOWN
};
enum { GK_SHIFT = 1, GK_OPTION = 2 };   /* `held`; Control counts as Option */

typedef struct {
    short what;
    short x, y;                 /* in the picture's pixels */
    unsigned char key;          /* with Option a digit is still that digit */
    unsigned char code;         /* the key itself, as below */
    unsigned char held, again;  /* again: it is only being held */
    short menu, item;
    unsigned long when;         /* GkTime_Ticks then: a key may have waited */
} GkEvent;

/* Call it until it is 0, in every pass of the game's loop.
 * GK_BUSY, in play: a Mac's system is asked only when a key or a click waits,
 * or twice a second. Each time gives other programs some 20 ms on a Mac SE.
 * GK_MOUSE: the pointer is of interest too. */
enum { GK_BUSY = 1, GK_MOUSE = 2 };
int GkInput_Next(GkEvent *e, int flags);

/* The keys that are down now, a bit for each of a Mac's key codes. Without the
 * system's leave: as fast as it gets. */
typedef unsigned char GkKeys[16];
void GkInput_Keys(GkKeys keys);
#define GK_IS_DOWN(keys, code) ((keys)[(code) >> 3] >> ((code) & 7) & 1)
#define GK_CODE_SPACE 0x31
#define GK_CODE_LEFT  0x7B
#define GK_CODE_RIGHT 0x7C
#define GK_CODE_DOWN  0x7D
#define GK_CODE_UP    0x7E

#endif

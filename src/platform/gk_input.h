/*
 * gk_input.h -- What the player and the system did, one event at a time, and
 * which keys are down. Call it from the game's loop alone, while gk_screen is
 * open: a click is a place in its picture, or outside it where the screen is larger.
 */
#ifndef GK_INPUT_H
#define GK_INPUT_H

#include "gk_event.h"

/* Call it until it is 0, nothing more happened, in every pass of the game's loop.
 * GK_BUSY, in play: no repeated keys, and a Mac's other programs get no time: some take
 * 20 ms on a Mac SE, and more than a second now and then on a Power Mac. The system is asked
 * only for a click outside the picture, a key with Command, a disk, or a lost picture. So
 * until the next page a file copy or a server behind the game stands still, and a Quit that
 * another Mac sends waits; once the game itself is behind, they have all their time.
 * Without it a pass may wait for a tick, and then a program leaves the machine to others:
 * so on each title, card, chart, menu and pause, and while the picture is covered, always.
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
 * program, and GkApp_Say keeps it until he has read: after some seconds the others in a
 * network take it for gone. `work` is then called again and again; it hears and answers the
 * network, draws nothing and asks for no events. 0 ends that: a game that asks the Mac for its events itself gives 0 when another
 * program comes in front, and `work` when it is back. A PC never calls it. */
void GkInput_Meanwhile(void (*work)(void));

/* The keys that are down now, a bit for each of a Mac's key codes; none while
 * another program is in front. Without the system's leave: as fast as it gets. The
 * arrows of a Mac Plus, which have codes of their own there, come as these. */
typedef unsigned char GkKeys[16];
void GkInput_Keys(GkKeys keys);
#define GK_IS_DOWN(keys, code) ((keys)[(code) >> 3] >> ((code) & 7) & 1)

#endif

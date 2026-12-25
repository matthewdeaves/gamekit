/* cycles_mac.h -- For cycles.c: the Mac's screen and input, whose Toolbox does nothing
 * and takes no time. So what is counted is GameKit's own share of a pass. */
#ifndef CYCLES_MAC_H
#define CYCLES_MAC_H

/* A Mac SE's window is open, its picture `bits`, `glass` the screen: the same, and it is
 * drawn there directly. */
void Mac_Is_Open(unsigned char *bits, unsigned char *glass);
void Mac_Mouse(short x, short y);

#endif

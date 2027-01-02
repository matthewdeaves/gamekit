/*
 * gk_app.h -- The program's start and end, the machine it runs on, and whose
 * it is.
 */
#ifndef GK_APP_H
#define GK_APP_H

/* First of all in main. On a Mac: a stack of so many bytes in all, the
 * Toolbox, and the menus with these resource ids, a 0 after the last and the
 * Apple menu first; 0: no menus. The items the Apple menu has in the resource are
 * the game's, each a GK_MENU; desk accessories come below. A third menu is Edit
 * (Undo, a line, Cut, Copy, Paste, Clear): a desk accessory in front gets its items.
 * The second has the name File, with an item Quit whose key is Q: it comes as GK_QUIT, and
 * with these words the system finds it when the Mac is shut down.
 * 0: the program cannot run, and the player has been told why. */
int  GkApp_Start(long stack, const short *menus);
void GkApp_End(void);

/* A text in a box of its own, as high as it needs, until a key or a click: why
 * the game cannot go on, or About. \r begins a new line. What belongs to a menu ends it and
 * is not lost: Quit comes as GK_QUIT next. The pointer is
 * then as it was, and a picture without a buffer gets a GK_REDRAW. */
void GkApp_Say(const char *line);

/* Ticks or clears an item. Elsewhere there are no menus. */
void GkApp_Check(short menu, short item, int on);

enum { GK_68000, GK_68K, GK_FAST };     /* 0: a Mac Plus, SE; GK_FAST: PowerPC and all later */
int  GkApp_Speed(void);

/* The owner's name as the system has it, made fit as in gk_name.h; its length,
 * 0 when there is none. */
int  GkApp_Owner(char *out, int size, int last);

#endif

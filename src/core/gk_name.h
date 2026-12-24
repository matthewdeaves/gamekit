/*
 * gk_name.h -- Players' names: made fit to show, and told apart. Whose Mac it
 * is, the platform knows (gk_app.h).
 */
#ifndef GK_NAME_H
#define GK_NAME_H

#define GK_ASCII     126        /* the last letter of gk_font.h */
#define GK_MAC_ROMAN 255        /* for text that QuickDraw draws */

/* n letters from a file, a system or a keyboard into size bytes: no control
 * characters, none above `last`, no spaces at the ends. The length; 0: nothing
 * was left. */
int GkName_Tidy(char *out, int size, const char *from, int n, int last);

/* The name to show for the player who is number `place`, from 1, among those
 * who share it: "Anna", "Anna 2" and so on to 9, in size bytes. Which key puts
 * them in order (address, token) the game decides; it must be the same on
 * every machine. */
void GkName_Number(char *out, int size, const char *name, int place);

#endif

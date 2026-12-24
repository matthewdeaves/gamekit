/*
 * gk_font.h -- One font of 8 x 8 letters for every machine, so that a page
 * looks the same on each and play needs no Toolbox call for its text.
 */
#ifndef GK_FONT_H
#define GK_FONT_H

#include "gk_pic.h"

#define GK_NO_PAPER (-1)        /* leaves what is behind the letters */

/* ASCII 32 to 127, 8 rows each, the highest bit leftmost. */
#define GK_FONT_FIRST 32
#define GK_FONT_COUNT 96
extern const unsigned char kGkFont[GK_FONT_COUNT][8];

/* Letters `size` (1 or 2) times 8 pixels, x and y their top left. ink and
 * paper differ. A letter that does not wholly fit in the picture is left out;
 * one the font lacks is a '?'. On 1 bit, x at a multiple of 8 is fast. */
void GkFont_Text(const GkPic *to, short x, short y, const char *text,
                 short ink, short paper, short size);

#endif

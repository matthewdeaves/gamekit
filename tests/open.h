/* open.h -- A test's screen, with 256 colours of which no two are the same. */
#ifndef OPEN_H
#define OPEN_H

#include "gk_screen.h"

static unsigned char sColours[256][3];
static const char *sTitle = "Test";

static int Open(int direct, GkPic *pic)
{
    GkScreenAsk ask;
    int i;

    for (i = 0; i < 256; i++) {
        sColours[i][0] = (unsigned char)i;
        sColours[i][1] = (unsigned char)(255 - i);
        sColours[i][2] = (unsigned char)(7 * i + 3);
    }
    ask.title = sTitle;
    ask.colours = (const unsigned char (*)[3])sColours;
    ask.direct = direct;
    return GkScreen_Open(&ask, pic);
}

#endif

/* gk_report.c -- see gk_report.h. The same for every platform. After
 * mac/bench.c in Deep Ping 7a62e43, PeerChess f09ef92, Crown and Tusk 7376174
 * and FuseBots src/bench.c eacd0f9. */
#include <string.h>
#include "gk_file.h"
#include "gk_font.h"
#include "gk_input.h"
#include "gk_report.h"
#include "gk_screen.h"
#include "gk_time.h"

#define STEP 9                  /* pixels from line to line: 35 on a Mac SE */
#define WIDEST 80               /* letters; a longer line goes on in the next */

static char sText[GK_REPORT_MOST];
static long sLength;

void GkReport_Line(const char *text)
{
    long n = (long)strlen(text);

    if (sLength + n + 1 > GK_REPORT_MOST) return;
    memcpy(sText + sLength, text, (size_t)n);
    sLength += n;
    sText[sLength++] = GK_LINE_END;
}

int GkReport_Save(const char *name)
{
    return (GkFile_Text(name, sText, sLength, 1) ? GK_REPORT_SAVED : 0)
         | (GkFile_Text("out", sText, sLength, 0) ? GK_REPORT_SENT : 0);
}

static void Draw(const GkPic *pic)
{
    char line[WIDEST + 1];
    int wide = pic->w / 8 < WIDEST ? pic->w / 8 : WIDEST, n;   /* mull-ignore: cxx_lt_to_le, equal is equal */
    short y = 0;
    long at = 0;

    GkPic_Fill(pic, 0, 0, pic->w, pic->h, GK_WHITE);
    while (at < sLength) {
        for (n = 0; n < wide && sText[at] != GK_LINE_END; n++) line[n] = sText[at++];
        line[n] = 0;
        if (sText[at] == GK_LINE_END) at++;
        GkFont_Text(pic, 0, y, line, GK_BLACK, GK_WHITE, 1);
        y = (short)(y + STEP);
    }
    GkScreen_Touched(0, 0, pic->w, pic->h);
    GkScreen_Show();
}

int GkReport_Show(const GkPic *pic, long ticks)
{
    unsigned long from = GkTime_Ticks();
    GkEvent e;
    int end = 0;

    while (GkInput_Next(&e, GK_BUSY)) {}        /* keys from before */
    Draw(pic);
    while (!end && GkTime_Ticks() - from < (unsigned long)ticks) {
        while (GkInput_Next(&e, 0)) {
            if (e.what == GK_BACK || e.what == GK_REDRAW) Draw(pic);
            if (e.what == GK_KEY || e.what == GK_PRESS || e.what == GK_QUIT) end = e.what;
        }
    }
    sLength = 0;
    return end;
}

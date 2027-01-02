/*
 * gk_report.h -- What a timing build found out: lines in a text file and on the
 * screen. For benches, not for players.
 */
#ifndef GK_REPORT_H
#define GK_REPORT_H

#include "gk_pic.h"

#define GK_REPORT_MOST 4000     /* letters; a line that no longer fits is left out */

void GkReport_Line(const char *text);

/* Into a text file beside the program. Also into "out" if there is one:
 * LaunchAPPL's server sends that back. */
enum { GK_REPORT_SAVED = 1, GK_REPORT_SENT = 2 };      /* one, both or 0: the disk took it not */
int  GkReport_Save(const char *name);

/* Shows the lines on GkScreen's picture and forgets them. Until a key
 * (GK_KEY), a click (GK_PRESS), the system's GK_QUIT, or so many ticks (0):
 * which it was. */
int  GkReport_Show(const GkPic *pic, long ticks);

#endif

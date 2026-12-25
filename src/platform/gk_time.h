/*
 * gk_time.h -- The clock. Every value starts anywhere and wraps: use only
 * differences, in the type it comes in.
 */
#ifndef GK_TIME_H
#define GK_TIME_H

#define GK_TICKS_A_SEC 60       /* 60.15 on a Mac */

unsigned long GkTime_Ticks(void);
unsigned long GkTime_Ms(void);          /* call it at least once a week */
unsigned long GkTime_Micros(void);      /* steps of a tick on the oldest Macs; a Mac
                                           begins again after 71 minutes */

#endif

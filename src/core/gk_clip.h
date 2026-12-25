/* gk_clip.h -- Inside the plain layer only: one side of a rectangle cut to a
 * picture. */
#ifndef GK_CLIP_H
#define GK_CLIP_H

/* From *at on, *size long, within 0 to most. 0: nothing is left. Cut in this order,
 * as the far edge as given may not fit in a short. */
static __inline__ int Clip(short *at, short *size, short most)
{
    short room;

    if (*size <= 0) return 0;                   /* mull-ignore: cxx_le_to_lt, below */
    if (*at < 0) {                              /* mull-ignore: cxx_lt_to_le, 0 less */
        *size = (short)(*size + *at);
        *at = 0;
    }
    room = (short)(most - *at);
    if (*size > room) *size = room;             /* mull-ignore: cxx_gt_to_ge, equal is equal */
    return *size > 0;
}

#endif

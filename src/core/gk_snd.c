/* gk_snd.c -- see gk_snd.h. From Load in Deep Ping mac/sound.c eb48e4a. */
#include "gk_snd.h"
#include "gk_wire.h"

#define HEADER_AT 20
#define LENGTH_AT (HEADER_AT + 4)

int GkSnd_Read(GkSnd *s, unsigned char *data, long size)
{
    unsigned long said;
    GkWire w;

    s->at = data + HEADER_AT + GK_SND_HEAD;
    s->length = size - (HEADER_AT + GK_SND_HEAD);
    if (s->length <= 0) return 0;
    GkWire_Open(&w, data + LENGTH_AT, 4);
    said = GkWire_Get32(&w);
    if (said < (unsigned long)s->length) {      /* mull-ignore: cxx_lt_to_le, equal is equal */
        s->length = (long)said;
        return said > 0;
    }
    GkWire_Open(&w, data + LENGTH_AT, 4);
    GkWire_Put32(&w, (unsigned long)s->length);
    return 1;
}

/* gk_wire.c -- see gk_wire.h. The cursor from PeerChess src/rules/wire.c
 * faecee9, the text fields from Deep Ping src/wire.c cd6b692. */
#include "gk_wire.h"

void GkWire_Open(GkWire *w, void *bytes, long size)
{
    w->p = (unsigned char *)bytes;
    w->at = 0;
    w->size = size;
    w->bad = 0;
}

/* The next n bytes, or 0 from the first time that they are not there. */
static unsigned char *Take(GkWire *w, long n)
{
    unsigned char *p = w->p + w->at;

    if (w->bad || n > w->size - w->at) {
        w->bad = 1;
        return 0;
    }
    w->at += n;
    return p;
}

void GkWire_Put8(GkWire *w, unsigned v)
{
    unsigned char *p = Take(w, 1);

    if (p) p[0] = (unsigned char)v;
}

void GkWire_Put16(GkWire *w, unsigned v)
{
    unsigned char *p = Take(w, 2);

    if (!p) return;
    p[0] = (unsigned char)(v >> 8);
    p[1] = (unsigned char)v;
}

void GkWire_Put32(GkWire *w, unsigned long v)
{
    unsigned char *p = Take(w, 4);

    if (!p) return;
    p[0] = (unsigned char)(v >> 24);
    p[1] = (unsigned char)(v >> 16);
    p[2] = (unsigned char)(v >> 8);
    p[3] = (unsigned char)v;
}

void GkWire_PutText(GkWire *w, const char *text, int field)
{
    unsigned char *p = Take(w, field);

    if (!p) return;
    for (; field > 0 && *text; field--) *p++ = (unsigned char)*text++;
    for (; field > 0; field--) *p++ = 0;
}

unsigned GkWire_Get8(GkWire *w)
{
    const unsigned char *p = Take(w, 1);

    return p ? p[0] : 0;
}

unsigned GkWire_Get16(GkWire *w)
{
    const unsigned char *p = Take(w, 2);

    return p ? (unsigned)p[0] << 8 | p[1] : 0;
}

unsigned long GkWire_Get32(GkWire *w)
{
    const unsigned char *p = Take(w, 4);

    return p ? (unsigned long)p[0] << 24 | (unsigned long)p[1] << 16
               | (unsigned long)p[2] << 8 | p[3] : 0;
}

void GkWire_GetText(GkWire *w, char *out, int field)
{
    const unsigned char *p = Take(w, field);

    for (; p && field > 0 && *p; field--, p++)
        *out++ = (char)(*p >= ' ' && *p < 127 ? *p : '?');
    *out = 0;
}

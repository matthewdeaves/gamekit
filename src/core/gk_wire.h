/*
 * gk_wire.h -- Numbers to and from the bytes of a message, high byte first and
 * a byte at a time: a 68000 faults on odd addresses, and PCs are the other way
 * round. A cursor with a limit: whoever goes past the end gets zeros, writes
 * nothing, and `bad` stays set, so a reader takes all its fields and asks once.
 */
#ifndef GK_WIRE_H
#define GK_WIRE_H

typedef struct {
    unsigned char *p;
    long at, size;
    int bad;                    /* went past the end */
    int reads;                  /* only: a Put is as past the end */
} GkWire;

void GkWire_Open(GkWire *w, void *bytes, long size);
void GkWire_Read(GkWire *w, const void *bytes, long size);

void GkWire_Put8(GkWire *w, unsigned v);
void GkWire_Put16(GkWire *w, unsigned v);
void GkWire_Put32(GkWire *w, unsigned long v);
/* A text in a field of `field` bytes, cut to fit, zeros after it. */
void GkWire_PutText(GkWire *w, const char *text, int field);

unsigned      GkWire_Get8(GkWire *w);
unsigned      GkWire_Get16(GkWire *w);
unsigned long GkWire_Get32(GkWire *w);
/* Into field + 1 bytes, always ended; what is not ASCII text becomes '?'. */
void GkWire_GetText(GkWire *w, char *out, int field);

#endif

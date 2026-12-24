/*
 * gk_pic.h -- A picture in plain memory, 1 or 8 bits a pixel: a buffer, or the
 * screen of a black and white Mac itself. The bytes mean the same on every
 * machine: in 1 bit the highest bit of a byte is its leftmost pixel and a set
 * bit is black, as QuickDraw has it.
 */
#ifndef GK_PIC_H
#define GK_PIC_H

typedef struct {
    unsigned char *bits;        /* the top left, at an even address */
    short rowBytes;             /* even */
    short w, h;                 /* nothing is drawn outside */
    short deep;                 /* 0: 1 bit a pixel; 1: 8 bits */
} GkPic;

/* In a 1-bit picture a colour is one of these; in a deep one an index. */
#define GK_WHITE 0
#define GK_BLACK 1

/* Clipped at every side. */
void GkPic_Fill(const GkPic *to, short x, short y, short w, short h,
                short colour);
/* The outline of the same rectangle, one pixel thick. */
void GkPic_Frame(const GkPic *to, short x, short y, short w, short h,
                 short colour);

#endif

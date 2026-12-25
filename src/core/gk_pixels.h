/*
 * gk_pixels.h -- For loops over pictures, here and in a game: two or four bytes of pixels at an
 * even address as a number, the leftmost pixel in the highest bit. The 68000
 * and the PowerPC read them so; others byte by byte.
 */
#ifndef GK_PIXELS_H
#define GK_PIXELS_H

#if defined(__GNUC__) && defined(__BYTE_ORDER__) \
    && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
typedef unsigned short __attribute__((may_alias)) Pixels16;
typedef unsigned int __attribute__((may_alias, aligned(2))) Pixels32;
#define GET16(p)    ((unsigned)*(const Pixels16 *)(p))
#define GET32(p)    (*(const Pixels32 *)(p))
#define PUT16(p, v) (*(Pixels16 *)(p) = (unsigned short)(v))
#define PUT32(p, v) (*(Pixels32 *)(p) = (v))
#else
#define GET16(p)    ((unsigned)(p)[0] << 8 | (p)[1])
#define GET32(p)    (GET16(p) << 16 | GET16((p) + 2))
#define PUT16(p, v) ((p)[0] = (unsigned char)((v) >> 8), \
                     (p)[1] = (unsigned char)(v))
#define PUT32(p, v) (PUT16(p, (v) >> 16), PUT16((p) + 2, v))
#endif

#endif

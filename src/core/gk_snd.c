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
    s->tick = GK_SND_TICK;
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

void GkSnd_Double(GkSnd *s)
{
    long i;

    for (i = s->length - 1; i >= 0; i--) s->at[2 * i] = s->at[2 * i + 1] = s->at[i];
    s->length *= 2;
    s->tick *= 2;
}

#if defined(__GNUC__) && defined(__mc68000__)
/* From FuseBots src/sndres.c 1a061b2: movep puts four bytes into every other one, 9
 * cycles a word with the read. */
/* cppcheck-suppress constParameterPointer ; the assembler writes */
void GkSnd_Double_Words(unsigned char *words, const unsigned char *in)
{
    long four;

#define LONGS(at, n) ".set gkAt," #at "\n\t.rept " #n "\n\tmove.l (%1)+,%2\n\t" \
    "movep.l %2,gkAt(%0)\n\t.set gkAt,gkAt+8\n\t.endr\n\t"
    __asm__ volatile (LONGS(24, 89) "move.b (%1)+,736(%0)\n\tmove.b (%1)+,738(%0)\n\t" LONGS(0, 3)
        : "+a"(words), "+a"(in), "=&d"(four) : : "cc", "memory");
}

/* Each sample into two words, 32 cycles. */
/* cppcheck-suppress constParameterPointer ; the assembler writes */
void GkSnd_Words(unsigned char *words, const unsigned char *in, short n)
{
#define PUT(a, b) \
    "move.b (%1)+,%%d0\n\tmove.b %%d0," a "(%0)\n\tmove.b %%d0," b "(%0)\n\t"
    short eights = (short)(n >> 3), rest = (short)(n & 7);

    __asm__ volatile (
        "bra 2f\n"
        "1:\t" PUT("0", "2") PUT("4", "6") PUT("8", "10") PUT("12", "14")
               PUT("16", "18") PUT("20", "22") PUT("24", "26") PUT("28", "30")
        "lea 32(%0),%0\n"
        "2:\tdbra %2,1b\n\tbra 4f\n"
        "3:\t" PUT("0", "2") "addq.l #4,%0\n"
        "4:\tdbra %3,3b"
        : "+a"(words), "+a"(in), "+d"(eights), "+d"(rest)
        : : "d0", "cc", "memory");
}

/* 28 cycles a sample, and 2 for each halving */
/* cppcheck-suppress constParameterPointer ; here too */
void GkSnd_Soft(unsigned char *out, const signed char *in, short halves)
{
#define ONE "move.b (%1)+,%%d0\n\tasr.b %3,%%d0\n\tadd.b %4,%%d0\n\tmove.b %%d0,(%0)+\n\t"
    short eights = GK_SND_TICK / 8 - 1;         /* and one */

    __asm__ volatile (
        "1:\t" ONE ONE ONE ONE ONE ONE ONE ONE "dbra %2,1b\n\t" ONE
        : "+a"(out), "+a"(in), "+d"(eights)
        : "d"(halves), "d"((short)128)
        : "d0", "cc", "memory");
}
#else
void GkSnd_Double_Words(unsigned char *words, const unsigned char *in)
{
    short i;

    for (i = 0; i < 2 * GK_SND_TICK; i++) words[2 * ((i + GK_SND_LEAD) % (2 * GK_SND_TICK))] = in[i];
}

void GkSnd_Words(unsigned char *words, const unsigned char *in, short n)
{
    for (; n > 0; n--, words += 4) words[0] = words[2] = *in++;
}

void GkSnd_Soft(unsigned char *out, const signed char *in, short halves)
{
    const int zero = 128 - (128 >> halves);
    short i;

    /* no number below 0 is shifted, which C leaves open */
    for (i = 0; i < GK_SND_TICK; i++) out[i] = (unsigned char)(((in[i] + 128) >> halves) + zero);
}
#endif

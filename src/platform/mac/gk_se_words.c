/* gk_se_words.c -- see gk_se_words.h. From FuseBots src/sndres.c 1a061b2: movep puts
 * four bytes into every other one, 9 cycles a word with the read. */
#include "gk_se_words.h"

#if defined(__GNUC__) && defined(__mc68000__)
/* cppcheck-suppress constParameterPointer ; the assembler writes */
void GkSe_Words(unsigned char *words, const unsigned char *in)
{
    long four;

#define LONGS(at, n) ".set gkAt," #at "\n\t.rept " #n "\n\tmove.l (%1)+,%2\n\t" \
    "movep.l %2,gkAt(%0)\n\t.set gkAt,gkAt+8\n\t.endr\n\t"
    __asm__ volatile (LONGS(24, 89) "move.b (%1)+,736(%0)\n\tmove.b (%1)+,738(%0)\n\t" LONGS(0, 3)
        : "+a"(words), "+a"(in), "=&d"(four) : : "cc", "memory");
}
#else
#define WORDS 370
void GkSe_Words(unsigned char *words, const unsigned char *in)
{
    short i;

    for (i = 0; i < WORDS; i++) words[2 * ((i + GK_SE_LEAD) % WORDS)] = in[i];
}
#endif

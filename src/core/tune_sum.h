/*
 * tune_sum.h -- The loops of tune.c, over the samples: for a 68000 in
 * tune_68000.S, and the same in C. Only tune.c includes it, once. One_First and
 * Pair_First write, with 128 for silence; Pair_More adds; the last two write each
 * sample into two words of a Mac SE's hardware, whose lower bytes are not ours.
 */
#if defined(__GNUC__) && defined(__mc68000__)
void Tune_One_First(TunePair *p);
void Tune_Pair_First(TunePair *p);
void Tune_Pair_More(TunePair *p);
void Tune_One_Words(TunePair *p);
void Tune_Pair_Words(TunePair *p);
void Tune_Add_Hit(unsigned char *out, const signed char *from, short n);
#else
/* All in variables of its own: for the compiler a sample that is written could be the pair
 * itself, which it then would read and write anew for each. */
static __inline__ void Sum_Voices(TunePair *p, int first, int voices, int apart)
{
    const signed char *const one = p->wave[0], *const two = voices > 1 ? p->wave[1] : one;
    const unsigned int step = (unsigned int)p->step[0] << 8, other = (unsigned int)(voices > 1 ? p->step[1] << 8 : 0);
    unsigned int at = (unsigned int)p->phase[0] << 8, by = (unsigned int)(voices > 1 ? p->phase[1] << 8 : 0);
    unsigned char *out = p->out, *const end = p->end;

    for (; out < end; out += apart) {       /* the upper 8 bits say where in the wave, and it goes round */
        int sum = (first ? 128 : *out) + one[at >> 24];

        at += step;
        if (voices > 1) {
            sum += two[by >> 24];
            by += other;
        }
        out[0] = (unsigned char)sum;
        if (apart > 1) out[2] = (unsigned char)sum;
    }
    p->phase[0] = at >> 8;
    if (voices > 1) p->phase[1] = by >> 8;
}
#define Tune_One_First(p)  Sum_Voices(p, 1, 1, 1)
#define Tune_Pair_First(p) Sum_Voices(p, 1, 2, 1)
#define Tune_Pair_More(p)  Sum_Voices(p, 0, 2, 1)
#define Tune_One_Words(p)  Sum_Voices(p, 1, 1, 4)
#define Tune_Pair_Words(p) Sum_Voices(p, 1, 2, 4)

static void Tune_Add_Hit(unsigned char *out, const signed char *from, short n)
{
    for (; n > 0; n--, out++) *out = (unsigned char)(*out + *from++);
}
#endif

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
static void Sum_Voices(TunePair *p, int first, int voices, int apart)
{
    for (; p->out < p->end; p->out += apart) {
        int sum = first ? 128 : *p->out, i;

        for (i = 0; i < voices; i++) {
            sum += p->wave[i][p->phase[i] >> 16];
            p->phase[i] = (p->phase[i] + p->step[i]) & 0xFFFFFFUL;
        }
        p->out[0] = (unsigned char)sum;
        if (apart > 1) p->out[2] = (unsigned char)sum;
    }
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

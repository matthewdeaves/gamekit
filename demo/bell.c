/* bell.c -- Makes the demo's one sound, on the PC that builds it:
 *   bell FILE.wav */
#include <math.h>
#include <stdio.h>

#define RATE    11127
#define SAMPLES 5000

static void Put(long v, int bytes, FILE *f)
{
    for (; bytes > 0; bytes--, v >>= 8) fputc((int)(v & 255), f);
}

int main(int argc, char **argv)
{
    FILE *f = argc == 2 ? fopen(argv[1], "wb") : NULL;
    int i;

    if (!f) return 1;
    fputs("RIFF", f);
    Put(36 + SAMPLES, 4, f);
    fputs("WAVEfmt ", f);
    Put(16, 4, f);
    Put(1, 2, f);               /* plain samples, one channel */
    Put(1, 2, f);
    Put(RATE, 4, f);
    Put(RATE, 4, f);
    Put(1, 2, f);               /* a byte each */
    Put(8, 2, f);
    fputs("data", f);
    Put(SAMPLES, 4, f);
    for (i = 0; i < SAMPLES; i++) {
        const double t = (double)i / RATE;

        fputc((int)(128 + 100 * exp(-t * 8) * sin(6.2832 * 880 * t)), f);
    }
    return fclose(f) != 0;
}

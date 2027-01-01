/*
 * wav2snd.c -- WAV files, mono, 8 or 16 bits, into the sounds of gk_sound.h, on
 * the PC that builds a game: FOLDER/"snd -1000" and so on for gk_data.h, and
 * all of them as text for Rez. CMake's gk_sounds() calls it.
 *   wav2snd FIRST-ID FOLDER REZ-FILE FILE.wav ...
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RATE 11127
#define HEAD 42
#define MOST (4L << 20)         /* bytes of a file */

typedef struct { const unsigned char *at; long n, rate; int bytes; } Wave;

static const unsigned char kHead[HEAD] = {
    0, 1, 0, 1, 0, 5, 0, 0, 0, 0x80,        /* format 1, sampled, mono */
    0, 1, 0x80, 0x51, 0, 0, 0, 0, 0, 20,    /* bufferCmd: the header is at 20 */
    0, 0, 0, 0, 0, 0, 0, 0,                 /* how many, at 24 */
    0x2B, 0x77, 0x45, 0xD1,                 /* 11127.27 Hz */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 60           /* no loop; middle C */
};
static unsigned char sFile[MOST];

static long Get(const unsigned char *p, int bytes)
{
    long n = 0;

    while (bytes-- > 0) n = n << 8 | p[bytes];
    return n;
}

/* The part "fmt ": what kind of samples; nothing else than mono PCM is taken. */
static void Format(const unsigned char *p, long n, Wave *w)
{
    if (n < 16 || Get(p, 2) != 1 || Get(p + 2, 2) != 1) return;
    w->rate = Get(p + 4, 4);
    w->bytes = (int)Get(p + 14, 2) / 8;
}

static int Read(const char *path, Wave *w)
{
    FILE *f = fopen(path, "rb");
    const long size = f ? (long)fread(sFile, 1, MOST, f) : 0;
    long at = 12, n;

    if (f) fclose(f);
    memset(w, 0, sizeof(*w));
    if (size < 12 || memcmp(sFile, "RIFF", 4) || memcmp(sFile + 8, "WAVE", 4)) return 0;
    for (; at + 8 <= size; at += 8 + n + (n & 1)) {
        const unsigned char *p = sFile + at;

        n = Get(p + 4, 4);
        if (n > size - at - 8) n = size - at - 8;
        if (!memcmp(p, "fmt ", 4)) Format(p + 8, n, w);
        if (memcmp(p, "data", 4) || w->bytes < 1 || w->bytes > 2 || w->rate < 1) continue;
        w->at = p + 8;
        w->n = n / w->bytes;
        return w->n > 0;
    }
    return 0;
}

/* Sample i as 0 to 255, 128 is silence; a WAV has 8 bits just so, 16 signed. */
static double Sample(const Wave *w, long i)
{
    if (i >= w->n) i = w->n - 1;
    if (w->bytes == 1) return w->at[i];
    return ((Get(w->at + 2 * i, 2) ^ 0x8000L) - 0x8000L) / 256.0 + 128;
}

static void Put(int byte, long at, FILE *data, FILE *rez)
{
    fputc(byte, data);
    if (at % 32 == 0) fprintf(rez, "%s\n    $\"", at ? "\"" : "");
    fprintf(rez, "%02X", (unsigned)byte);
}

static int Write(const Wave *w, int id, const char *folder, FILE *rez)
{
    const long n = (long)((double)w->n * RATE / w->rate + 0.5);
    char path[1024];
    FILE *data;
    long i;

    if (strlen(folder) > sizeof(path) - 20) return 0;
    snprintf(path, sizeof(path), "%s/snd -%d", folder, id);
    data = fopen(path, "wb");
    if (!data) return 0;
    fprintf(rez, "data 'snd ' (%d) {", id);
    for (i = 0; i < HEAD; i++)
        Put(i >= 24 && i < 28 ? (int)(n >> 8 * (27 - i) & 255) : kHead[i], i, data, rez);
    for (i = 0; i < n; i++) {
        const double at = (double)i * w->rate / RATE, part = at - (long)at;
        const double v = Sample(w, (long)at) * (1 - part) + Sample(w, (long)at + 1) * part;

        Put(v >= 255 ? 255 : (int)(v + 0.5), HEAD + i, data, rez);
    }
    fprintf(rez, "\"\n};\n");
    return fclose(data) == 0;
}

int main(int argc, char **argv)
{
    FILE *rez = argc > 4 ? fopen(argv[3], "w") : NULL;
    Wave w;
    int i, bad = 0;

    for (i = 4; rez && !bad && i < argc; i++) {
        bad = !Read(argv[i], &w) || !Write(&w, atoi(argv[1]) + i - 4, argv[2], rez);
        if (bad) fprintf(stderr, "%s: not a mono WAV of 8 or 16 bits, or no room\n", argv[i]);
    }
    return !rez || fclose(rez) != 0 || bad;
}

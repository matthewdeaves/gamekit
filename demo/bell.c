/* bell.c -- Makes the demo's one sound, 'snd ' 1000, on the PC that builds it,
 * as bytes for gk_data.h and as text for Rez:
 *   bell DATA-FILE REZ-FILE */
#include <math.h>
#include <stdio.h>

#define RATE    11127
#define SAMPLES 5000
#define HEAD    42

static const unsigned char kHead[HEAD] = {
    0, 1, 0, 1, 0, 5, 0, 0, 0, 0x80,        /* format 1, sampled, mono */
    0, 1, 0x80, 0x51, 0, 0, 0, 0, 0, 20,    /* bufferCmd: header at 20 */
    0, 0, 0, 0, 0, 0, SAMPLES >> 8, SAMPLES & 255,
    0x2B, 0x77, 0x45, 0xD1,                 /* 11127.27 Hz */
    0, 0, 0, 0, 0, 0, 0, 0, 0, 60
};

static int Byte(int i)
{
    double t = (double)(i - HEAD) / RATE;

    if (i < HEAD) return kHead[i];
    return (int)(128 + 100 * exp(-t * 8) * sin(6.2832 * 880 * t));
}

int main(int argc, char **argv)
{
    FILE *data = argc == 3 ? fopen(argv[1], "wb") : NULL;
    FILE *rez = argc == 3 ? fopen(argv[2], "w") : NULL;
    int i;

    if (!data || !rez) return 1;
    fprintf(rez, "data 'snd ' (1000, \"bell\") {");
    for (i = 0; i < HEAD + SAMPLES; i++) {
        fputc(Byte(i), data);
        if (i % 32 == 0) fprintf(rez, "%s\n    $\"", i ? "\"" : "");
        fprintf(rez, "%02X", (unsigned)Byte(i));
    }
    fprintf(rez, "\"\n};\n");
    return fclose(data) != 0 || fclose(rez) != 0;
}

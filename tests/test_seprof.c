/* test_seprof.c -- tools/seprof.c on a program of five routines and a log made by
 * hand: who was running, and who had called him in each of the ways there are. */
#include <stdio.h>
#include <string.h>
#include "check.h"

#define SIZE   96               /* of the code */
#define SHIFT  0x20000UL        /* it lies there in memory */
#define A_SECOND 501350400UL

static unsigned char sFile[1000];

static void Put16(unsigned char *b, unsigned long n) { b[0] = (unsigned char)(n >> 8); b[1] = (unsigned char)n; }
static void Put32(unsigned char *b, unsigned long n) { Put16(b, n >> 16); Put16(b + 2, n & 0xFFFF); }

/* The heads lie at 100, 40 bytes each; the code at 300. */
static void Section(int i, unsigned long type, unsigned long flags, unsigned long at, unsigned long size, unsigned long link)
{
    unsigned char *h = sFile + 100 + 40 * i;

    Put32(h + 4, type);
    Put32(h + 8, flags);
    Put32(h + 16, at);
    Put32(h + 20, size);
    Put32(h + 24, link);
}

static void Symbol(int i, int name, unsigned long at, unsigned long size, int kind)
{
    unsigned char *s = sFile + 400 + 16 * i;

    Put32(s, (unsigned long)name);
    Put32(s + 4, at);
    Put32(s + 8, size);
    s[12] = (unsigned char)kind;
    Put16(s + 14, 1);
}

/* Main: calls Draw at 0, has Row's address at 6, calls it by a register at 12.
 * Draw at 32 ends with a jump to Row. Row at 48. Sum, a label, is behind it. */
static void Make_Program(void)
{
    static const char kNames[] = "\0Main\0Draw\0Row\0Sum";
    unsigned char *code = sFile + 300;
    FILE *f = fopen("seprof.elf", "wb");
    int i;

    memcpy(sFile, "\177ELF", 4);
    Put32(sFile + 32, 100);
    Put16(sFile + 46, 40);
    Put16(sFile + 48, 4);
    Section(1, 1, 4, 300, SIZE, 0);
    Section(2, 2, 0, 400, 5 * 16, 3);
    Section(3, 3, 0, 600, sizeof(kNames), 0);
    memcpy(sFile + 600, kNames, sizeof(kNames));
    Symbol(1, 1, 0, 32, 2);
    Symbol(2, 6, 32, 16, 2);
    Symbol(3, 11, 48, 32, 2);
    Symbol(4, 15, 80, 0, 0);
    for (i = 0; i < SIZE; i += 2) Put16(code + i, 0x7000UL + (unsigned long)i);        /* moveq, each another */
    Put16(code, 0x4EB9);                /* jsr Draw */
    Put32(code + 2, 32);
    Put16(code + 6, 0x41F9);            /* lea Row,a0 */
    Put32(code + 8, 48);
    Put16(code + 12, 0x4E90);           /* jsr (a0) */
    Put16(code + 44, 0x6000);           /* bra.w Row */
    Put16(code + 46, 2);
    Put16(code + 60, 0xA9F4);           /* Row calls the system */
    CHECK(f && fwrite(sFile, 1, 700, f) == 700);
    if (f) fclose(f);
}

/* One stop: where, and what the stack holds */
static void Stop_At(FILE *log, int second, unsigned long pc, unsigned long one, unsigned long two)
{
    unsigned long at = pc;
    int i;

    fprintf(log, "Breakpoint 1 at cycle %lu\nPC=%08lX  SR=2000\n", A_SECOND * (unsigned long)second, pc);
    for (i = 0; i < 12; i++, at += 2) {
        const unsigned char *b = sFile + 300 + (at - SHIFT);

        if (i % 8 == 0) fprintf(log, "%s$%08lX:", i ? "\n" : "", at);
        fprintf(log, " %02X%02X", at - SHIFT < SIZE ? b[0] : 0, at - SHIFT < SIZE ? b[1] : 0);
    }
    fprintf(log, "\n$003F0000: 0000 1234 %04lX %04lX FFFF %04lX %04lX 0000\n",
            one >> 16, one & 0xFFFF, two >> 16, two & 0xFFFF);
}

static void Make_Log(void)
{
    FILE *f = fopen("seprof.log", "w");

    CHECK(f != NULL);
    if (!f) return;
    fprintf(f, "maxivmac\n");
    Stop_At(f, 1, SHIFT + 34, SHIFT + 6, 0);                    /* Draw, of Main */
    Stop_At(f, 2, SHIFT + 50, SHIFT + 6, 0);                    /* Row, by Draw's jump */
    Stop_At(f, 3, SHIFT + 52, SHIFT + 14, 0);                   /* Row, by a register */
    Stop_At(f, 4, SHIFT + 82, SHIFT + 34, SHIFT + 14);          /* Sum: 34 is no call's end */
    Stop_At(f, 5, 0x400100UL, SHIFT + 62, SHIFT + 6);           /* the ROM, for Row */
    fclose(f);
}

static const char *Said(const char *wishes)
{
    static char text[2000];
    char line[300];
    FILE *f;
    size_t n;

    snprintf(line, sizeof(line), "%s seprof.log seprof.elf %s 2>&1", SEPROF, wishes);
    f = popen(line, "r");
    n = f ? fread(text, 1, sizeof(text) - 1, f) : 0;
    text[n] = 0;
    if (f) pclose(f);
    return text;
}

static int Has(const char *wishes, const char *line)
{
    const char *all = Said(wishes);

    if (strstr(all, line)) return 1;
    printf("%s: no \"%s\" in\n%s", wishes, line, all);
    return 0;
}

TESTS(Seprof)
{
    Make_Program();
    Make_Log();
    CHECK(Has("", "5 samples"));
    CHECK(Has("", " 40.00 %  20.00 %  60.00 %  Row\n"));        /* own, for it in the ROM, all */
    CHECK(Has("", " 20.00 %   0.00 %  20.00 %  Draw\n"));
    CHECK(Has("", "  0.00 %   0.00 % 100.00 %  Main\n"));
    CHECK(Has("", " 20.00 %   0.00 %  20.00 %  (ROM)\n"));
    CHECK(Has("", " 20.00 %   0.00 %  20.00 %  Sum\n"));
    CHECK(Has("callers=Row", " 60.00 %  Main\n"));
    CHECK(Has("under=Row", "3 samples"));
    CHECK(Has("from=1 to=3", "2 samples"));
    CHECK(Has("from=9", "no sample"));
    CHECK(Has("what", "is no wish"));
}

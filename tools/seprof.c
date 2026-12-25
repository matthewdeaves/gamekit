/*
 * seprof.c -- Where a program's time goes on an emulated Mac SE, by routine.
 *
 *   SAMPLES=600 tools/start-se.sh PROGRAM.bin SCRIPT.dbg OUT
 *   cc -O2 -o seprof tools/seprof.c
 *   ./seprof OUT/said PROGRAM.code.bin.gdb [under=ROUTINE] [callers=ROUTINE]
 *            [from=SECOND] [to=SECOND] [top=30]
 *
 * Nothing is added to the program: the emulator stops it at regular moments, and
 * the place it had reached is looked up in the ELF file Retro68 leaves beside the
 * program. Where the program's segments lie in memory is found from the code.
 *
 * Each sample gives the routine the processor was in and, from the stack, its
 * callers: an address there counts if it lies behind a call that can have led to
 * the routine below it. Where that was a call by a pointer or by way of the jump
 * table, an old address left there may be taken for one. Time in the ROM or the
 * system is given to them and to the routine that called. After the speed
 * specialist's seprof.py.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CODE     24             /* bytes of code in a sample */
#define KNOWN    10             /* so many make a place in the code sure */
#define STACK    256            /* bytes of it */
#define DEEP     64             /* callers of callers */
#define A_SECOND 501350400.0    /* the emulator's units */

typedef unsigned char Byte;
typedef struct { unsigned base, size, at; const Byte *body; } Section;   /* at: in memory */
typedef struct {
    unsigned start, size;
    const char *name;
    int jumps, takes;           /* the first Edge: goes there without a call; has its address */
    int seen;
    long own, whole, system, called;
} Routine;
typedef struct { int to, next; } Edge;
typedef struct { double cycle; unsigned pc; int bytes; Byte b[CODE + STACK]; } Sample;

enum { ROM, SYSTEM, PROGRAM, SPECIAL };         /* the first Routines */
enum { NO_CALL, SOMEWHERE, THERE };

static Section *sSection;
static Routine *sRoutine;
static Edge *sEdge;
static Sample *sSample;
static int sSections, sRoutines, sEdges, sSamples;

static void Stop(const char *what, const char *which)
{
    fprintf(stderr, "seprof: %s %s\n", which, what);
    exit(1);
}

/* Room for one more; the list grows by doubling. */
static void *More(void *list, int have, size_t each)
{
    if (have & (have - 1)) return list;
    list = realloc(list, (size_t)(have ? 2 * have : 1) * each);
    if (!list) Stop("is too large", "it");
    return list;
}

static unsigned Get16(const Byte *b) { return (unsigned)(b[0] << 8 | b[1]); }
static unsigned Get32(const Byte *b) { return Get16(b) << 16 | Get16(b + 2); }
static unsigned Far(unsigned from, unsigned by) { return from + (by ^ 0x8000) - 0x8000; }
static unsigned Near(unsigned from, unsigned by) { return from + ((by & 255) ^ 128) - 128; }

/* ---- The program ---- */

static void Add_Routine(unsigned start, unsigned size, const char *name)
{
    sRoutine = More(sRoutine, sRoutines, sizeof(*sRoutine));
    sRoutine[sRoutines++] = (Routine){ .start = start, .size = size, .name = name, .jumps = -1, .takes = -1 };
}

/* The special ones lie at 0 and have no size; of two at one place that with a size first */
static int Earlier(const void *a, const void *b)
{
    const Routine *x = a, *y = b;

    if (x->start != y->start) return x->start < y->start ? -1 : 1;
    return (x->size < y->size) - (x->size > y->size);
}

static const Section *Section_Of(unsigned address)
{
    int i;

    for (i = 0; i < sSections; i++)
        if (address - sSection[i].base < sSection[i].size) return &sSection[i];
    return NULL;
}

/* The routine there in the file; -1: none */
static int Routine_At(unsigned address)
{
    int low = SPECIAL, high = sRoutines;

    while (low < high) {
        const int mid = (low + high) / 2;

        if (sRoutine[mid].start <= address) low = mid + 1;
        else high = mid;
    }
    low--;
    return low >= SPECIAL && address - sRoutine[low].start < sRoutine[low].size ? low : -1;
}

/* libgcc's arithmetic is assembler: a label has no size and runs to the next. */
static void Sort_Routines(void)
{
    int i, n = SPECIAL;

    qsort(sRoutine + SPECIAL, (size_t)(sRoutines - SPECIAL), sizeof(*sRoutine), Earlier);
    for (i = SPECIAL; i < sRoutines; i++)
        if (n == SPECIAL || sRoutine[i].start != sRoutine[n - 1].start) sRoutine[n++] = sRoutine[i];
    sRoutines = n;
    for (i = SPECIAL; i < n; i++) {
        const Section *s = Section_Of(sRoutine[i].start);
        unsigned end = s ? s->base + s->size : sRoutine[i].start;

        if (sRoutine[i].size) continue;
        if (i + 1 < n && sRoutine[i + 1].start < end) end = sRoutine[i + 1].start;
        sRoutine[i].size = end - sRoutine[i].start;
    }
}

static void Read_Symbols(const Byte *file, const Byte *table, const Byte *strings)
{
    const Byte *s = file + Get32(table + 16), *end = s + Get32(table + 20);

    for (; s < end; s += 16) {
        const char *name = (const char *)file + Get32(strings + 16) + Get32(s);
        const int kind = s[12] & 15;

        if (Get16(s + 14) == 0 || !*name || *name == '.' || *name == '$') continue;
        if (kind == 2 || (kind == 0 && Section_Of(Get32(s + 4))))
            Add_Routine(Get32(s + 4), kind == 2 ? Get32(s + 8) : 0, name);
    }
}

static Byte *Read_File(const char *name, long *size)
{
    FILE *f = fopen(name, "rb");
    long n = -1;
    Byte *b;

    if (f && fseek(f, 0, SEEK_END) == 0) n = ftell(f);
    if (!f || n < 0 || fseek(f, 0, SEEK_SET) != 0) Stop("cannot be read", name);
    b = calloc(1, (size_t)n + 1);
    if (!b || fread(b, 1, (size_t)n, f) != (size_t)n) Stop("cannot be read", name);
    fclose(f);
    *size = n;
    return b;
}

static void Add_Edge(int *first, int to)
{
    sEdge = More(sEdge, sEdges, sizeof(*sEdge));
    sEdge[sEdges] = (Edge){ to, *first };
    *first = sEdges++;
}

/* The jump or the taking of an address that begins here in a section, and what
 * place it means */
enum { NEITHER, JUMPS, TAKES };
static int Goes_To(const Section *s, unsigned i, unsigned *to)
{
    const unsigned w = Get16(s->body + i), next = s->base + i + 2;

    if ((w & 0xFF00) == 0x6000 && (w & 255)) {                  /* bra.s */
        *to = Near(next, w);
        return JUMPS;
    }
    *to = Get32(s->body + i + 2);
    if (w == 0x4EF9) return JUMPS;                              /* jmp address */
    if ((w & 0xF1FF) == 0x41F9 || (w & 0xF1FF) == 0x207C) return TAKES;     /* lea, move.l # */
    *to = Far(next, Get16(s->body + i + 2));
    if (w == 0x4EFA || w == 0x6000) return JUMPS;               /* jmp d(pc), bra.w */
    return (w & 0xF1FF) == 0x41FA ? TAKES : NEITHER;            /* lea d(pc) */
}

/* A routine that ends with a call may jump there and leave the stack as if its
 * own caller had called; and one that takes another's address may call it by a
 * register. */
static void Find_Edges(const Section *s)
{
    unsigned i, to;

    for (i = 0; i + 6 <= s->size; i += 2) {
        const int kind = Goes_To(s, i, &to), from = Routine_At(s->base + i);
        const int r = kind == NEITHER || from < 0 ? -1 : Routine_At(to);

        if (r < 0 || sRoutine[r].start != to) continue;
        Add_Edge(kind == JUMPS ? &sRoutine[from].jumps : &sRoutine[from].takes, r);
    }
}

static void Read_Program(const char *name)
{
    static const Byte *file;            /* the names and the code stay in it */
    const Byte *heads, *h;
    long size;
    int i, n, each;

    file = Read_File(name, &size);
    if (size < 52 || memcmp(file, "\177ELF", 4) != 0) Stop("is not an ELF file", name);
    heads = file + Get32(file + 32);
    each = (int)Get16(file + 46);
    n = (int)Get16(file + 48);
    for (i = 0; i < n; i++) {
        h = heads + i * each;
        if (Get32(h + 4) != 1 || !(Get32(h + 8) & 4)) continue;
        sSection = More(sSection, sSections, sizeof(*sSection));
        sSection[sSections++] = (Section){ Get32(h + 12), Get32(h + 20), 0, file + Get32(h + 16) };
    }
    Add_Routine(0, 0, "(ROM)");
    Add_Routine(0, 0, "(system)");
    Add_Routine(0, 0, "(program)");
    for (i = 0; i < n; i++) {
        h = heads + i * each;
        if (Get32(h + 4) == 2) Read_Symbols(file, h, heads + (int)Get32(h + 24) * each);
    }
    Sort_Routines();
    for (i = 0; i < sSections; i++) Find_Edges(&sSection[i]);
}

/* ---- What the emulator said ---- */

/* The words of a line "$0005C422: 4CD5 0700 ..." */
static void Add_Bytes(Sample *s, const char *line)
{
    const char *p = strchr(line, ':');
    unsigned word;
    int used;

    while (p && s->bytes < CODE + STACK && sscanf(p + 1, " %4x%n", &word, &used) == 1) {
        s->b[s->bytes++] = (Byte)(word >> 8);
        s->b[s->bytes++] = (Byte)word;
        p += used;
    }
}

static void Read_Samples(const char *name)
{
    long size;
    char *text = (char *)Read_File(name, &size), *line;
    double cycle = 0;

    for (line = strtok(text, "\r\n"); line; line = strtok(NULL, "\r\n")) {
        const char *at = strstr(line, " at cycle ");

        if (at) cycle = atof(at + 10);
        if (strncmp(line, "PC=", 3) == 0) {
            sSample = More(sSample, sSamples, sizeof(*sSample));
            sSample[sSamples++] = (Sample){ .cycle = cycle, .pc = (unsigned)strtoul(line + 3, NULL, 16) };
        }
        if (sSamples && line[0] == '$') Add_Bytes(&sSample[sSamples - 1], line);
    }
    free(text);
}

/* Where this sample says the section lies: some bytes that it has only once,
 * since a call's address in memory differs from the file's. 0: it does not */
static unsigned Vote(const Sample *s, const Section *to)
{
    int cut;

    for (cut = 0; cut + KNOWN <= CODE && s->bytes >= CODE; cut += 2) {
        const Byte *at = memmem(to->body, to->size, s->b + cut, KNOWN);
        const size_t before = at ? (size_t)(at - to->body) + 1 : 0;

        if (at && !memmem(at + 1, to->size - before, s->b + cut, KNOWN))
            return s->pc + (unsigned)cut - (unsigned)(at - to->body);
    }
    return 0;
}

/* Each section lies where most samples say. */
static void Place(Section *to)
{
    unsigned *vote = calloc((size_t)sSamples + 1, sizeof(*vote));
    int i, k, n, most = 0;

    if (!vote) Stop("are too many", "the samples");
    for (i = 0; i < sSamples; i++) if (sSample[i].pc < 0x400000) vote[i] = Vote(&sSample[i], to);
    for (i = 0; i < sSamples; i++) {
        for (k = i, n = 0; k < sSamples; k++) n += vote[k] == vote[i];
        if (vote[i] && n > most) {
            most = n;
            to->at = vote[i];
        }
    }
    free(vote);
}

/* ---- Who called whom ---- */

/* The section this address in memory is in, with so many bytes before it */
static const Section *Where(unsigned address, unsigned before)
{
    int i;

    for (i = 0; i < sSections; i++) {
        const unsigned at = address - sSection[i].at;

        if (sSection[i].at && at < sSection[i].size && at >= before) return &sSection[i];
    }
    return NULL;
}

/* The routine this address in memory is in; -1: none */
static int Routine_Of(unsigned address)
{
    const Section *s = Where(address, 0);

    return s ? Routine_At(address - s->at + s->base) : -1;
}

/* Is there a call before this address? Where it leads, as the file has it */
static int Call_Before(unsigned address, unsigned *to)
{
    const Section *s = Where(address, 6);
    const unsigned at = s ? address - s->at : 1;
    unsigned one, two, here;

    if (at & 1) return NO_CALL;
    one = Get16(s->body + at - 2);
    two = Get16(s->body + at - 4);
    here = s->base + at;
    if (Get16(s->body + at - 6) == 0x4EB9) *to = Get32(s->body + at - 4);       /* jsr address */
    else if (two == 0x4EBA || two == 0x6100) *to = Far(here - 2, one);          /* jsr d(pc), bsr.w */
    else if ((one & 0xFF00) == 0x6100 && (one & 255) != 0 && (one & 255) != 255) *to = Near(here, one);
    else return (two & 0xFFF8) == 0x4EA8 || (two & 0xFFF8) == 0x4EB0 || two == 0x4EB8 || two == 0x4EBB
                || (one & 0xFFF8) == 0x4E90 ? SOMEWHERE : NO_CALL;              /* by a register */
    return THERE;
}

/* The word before this address calls the system. */
static int Is_Trap(unsigned address)
{
    const Section *s = Where(address, 2);

    return s && !((address - s->at) & 1) && (s->body[address - s->at - 2] & 0xF0) == 0xA0;
}

/* Can a call of this one come to be in `to` by jumps alone? */
static int Leads(int from, int to, int round)
{
    int e;

    if (from == to) return 1;
    if (from < 0 || sRoutine[from].seen == round) return 0;
    sRoutine[from].seen = round;
    for (e = sRoutine[from].jumps; e >= 0; e = sEdge[e].next) if (Leads(sEdge[e].to, to, round)) return 1;
    return 0;
}

static int Reaches(int from, int to)
{
    static int round;

    return Leads(from, to, ++round);
}

/* Can what this address on the stack says have led to `called`? 2: surely */
static int Has_Called(unsigned address, int called)
{
    unsigned to = 0;
    const int call = Call_Before(address, &to), who = Routine_Of(address);
    int e;

    if (called < SPECIAL) return call == THERE || (call == NO_CALL && !Is_Trap(address)) ? 0 : 2;
    if (call == NO_CALL) return 0;
    if (call == THERE) return Reaches(Routine_At(to), called) ? 2 : 0;
    for (e = sRoutine[who].takes; e >= 0; e = sEdge[e].next) if (Reaches(sEdge[e].to, called)) return 2;
    return 1;
}

/* Who called; *at moves up the stack. -1: nobody did. A call that names the
 * routine is believed before one by an unknown pointer. */
static int Caller(const Sample *s, int called, int *at)
{
    int i, doubtful = -1, after = 0;

    for (i = *at; i + 4 <= s->bytes; i += 2) {
        const unsigned address = Get32(s->b + i);
        const int who = Routine_Of(address), sure = who < 0 ? 0 : Has_Called(address, called);

        if (sure == 2) {
            *at = i + 4;
            return who;
        }
        if (sure && doubtful < 0) {
            doubtful = who;
            after = i + 4;
        }
    }
    *at = after;
    return doubtful;
}

/* The routine reached, then its callers, the nearest first; how many */
static int Line(const Sample *s, int *line)
{
    int n = 0, at = CODE, who = Routine_Of(s->pc);

    if (who < 0) who = Where(s->pc, 0) ? PROGRAM : s->pc >= 0x400000 ? ROM : SYSTEM;
    do line[n++] = who; while (n < DEEP && (who = Caller(s, who, &at)) >= 0);
    return n;
}

/* ---- The report ---- */

typedef struct { const char *under, *callers; double from, to; int top; } Wish;

static int Find(const int *line, int n, const char *name)
{
    int i;

    for (i = 0; i < n; i++) if (strcmp(sRoutine[line[i]].name, name) == 0) return i;
    return -1;
}

static int Count(const Sample *s, const Wish *wish)
{
    int line[DEEP], n = Line(s, line), i, k;

    if (wish->under) {
        n = Find(line, n, wish->under) + 1;
        if (n == 0) return 0;
    }
    sRoutine[line[0]].own++;
    if (line[0] <= SYSTEM && n > 1) sRoutine[line[1]].system++;
    for (i = 0; i < n; i++) {
        for (k = 0; k < i && line[k] != line[i]; k++) { }
        if (k == i) sRoutine[line[i]].whole++;          /* once, also when it calls itself */
    }
    i = wish->callers ? Find(line, n, wish->callers) : -1;
    if (i >= 0 && i + 1 < n) sRoutine[line[i + 1]].called++;
    return 1;
}

static int By_Own(const void *a, const void *b)
{
    const Routine *x = a, *y = b;

    return (int)(y->own + y->system - x->own - x->system);
}

static int By_Whole(const void *a, const void *b)
{
    return (int)(((const Routine *)b)->whole - ((const Routine *)a)->whole);
}

static int By_Called(const void *a, const void *b)
{
    return (int)(((const Routine *)b)->called - ((const Routine *)a)->called);
}

static void Print(const Wish *wish, long all)
{
    const double part = 100.0 / (double)all;
    int i, top = wish->top < sRoutines ? wish->top : sRoutines;

    if (wish->callers) {
        qsort(sRoutine, (size_t)sRoutines, sizeof(*sRoutine), By_Called);
        for (i = 0; i < top && sRoutine[i].called; i++)
            printf("%6.2f %%  %s\n", part * (double)sRoutine[i].called, sRoutine[i].name);
        return;
    }
    printf("%ld samples\n   own   system      all, with what it calls\n", all);
    qsort(sRoutine, (size_t)sRoutines, sizeof(*sRoutine), By_Own);
    for (i = 0; i < 2 * top; i++) {
        const Routine *r = &sRoutine[i % top];

        if (i == top) {
            qsort(sRoutine, (size_t)sRoutines, sizeof(*sRoutine), By_Whole);
            printf("by all:\n");
        }
        if (r->whole)
            printf("%6.2f %%%7.2f %%%7.2f %%  %s\n", part * (double)r->own, part * (double)r->system,
                   part * (double)r->whole, r->name);
    }
}

int main(int argc, char **argv)
{
    Wish wish = { NULL, NULL, 0, 1e9, 30 };
    long all = 0;
    int i;

    if (argc < 3) Stop("OUT/said PROGRAM.code.bin.gdb [under=] [callers=] [from=] [to=] [top=]", "usage:");
    for (i = 3; i < argc; i++) {
        const char *is = strchr(argv[i], '=');

        if (!is) Stop("is no wish", argv[i]);
        if (argv[i][0] == 'u') wish.under = is + 1;
        else if (argv[i][0] == 'c') wish.callers = is + 1;
        else if (argv[i][0] == 'f') wish.from = atof(is + 1);
        else if (argv[i][1] == 'o' && argv[i][2] == '=') wish.to = atof(is + 1);
        else wish.top = atoi(is + 1);
    }
    Read_Program(argv[2]);
    Read_Samples(argv[1]);
    for (i = 0; i < sSections; i++) Place(&sSection[i]);
    for (i = 0; i < sSamples; i++) {
        const double second = (sSample[i].cycle - sSample[0].cycle) / A_SECOND;

        if (second >= wish.from && second < wish.to) all += Count(&sSample[i], &wish);
    }
    if (!all) Stop("there: was the program running?", "no sample");
    Print(&wish, all);
    return 0;
}

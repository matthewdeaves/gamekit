/*
 * macfile.c -- the parts of a Mac release that no standard tool does, on the PC
 * or Mac that makes it. From FuseBots' classic_disk.py and fuse-mac.py (67f24fb).
 *   macfile icon IN.bin OUT.bin            let the Finder show the program's icon
 *   macfile program FILE.bin CREATOR       is it a whole MacBinary program?
 *   macfile same A.bin B.bin               the same kind, data and resources?
 *   macfile diskcopy RAW OUT.image NAME    an 800K floppy as Disk Copy 4.2 has it
 *   macfile floppy RAW FILE.image          800K, HFS, not for starting up, both alike?
 *   macfile fuse OUT SLICE...              one program for several processors
 *   macfile list FILE                      the processors a program is for
 * 0: done, or yes. 1: no, and why.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FLOPPY 819200L
#define HEAD 128                /* of a MacBinary file */
#define IMAGE 84                /* of a Disk Copy 4.2 file */
#define FAT 0xCAFEBABEUL
#define MOST_SLICES 8

typedef struct { unsigned char *at; long n; const char *name; } File;
typedef struct { unsigned long cpu, sub; const unsigned char *at; long n; } Slice;
typedef struct { unsigned long cpu; const char *name; int align; } Kind;

/* PowerPC first and arm64 last, the order old loaders have always met. A slice
 * begins on a page: arm64 has pages of 16 KB, the others of 4 */
static const Kind kKind[] = {
    { 18, "ppc", 12 }, { 7, "i386", 12 },
    { 0x01000007UL, "x86_64", 12 }, { 0x0100000CUL, "arm64", 14 }
};
#define KINDS ((int)(sizeof kKind / sizeof kKind[0]))

static void Fail(const char *name, const char *why)
{
    fprintf(stderr, "macfile: %s: %s\n", name, why);
    exit(1);
}

/* The bytes stay until the program ends: no command reads more than MOST_SLICES files */
static File Read(const char *name)
{
    static unsigned char *kept[MOST_SLICES];
    static int files;
    File f;
    FILE *in = fopen(name, "rb");

    f.name = name;
    if (files == MOST_SLICES) Fail(name, "is one too many");
    if (!in || fseek(in, 0, SEEK_END) || (f.n = ftell(in)) < 0 || fseek(in, 0, SEEK_SET)) {
        Fail(name, "cannot be read");
    }
    f.at = kept[files++] = (unsigned char *)malloc((size_t)f.n + 1);
    if (!f.at || fread(f.at, 1, (size_t)f.n, in) != (size_t)f.n) Fail(name, "cannot be read");
    fclose(in);
    return f;
}

static FILE *Make(const char *name)
{
    FILE *out = fopen(name, "wb");

    if (!out) Fail(name, "cannot be written");
    return out;
}

static void Put(FILE *out, const unsigned char *p, long n, const char *name)
{
    if (n && fwrite(p, 1, (size_t)n, out) != (size_t)n) Fail(name, "cannot be written");
}

static void Done(FILE *out, const char *name)
{
    if (fclose(out)) Fail(name, "cannot be written");
}

static unsigned long Get(const unsigned char *p, int bytes, int little)
{
    unsigned long n = 0;
    int i;

    for (i = 0; i < bytes; i++) n = n << 8 | p[little ? bytes - 1 - i : i];
    return n;
}

static void Set(unsigned char *p, int bytes, unsigned long n)
{
    while (bytes-- > 0) {
        p[bytes] = (unsigned char)(n & 255);
        n >>= 8;
    }
}

/* ---- MacBinary ---- */

/* CRC-16/XMODEM, as in the head of a MacBinary II file */
static unsigned long Crc(const unsigned char *p, int n)
{
    unsigned long crc = 0;
    int bit;

    while (n-- > 0) {
        crc ^= (unsigned long)*p++ << 8;
        for (bit = 0; bit < 8; bit++) crc = (crc << 1 ^ (crc & 0x8000UL ? 0x1021UL : 0)) & 0xFFFFUL;
    }
    return crc;
}

static long Up(unsigned long n, long to)
{
    return ((long)n + to - 1) / to * to;
}

/* Where the resources begin. The data begins at HEAD */
static long Forks(const File *f, long *data, long *resources)
{
    long at;

    if (f->n < HEAD || f->at[0] || f->at[74]) Fail(f->name, "is not MacBinary");
    *data = (long)Get(f->at + 83, 4, 0);
    *resources = (long)Get(f->at + 87, 4, 0);
    if (*data > f->n || *resources > f->n) Fail(f->name, "is cut short");
    at = HEAD + Up((unsigned long)*data, HEAD);
    if (at + *resources > f->n) Fail(f->name, "is cut short");
    return at;
}

/* A disk made off a Mac has no Desktop database, so the icon has to come from
 * the file: hasBundle on, hasBeenInited off */
static void Icon(char **arg)
{
    File f = Read(arg[0]);
    long data, resources;
    FILE *out;

    Forks(&f, &data, &resources);
    f.at[73] = (unsigned char)((f.at[73] | 0x20) & ~0x01);
    Set(f.at + 124, 2, Crc(f.at, 124));
    out = Make(arg[1]);
    Put(out, f.at, f.n, arg[1]);
    Done(out, arg[1]);
}

static void Program(char **arg)
{
    File f = Read(arg[0]);
    long data, resources;

    Forks(&f, &data, &resources);
    if (strlen(arg[1]) != 4 || memcmp(f.at + 65, "APPL", 4) || memcmp(f.at + 69, arg[1], 4)) {
        Fail(f.name, "is not a program of that creator");
    }
    if (!resources) Fail(f.name, "has no resources");
    if (Get(f.at + 124, 2, 0) != Crc(f.at, 124)) Fail(f.name, "has a damaged head");
}

static void Same(char **arg)
{
    File a = Read(arg[0]), b = Read(arg[1]);
    long data[2], resources[2], from[2];

    from[0] = Forks(&a, &data[0], &resources[0]);
    from[1] = Forks(&b, &data[1], &resources[1]);
    if (memcmp(a.at + 65, b.at + 65, 8)) Fail(b.name, "has another type or creator");
    if (data[0] != data[1] || memcmp(a.at + HEAD, b.at + HEAD, (size_t)data[0])) {
        Fail(b.name, "has other data");
    }
    if (resources[0] != resources[1]
        || memcmp(a.at + from[0], b.at + from[1], (size_t)resources[0])) {
        Fail(b.name, "has other resources");
    }
}

/* ---- floppies ---- */

static unsigned long Sum(const unsigned char *p, long n)
{
    unsigned long sum = 0;

    for (; n > 0; n -= 2, p += 2) {
        sum = (sum + Get(p, 2, 0)) & 0xFFFFFFFFUL;
        sum = sum >> 1 | (sum & 1) << 31;
    }
    return sum;
}

static void Disk_Head(unsigned char *head, const File *raw, const char *name)
{
    size_t n = strlen(name);

    if (raw->n != FLOPPY) Fail(raw->name, "is not 800K");
    if (!n || n > 27) Fail(name, "is no name for a disk");
    memset(head, 0, IMAGE);
    head[0] = (unsigned char)n;
    memcpy(head + 1, name, n);
    Set(head + 64, 4, FLOPPY);
    Set(head + 72, 4, Sum(raw->at, raw->n));
    head[80] = 1;               /* 800K, GCR */
    head[81] = 0x22;            /* a Macintosh disk */
    Set(head + 82, 2, 0x100);
}

static void Disk_Copy(char **arg)
{
    File raw = Read(arg[0]);
    unsigned char head[IMAGE];
    FILE *out;

    Disk_Head(head, &raw, arg[2]);
    out = Make(arg[1]);
    Put(out, head, IMAGE, arg[1]);
    Put(out, raw.at, raw.n, arg[1]);
    Done(out, arg[1]);
}

static void Floppy(char **arg)
{
    File raw = Read(arg[0]), image = Read(arg[1]);
    unsigned char head[IMAGE];
    char name[28];
    int i;

    if (raw.n != FLOPPY) Fail(raw.name, "is not 800K");
    if (memcmp(raw.at + 1024, "BD", 2)) Fail(raw.name, "is not HFS");
    for (i = 0; i < 1024; i++) if (raw.at[i]) Fail(raw.name, "has boot blocks");
    if (image.n != IMAGE + FLOPPY || memcmp(image.at + IMAGE, raw.at, FLOPPY)) {
        Fail(image.name, "holds another disk");
    }
    if (image.at[0] > 27) Fail(image.name, "has a damaged head");
    memcpy(name, image.at + 1, image.at[0]);
    name[image.at[0]] = '\0';
    Disk_Head(head, &raw, name);
    if (memcmp(head, image.at, IMAGE)) Fail(image.name, "has a damaged head");
}

/* ---- programs for several processors. Apple's lipo on a current Mac drops
 * PowerPC without an error, so this writes the head itself ---- */

static int Kind_Of(unsigned long cpu, const char *name)
{
    int i;

    for (i = 0; i < KINDS; i++) if (kKind[i].cpu == cpu) return i;
    Fail(name, "is for an unknown processor");
    return 0;
}

static Slice Thin(const unsigned char *p, long n, const char *name)
{
    Slice s;
    int little;
    unsigned long magic;

    if (n < 28) Fail(name, "is not a program for Mac OS X");
    little = p[0] != 0xFE;
    magic = Get(p, 4, little);
    if (magic != 0xFEEDFACEUL && magic != 0xFEEDFACFUL) Fail(name, "is not a program for Mac OS X");
    s.cpu = Get(p + 4, 4, little);
    s.sub = Get(p + 8, 4, little);
    s.at = p;
    s.n = n;
    Kind_Of(s.cpu, name);
    return s;
}

/* Adds what the file holds to the list. Gives how many there are then */
static int Slices(const File *f, Slice *list, int n)
{
    unsigned long i, many;

    if (f->n < 8 || Get(f->at, 4, 0) != FAT) {
        if (n == MOST_SLICES) Fail(f->name, "is one too many");
        list[n] = Thin(f->at, f->n, f->name);
        return n + 1;
    }
    many = Get(f->at + 4, 4, 0);
    if (many > (unsigned long)(MOST_SLICES - n)) Fail(f->name, "has too many slices");
    for (i = 0; i < many; i++) {
        const unsigned char *head = f->at + 8 + 20 * i;
        unsigned long from, size;

        if (f->n < (long)(28 + 20 * i)) Fail(f->name, "is cut short");
        from = Get(head + 8, 4, 0);
        size = Get(head + 12, 4, 0);
        if (from > (unsigned long)f->n || size > (unsigned long)f->n - from) {
            Fail(f->name, "is cut short");
        }
        list[n] = Thin(f->at + from, (long)size, f->name);
        if (list[n++].cpu != Get(head, 4, 0)) Fail(f->name, "has a slice that is not what its head says");
    }
    return n;
}

static int By_Kind(const void *a, const void *b)
{
    return Kind_Of(((const Slice *)a)->cpu, "") - Kind_Of(((const Slice *)b)->cpu, "");
}

static void Write_Fat(const char *name, const Slice *list, int n)
{
    static unsigned char head[1L << 14];        /* and the nothing between two slices */
    long at = 8 + 20L * n, from[MOST_SLICES];
    FILE *out = Make(name);
    int i;

    Set(head, 4, FAT);
    Set(head + 4, 4, (unsigned long)n);
    for (i = 0; i < n; i++) {
        unsigned char *p = head + 8 + 20 * i;
        int align = kKind[Kind_Of(list[i].cpu, name)].align;

        from[i] = Up((unsigned long)at, 1L << align);
        Set(p, 4, list[i].cpu);
        Set(p + 4, 4, list[i].sub);
        Set(p + 8, 4, (unsigned long)from[i]);
        Set(p + 12, 4, (unsigned long)list[i].n);
        Set(p + 16, 4, (unsigned long)align);
        at = from[i] + list[i].n;
    }
    at = 8 + 20L * n;
    Put(out, head, at, name);
    memset(head, 0, sizeof head);
    for (i = 0; i < n; i++) {
        Put(out, head, from[i] - at, name);
        Put(out, list[i].at, list[i].n, name);
        at = from[i] + list[i].n;
    }
    Done(out, name);
}

static void Fuse(char **arg)
{
    Slice list[MOST_SLICES] = { { 0, 0, NULL, 0 } };
    const char *out = *arg++;
    int i, n = 0;

    for (; *arg; arg++) {
        File f = Read(*arg);

        n = Slices(&f, list, n);
    }
    qsort(list, (size_t)n, sizeof list[0], By_Kind);
    for (i = 1; i < n; i++) if (list[i].cpu == list[i - 1].cpu) Fail(out, "two slices for one processor");
    Write_Fat(out, list, n);
}

static void List(char **arg)
{
    File f = Read(arg[0]);
    Slice list[MOST_SLICES];
    int i, n = Slices(&f, list, 0);

    for (i = 0; i < n; i++) printf("%s\n", kKind[Kind_Of(list[i].cpu, f.name)].name);
}

static const struct { const char *name; int least, most; void (*go)(char **arg); } kCommand[] = {
    { "icon", 2, 2, Icon }, { "program", 2, 2, Program }, { "same", 2, 2, Same },
    { "diskcopy", 3, 3, Disk_Copy }, { "floppy", 2, 2, Floppy },
    { "fuse", 2, 1 + MOST_SLICES, Fuse }, { "list", 1, 1, List }
};

int main(int argc, char **argv)
{
    size_t i;

    for (i = 0; argc > 1 && i < sizeof kCommand / sizeof kCommand[0]; i++) {
        if (!strcmp(argv[1], kCommand[i].name) && argc - 2 >= kCommand[i].least
            && argc - 2 <= kCommand[i].most) {
            kCommand[i].go(argv + 2);
            return 0;
        }
    }
    fprintf(stderr, "macfile: icon, program, same, diskcopy, floppy, fuse or list; see macfile.c\n");
    return 2;
}

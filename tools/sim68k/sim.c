/*
 * sim.c -- Runs a program for the 68000 and counts its cycles, function by
 * function, so that a routine can be tuned for a Mac SE on Linux.
 *
 *   sim program.elf [args for d0..]
 *
 * User mode, no interrupts, the cycle counts of Motorola's manual without
 * wait states (a Mac SE's screen steals some, up to a quarter). It stops
 * with an error on an odd word address or an instruction it does not know. FOR_68020=1
 * lets a word or a long be at an odd address, as a 68020 does; the cycles stay a 68000's.
 * TRAP #0 ends, #1 prints the number in d0, #2 the string at d0, #3 returns
 * the cycles so far in d0.
 *
 * PROFILE=1 lists the functions that took most, WHERE=name besides it what each
 * instruction of one took. The target `profile` does so for tests/cycles.c.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MEM (8u << 20)
typedef uint32_t u32;
typedef uint16_t u16;
typedef uint8_t u8;
typedef int32_t s32;

static u8 m[MEM];
static u32 R[16], pc, start;          /* d0-d7, a0-a7 */
static int X, N, Z, V, C;
static uint64_t cycles, count;
static u32 *spent;                      /* cycles per address / 2 */
static struct Sym { u32 at, size; const char *name; uint64_t cy; } *sym;
static int syms;
static u32 odd = 1;                     /* this bit of an address is an error */

static __attribute__((noreturn)) void Die(const char *why)
{
    fprintf(stderr, "sim: %s at pc %06x (sp %06x)\n", why, start, R[15]);
    for (int i = 0; i < 16; i++) fprintf(stderr, "%s%08x", i % 8 ? " " : "\n", R[i]);
    fprintf(stderr, "\n");
    exit(3);
}
static u32 Rd(u32 a, int s)
{
    a &= 0xFFFFFF;
    if (a + (u32)s > MEM || a < 16) Die("read outside memory");
    if (s == 1) return m[a];
    if (a & odd) Die("odd address read");
    if (s == 2) return (u32)(m[a] << 8 | m[a + 1]);
    return (u32)m[a] << 24 | (u32)m[a + 1] << 16 | (u32)m[a + 2] << 8 | m[a + 3];
}
static void Wr(u32 a, int s, u32 v)
{
    a &= 0xFFFFFF;
    if (a + (u32)s > MEM || a < 16) Die("write outside memory");
    if (s == 1) { m[a] = (u8)v; return; }
    if (a & odd) Die("odd address written");
    if (s == 4) { m[a] = (u8)(v >> 24); m[a + 1] = (u8)(v >> 16); a += 2; }
    m[a] = (u8)(v >> 8);
    m[a + 1] = (u8)v;
}
static u32 Next(void) { if (pc & 1) Die("odd program counter"); u32 v = Rd(pc, 2); pc += 2; return v; }
static u32 Next4(void) { u32 v = Rd(pc, 4); pc += 4; return v; }
static u32 Sx(u32 v, int s) { return s == 1 ? (u32)(s32)(int8_t)v : s == 2 ? (u32)(s32)(int16_t)v : v; }
static u32 Msk(int s) { return s == 1 ? 0xFF : s == 2 ? 0xFFFF : 0xFFFFFFFFu; }
static u32 Top(int s) { return s == 1 ? 0x80 : s == 2 ? 0x8000 : 0x80000000u; }

/* ---- Effective addresses ---- */

typedef struct { int kind; u32 at; } Ea;        /* 0 register, 1 memory, 2 value */

static u32 Indexed(u32 base)
{
    u32 e = Next(), x = R[e >> 12];

    if (e & 0x700) Die("68020 address mode");
    if (!(e & 0x800)) x = Sx(x, 2);
    return base + x + Sx(e & 0xFF, 1);
}
/* How far (a)+ and -(a) go: the stack stays even */
static u32 Stride(int reg, int s) { return (u32)(s == 1 && reg == 7 ? 2 : s); }

/* The modes that need no address register */
static Ea Without(int reg, int s)
{
    Ea e = { 1, 0 };

    cycles += s == 4 ? 4 : 0;
    switch (reg) {
    case 0: e.at = Sx(Next(), 2); cycles += 8; break;
    case 1: e.at = Next4(); cycles += 12; break;
    case 2: e.at = pc; e.at += Sx(Next(), 2); cycles += 8; break;
    case 3: e.at = Indexed(pc); cycles += 10; break;
    case 4: e.kind = 2; e.at = s == 4 ? Next4() : Next() & Msk(s); cycles += 4; break;
    default: Die("bad address mode");
    }
    return e;
}
static Ea Get(int mode, int reg, int s)
{
    static const int kBw[8] = { 0, 0, 4, 4, 6, 8, 10, 0 };
    Ea e = { 1, 0 };

    if (mode == 7) return Without(reg, s);
    cycles += (u32)kBw[mode] + (s == 4 && mode >= 2 ? 4 : 0);
    switch (mode) {
    case 0: e.kind = 0; e.at = (u32)reg; break;
    case 1: e.kind = 0; e.at = (u32)reg + 8; break;
    case 2: e.at = R[8 + reg]; break;
    case 3: e.at = R[8 + reg]; R[8 + reg] += Stride(reg, s); break;
    case 4: e.at = R[8 + reg] -= Stride(reg, s); break;
    case 5: e.at = R[8 + reg]; e.at += Sx(Next(), 2); break;
    case 6: e.at = Indexed(R[8 + reg]); break;
    }
    return e;
}
static u32 Val(Ea e, int s)
{
    return e.kind == 0 ? R[e.at] & Msk(s) : e.kind == 2 ? e.at : Rd(e.at, s);
}
static void Put(Ea e, int s, u32 v)
{
    if (e.kind == 0) {
        if (e.at >= 8) R[e.at] = Sx(v, s);
        else R[e.at] = (R[e.at] & ~Msk(s)) | (v & Msk(s));
    } else if (e.kind == 1) {
        Wr(e.at, s, v);
    } else {
        Die("write to a constant");
    }
}
/* The address alone, for what costs by the way it is given: in a register, with
 * a distance, with an index, in four bytes */
static u32 Address(int mode, int reg, const int cost[4])
{
    uint64_t c = cycles;
    u32 at = Get(mode, reg, 2).at;
    int way = mode == 2 ? 0 : mode == 6 || (mode == 7 && reg == 3) ? 2
            : mode == 7 && reg == 1 ? 3 : 1;

    cycles = c + (u32)cost[way];
    return at;
}
/* In a data register, with s 1 or 2 the rest of it stays */
static void Set(int reg, int s, u32 v) { R[reg] = (R[reg] & ~Msk(s)) | (v & Msk(s)); }
/* What a register and what memory costs, by size */
static u32 Cost(int mode, int s, int reg, int regLong, int mem, int memLong)
{
    if (mode < 2) return (u32)(s == 4 ? regLong : reg);
    return (u32)(s == 4 ? memLong : mem);
}

/* ---- Flags ---- */

static void Logic(u32 v, int s) { N = (v & Top(s)) != 0; Z = (v & Msk(s)) == 0; V = C = 0; }
static u32 Add(u32 a, u32 b, int s, int x)
{
    u32 r = a + b + (u32)x, t = Top(s);

    r &= Msk(s);
    N = (r & t) != 0;
    if (r) Z = 0; else if (x >= 0) Z = 1;
    V = (~(a ^ b) & (a ^ r) & t) != 0;
    C = (((a & b) | (~r & (a | b))) & t) != 0;
    X = C;
    return r;
}
static u32 Sub(u32 a, u32 b, int s, int x)      /* a - b - x */
{
    u32 r = (a - b - (u32)x) & Msk(s), t = Top(s);

    N = (r & t) != 0;
    Z = r == 0;
    V = ((a ^ b) & (a ^ r) & t) != 0;
    C = (((b & ~a) | (r & (~a | b))) & t) != 0;
    X = C;
    return r;
}
static void Cmp(u32 a, u32 b, int s) { int x = X; Sub(a & Msk(s), b & Msk(s), s, 0); X = x; }
/* The conditions come in pairs, and the odd one is the even one's opposite. */
static int Cond(int c)
{
    int is = 0;

    switch (c >> 1) {
    case 0: is = 1; break;
    case 1: is = !C && !Z; break;
    case 2: is = !C; break;
    case 3: is = !Z; break;
    case 4: is = !V; break;
    case 5: is = !N; break;
    case 6: is = N == V; break;
    case 7: is = !Z && N == V; break;
    }
    return c & 1 ? !is : is;
}
static void Push(u32 v) { R[15] -= 4; Wr(R[15], 4, v); }
static int Bits(u32 v) { return __builtin_popcount(v); }

static u32 Shift(u32 v, int kind, int left, int n, int s)
{
    u32 t = Top(s), mk = Msk(s);
    int i;

    v &= mk;
    V = 0;
    if (!n) { C = kind == 2 ? X : 0; N = (v & t) != 0; Z = !v; return v; }
    for (i = 0; i < n; i++) {
        u32 old = v;

        if (left) {
            C = (v & t) != 0;
            v = (v << 1) & mk;
            if (kind == 3) v |= (u32)C;
            if (kind == 2) { v |= (u32)X; }
            if (kind == 0 && ((old ^ v) & t)) V = 1;
        } else {
            C = v & 1;
            v >>= 1;
            if (kind == 0) v |= old & t;
            if (kind == 3 && C) v |= t;
            if (kind == 2 && X) v |= t;
        }
        if (kind != 3) X = C;
    }
    N = (v & t) != 0;
    Z = !v;
    return v;
}

/* ---- One instruction ---- */

/* btst, bchg, bclr, bset; in a register, of 32 bits, or in a byte */
/* A register's bytes at every other address, the highest first */
static void Movep(u32 op, int reg)
{
    u32 a = R[8 + reg] + Sx(Next(), 2), *d = &R[op >> 9 & 7];
    int bits = op & 0x40 ? 32 : 16;

    cycles += bits == 32 ? 24 : 16;
    for (; bits > 0; a += 2) {
        bits -= 8;
        if (op & 0x80) Wr(a, 1, *d >> bits & 0xFF);
        else *d = (*d & ~(0xFFu << bits)) | Rd(a, 1) << bits;
    }
}

static void Bit_Of(u32 op, int mode, int reg)
{
    static const u32 kRegister[4] = { 6, 8, 10, 8 };
    int what = op >> 6 & 3;
    u32 bit, v;
    Ea e;

    if ((op & 0x100) && mode == 1) {
        Movep(op, reg);
        return;
    }
    bit = op & 0x100 ? R[op >> 9 & 7] : Next();
    cycles += op & 0x100 ? 0 : 4;
    cycles += mode == 0 ? kRegister[what] : what ? 8 : 4;
    e = Get(mode, reg, mode == 0 ? 4 : 1);
    v = Val(e, mode == 0 ? 4 : 1);
    bit = 1u << (bit & (mode == 0 ? 31 : 7));
    Z = !(v & bit);
    if (what == 1) v ^= bit;
    if (what == 2) v &= ~bit;
    if (what == 3) v |= bit;
    if (what) Put(e, mode == 0 ? 4 : 1, v);
}

/* or, and, sub, add, eor, cmp: what the instruction has with it into ea */
static void Immediate(u32 op, int mode, int reg)
{
    static const char *kBad = "unknown bit or immediate instruction";
    static const u32 kLong[8] = { 16, 14, 16, 16, 0, 16, 14, 0 };
    int s = 1 << (op >> 6 & 3), what = op >> 9 & 7;
    u32 v, imm;
    Ea e;

    if (s == 8) Die(kBad);
    imm = s == 4 ? Next4() : Next() & Msk(s);
    if (mode == 7 && reg == 4) Die("operation on the flags");
    if (what == 6) cycles += Cost(mode == 0 ? 0 : 2, s, 8, 14, 8, 12);
    else cycles += Cost(mode == 0 ? 0 : 2, s, 8, (int)kLong[what], 12, 20);
    e = Get(mode, reg, s);
    v = Val(e, s);
    switch (what) {
    case 0: v |= imm; Logic(v, s); break;
    case 1: v &= imm; Logic(v, s); break;
    case 2: v = Sub(v, imm, s, 0); break;
    case 3: v = Add(v, imm, s, 0); break;
    case 5: v ^= imm; Logic(v, s); break;
    case 6: Cmp(v, imm, s); return;
    default: Die(kBad);
    }
    Put(e, s, v);
}

static void Movem_Down(u32 list, int reg, int s)
{
    u32 a = R[8 + reg];
    int i;

    for (i = 0; i < 16; i++) {
        if (list >> i & 1) { a -= (u32)s; Wr(a, s, R[15 - i]); }
    }
    R[8 + reg] = a;
}

static void Movem(u32 op, int mode, int reg)
{
    static const int kCost[4] = { 0, 4, 6, 8 };
    u32 list = Next(), a;
    int s = op & 0x40 ? 4 : 2, i, load = op >> 10 & 1;

    cycles += (load ? 12 : 8) + (u32)(Bits(list) * (s == 4 ? 8 : 4));
    if (mode == 4) {
        Movem_Down(list, reg, s);
        return;
    }
    a = mode == 3 ? R[8 + reg] : Address(mode, reg, kCost);
    for (i = 0; i < 16; i++) {
        if (!(list >> i & 1)) continue;
        if (load) R[i] = Sx(Rd(a, s), s);
        else Wr(a, s, R[i]);
        a += (u32)s;
    }
    if (mode == 3) R[8 + reg] = a;
}


static void Trap(int n)
{
    cycles += 34;
    if (n == 1) printf("%d", (s32)R[0]);
    else if (n == 2) { u32 a = R[0]; while (m[a]) putchar(m[a++]); }
    else if (n == 3) R[0] = (u32)cycles;
    else Die("trap");
}

static void Link(int reg)
{
    Push(R[8 + reg]);
    R[8 + reg] = R[15];
    R[15] += Sx(Next(), 2);
    cycles += 16;
}

static void Unlink(int reg)
{
    u32 v;

    R[15] = R[8 + reg];
    v = Rd(R[15], 4);
    R[15] += 4;
    R[8 + reg] = v;
    cycles += 12;
}

static void Jump(u32 op, int mode, int reg)
{
    static const int kCost[4] = { 8, 10, 14, 12 };
    u32 a = Address(mode, reg, kCost);

    if (!(op & 0x40)) { Push(pc); cycles += 8; }        /* jsr */
    pc = a;
}

/* Where the program goes on, and its frames; 0: it is something else */
static int Flow(u32 op, int mode, int reg)
{
    if (op == 0x4E75) { pc = Rd(R[15], 4); R[15] += 4; cycles += 16; }
    else if (op == 0x4E71) cycles += 4;
    else if ((op & 0xFFF0) == 0x4E40) Trap(op & 15);
    else if ((op & 0xFFF8) == 0x4E50) Link(reg);
    else if ((op & 0xFFF8) == 0x4E58) Unlink(reg);
    else if ((op & 0xFF80) == 0x4E80) Jump(op, mode, reg);
    else return 0;
    return 1;
}

static void Extend(u32 op, int reg)
{
    if (op & 0x40) R[reg] = Sx(R[reg], 2);
    else Set(reg, 2, Sx(R[reg], 1));
    Logic(R[reg], op & 0x40 ? 4 : 2);
    cycles += 4;
}

static void Swap(int reg)
{
    R[reg] = R[reg] >> 16 | R[reg] << 16;
    Logic(R[reg], 4);
    cycles += 4;
}

/* negx, clr, neg, not, tst */
static void Unary(u32 op, int mode, int reg)
{
    int s = 1 << (op >> 6 & 3), what = op >> 8 & 15, x = Z;
    u32 v;
    Ea e;

    if (s == 8 || (what & 1) || what == 8 || what > 10) Die("unknown instruction, group 4");
    cycles += what == 10 ? 4 : Cost(mode, s, 4, 6, 8, 12);
    e = Get(mode, reg, s);
    v = Val(e, s);
    switch (what) {
    case 0: v = Sub(0, v, s, X); Z = Z && x; break;
    case 2: v = 0; Logic(v, s); break;
    case 4: v = Sub(0, v, s, 0); break;
    case 6: v = ~v; Logic(v, s); break;
    default: Logic(v, s); return;
    }
    Put(e, s, v);
}

static void Group4(u32 op, int mode, int reg)
{
    static const int kCost[4] = { 4, 8, 12, 12 };       /* of an address by itself */

    if (Flow(op, mode, reg)) return;
    if ((op & 0x1C0) == 0x1C0) R[8 + (op >> 9 & 7)] = Address(mode, reg, kCost);    /* lea */
    else if ((op & 0xFFF8) == 0x4840) Swap(reg);
    else if ((op & 0xFFB8) == 0x4880) Extend(op, reg);
    else if ((op & 0xFFC0) == 0x4840) { Push(Address(mode, reg, kCost)); cycles += 8; }
    else if ((op & 0xFB80) == 0x4880) Movem(op, mode, reg);
    else Unary(op, mode, reg);
}

static void Multiply(int dn, u32 v, int with_sign)
{
    if (with_sign) {
        R[dn] = (u32)((s32)(int16_t)R[dn] * (s32)(int16_t)v);
        cycles += 38 + 2 * (u32)Bits((v ^ v << 1) & 0xFFFF);
    } else {
        R[dn] = (R[dn] & 0xFFFF) * v;
        cycles += 38 + 2 * (u32)Bits(v);
    }
    Logic(R[dn], 4);
}

static void Divide(int dn, u32 v, int with_sign)
{
    u32 q, rest;
    int fits;

    if (!v) Die("division by zero");
    if (with_sign) {
        s32 a = (s32)R[dn], b = (int16_t)v;

        q = (u32)((int64_t)a / b);      /* the lowest number by -1 needs a bit more */
        rest = (u32)((int64_t)a % b);
        fits = (int64_t)a / b <= 32767 && (int64_t)a / b >= -32768;
        cycles += 152;
    } else {
        q = R[dn] / v;
        rest = R[dn] % v;
        fits = q <= 0xFFFF;
        cycles += 133;
    }
    C = 0;
    V = !fits;
    if (!fits) return;
    R[dn] = rest << 16 | (q & 0xFFFF);
    Logic(q, 2);
}

/* The groups of instructions that count */
enum { OR_DIV = 8, SUB, CMP_EOR = 11, AND_MUL, ADD };

/* or, sub, and, add of two values; the flags too */
static u32 Two(int g, u32 a, u32 b, int s)
{
    u32 v = 0;

    switch (g) {
    case OR_DIV:  v = a | b; Logic(v, s); break;
    case AND_MUL: v = a & b; Logic(v, s); break;
    case SUB:     v = Sub(a, b, s, 0); break;
    case ADD:     v = Add(a, b, s, 0); break;
    }
    return v;
}

/* A register or a constant is there at once: long sums then take 8, not 6. */
static int At_Once(int mode, int reg) { return mode < 2 || (mode == 7 && reg == 4); }

/* adda suba cmpa */
static void To_Address(int g, int dn, int s, int mode, int reg)
{
    u32 v = Sx(Val(Get(mode, reg, s), s), s);

    if (g == CMP_EOR) { Cmp(R[8 + dn], v, 4); cycles += 6; return; }
    cycles += s == 2 || At_Once(mode, reg) ? 8 : 6;
    R[8 + dn] += g == ADD ? v : (u32)-v;
}

/* ea with dn into dn, or only compared */
static void To_Register(int g, int dn, int s, int mode, int reg)
{
    u32 v = Val(Get(mode, reg, s), s), r = R[dn] & Msk(s);

    cycles += s < 4 ? 4 : g != CMP_EOR && At_Once(mode, reg) ? 8 : 6;
    if (g == CMP_EOR) Cmp(r, v, s);
    else Set(dn, s, Two(g, r, v, s));
}

static void Cmpm(int dn, int s, int reg)
{
    u32 v = Rd(R[8 + reg], s), r;

    R[8 + reg] += (u32)s;
    r = Rd(R[8 + dn], s);
    R[8 + dn] += (u32)s;
    Cmp(r, v, s);
    cycles += s == 4 ? 20 : 12;
}

static void Eor(int dn, int s, int mode, int reg)
{
    u32 v;
    Ea e;

    cycles += Cost(mode, s, 4, 8, 8, 12);
    e = Get(mode, reg, s);
    v = Val(e, s) ^ (R[dn] & Msk(s));
    Logic(v, s);
    Put(e, s, v);
}

static void Exchange(int om, int a, int b, int mode)
{
    u32 v;

    if (om == 5 && mode == 1) { a += 8; b += 8; }       /* two addresses */
    else if (om == 6 && mode == 1) b += 8;
    else if (om != 5) Die("abcd");
    v = R[a]; R[a] = R[b]; R[b] = v;
    cycles += 6;
}

/* addx subx: Z only ever goes away */
static void With_X(int g, int dn, int s, int mode, int reg)
{
    u32 v = R[reg] & Msk(s), r = R[dn] & Msk(s);
    int x = Z;

    if (g == OR_DIV) Die("sbcd");
    if (mode == 1) Die("addx in memory");
    r = g == ADD ? Add(r, v, s, X) : Sub(r, v, s, X);
    Z = r ? 0 : x;
    Set(dn, s, r);
    cycles += s == 4 ? 8 : 4;
}

static void To_Memory(int g, int dn, int s, int mode, int reg)
{
    Ea e;

    cycles += s == 4 ? 12 : 8;
    e = Get(mode, reg, s);
    Put(e, s, Two(g, Val(e, s), R[dn] & Msk(s), s));
}

static void Arith(u32 op, int mode, int reg)
{
    int g = op >> 12, dn = op >> 9 & 7, om = op >> 6 & 7, s = 1 << (om & 3);

    if ((om & 3) == 3) {
        if (g == AND_MUL) Multiply(dn, Val(Get(mode, reg, 2), 2), om == 7);
        else if (g == OR_DIV) Divide(dn, Val(Get(mode, reg, 2), 2), om == 7);
        else To_Address(g, dn, om == 7 ? 4 : 2, mode, reg);
    } else if (om < 4) {
        To_Register(g, dn, s, mode, reg);
    } else if (g == CMP_EOR) {
        if (mode == 1) Cmpm(dn, s, reg);
        else Eor(dn, s, mode, reg);
    } else if (mode >= 2) {
        To_Memory(g, dn, s, mode, reg);
    } else if (g == AND_MUL) {
        Exchange(om, dn, reg, mode);
    } else {
        With_X(g, dn, s, mode, reg);
    }
}

static void Move(u32 op, int mode, int reg)
{
    static const int kSize[4] = { 0, 1, 4, 2 };
    int s = kSize[op >> 12], way = op >> 6 & 7;
    u32 v = Val(Get(mode, reg, s), s);
    Ea to = Get(way, op >> 9 & 7, s);

    if (way == 4) cycles -= 2;
    cycles += 4;
    if (way != 1) Logic(v, s);
    Put(to, s, v);
}

static void Count_Down(int reg, int done)       /* dbcc */
{
    u32 to = pc, n = (R[reg] - 1) & 0xFFFF;

    to += Sx(Next(), 2);
    if (done) { cycles += 12; return; }
    Set(reg, 2, n);
    if (n != 0xFFFF) { pc = to; cycles += 10; }
    else cycles += 14;
}

/* addq, subq; scc, dbcc */
static void Quick(u32 op, int mode, int reg)
{
    int s = 1 << (op >> 6 & 3), c;
    u32 n = op >> 9 & 7, v;
    Ea e;

    if (s == 8) {
        c = Cond(op >> 8 & 15);
        if (mode == 1) { Count_Down(reg, c); return; }
        cycles += mode == 0 ? (c ? 6 : 4) : 8;
        Put(Get(mode, reg, 1), 1, c ? 0xFF : 0);
        return;
    }
    if (!n) n = 8;
    if (mode == 1) {
        R[8 + reg] += op & 0x100 ? (u32)-n : n;
        cycles += 8;
        return;
    }
    cycles += Cost(mode, s, 4, 8, 8, 12);
    e = Get(mode, reg, s);
    v = Val(e, s);
    Put(e, s, op & 0x100 ? Sub(v, n, s, 0) : Add(v, n, s, 0));
}

static void Branch(u32 op, int mode, int reg)
{
    int in_word = (op & 0xFF) == 0, n = op >> 8 & 15;
    u32 to = pc;

    (void)mode;
    (void)reg;
    to += in_word ? Sx(Next(), 2) : Sx(op & 0xFF, 1);
    if ((op & 0xFF) == 0xFF) Die("68020 branch");
    if (n == 1) { Push(pc); pc = to; cycles += 18; }
    else if (Cond(n)) { pc = to; cycles += 10; }
    else cycles += in_word ? 12 : 8;
}

static void Shifts(u32 op, int mode, int reg)
{
    int s = 1 << (op >> 6 & 3), n = op >> 9 & 7;
    Ea e;

    if (s == 8) {
        if (op & 0x800) Die("bit field");
        cycles += 8;
        e = Get(mode, reg, 2);
        Wr(e.at, 2, Shift(Rd(e.at, 2), op >> 9 & 3, op >> 8 & 1, 1, 2));
        return;
    }
    n = op & 0x20 ? (int)(R[n] & 63) : n ? n : 8;
    Set(reg, s, Shift(R[reg], op >> 3 & 3, op >> 8 & 1, n, s));
    cycles += (s == 4 ? 8 : 6) + 2 * (u32)n;
}

static void Group0(u32 op, int mode, int reg)
{
    if ((op & 0x100) || (op >> 9 & 7) == 4) Bit_Of(op, mode, reg);
    else Immediate(op, mode, reg);
}

static void Moveq(u32 op, int mode, int reg)
{
    (void)mode;
    (void)reg;
    R[op >> 9 & 7] = Sx(op & 0xFF, 1);
    Logic(op & 0xFF, 1);
    cycles += 4;
}

static void Unknown(u32 op, int mode, int reg)
{
    (void)op;
    (void)mode;
    (void)reg;
    Die("unknown instruction");
}

/* 0: the program has ended. */
static int Step(void)
{
    static void (*const kGroup[16])(u32 op, int mode, int reg) = {
        Group0, Move, Move, Move, Group4, Quick, Branch, Moveq,
        Arith, Arith, Unknown, Arith, Arith, Arith, Shifts, Unknown
    };
    u32 op;

    start = pc;
    op = Next();
    if (op == 0x4E40) return 0;                 /* trap #0 */
    kGroup[op >> 12](op, op >> 3 & 7, op & 7);
    return 1;
}

/* ---- Loading, report ---- */

static u8 *file;
static u32 B4(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static u32 B2(const u8 *p) { return (u32)(p[0] << 8 | p[1]); }

static void Load(const char *path)
{
    FILE *f = fopen(path, "rb");
    long n;
    u32 i, k;

    if (!f) { perror(path); exit(2); }
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    if (n <= 0 || fseek(f, 0, SEEK_SET)) exit(2);
    file = malloc((size_t)n);
    if (!file || fread(file, 1, (size_t)n, f) != (size_t)n) exit(2);
    fclose(f);
    pc = B4(file + 24);
    for (i = 0; i < B2(file + 44); i++) {
        const u8 *p = file + B4(file + 28) + i * B2(file + 42);

        if (B4(p) != 1) continue;
        memcpy(m + B4(p + 8), file + B4(p + 4), B4(p + 16));
    }
    for (i = 0; i < B2(file + 48); i++) {
        const u8 *s = file + B4(file + 32) + i * 40, *t, *str;

        if (B4(s + 4) != 2) continue;
        t = file + B4(s + 16);
        str = file + B4(file + B4(file + 32) + B4(s + 24) * 40 + 16);
        sym = calloc(B4(s + 20) / 16, sizeof(*sym));
        if (!sym) exit(2);
        for (k = 0; k < B4(s + 20) / 16; k++, t += 16) {
            if ((t[12] & 15) != 2 && !((t[12] & 15) == 0 && t[12] >> 4 == 1)) continue;
            sym[syms].at = B4(t + 4);
            sym[syms].size = B4(t + 8);
            sym[syms++].name = (const char *)str + B4(t);
        }
        break;                          /* there is one table */
    }
}
static int ByAt(const void *a, const void *b)
{
    u32 x = ((const struct Sym *)a)->at, y = ((const struct Sym *)b)->at;
    return x < y ? -1 : x > y;
}
static int ByCy(const void *a, const void *b)
{
    uint64_t x = ((const struct Sym *)a)->cy, y = ((const struct Sym *)b)->cy;
    return x > y ? -1 : x < y;
}

/* PROFILE: the functions that took most; WHERE=name: that one's instructions */
static void Where(const char *name)
{
    int i;
    u32 a;

    for (i = 0; i < syms; i++) {
        if (strcmp(sym[i].name, name)) continue;
        for (a = sym[i].at; a < sym[i].at + sym[i].size; a += 2)
            if (spent[a >> 1]) printf("%6x %10u %5.2f%%\n", a, spent[a >> 1],
                                      100.0 * spent[a >> 1] / (double)cycles);
    }
}

static void Report(void)
{
    const char *where = getenv("WHERE");
    int i;

    if (!sym) Die("no names in the program");
    qsort(sym, (size_t)syms, sizeof(*sym), ByAt);
    for (i = 0; i < syms; i++) {
        u32 a = sym[i].at, end = i + 1 < syms ? sym[i + 1].at : a + sym[i].size;

        for (; a < end; a += 2) sym[i].cy += spent[a >> 1];
    }
    if (where) Where(where);
    qsort(sym, (size_t)syms, sizeof(*sym), ByCy);
    for (i = 0; i < syms && i < 25 && sym[i].cy; i++)
        printf("%6.2f%% %12llu  %s\n", 100.0 * (double)sym[i].cy / (double)cycles,
               (unsigned long long)sym[i].cy, sym[i].name);
    printf("%llu cycles, %llu instructions\n",
           (unsigned long long)cycles, (unsigned long long)count);
}

int main(int argc, char **argv)
{
    uint64_t before;
    int i, k;

    if (argc < 2) return 2;
    if (getenv("FOR_68020")) odd = 0;
    Load(argv[1]);
    spent = calloc(MEM / 2, sizeof(*spent));
    if (!spent) return 2;
    for (i = 2; i < argc && i < 10; i++) R[i - 2] = (u32)atoi(argv[i]);
    R[15] = MEM - 4096;                  /* SIM_FREE in ask.h */
    do {
        before = cycles;
        count++;
        k = Step();
        spent[start >> 1] += (u32)(cycles - before);
    } while (k);
    fflush(stdout);
    if (getenv("PROFILE")) Report();
    return 0;
}

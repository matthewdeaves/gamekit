/*
 * sim.c -- Runs a program for the 68000 and counts its cycles, function by
 * function, so that the engine can be tuned for a Mac SE on Linux.
 *
 *   sim program.elf [args for d0..]
 *
 * User mode, no interrupts, the cycle counts of Motorola's manual without
 * wait states (a Mac SE's screen steals some: see notes/engine.md). It stops
 * with an error on an odd word address or an instruction it does not know.
 * TRAP #0 ends, #1 prints the number in d0, #2 the string at d0, #3 returns
 * the cycles so far in d0, #4 leaves what follows out of the profile (d0 0) or
 * takes it in again.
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

static void Die(const char *why)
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
    if (a & 1) Die("odd address read");
    if (s == 2) return (u32)(m[a] << 8 | m[a + 1]);
    return (u32)m[a] << 24 | (u32)m[a + 1] << 16 | (u32)m[a + 2] << 8 | m[a + 3];
}
static void Wr(u32 a, int s, u32 v)
{
    a &= 0xFFFFFF;
    if (a + (u32)s > MEM || a < 16) Die("write outside memory");
    if (s == 1) { m[a] = (u8)v; return; }
    if (a & 1) Die("odd address written");
    if (s == 4) { m[a] = (u8)(v >> 24); m[a + 1] = (u8)(v >> 16); a += 2; }
    m[a] = (u8)(v >> 8);
    m[a + 1] = (u8)v;
}
static u32 Next(void) { u32 v = Rd(pc, 2); pc += 2; return v; }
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
static Ea Get(int mode, int reg, int s)
{
    static const int kBw[8] = { 0, 0, 4, 4, 6, 8, 10, 0 };
    Ea e;

    e.kind = 1;
    e.at = 0;
    cycles += (u32)kBw[mode] + (s == 4 && mode >= 2 && mode < 7 ? 4 : 0);
    switch (mode) {
    case 0: e.kind = 0; e.at = (u32)reg; break;
    case 1: e.kind = 0; e.at = (u32)reg + 8; break;
    case 2: e.at = R[8 + reg]; break;
    case 3: e.at = R[8 + reg]; R[8 + reg] += (u32)(s == 1 && reg == 7 ? 2 : s); break;
    case 4: R[8 + reg] -= (u32)(s == 1 && reg == 7 ? 2 : s); e.at = R[8 + reg]; break;
    case 5: e.at = R[8 + reg]; e.at += Sx(Next(), 2); break;
    case 6: e.at = Indexed(R[8 + reg]); break;
    case 7:
        cycles += s == 4 ? 4 : 0;
        switch (reg) {
        case 0: e.at = Sx(Next(), 2); cycles += 8; break;
        case 1: e.at = Next4(); cycles += 12; break;
        case 2: e.at = pc; e.at += Sx(Next(), 2); cycles += 8; break;
        case 3: e.at = Indexed(pc); cycles += 10; break;
        case 4: e.kind = 2; e.at = s == 4 ? Next4() : Next() & Msk(s); cycles += 4; break;
        default: Die("bad address mode");
        }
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
/* Cycles of an address by itself: LEA; the others add to it */
static int AtCost(int mode, int reg)
{
    static const int k[8] = { 0, 0, 4, 0, 0, 8, 12, 0 };

    return mode == 7 ? (reg == 1 || reg == 3 ? 12 : 8) : k[mode];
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
static int Cond(int c)
{
    switch (c) {
    case 0: return 1;
    case 1: return 0;
    case 2: return !C && !Z;
    case 3: return C || Z;
    case 4: return !C;
    case 5: return C;
    case 6: return !Z;
    case 7: return Z;
    case 8: return !V;
    case 9: return V;
    case 10: return !N;
    case 11: return N;
    case 12: return N == V;
    case 13: return N != V;
    case 14: return !Z && N == V;
    default: return Z || N != V;
    }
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

static void Group0(u32 op, int mode, int reg)
{
    static const char *kBad = "unknown bit or immediate instruction";
    int s = 1 << (op >> 6 & 3), what = op >> 9 & 7, x;
    u32 bit, v, imm;
    Ea e;

    if ((op & 0x100) || what == 4) {            /* bits */
        if ((op & 0x100) && mode == 1) Die("movep");
        what = op >> 6 & 3;
        bit = op & 0x100 ? R[op >> 9 & 7] : Next();
        cycles += op & 0x100 ? 0 : 4;
        if (mode == 0) {
            bit &= 31;
            Z = !(R[reg] >> bit & 1);
            cycles += what == 0 ? 6 : what == 2 ? 10 : 8;
            if (what == 1) R[reg] ^= 1u << bit;
            if (what == 2) R[reg] &= ~(1u << bit);
            if (what == 3) R[reg] |= 1u << bit;
            return;
        }
        cycles += what ? 8 : 4;
        e = Get(mode, reg, 1);
        v = Val(e, 1);
        bit &= 7;
        Z = !(v >> bit & 1);
        if (what == 1) v ^= 1u << bit;
        if (what == 2) v &= ~(1u << bit);
        if (what == 3) v |= 1u << bit;
        if (what) Wr(e.at, 1, v);
        return;
    }
    if (s == 8) Die(kBad);
    imm = s == 4 ? Next4() : Next() & Msk(s);
    if (mode == 7 && reg == 4) Die("operation on the flags");
    if (mode == 0) cycles += s == 4 ? (what == 6 || what == 1 ? 14 : 16) : 8;
    else cycles += what == 6 ? (s == 4 ? 12 : 8) : (s == 4 ? 20 : 12);
    e = Get(mode, reg, s);
    v = Val(e, s);
    switch (what) {
    case 0: v |= imm; Logic(v, s); break;
    case 1: v &= imm; Logic(v, s); break;
    case 2: v = Sub(v, imm, s, 0); break;
    case 3: v = Add(v, imm, s, 0); break;
    case 5: v ^= imm; Logic(v, s); break;
    case 6: x = X; Sub(v, imm, s, 0); X = x; return;
    default: Die(kBad);
    }
    Put(e, s, v);
}

static void Movem(u32 op, int mode, int reg)
{
    u32 list = Next(), a;
    int s = op & 0x40 ? 4 : 2, i, load = op >> 10 & 1;

    cycles += (load ? 12 : 8) + (u32)(Bits(list) * (s == 4 ? 8 : 4));
    if (mode == 4) {
        a = R[8 + reg];
        for (i = 0; i < 16; i++) {
            if (list >> i & 1) { a -= (u32)s; Wr(a, s, R[15 - i]); }
        }
        R[8 + reg] = a;
        return;
    }
    if (mode == 3) {
        a = R[8 + reg];
    } else {
        uint64_t c = cycles;

        a = Get(mode, reg, 2).at;
        cycles = c + (u32)(mode == 2 ? 0 : mode == 6 || (mode == 7 && reg == 3) ? 6
                           : mode == 7 && reg == 1 ? 8 : 4);
    }
    for (i = 0; i < 16; i++) {
        if (!(list >> i & 1)) continue;
        if (load) R[i] = Sx(Rd(a, s), s);
        else Wr(a, s, R[i]);
        a += (u32)s;
    }
    if (mode == 3) R[8 + reg] = a;
}

static int counting = 1;                /* the profile takes this cycle */
static uint64_t counted;

static void Trap(int n)
{
    cycles += 34;
    if (n == 1) printf("%d", (s32)R[0]);
    else if (n == 2) { u32 a = R[0]; while (m[a]) putchar(m[a++]); }
    else if (n == 3) R[0] = (u32)cycles;
    else if (n == 4) counting = R[0] != 0;
    else Die("trap");
}

static int Group4(u32 op, int mode, int reg)
{
    int s = 1 << (op >> 6 & 3), x;
    u32 v, a;
    uint64_t c;
    Ea e;

    if (op == 0x4E40) return 0;
    if ((op & 0xFFF0) == 0x4E40) { Trap(op & 15); return 1; }
    if (op == 0x4E75) { pc = Rd(R[15], 4); R[15] += 4; cycles += 16; return 1; }
    if (op == 0x4E71) { cycles += 4; return 1; }
    if ((op & 0xFFF8) == 0x4E50) {
        Push(R[8 + reg]);
        R[8 + reg] = R[15];
        R[15] += Sx(Next(), 2);
        cycles += 16;
        return 1;
    }
    if ((op & 0xFFF8) == 0x4E58) {
        R[15] = R[8 + reg];
        v = Rd(R[15], 4);
        R[15] += 4;
        R[8 + reg] = v;
        cycles += 12;
        return 1;
    }
    if ((op & 0xFF80) == 0x4E80) {              /* jsr, jmp */
        c = cycles;
        a = Get(mode, reg, 2).at;
        cycles = c + (u32)(mode == 2 ? 8 : mode == 6 || (mode == 7 && reg == 3) ? 14
                           : mode == 7 && reg == 1 ? 12 : 10);
        if (!(op & 0x40)) { Push(pc); cycles += 8; }
        pc = a;
        return 1;
    }
    if ((op & 0x1C0) == 0x1C0) {                /* lea */
        c = cycles;
        a = Get(mode, reg, 2).at;
        cycles = c + (u32)AtCost(mode, reg);
        R[8 + (op >> 9 & 7)] = a;
        return 1;
    }
    if ((op & 0xFFF8) == 0x4840) {
        R[reg] = R[reg] >> 16 | R[reg] << 16;
        Logic(R[reg], 4);
        cycles += 4;
        return 1;
    }
    if ((op & 0xFFB8) == 0x4880) {              /* ext */
        if (op & 0x40) R[reg] = Sx(R[reg], 2);
        else R[reg] = (R[reg] & 0xFFFF0000u) | (Sx(R[reg], 1) & 0xFFFF);
        Logic(R[reg], op & 0x40 ? 4 : 2);
        cycles += 4;
        return 1;
    }
    if ((op & 0xFFC0) == 0x4840) {              /* pea */
        c = cycles;
        a = Get(mode, reg, 2).at;
        cycles = c + 8 + (u32)AtCost(mode, reg);
        Push(a);
        return 1;
    }
    if ((op & 0xFB80) == 0x4880) { Movem(op, mode, reg); return 1; }
    if (s == 8) Die("unknown instruction, group 4");
    switch (op >> 8 & 15) {
    case 10:                                    /* tst */
        e = Get(mode, reg, s);
        Logic(Val(e, s), s);
        cycles += 4;
        return 1;
    case 0: case 2: case 4: case 6:
        cycles += mode < 2 ? (s == 4 ? 6 : 4) : (s == 4 ? 12 : 8);
        e = Get(mode, reg, s);
        v = Val(e, s);
        switch (op >> 8 & 15) {
        case 0: x = Z; v = Sub(0, v, s, X); Z = Z && x; break;
        case 2: v = 0; Logic(v, s); break;
        case 4: v = Sub(0, v, s, 0); break;
        default: v = ~v; Logic(v, s);
        }
        Put(e, s, v);
        return 1;
    }
    Die("unknown instruction, group 4");
    return 0;
}

static void Arith(u32 op, int mode, int reg)    /* 8 9 B C D */
{
    int g = op >> 12, dn = op >> 9 & 7, om = op >> 6 & 7, s = 1 << (om & 3), x;
    u32 v, r;
    Ea e;

    if ((om & 3) == 3) {
        if (g == 8 || g == 12) {                /* div, mul */
            e = Get(mode, reg, 2);
            v = Val(e, 2);
            if (g == 12) {
                if (om == 3) {
                    R[dn] = (R[dn] & 0xFFFF) * v;
                    cycles += 38 + 2 * (u32)Bits(v);
                } else {
                    R[dn] = (u32)((s32)(int16_t)R[dn] * (s32)(int16_t)v);
                    cycles += 38 + 2 * (u32)Bits((v ^ v << 1) & 0xFFFF);
                }
                Logic(R[dn], 4);
                return;
            }
            if (!v) Die("division by zero");
            if (om == 3) {
                u32 q = R[dn] / v;

                cycles += 133;
                C = 0;
                if (q > 0xFFFF) { V = 1; return; }
                R[dn] = R[dn] % v << 16 | q;
                Logic(q, 2);
            } else {
                s32 a = (s32)R[dn], b = (int16_t)v, q = a / b;

                cycles += 152;
                C = 0;
                if (q > 32767 || q < -32768) { V = 1; return; }
                R[dn] = (u32)(a % b) << 16 | ((u32)q & 0xFFFF);
                Logic((u32)q, 2);
            }
            return;
        }
        s = om == 7 ? 4 : 2;                    /* adda suba cmpa */
        e = Get(mode, reg, s);
        v = Sx(Val(e, s), s);
        if (g == 11) { Cmp(R[8 + dn], v, 4); cycles += 6; return; }
        cycles += s == 2 || mode < 2 || (mode == 7 && reg == 4) ? 8 : 6;
        if (g == 13) R[8 + dn] += v;
        else R[8 + dn] -= v;
        return;
    }
    if (om < 4) {                               /* ea with dn into dn */
        e = Get(mode, reg, s);
        v = Val(e, s);
        r = R[dn] & Msk(s);
        cycles += s < 4 ? 4 : g != 11 && (mode < 2 || (mode == 7 && reg == 4)) ? 8 : 6;
        switch (g) {
        case 8: r |= v; Logic(r, s); break;
        case 12: r &= v; Logic(r, s); break;
        case 9: r = Sub(r, v, s, 0); break;
        case 13: r = Add(r, v, s, 0); break;
        default: Cmp(r, v, s); return;
        }
        R[dn] = (R[dn] & ~Msk(s)) | r;
        return;
    }
    if (g == 11) {
        if (mode == 1) {                        /* cmpm */
            v = Rd(R[8 + reg], s);
            R[8 + reg] += (u32)s;
            r = Rd(R[8 + dn], s);
            R[8 + dn] += (u32)s;
            Cmp(r, v, s);
            cycles += s == 4 ? 20 : 12;
            return;
        }
        cycles += mode == 0 ? (s == 4 ? 8 : 4) : (s == 4 ? 12 : 8);
        e = Get(mode, reg, s);
        v = Val(e, s) ^ (R[dn] & Msk(s));
        Logic(v, s);
        Put(e, s, v);
        return;
    }
    if (mode < 2 && g == 12) {                  /* exg */
        int a = dn, b = reg;

        if (om == 5) { if (mode == 1) { a += 8; b += 8; } }
        else if (om == 6 && mode == 1) b += 8;
        else Die("abcd");
        v = R[a]; R[a] = R[b]; R[b] = v;
        cycles += 6;
        return;
    }
    if (mode < 2) {                             /* addx subx */
        if (g == 8) Die("sbcd");
        if (mode == 1) Die("addx in memory");
        x = Z;
        v = R[reg] & Msk(s);
        r = R[dn] & Msk(s);
        r = g == 13 ? Add(r, v, s, X) : Sub(r, v, s, X);
        Z = r ? 0 : x;
        R[dn] = (R[dn] & ~Msk(s)) | r;
        cycles += s == 4 ? 8 : 4;
        return;
    }
    cycles += s == 4 ? 12 : 8;
    e = Get(mode, reg, s);
    v = Val(e, s);
    r = R[dn] & Msk(s);
    switch (g) {
    case 8: v |= r; Logic(v, s); break;
    case 12: v &= r; Logic(v, s); break;
    case 9: v = Sub(v, r, s, 0); break;
    default: v = Add(v, r, s, 0);
    }
    Put(e, s, v);
}

static int Step(void)
{
    u32 op, v;
    int mode, reg, s, n, c, x;
    Ea e, f;

    start = pc;
    op = Next();
    mode = op >> 3 & 7;
    reg = op & 7;
    switch (op >> 12) {
    case 0:
        Group0(op, mode, reg);
        break;
    case 1: case 2: case 3:
        s = op >> 12 == 1 ? 1 : op >> 12 == 3 ? 2 : 4;
        e = Get(mode, reg, s);
        v = Val(e, s);
        n = op >> 6 & 7;
        f = Get(n, op >> 9 & 7, s);
        if (n == 4) cycles -= 2;
        cycles += 4;
        if (n != 1) Logic(v, s);
        Put(f, s, v);
        break;
    case 4:
        return Group4(op, mode, reg);
    case 5:
        s = 1 << (op >> 6 & 3);
        if (s == 8) {
            c = Cond(op >> 8 & 15);
            if (mode == 1) {
                v = pc;
                v += Sx(Next(), 2);
                if (c) { cycles += 12; break; }
                n = (int)((R[reg] - 1) & 0xFFFF);
                R[reg] = (R[reg] & 0xFFFF0000u) | (u32)n;
                if (n != 0xFFFF) { pc = v; cycles += 10; }
                else cycles += 14;
                break;
            }
            cycles += mode == 0 ? (c ? 6 : 4) : 8;
            Put(Get(mode, reg, 1), 1, c ? 0xFF : 0);
            break;
        }
        n = op >> 9 & 7;
        if (!n) n = 8;
        if (mode == 1) {
            R[8 + reg] += (u32)(op & 0x100 ? -n : n);
            cycles += 8;
            break;
        }
        cycles += mode == 0 ? (s == 4 ? 8 : 4) : (s == 4 ? 12 : 8);
        e = Get(mode, reg, s);
        v = Val(e, s);
        Put(e, s, op & 0x100 ? Sub(v, (u32)n, s, 0) : Add(v, (u32)n, s, 0));
        break;
    case 6:
        v = pc;
        s = (op & 0xFF) == 0;
        v += s ? Sx(Next(), 2) : Sx(op & 0xFF, 1);
        if ((op & 0xFF) == 0xFF) Die("68020 branch");
        n = op >> 8 & 15;
        if (n == 1) { Push(pc); pc = v; cycles += 18; break; }
        if (Cond(n)) { pc = v; cycles += 10; }
        else cycles += s ? 12 : 8;
        break;
    case 7:
        R[op >> 9 & 7] = Sx(op & 0xFF, 1);
        Logic(op & 0xFF, 1);
        cycles += 4;
        break;
    case 8: case 9: case 11: case 12: case 13:
        Arith(op, mode, reg);
        break;
    case 14:
        s = 1 << (op >> 6 & 3);
        if (s == 8) {
            if (op & 0x800) Die("bit field");
            cycles += 8;
            e = Get(mode, reg, 2);
            Wr(e.at, 2, Shift(Rd(e.at, 2), op >> 9 & 3, op >> 8 & 1, 1, 2));
            break;
        }
        n = op >> 9 & 7;
        n = op & 0x20 ? (int)(R[n] & 63) : n ? n : 8;
        x = op >> 3 & 3;
        v = Shift(R[reg], x, op >> 8 & 1, n, s);
        R[reg] = (R[reg] & ~Msk(s)) | v;
        cycles += (s == 4 ? 8 : 6) + 2 * (u32)n;
        break;
    default:
        Die("unknown instruction");
    }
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
    rewind(f);
    file = malloc((size_t)n);
    if (fread(file, 1, (size_t)n, f) != (size_t)n) exit(2);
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
        for (k = 0; k < B4(s + 20) / 16; k++, t += 16) {
            if ((t[12] & 15) != 2 && !((t[12] & 15) == 0 && t[12] >> 4 == 1)) continue;
            sym[syms].at = B4(t + 4);
            sym[syms].size = B4(t + 8);
            sym[syms++].name = (const char *)str + B4(t);
        }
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

int main(int argc, char **argv)
{
    uint64_t before;
    int i, k;

    if (argc < 2) return 2;
    Load(argv[1]);
    spent = calloc(MEM / 2, sizeof(*spent));
    for (i = 2; i < argc && i < 10; i++) R[i - 2] = (u32)atoi(argv[i]);
    R[15] = MEM - 16;
    do {
        before = cycles;
        count++;
        k = Step();
        if (counting) {
            spent[start >> 1] += (u32)(cycles - before);
            counted += cycles - before;
        }
    } while (k);
    fflush(stdout);
    if (getenv("PROFILE")) {
        qsort(sym, (size_t)syms, sizeof(*sym), ByAt);
        for (i = 0; i < syms; i++) {
            u32 a = sym[i].at, end = i + 1 < syms ? sym[i + 1].at : a + sym[i].size;

            for (; a < end; a += 2) sym[i].cy += spent[a >> 1];
        }
        if (getenv("WHERE")) {
            u32 a;

            for (i = 0; i < syms; i++) if (!strcmp(sym[i].name, getenv("WHERE")))
                for (a = sym[i].at; a < sym[i].at + sym[i].size; a += 2)
                    if (spent[a >> 1]) printf("%6x %10u %5.2f%%\n", a, spent[a >> 1],
                                              100.0 * spent[a >> 1] / (double)counted);
        }
        qsort(sym, (size_t)syms, sizeof(*sym), ByCy);
        for (i = 0; i < syms && i < 25 && sym[i].cy; i++)
            printf("%6.2f%% %12llu  %s\n", 100.0 * (double)sym[i].cy / (double)counted,
                   (unsigned long long)sym[i].cy, sym[i].name);
        printf("%llu cycles counted, %llu instructions\n",
               (unsigned long long)counted,
               (unsigned long long)count);
    }
    return 0;
}

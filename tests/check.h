/*
 * check.h -- What every test uses. The same test runs on the PC and, built for
 * a Mac SE, in the simulator (tools/sim68k): there the assembler is tested.
 *
 *   TESTS(name) { Test_This(); Test_That(); }
 */
#ifndef CHECK_H
#define CHECK_H

static long sChecks, sFails;
static unsigned int sDice = 12345;

/* 0 to n - 1, the same row of numbers everywhere */
static int __attribute__((unused)) Roll(int n)
{
    sDice = sDice * 1664525U + 1013904223U;
    return (int)((sDice >> 16) % (unsigned)n);
}

#ifdef SIMULATED
#include "ask.h"
#define FEWER 20                /* random cases: a simulator takes its time */
#define FAILED(line, what) \
    (Say("FAIL line "), Number(line), Say(" "), Say(what), Say("\n"))
#define REPORT() \
    (Number((int)sChecks), Say(" checks, "), Number((int)sFails), \
     Say(sFails ? " FAILED\n" : " failed\n"))
#define TESTS(name) \
    static void name(void); \
    void Sim_Main(int a, int b) { (void)a; (void)b; name(); REPORT(); Ask(0, 0); } \
    static void name(void)
#else
#include <stdio.h>
#define FEWER 1
#define FAILED(line, what) printf("FAIL %s:%d %s\n", __FILE__, line, what)
#define REPORT() printf("%ld checks, %ld failed\n", sChecks, sFails)
#define TESTS(name) \
    static void name(void); \
    int main(void) { name(); REPORT(); return sFails || !sChecks; } \
    static void name(void)
#endif

/* Says it for the first few only. */
#define CHECK(c) \
    (sChecks++, (c) ? (void)0 : \
     (void)(sFails++ < 10 && (FAILED(__LINE__, #c), 0)))

#endif

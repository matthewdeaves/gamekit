/*
 * ask.h -- What a program under the simulator may ask of it, and its entry:
 * Sim_Main(a, b) gets the two numbers of the command line.
 */
#ifndef ASK_H
#define ASK_H

static int Ask(int trap, int v)
{
    register int d0 __asm__("d0") = v;

    if (trap == 0) __asm__ volatile ("trap #0" : "+d"(d0) : : "memory");
    if (trap == 1) __asm__ volatile ("trap #1" : "+d"(d0) : : "memory");
    if (trap == 2) __asm__ volatile ("trap #2" : "+d"(d0) : : "memory");
    if (trap == 3) __asm__ volatile ("trap #3" : "+d"(d0) : : "memory");
    return d0;
}
/* After it there is no memory; the last SIM_FREE bytes are the program's own. */
#define SIM_END  0x800000UL
#define SIM_FREE 4096
#define Say(s)    Ask(2, (int)(s))
#define Number(n) Ask(1, (int)(n))

void Sim_Main(int which, int steps);
void Begin(void);
__asm__(".globl Begin\nBegin: move.l %d1,-(%sp)\n move.l %d0,-(%sp)\n jsr Sim_Main\n");

#endif

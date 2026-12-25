/* tune_68000.S -- The sums of tune.c for a 68000, for which tune_sum.h is the
 * reference: tests/test_tune.c runs over both. Cycles without waits. */
#ifdef __mc68000__

/* Two voices for one tick, or one: a0 where it goes, a1 and a2 the waves, d2.b d1.w
 * and d4.b d3.w the phases, whose whole part is the index and wraps by itself, d5 a3
 * and d6 a4 the steps, d7 is 128, a5 the end. */
    .macro  one
    move.b  0(%a1,%d2.w),%d0
    .endm
    .macro  two
    move.b  0(%a1,%d2.w),%d0
    add.b   0(%a2,%d4.w),%d0
    .endm
    .macro  first at
    add.b   %d7,%d0
    move.b  %d0,(%a0)+
    .endm
    .macro  more at
    add.b   %d0,(%a0)+
    .endm
    .macro  words at                    /* the hardware's: a sample is two of them */
    add.b   %d7,%d0
    move.b  %d0,\at(%a0)
    move.b  %d0,\at+2(%a0)
    .endm
    .macro  on_one
    add.w   %a3,%d1
    addx.b  %d5,%d2
    .endm
    .macro  on_two
    on_one
    add.w   %a4,%d3
    addx.b  %d6,%d4
    .endm

/* void name(TunePair *p). Eight samples at a time, then the rest: there are some
 * before `eights` and before `end`. `apart`: bytes from a sample to the next, or 0
 * where `put` goes on by itself. */
    .macro  routine name, get, put, on, apart=0
    .section .text.\name,"ax",@progbits
    .globl  \name
\name:
    movea.l 4(%sp),%a0
    movem.l %d2-%d7/%a2-%a5,-(%sp)
    movea.l %a0,%a5
    movem.l (%a5),%a0-%a2
    move.w  12(%a5),%d2
    move.w  14(%a5),%d1
    move.w  16(%a5),%d4
    move.w  18(%a5),%d3
    move.w  20(%a5),%d5
    move.w  22(%a5),%a3
    move.w  24(%a5),%d6
    move.w  26(%a5),%a4
    moveq   #-128,%d7
    move.l  32(%a5),-(%sp)
    movea.l 28(%a5),%a5
1:  \get
    \put    0
    \on
    .set    at,\apart
    .rept   7
    \get
    \put    at
    \on
    .set    at,at+\apart
    .endr
    .if     \apart
    lea     8*\apart(%a0),%a0
    .endif
    cmpa.l  %a5,%a0
    jne     1b
    movea.l (%sp)+,%a5
2:  \get
    \put    0
    \on
    .if     \apart
    addq.l  #\apart,%a0
    .endif
    cmpa.l  %a5,%a0
    jne     2b
    movea.l 44(%sp),%a5
    move.w  %d2,12(%a5)
    move.w  %d1,14(%a5)
    move.w  %d4,16(%a5)
    move.w  %d3,18(%a5)
    movem.l (%sp)+,%d2-%d7/%a2-%a5
    rts
    .endm

/* A sample: 36, 58, 58; into the words 52 and 74 */
    routine Tune_One_First, one, first, on_one
    routine Tune_Pair_First, two, first, on_two
    routine Tune_Pair_More, two, more, on_two
    routine Tune_One_Words, one, words, on_one, 4
    routine Tune_Pair_Words, two, words, on_two, 4

/* void Tune_Add_Hit(out, from, short n): adds n samples. 20 cycles each. */
    .section .text.Tune_Add_Hit,"ax",@progbits
    .globl  Tune_Add_Hit
Tune_Add_Hit:
    movea.l 4(%sp),%a0
    movea.l 8(%sp),%a1
    move.w  12(%sp),%d1
    moveq   #7,%d0
    and.w   %d1,%d0
    lsr.w   #3,%d1
    neg.w   %d0
    lsl.w   #2,%d0                  /* so many are left out of the first turn */
    jmp     2f(%pc,%d0.w)
1:  .rept   8
    move.b  (%a1)+,%d0
    add.b   %d0,(%a0)+
    .endr
2:  dbra    %d1,1b
    rts
#endif

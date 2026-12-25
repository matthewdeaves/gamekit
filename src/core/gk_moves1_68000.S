/* gk_moves1_68000.S -- The loops of gk_moves1.c for a 68000: that file is the
 * reference, tests/test_moves1.c runs over both. Cycles without waits. */
#ifdef __mc68000__

/* d2 rows, two to a turn */
    .macro  rows of
    subq.w  #1,%d2
    lsr.w   #1,%d2                  /* carry: they are even */
    jcc     9f
8:  \of
9:  \of
    dbra    %d2,8b
    .endm

/* void GkKeep1_Draw(const GkKeep1 *k)
 * a0 to, a1 the cell, a2 what is kept, a3 from the end of a row to the next; d0
 * how far to turn, d1 ink, d3 mask, d4 the picture. */
    .macro  fetch turn
    move.l  (%a1)+,%d1
    \turn   %d0,%d1
    move.l  (%a1)+,%d3
    \turn   %d0,%d3
    not.l   %d3
    .endm
    .macro  long
    move.l  (%a0),%d4
    move.l  %d4,(%a2)+
    and.l   %d3,%d4
    or.l    %d1,%d4
    move.l  %d4,(%a0)
    adda.l  %a3,%a0
    .endm
/* 106 cycles a row, and 4 for each pixel */
    .macro  near
    fetch   lsr.l
    long
    .endm
/* 148, and 4 for each to the left. The cell's fourth byte is empty: turned to
 * the left it holds what belongs in the word before the long. */
    .macro  far
    fetch   rol.l
    move.w  (%a0),%d4
    move.w  %d4,(%a2)+
    and.b   %d3,%d4
    or.b    %d1,%d4
    move.w  %d4,(%a0)+
    st      %d3
    clr.b   %d1
    long
    .endm
    .section .text.GkKeep1_Draw,"ax",@progbits
    .globl  GkKeep1_Draw
GkKeep1_Draw:
    movea.l 4(%sp),%a0
    movem.l %d3-%d4/%a2-%a3,-(%sp)
    movem.w 12(%a0),%d0-%d2
    movem.l (%a0),%a0-%a2
    movea.w %d0,%a3
    move.w  %d1,%d0
    cmp.w   #8,%d0
    jhi     1f
    rows    near
    movem.l (%sp)+,%d3-%d4/%a2-%a3
    rts
1:  neg.w   %d0
    add.w   #16,%d0
    subq.l  #2,%a3
    rows    far
    movem.l (%sp)+,%d3-%d4/%a2-%a3
    rts

/* void GkKeep1_Mend(const GkKeep1 *k): 28 or 40 a row, eight to a turn */
    .macro  mend size, more
    move.w  %d2,%d1
    neg.w   %d1
    and.w   #7,%d1
    mulu    #\size,%d1
    subq.w  #1,%d2
    lsr.w   #3,%d2
    jmp     3f(%pc,%d1.w)
3:  .rept   8
    \more
    move.l  (%a1)+,(%a0)
    adda.w  %d0,%a0
    .endr
    dbra    %d2,3b
    rts
    .endm
    .section .text.GkKeep1_Mend,"ax",@progbits
    .globl  GkKeep1_Mend
GkKeep1_Mend:
    movea.l 4(%sp),%a0
    movem.w 12(%a0),%d0-%d2
    movea.l 8(%a0),%a1
    movea.l (%a0),%a0
    cmp.w   #8,%d1
    jhi     1f
    mend    4
1:  subq.w  #2,%d0
    mend    6, "move.w (%a1)+,(%a0)+"

/* void GkReady1_Draw(to, short row, rows, short h): 97 a row */
    .macro  ready
    move.l  (%a1)+,%d1
    and.l   (%a0),%d1
    or.l    (%a1)+,%d1
    move.l  %d1,(%a0)+
    move.w  (%a1)+,%d1
    and.w   (%a0),%d1
    or.w    (%a1)+,%d1
    move.w  %d1,(%a0)
    adda.w  %d0,%a0
    .endm
    .section .text.GkReady1_Draw,"ax",@progbits
    .globl  GkReady1_Draw
GkReady1_Draw:
    movea.l 4(%sp),%a0
    move.w  8(%sp),%d0
    movea.l 10(%sp),%a1
    move.w  14(%sp),%d2
    subq.w  #4,%d0
    rows    ready
    rts
#endif

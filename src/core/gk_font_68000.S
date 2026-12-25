/* gk_font_68000.S -- Letters in 1 bit for a 68000: gk_font.c says what they do and
 * is the reference, tests/test_font.c runs over both. Cycles without waits. */
#ifdef __mc68000__

/* The next letter of a1 as its place in the font, whose table is a2 */
    .macro  next_letter
    moveq   #0,%d0
    move.b  (%a1)+,%d0
    sub.w   #32,%d0
    cmp.w   #96,%d0
    jcs     9f
    moveq   #'?'-32,%d0
9:  lsl.w   #3,%d0
    .endm

/* void GkFont_Bytes(to, short row, text, short n, short white, short behind)
 * Letters on whole bytes: 260 each on paper, 324 the others */
    .macro  bytes rows:vararg
1:  next_letter
    lea     (%a2,%d0.w),%a3
    movea.l %a4,%a0
    addq.l  #1,%a4
    .rept   8
    \rows
    adda.w  %d1,%a0
    .endr
    dbra    %d2,1b
    jra     written
    .endm
    .macro  as_it_is
    move.b  (%a3)+,(%a0)
    .endm
    .macro  changed first, then
    move.b  (%a3)+,%d0
    \first
    \then   %d0,(%a0)
    .endm
    .section .text.GkFont_Bytes,"ax",@progbits
    .globl  GkFont_Bytes
GkFont_Bytes:
    movea.l 10(%sp),%a1
    movem.l %a2-%a4,-(%sp)
    movea.l 16(%sp),%a4
    move.w  20(%sp),%d1
    move.w  26(%sp),%d2
    subq.w  #1,%d2
    lea     kGkFont,%a2
    tst.w   30(%sp)
    jne     behind
    tst.w   28(%sp)
    jne     white
    bytes   as_it_is
white:
    bytes   changed "not.b %d0", move.b
behind:
    tst.w   28(%sp)
    jne     white_behind
    bytes   changed "", or.b
white_behind:
    bytes   changed "not.b %d0", and.b
written:
    movem.l (%sp)+,%a2-%a4
    rts

/* void GkFont_Letters(unsigned short *room, const char *text, short n, short white)
 * Two letters to a column: movep writes a byte in each of four words. 170 each */
    .macro  letter at
    next_letter
    movem.l (%a2,%d0.w),%d3-%d4
    eor.l   %d2,%d3
    eor.l   %d2,%d4
    movep.l %d3,\at(%a0)
    movep.l %d4,\at+8(%a0)
    .endm
    .section .text.GkFont_Letters,"ax",@progbits
    .globl  GkFont_Letters
GkFont_Letters:
    movea.l 4(%sp),%a0
    movea.l 8(%sp),%a1
    movem.w 12(%sp),%d1-%d2
    movem.l %d3-%d5/%a2,-(%sp)
    lea     kGkFont,%a2
    move.w  %d1,%d5
    lsr.w   #1,%d1
    jra     2f
1:  letter  0
    letter  1
    lea     16(%a0),%a0
2:  dbra    %d1,1b
    btst    #0,%d5
    jeq     3f
    letter  0
3:  movem.l (%sp)+,%d3-%d5/%a2
    rts

/* void GkFont_Doubled(unsigned short *room, const char *text, short n, short half,
 *                     short white)
 * A quarter of a large letter to a column: each byte as a word, twice */
    .section .rodata.kDoubled
    .balign 2
kDoubled:
    .set    v,0
    .rept   256
    .short  3*((v&1)+((v&2)<<1)+((v&4)<<2)+((v&8)<<3)+((v&16)<<4)+((v&32)<<5)+((v&64)<<6)+((v&128)<<7))
    .set    v,v+1
    .endr
    .section .text.GkFont_Doubled,"ax",@progbits
    .globl  GkFont_Doubled
GkFont_Doubled:
    movea.l 4(%sp),%a0
    movea.l 8(%sp),%a1
    movem.w 12(%sp),%d1-%d2
    movem.l %d3/%a2-%a4,-(%sp)
    lea     kGkFont,%a2
    adda.w  %d2,%a2
    lea     kDoubled,%a4
    move.w  32(%sp),%d3
    jra     2f
1:  next_letter
    lea     (%a2,%d0.w),%a3
    .rept   4
    moveq   #0,%d2
    move.b  (%a3)+,%d2
    add.w   %d2,%d2
    move.w  (%a4,%d2.w),%d2
    eor.w   %d3,%d2
    move.w  %d2,(%a0)+
    move.w  %d2,(%a0)+
    .endr
2:  dbra    %d1,1b
    movem.l (%sp)+,%d3/%a2-%a4
    rts

/* void GkFont_Large(to, short row, const char *text, short n, short white)
 * Whole large letters on whole words, with their paper: 640 each */
    .section .text.GkFont_Large,"ax",@progbits
    .globl  GkFont_Large
GkFont_Large:
    movea.l 10(%sp),%a1
    movem.l %d3/%a2-%a5,-(%sp)
    movea.l 24(%sp),%a5
    move.w  28(%sp),%d1
    movem.w 34(%sp),%d2-%d3
    lea     kGkFont,%a2
    lea     kDoubled,%a4
    jra     2f
1:  next_letter
    lea     (%a2,%d0.w),%a3
    movea.l %a5,%a0
    addq.l  #2,%a5
    .rept   8
    moveq   #0,%d0
    move.b  (%a3)+,%d0
    add.w   %d0,%d0
    move.w  (%a4,%d0.w),%d0
    eor.w   %d3,%d0
    move.w  %d0,(%a0)
    adda.w  %d1,%a0
    move.w  %d0,(%a0)
    adda.w  %d1,%a0
    .endr
2:  dbra    %d2,1b
    movem.l (%sp)+,%d3/%a2-%a5
    rts

/* void GkFont_Columns(to, short row, short shift, room, short bytes, short white,
 *                     short behind)
 * A word of the picture comes from two columns. a1 the top of its rows a0; a2 the
 * higher and a3 the lower half of what is turned by d0; d1 bytes to the next row,
 * d3 the mask of this column and d6 of the last, d5 the columns after this one. */
    .macro  turned turn
    move.w  (%a2)+,%d2
    swap    %d2
    move.w  (%a3)+,%d2
    \turn   %d0,%d2
    .endm
/* A row: 44 cycles, 68 at an edge, 48 over a picture; and 2 for each pixel */
    .macro  inner turn
    turned  \turn
    move.w  %d2,(%a0)
    adda.w  %d1,%a0
    .endm
    .macro  edge turn
    turned  \turn
    move.w  (%a0),%d4
    eor.w   %d4,%d2
    and.w   %d3,%d2
    eor.w   %d4,%d2
    move.w  %d2,(%a0)
    adda.w  %d1,%a0
    .endm
    .macro  over turn, how
    turned  \turn
    \how    %d2,(%a0)
    adda.w  %d1,%a0
    .endm
/* On whole words: 20 */
    .macro  whole
    move.w  (%a3)+,(%a0)
    adda.w  %d1,%a0
    .endm
/* All eight rows of a column, then the next */
    .macro  column again, row:vararg
    .rept   8
    \row
    .endr
    dbra    %d5,\again
    jra     away
    .endm
    .macro  columns turn, to
    tst.w   44(%sp)
    jeq     paper_\to
    tst.w   42(%sp)
    jne     white_\to
black_\to:
    movea.l %a1,%a0
    addq.l  #2,%a1
    column  black_\to, over \turn, or.w
white_\to:
    movea.l %a1,%a0
    addq.l  #2,%a1
    column  white_\to, over \turn, and.w
paper_\to:
    movea.l %a1,%a0
    addq.l  #2,%a1
    tst.w   %d5
    jne     1f
    and.w   %d6,%d3
1:  cmp.w   #-1,%d3
    jne     edge_\to
    .ifc    \to,right
    tst.w   %d0
    jeq     straight
    .endif
    column  paper_\to, inner \turn
edge_\to:
    .rept   8
    edge    \turn
    .endr
    moveq   #-1,%d3
    dbra    %d5,paper_\to
    jra     away
    .endm

    .section .text.GkFont_Columns,"ax",@progbits
    .globl  GkFont_Columns
GkFont_Columns:
    movem.l %d3-%d6/%a2-%a3,-(%sp)
    movea.l 28(%sp),%a1
    movem.w 32(%sp),%d1-%d2
    movea.l 36(%sp),%a2
    lea     16(%a2),%a3
    move.w  %d2,%d0
    move.w  40(%sp),%d5
    lsl.w   #3,%d5
    add.w   %d0,%d5                 /* pixels from the first word's left */
    move.w  %d5,%d4
    neg.w   %d4
    and.w   #15,%d4
    moveq   #-1,%d6
    lsl.w   %d4,%d6
    moveq   #-1,%d3
    lsr.w   %d0,%d3
    subq.w  #1,%d5
    lsr.w   #4,%d5
    cmp.w   #8,%d0
    jhi     leftward
    columns ror.l, right
leftward:
    exg     %a2,%a3
    neg.w   %d0
    add.w   #16,%d0
    columns rol.l, left
straight:
    column  paper_right, whole
away:
    movem.l (%sp)+,%d3-%d6/%a2-%a3
    rts
#endif

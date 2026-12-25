/* gk_pic_68000.S -- The filling of gk_pic.c in 1 bit for a 68000, for which that
 * file is the reference: tests/test_pic.c runs over both. */
#ifdef __mc68000__
#define LONGS 14                /* between the first and the last: 64 bytes in all */

/* void GkPic_Fill(to, short x, short y, short w, short h, short colour)
 * A deep picture, and a row of more than 64 bytes, goes to GkFill_Anywhere, in
 * C, with all as it came. a0 the place, d3 the rows, d1 from one to the next; d0
 * and d2 the pixels of the row's first and last four bytes; d5 is what whole
 * longs between them become. White ANDs where black ORs, all turned round. */

/* Within a word or a long: four rows to a turn, 14.5 or 22.5 cycles and 8 */
    .macro  narrow op
    jmp     1f(%pc,%d4.w)
1:  .rept   4
    \op     %d0,(%a0)
    adda.w  %d1,%a0
    .endr
    dbra    %d3,1b
    jra     filled
    .endm
/* Else along the row: 58 or 66 cycles, and 12 for each long between */
    .macro  broad name, op, last
\name\()_row:
    \op\().l %d0,(%a0)+
    jmp     (%a1)
    .rept   LONGS
    move.l  %d5,(%a0)+
    .endr
\name\():
    \op\last %d2,(%a0)
    adda.w  %d1,%a0
    dbra    %d3,\name\()_row
    jra     filled
    .endm
/* In at so many longs, d4, before the end, which take 2 bytes of code each */
    .macro  way black, white
    lea     \black(%pc),%a1
    tst.w   %d5
    jne     2f
    lea     \white(%pc),%a1
2:  add.w   %d4,%d4
    suba.w  %d4,%a1
    add.w   %d4,%d4
    sub.w   %d4,%d1
    tst.w   %d5
    jne     \black\()_row
    jra     \white\()_row
    .endm

    .section .text.GkPic_Fill,"ax",@progbits
    .globl  GkPic_Fill
GkPic_Fill:
    movea.l 4(%sp),%a1
    tst.w   10(%a1)                 /* deep */
    jne     anywhere
    movem.l %d3-%d6,-(%sp)
    movem.w 16+8(%sp),%d0-%d3
    tst.w   %d0
    jge     1f
    tst.w   %d2                     /* less than nothing would wrap */
    jle     filled
    add.w   %d0,%d2
    moveq   #0,%d0
1:  tst.w   %d1
    jge     1f
    tst.w   %d3
    jle     filled
    add.w   %d1,%d3
    moveq   #0,%d1
1:  move.w  6(%a1),%d4              /* the room to the right, and below */
    sub.w   %d0,%d4
    cmp.w   %d4,%d2
    jle     1f
    move.w  %d4,%d2
1:  move.w  8(%a1),%d4
    sub.w   %d1,%d4
    cmp.w   %d4,%d3
    jle     1f
    move.w  %d4,%d3
1:  subq.w  #1,%d2
    jlt     filled
    subq.w  #1,%d3
    jlt     filled
    add.w   %d0,%d2                 /* the last column */
    move.w  4(%a1),%d4
    mulu    %d4,%d1
    movea.l (%a1),%a0
    adda.l  %d1,%a0
    move.w  %d4,%d1
    move.w  %d0,%d5
    lsr.w   #4,%d5
    adda.w  %d5,%a0
    adda.w  %d5,%a0
    move.w  %d2,%d4
    lsr.w   #4,%d4
    sub.w   %d5,%d4                 /* words after the first */
    moveq   #15,%d5
    and.w   %d5,%d0
    and.w   %d5,%d2
    eor.w   %d5,%d2
    moveq   #-1,%d5
    lsr.l   %d0,%d5
    move.l  %d5,%d0
    moveq   #-1,%d5
    lsl.l   %d2,%d5
    move.l  %d5,%d2
    subq.w  #1,%d4
    jgt     more
    jeq     1f
    swap    %d0
1:  and.l   %d2,%d0
    move.w  %d4,%d6                 /* below 0: one word */
    move.w  %d3,%d4
    not.w   %d4
    and.w   #3,%d4                  /* rows left out of the first turn */
    lsl.w   #2,%d4
    lsr.w   #2,%d3
    tst.w   16+16(%sp)
    jeq     white
    tst.w   %d6
    jlt     2f
    narrow  or.l
2:  narrow  or.w
white:
    not.l   %d0
    tst.w   %d6
    jlt     2f
    narrow  and.l
2:  narrow  and.w
more:
    cmp.w   #2*LONGS+2,%d4
    jgt     3f
    moveq   #-1,%d5                 /* black */
    tst.w   16+16(%sp)
    jne     1f
    moveq   #0,%d5
    not.l   %d0
    not.l   %d2
1:  subq.w  #4,%d1
    lsr.w   #1,%d4                  /* carry: the last word alone is left */
    jcs     1f
    subq.w  #1,%d4
    way     black_long, white_long
1:  way     black_word, white_word
    broad   black_long, or, .l
    broad   white_long, and, .l
    broad   black_word, or, .w
    broad   white_word, and, .w
filled:
    movem.l (%sp)+,%d3-%d6
    rts
3:  movem.l (%sp)+,%d3-%d6
anywhere:
    jmp     GkFill_Anywhere
#endif

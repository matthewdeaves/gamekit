/* gk_bits1_68000.S -- The cells and copies of gk_bits1.c for a 68000, for which
 * that file is the reference: tests/test_bits1.c runs over both. Cycles are
 * without waits. A function may change d0-d2, a0 and a1; a short argument takes
 * two bytes of the stack. */
#ifdef __mc68000__

/* void GkBits1_Cell(const GkPic *to, short x, short y, const GkCell1 *cell)
 * All of it but in a picture two bytes wide, which goes to GkCell_Anywhere, in C.
 *   Of a row there are 32 pixels in a long, d2 the ones to be drawn. They are
 * turned by d0 to where they belong in the long at a2, and what of them belongs
 * in the word before or after it, the bits d5 of the low word, is cut off. a0
 * ink, a1 mask, a4 from one row of these to the next, a3 the same of a2, d1 the
 * rows; d4 the ink of a row, d3 the mask or, without one, what is kept. */

/* Two rows to a turn; d1 the rows - 1 */
    .macro  two_rows of, turn
    lsr.w   #1,%d1                  /* carry: they are even */
    jcc     9f
8:  \of     \turn
9:  \of     \turn
    dbra    %d1,8b
    .endm
/* and the way out */
    .macro  rows of, turn
    two_rows \of, \turn
    movem.l (%sp)+,%d3-%d7/%a2-%a4
    rts
    .endm
/* The same twice: for a cell whose rows are four bytes of mask and four of ink, as
 * most are, 8 cycles a row less */
    .set    woven, 0
    .macro  masked_rows of, turn
    move.l  %a0,%d3
    sub.l   %a1,%d3
    subq.l  #4,%d3
    jne     7f
    subq.l  #4,%a4
    .set    woven, 1
    rows    \of, \turn
    .set    woven, 0
7:  rows    \of, \turn
    .endm
    .macro  next
    .if     woven==0
    adda.l  %a4,%a0
    .endif
    adda.l  %a3,%a2
    .endm
    .macro  fetch
    move.l  %d2,%d3
    .if     woven
    and.l   (%a1)+,%d3
    move.l  %d3,%d4
    and.l   (%a1),%d4
    .else
    and.l   (%a1),%d3
    move.l  %d3,%d4
    and.l   (%a0),%d4
    .endif
    adda.l  %a4,%a1
    .endm
    .macro  put_long
    not.l   %d3
    and.l   (%a2),%d3
    or.l    %d4,%d3
    move.l  %d3,(%a2)
    .endm
    .macro  put_word from, to
    not.w   %d6
    and.w   \from,%d6
    or.w    %d7,%d6
    move.w  %d6,\to
    .endm
/* the bits d5 of the low word of a long go into another */
    .macro  part long, word
    move.w  \long,\word
    and.w   %d5,\word
    eor.w   \word,\long
    .endm
/* 105 cycles, and 16 and 4 for each pixel it is turned by */
    .macro  masked turn:vararg
    fetch
    .ifnb   \turn
    \turn  %d0,%d3
    \turn  %d0,%d4
    .endif
    put_long
    next
    .endm
    .macro  masked_after turn
    fetch
    \turn  %d0,%d3
    swap    %d3
    part    %d3,%d6
    swap    %d3
    \turn  %d0,%d4
    swap    %d4
    part    %d4,%d7
    swap    %d4
    put_long
    put_word 4(%a2), 4(%a2)
    next
    .endm
    .macro  masked_before turn
    fetch
    \turn  %d0,%d3
    part    %d3,%d6
    \turn  %d0,%d4
    part    %d4,%d7
    put_word (%a2), (%a2)+
    put_long
    next
    .endm
/* The same for a cell of up to 24: 150, and 4 for each. Its fourth byte is empty,
 * and turned it holds what belongs in the word before. */
    .macro  short_before turn
    fetch
    \turn  %d0,%d3
    \turn  %d0,%d4
    not.l   %d3
    move.w  (%a2),%d6
    and.b   %d3,%d6
    or.b    %d4,%d6
    move.w  %d6,(%a2)+
    st      %d3
    clr.b   %d4
    and.l   (%a2),%d3
    or.l    %d4,%d3
    move.l  %d3,(%a2)
    next
    .endm
/* and without a mask: 98, and 8 and 2 for each; a1 is what is kept of the word */
    .macro  whole turn
    move.l  %d2,%d4
    and.l   (%a0),%d4
    \turn  %d0,%d4
    move.l  %d3,%d6
    and.l   (%a2),%d6
    or.l    %d6,%d4
    move.l  %d4,(%a2)
    next
    .endm
    .macro  whole_before turn
    move.l  %d2,%d4
    and.l   (%a0),%d4
    \turn  %d0,%d4
    part    %d4,%d7
    move.w  %a1,%d6
    and.w   (%a2),%d6
    or.w    %d7,%d6
    move.w  %d6,(%a2)+
    move.l  %d3,%d6
    and.l   (%a2),%d6
    or.l    %d6,%d4
    move.l  %d4,(%a2)
    next
    .endm

    .section .text.GkBits1_Cell,"ax",@progbits
    .globl  GkBits1_Cell
GkBits1_Cell:
    movem.l %d3-%d7/%a2-%a4,-(%sp)
    movea.l 44(%sp),%a2
    movem.l (%a2)+,%a0-%a1
    movem.w (%a2)+,%d5-%d7          /* step, w, h */
    movea.l 36(%sp),%a3
    movem.w 40(%sp),%d0-%d1         /* x, y */
    movea.w %d5,%a4
    tst.w   %d1
    jlt     above
below:
    move.w  8(%a3),%d2
    sub.w   %d1,%d2
    cmp.w   %d2,%d7
    jgt     lower
    move.w  %d7,%d2
lower:
    subq.w  #1,%d2
    jlt     gone
    movea.l (%a3),%a2
    move.w  4(%a3),%d3
    mulu    %d3,%d1
    adda.l  %d1,%a2
    move.w  %d2,%d1
    move.w  6(%a3),%d5
    movea.w %d3,%a3
    sub.w   %d0,%d5
    move.w  %d0,%d4
    jlt     left
    cmp.w   %d5,%d6
    jle     1f
    move.w  %d5,%d6
1:  moveq   #32,%d5
    sub.w   %d6,%d5
    cmp.w   #32,%d5
    jge     gone                    /* w <= 0 */
    moveq   #-1,%d2
    lsl.l   %d5,%d2
    lsr.w   #4,%d4
    add.w   %d4,%d4
    adda.w  %d4,%a2
    and.w   #15,%d0
    cmp.w   %d0,%d5
    jlt     spilling                /* shift + w > 32 */
    sub.w   %d4,%d3
    subq.w  #4,%d3
    jlt     last_word
within:
    move.l  %a1,%d3
    jeq     opaque
    tst.w   %d0
    jne     1f
    masked_rows masked
1:  masked_rows masked, ror.l
last_word:
    subq.l  #2,%a2                  /* the long that ends with the row */
    neg.w   %d0
    add.w   #16,%d0
    tst.w   %d4
    jne     to_left
    jra     anywhere
left:
    cmp.w   #4,%d3
    jlt     anywhere
    move.w  %d6,%d2
    add.w   %d0,%d2
    jle     gone                    /* nothing of it is in */
    cmp.w   %d5,%d6
    jle     1f
    move.w  %d5,%d6
1:  moveq   #32,%d5
    sub.w   %d6,%d5
    moveq   #-1,%d2
    lsl.l   %d5,%d2
    neg.w   %d0
    moveq   #-1,%d3
    lsr.l   %d0,%d3
    and.l   %d3,%d2
to_left:
    move.l  %a1,%d3
    jeq     1f
    rows    masked, rol.l
1:  move.l  %d2,%d3
    rol.l   %d0,%d3
    not.l   %d3
    rows    whole, rol.l
opaque:
    move.l  %d2,%d3
    ror.l   %d0,%d3
    not.l   %d3
    rows    whole, ror.l
above:
    move.l  %a4,%d2
    muls    %d1,%d2
    suba.l  %d2,%a0
    move.l  %a1,%d3
    jeq     1f
    suba.l  %d2,%a1
1:  add.w   %d1,%d7
    moveq   #0,%d1
    jra     below
spilling:
    moveq   #-1,%d5
    move.l  %a1,%d3
    jeq     opaque_spilling
    cmp.w   #5,%d0
    jhi     1f
    lsr.w   %d0,%d5
    not.w   %d5
    masked_rows masked_after, ror.l
1:  neg.w   %d0
    add.w   #16,%d0
    subq.l  #2,%a3
    cmp.w   #24,%d6
    jhi     1f
    masked_rows short_before, rol.l
1:  lsl.w   %d0,%d5
    not.w   %d5
    masked_rows masked_before, rol.l
opaque_spilling:
    neg.w   %d0
    add.w   #16,%d0
    lsl.w   %d0,%d5
    not.w   %d5
    subq.l  #2,%a3
    move.l  %d2,%d3
    rol.l   %d0,%d3
    part    %d3,%d6
    not.l   %d3
    not.w   %d6
    movea.w %d6,%a1
    rows    whole_before, rol.l
anywhere:
    movem.l (%sp)+,%d3-%d7/%a2-%a4
    jmp     GkCell_Anywhere
gone:
    movem.l (%sp)+,%d3-%d7/%a2-%a4
    rts

/* void GkBits1_Packed(const GkPic *to, short x, short y, const GkPacked1 *packed)
 * a0 the pairs of longs, a1 to, d0 the shift, d1 the rows, d2 from one row of
 * `to` to the next; d3 what stays of a row, d4 what comes. */
#define MOST_ROWS 36            /* GK_PACK1_H */
/* 87 cycles, and 4 for each pixel */
    .macro  packed_right turn
    move.l  (%a0)+,%d3
    ror.l   %d0,%d3
    move.l  (%a0)+,%d4
    lsr.l   %d0,%d4
    and.l   (%a1),%d3
    or.l    %d4,%d3
    move.l  %d3,(%a1)
    adda.w  %d2,%a1
    .endm
/* 112, and 4 for each. No packed cell is wider than 24: the fourth byte is empty,
 * and turned to the left it holds what belongs in the byte before the long. */
    .macro  packed_left turn
    move.l  (%a0)+,%d3
    rol.l   %d0,%d3
    move.l  (%a0)+,%d4
    rol.l   %d0,%d4
    and.b   (%a1),%d3
    or.b    %d4,%d3
    move.b  %d3,(%a1)+
    st      %d3
    clr.b   %d4
    and.l   (%a1),%d3
    or.l    %d4,%d3
    move.l  %d3,(%a1)
    adda.w  %d2,%a1
    .endm
    .section .text.GkBits1_Packed,"ax",@progbits
    .globl  GkBits1_Packed
GkBits1_Packed:
    movea.l 12(%sp),%a0
    movea.l 4(%sp),%a1
    move.w  8(%sp),%d0
    jlt     cut
    move.w  %d0,%d2
    add.w   10(%a0),%d2             /* w */
    cmp.w   6(%a1),%d2
    jhi     cut
    move.w  10(%sp),%d1
    jlt     cut
    move.w  %d1,%d2
    add.w   12(%a0),%d2             /* h */
    cmp.w   8(%a1),%d2
    jhi     cut
    add.w   14(%a0),%d1             /* first */
    move.w  4(%a1),%d2
    mulu    %d2,%d1
    movea.l (%a1),%a1
    adda.l  %d1,%a1
    move.w  %d0,%d1
    lsr.w   #3,%d1
    and.w   #-2,%d1
    adda.w  %d1,%a1
    addq.w  #6,%d1
    cmp.w   %d2,%d1
    jhi     cut
    move.w  16(%a0),%d1             /* rows */
    jeq     nothing
    and.w   #15,%d0
    jeq     on_word
    subq.w  #8,%d0
    jeq     on_byte
    jgt     over_word
/* 1 to 7 to the right */
    movea.l 18(%a0),%a0
    addq.w  #8,%d0
    move.l  %d3,-(%sp)
    move.l  %d4,-(%sp)
    subq.w  #1,%d1
    two_rows packed_right
    move.l  (%sp)+,%d4
    move.l  (%sp)+,%d3
    rts
/* Straight down, 60 cycles a row and none for a loop */
on_byte:
    movea.l 22(%a0),%a0
    jra     1f
on_word:
    movea.l 18(%a0),%a0
1:  neg.w   %d1
    add.w   #MOST_ROWS,%d1
    add.w   %d1,%d1
    move.w  %d1,%d0
    lsl.w   #2,%d0
    add.w   %d1,%d0                 /* 10 bytes of code a row */
    jmp     1f(%pc,%d0.w)
1:  .rept   MOST_ROWS
    move.l  (%a0)+,%d0
    and.l   (%a1),%d0
    or.l    (%a0)+,%d0
    move.l  %d0,(%a1)
    adda.w  %d2,%a1
    .endr
    rts
/* 9 to 15 to the right, which is 7 to 1 to the left from the next word on */
over_word:
    movea.l 18(%a0),%a0
    move.l  %d3,-(%sp)
    move.l  %d4,-(%sp)
    subq.w  #8,%d0
    neg.w   %d0
    addq.l  #1,%a1
    subq.w  #1,%d2
    subq.w  #1,%d1
    two_rows packed_left
    move.l  (%sp)+,%d4
    move.l  (%sp)+,%d3
nothing:
    rts
cut:                                /* what is packed begins with the cell */
    jmp     GkBits1_Cell

/* void GkBits1_Copy(to, short toRow, from, short fromRow, short first,
 *                   short end, short rows)
 * Rows in one go and in the widest pieces, a loop for each width: a row costs
 * 18.5 cycles beside its moves, or 26 in the wide ones. a0 to, a1 from, d0 the
 * turns - 1, d1 what is left of a row of from, d2 of to. */

/* A loop of four rows a turn, and its line in kWays: where to go in for each
 * number of rows left out of the first turn */
    .macro  four_rows a, b
    .subsection 1
in\@:
1:  .rept   4
    \a
    \b
    adda.w  %d1,%a1
    adda.w  %d2,%a0
    .endr
end\@:
    dbra    %d0,1b
    move.l  (%sp)+,%d3
    rts
    .subsection 0
    .irp    left,0,1,2,3
    .short  in\@-base+(end\@-in\@)/4*\left
    .endr
    .endm

    .section .text.GkBits1_Copy,"ax",@progbits
    .globl  GkBits1_Copy
GkBits1_Copy:
    move.l  %d3,-(%sp)
    movem.w 20(%sp),%d0-%d2         /* first, end, rows */
    movea.l 8(%sp),%a0
    movea.l 14(%sp),%a1
    adda.w  %d0,%a0
    adda.w  %d0,%a1
    sub.w   %d0,%d1                 /* the bytes of a row */
    jle     out
    subq.w  #1,%d2
    jlt     out
    or.w    %d1,%d0
    btst    #0,%d0
    jne     uneven
    cmp.w   #30,%d1
    jhi     wide
    move.w  %d1,%d3
go: lsl.w   #2,%d3                  /* two bytes of width are a line of 8 */
    move.w  %d2,%d0
    not.w   %d0
    and.w   #3,%d0
    add.w   %d0,%d0
    add.w   %d0,%d3
    move.w  kWays-8(%pc,%d3.w),%d3
    move.w  %d2,%d0
    lsr.w   #2,%d0
    move.w  12(%sp),%d2
    sub.w   %d1,%d2
    neg.w   %d1
    add.w   18(%sp),%d1
base:
    jmp     base(%pc,%d3.w)
/* One byte, and three, a tile of 24 pixels, from an even and an odd address, are
 * lines 16 to 18; others go in pieces, as do more than 64 bytes. */
uneven:
    moveq   #32,%d3
    subq.w  #3,%d1
    jeq     three
    addq.w  #3,%d1
    cmp.w   #1,%d1
    jeq     go
pieces:
    move.l  (%sp)+,%d3
    jmp     GkCopy_Pieces
three:
    moveq   #3,%d1
    moveq   #34,%d3
    btst    #0,21(%sp)
    jeq     go
    moveq   #36,%d3
    jra     go
out:
    move.l  (%sp)+,%d3
    rts
wide:
    cmp.w   #64,%d1
    jhi     pieces
    cmp.w   #256,12(%sp)            /* a colour Mac's rows */
    jge     pieces
    bra.w   broad

kWays:
    .irp    words,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15
    four_rows ".rept \words/2; move.l (%a1)+,(%a0)+; .endr", ".rept \words&1; move.w (%a1)+,(%a0)+; .endr"
    .endr
    four_rows "move.b (%a1)+,(%a0)+"
    four_rows "move.w (%a1)+,(%a0)+", "move.b (%a1)+,(%a0)+"
    four_rows "move.b (%a1)+,(%a0)+", "move.w (%a1)+,(%a0)+"

/* 32 to 64 bytes: eight registers carry 32 and up to eight the rest; movem costs
 * less a byte than any other move */
#define LINE 34
    .macro  wide_row longs, regs=none
    .irp    odd,0,1
1:  movem.l (%a1)+,%d1-%d7/%a2
    movem.l %d1-%d7/%a2,(%a0)
    .ifnc   \regs,none
    movem.l (%a1)+,\regs
    movem.l \regs,32(%a0)
    .else
    .if     \longs>0
    move.l  (%a1)+,32(%a0)
    .endif
    .if     \longs>1
    move.l  (%a1)+,36(%a0)
    .endif
    .endif
    .if     \odd
    move.w  (%a1)+,32+4*\longs(%a0)
    .endif
    adda.l  %a3,%a1
    adda.l  %a4,%a0
    dbra    %d0,1b
    bra.w   wide_done
    .org    kWide+LINE*(2*\longs+\odd+1)
    .endr
    .endm
broad:
    movem.l %d4-%d7/%a2-%a4,-(%sp)
    movea.w 28+12(%sp),%a4
    movea.w 28+18(%sp),%a3
    suba.w  %d1,%a3
    move.w  %d2,%d0
    cmp.w   #64,%d1
    jne     1f
    cmpa.w  #64,%a4
    jeq     screens
1:  lsr.w   #1,%d1
    mulu    #LINE,%d1
    sub.w   #16*LINE,%d1
    jmp     kWide(%pc,%d1.w)
kWide:
    wide_row 0
    wide_row 1
    wide_row 2
    wide_row 3,%d1-%d3
    wide_row 4,%d1-%d4
    wide_row 5,%d1-%d5
    wide_row 6,%d1-%d6
    wide_row 7,%d1-%d7
    wide_row 8,%d1-%d7/%a2
/* All of a Mac SE's row into another: four to a turn, 316 cycles. a0 is 32 bytes
 * back, so that no place is written without a distance */
    .macro  screen_row at
    movem.l (%a1)+,%d1-%d7/%a2
    movem.l %d1-%d7/%a2,32+\at(%a0)
    movem.l (%a1)+,%d1-%d7/%a2
    movem.l %d1-%d7/%a2,64+\at(%a0)
    adda.l  %a3,%a1
    .endm
screens:
    moveq   #3,%d1
    and.w   %d0,%d1
    subq.w  #3,%d1                  /* below 0: rows left out of the first turn */
    lsr.w   #2,%d0
    move.w  %d1,%d2
    lsl.w   #6,%d2
    lea     -32(%a0,%d2.w),%a0
    muls    #-22,%d1
    jmp     1f(%pc,%d1.w)
1:  screen_row 0
    screen_row 64
    screen_row 128
    screen_row 192
    lea     256(%a0),%a0
    dbra    %d0,1b
wide_done:
    movem.l (%sp)+,%d4-%d7/%a2-%a4
    move.l  (%sp)+,%d3
    rts

/* void GkCopy_Longs(to, short toSkip, from, short fromSkip, short longs, short rows)
 * At least one of each; eight to a turn, and into the first one behind those that
 * are not there. The skips lead from the end of a row to the next. */
    .section .text.GkCopy_Longs,"ax",@progbits
    .globl  GkCopy_Longs
GkCopy_Longs:
    movea.l 4(%sp),%a0
    movea.l 10(%sp),%a1
    movem.w 16(%sp),%d0-%d1         /* longs, rows */
    movem.l %d3/%a2-%a4,-(%sp)
    movea.w 24(%sp),%a3
    movea.w 30(%sp),%a4
    move.w  %d0,%d3
    neg.w   %d3
    and.w   #7,%d3
    add.w   %d3,%d3
    lea     2f(%pc,%d3.w),%a2
    subq.w  #1,%d0
    lsr.w   #3,%d0
    subq.w  #1,%d1
1:  move.w  %d0,%d2
    jmp     (%a2)
2:  .rept   8
    move.l  (%a1)+,(%a0)+
    .endr
    dbra    %d2,2b
    adda.l  %a4,%a1
    adda.l  %a3,%a0
    dbra    %d1,1b
    movem.l (%sp)+,%d3/%a2-%a4
    rts
#endif

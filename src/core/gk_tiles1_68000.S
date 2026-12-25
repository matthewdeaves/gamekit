/* gk_tiles1_68000.S -- gk_tiles1.c for a 68000, for which that file is the
 * reference: tests/test_tiles1.c runs over both. Asked for some fifty times a
 * picture. a0 is the tile's place, a1 where it comes from, d0 the columns still
 * to come; two tiles side by side go together. */
#ifdef __mc68000__
#define SIDE 24

/* The next column: to `set` if it is copied, to `end` if there is none */
    .macro  column set, end
    lsr.w   #1,%d0
    jcs     \set
    jeq     \end
    .endm
    .macro  along bytes
    adda.w  #\bytes,%a0
    adda.w  #\bytes,%a1
    .endm

/* void GkTiles1_Copy(to, short toRow, from, short fromRow, grid, short rows)
 * d1 and d2 are what is left of a row after one tile, d3 and d4 after two; d5
 * and d6 a row of tiles. */
    .macro  tile toSkip, fromSkip, moves:vararg
    movea.l %a0,%a2
    movea.l %a1,%a3
    .rept   SIDE
    .irp    size,\moves
    move.\size (%a3)+,(%a2)+
    .endr
    adda.w  \fromSkip,%a3
    adda.w  \toSkip,%a2
    .endr
    .endm
    .section .text.GkTiles1_Copy,"ax",@progbits
    .globl  GkTiles1_Copy
GkTiles1_Copy:
    movem.l %d3-%d7/%a2-%a4,-(%sp)
    move.w  36+4(%sp),%d1
    move.w  36+10(%sp),%d2
    movea.l 36+12(%sp),%a4
    move.w  %d1,%d5
    mulu    #SIDE,%d5
    move.w  %d2,%d6
    mulu    #SIDE,%d6
    subq.w  #3,%d1
    subq.w  #3,%d2
    move.w  %d1,%d3
    subq.w  #3,%d3
    move.w  %d2,%d4
    subq.w  #3,%d4
    move.w  36+16(%sp),%d7
    jra     copied
copy_row:
    movea.l 36(%sp),%a0
    movea.l 36+6(%sp),%a1
    add.l   %d5,36(%sp)
    add.l   %d6,36+6(%sp)
    move.w  (%a4)+,%d0
even:
    column  even_set, copied
    along   3
odd:
    column  odd_set, copied
    along   3
    jra     even
even_set:
    lsr.w   #1,%d0
    jcs     even_two
    tile    %d1, %d2, w, b
    along   6
    jra     even
even_two:
    tile    %d3, %d4, l, w
    along   6
    jra     even
odd_set:
    lsr.w   #1,%d0
    jcs     odd_two
    tile    %d1, %d2, b, w
    along   6
    jra     odd
odd_two:
    tile    %d3, %d4, b, l, b
    along   6
    jra     odd
copied:
    dbra    %d7,copy_row
    movem.l (%sp)+,%d3-%d7/%a2-%a4
    rts

/* void GkTiles1_Show(to, from, grid, short rows)
 * A tile alone goes as longs, 28 cycles a row; at an odd column a0 and a1 are at
 * the even address before it. */
#define ROW 64
    .macro  shown size, at
    .set    n, 0
    .rept   SIDE
    move.\size n*ROW+\at(%a1),n*ROW+\at(%a0)
    .set    n, n+1
    .endr
    .endm
    .section .text.GkTiles1_Show,"ax",@progbits
    .globl  GkTiles1_Show
GkTiles1_Show:
    move.l  %a2,-(%sp)
    movea.l 8(%sp),%a0
    movea.l 12(%sp),%a1
    movea.l 16(%sp),%a2
    move.w  20(%sp),%d1
    jra     shown_all
show_row:
    move.l  %a0,%d2
    move.w  (%a2)+,%d0
at_even:
    column  1f, row_shown
    jra     2f
1:  shown   l, 0
    btst    #0,%d0
    jeq     2f
    shown   w, 4                    /* and the one beside it */
    lsr.w   #1,%d0
    jra     3f
2:  addq.l  #2,%a0
    addq.l  #2,%a1
    column  1f, row_shown
    jra     2f
1:  shown   l, 0
2:  addq.l  #4,%a0
    addq.l  #4,%a1
    jra     at_even
3:  addq.l  #6,%a0
    addq.l  #6,%a1
    jra     at_even
row_shown:
    suba.l  %d2,%a0                 /* so far along the row */
    suba.l  %a0,%a1
    movea.l %d2,%a0
    lea     ROW*SIDE(%a0),%a0
    lea     ROW*SIDE(%a1),%a1
shown_all:
    dbra    %d1,show_row
    movea.l (%sp)+,%a2
    rts
#endif

/* gk_stack.h -- How deep a program goes on a classic Mac's stack. GkApp_Start makes it as
 * large as the game says, and interrupts and MacTCP use the same. For benches, on a Mac only. */
#ifndef GK_STACK_H
#define GK_STACK_H

/* Fills what is free with a pattern. After the window's first update: QuickDraw joins
 * regions in buffers spread over all the free stack, however much there is, and that is
 * not the program's depth. */
void GkStack_Fill(void);
/* How deep it went since then, and in *written how many bytes of that were used at all:
 * much less, if something took a large buffer and used little of it. */
long GkStack_Used(long *written);
long GkStack_Size(void);

#endif

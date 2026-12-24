/*
 * gk_stack.h -- The stack on a classic Mac: how large it is, and how deep the
 * program goes. Mac only: elsewhere the system sees to it.
 */
#ifndef GK_STACK_H
#define GK_STACK_H

/* A Mac SE gives a program 8 KB, and interrupts, MacTCP's too, use the same.
 * This makes it `bytes` in all, and the heap as large as it can then be. Call
 * it before anything else in main. */
void GkStack_Make(long bytes);

/* Fills what is free with a pattern. After the window's first update:
 * QuickDraw joins regions in buffers spread over all the free stack, however
 * much there is, and that is not the program's depth. */
void GkStack_Fill(void);

/* How deep it went since then, and in *written how many bytes of that were
 * used at all: much less, if something took a large buffer and used little. */
long GkStack_Used(long *written);
long GkStack_Size(void);

#endif

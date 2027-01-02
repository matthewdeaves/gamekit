/* gk_mem.h -- Whether memory is left, for what a game can do without. Of gk_extra. */
#ifndef GK_MEM_H
#define GK_MEM_H

/* 1: a piece of so many bytes is free, and stays free: none is taken. malloc and free in a
 * row do not tell, for a compiler leaves the two out and says yes.
 * Open first what the game cannot do without, its network too; then ask before each thing
 * that it can, for that thing and all that must stay free. A Power Mac without virtual memory
 * has the program's code in the same memory: what the SIZE resource asks for holds both. */
int GkMem_Spare(long bytes);

#endif

/*
 * gk_file.h -- Settings and saved games: small files, whole. On a Mac in the
 * Preferences folder where there is one (System 7 and later), otherwise beside
 * the program; elsewhere where the system keeps such things, or in
 * GAMEKIT_SAVES. A write that fails leaves the old file, a machine that stops in the
 * middle that or all of the new one.
 */
#ifndef GK_FILE_H
#define GK_FILE_H

#include "gk_data.h"            /* GK_TYPE */
#define GK_FILE_NAME 27         /* letters of a name; the rest is cut off */

/* First of all here: it finds the folder, and before it Read and Write give 0.
 * `creator` is the Mac's sign of the program (GK_TYPE). A Mac has one folder for all
 * programs: there the names below must have the game's in them, "Ball Settings". */
void GkFile_Open(const char *program, unsigned long creator);

/* How many bytes came, at most `size`; 0: there is no such file. Check them:
 * they may come from another version of the game, or from a damaged disk. */
long GkFile_Read(const char *name, void *bytes, long size);
/* 1: all of it is on the disk. 0: that is not sure, and what is there is whole, the old
 * file or, if only the disk's last word failed, the new one: the disk is full, locked or
 * damaged. Tell the player. */
int  GkFile_Write(const char *name, const void *bytes, long size) __attribute__((warn_unused_result));

/* A text to be read by people, beside the program (elsewhere in the current
 * folder), without GkFile_Open. make 0: only if there is such a file. 1: it is
 * written; 0: it is not. */
int  GkFile_Text(const char *name, const char *text, long size, int make);
#if defined(__MACH__) || defined(__linux__)
#define GK_LINE_END '\n'
#else
#define GK_LINE_END '\r'
#endif

#endif

/*
 * gk_file.h -- Settings and saved games: small files, whole. On a Mac in the
 * Preferences folder where there is one (System 7 and later), otherwise beside
 * the program; elsewhere where the system keeps such things, or in
 * GAMEKIT_SAVES.
 */
#ifndef GK_FILE_H
#define GK_FILE_H

/* `creator` is the Mac's sign of the program (GK_TYPE). */
void GkFile_Open(const char *program, unsigned long creator);

/* How many bytes came, at most `size`; 0: there is no such file. */
long GkFile_Read(const char *name, void *bytes, long size);
int  GkFile_Write(const char *name, const void *bytes, long size);

#endif

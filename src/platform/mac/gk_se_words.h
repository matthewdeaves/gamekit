/* gk_se_words.h -- Not for games: a tick of a doubled sound for a Mac SE's hardware. */
#ifndef GK_SE_WORDS_H
#define GK_SE_WORDS_H

/* 370 samples into its words, high bytes only: from word GK_SE_LEAD on, and the last
 * ones, which it plays at the start of the next tick, at the front. */
#define GK_SE_LEAD 12
void GkSe_Words(unsigned char *words, const unsigned char *in);

#endif

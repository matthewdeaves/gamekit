/* gk_sdl.h -- What the files here tell each other, and gk_extra. */
#ifndef GK_SDL_H
#define GK_SDL_H

void GkSdl_Exposed(void);               /* the window has lost its picture */
void GkSdl_Whole_Screen(void);          /* there, or back to a window */
struct SDL_RWops *GkSdl_File(unsigned long type, short id);     /* of gk_data.h, open; NULL: there is none */

#endif

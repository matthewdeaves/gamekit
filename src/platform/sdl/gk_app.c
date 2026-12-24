/* gk_app.c -- see gk_app.h. */
#include <SDL.h>
#include <string.h>
#include "gk_app.h"
#include "gk_name.h"

int GkApp_Start(long stack, const short *menus)
{
    (void)stack;
    (void)menus;
    SDL_SetMainReady();     /* mull-ignore: cxx_remove_void_call, for systems that want main to be SDL's */
    /* a machine without a loudspeaker plays too: gk_sound.c opens that */
    return SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0;
}

void GkApp_End(void)
{
    SDL_Quit();
}

void GkApp_Say(const char *line)
{
    SDL_Log("%s", line);        /* where no window can be */
    (void)SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Sorry", line, NULL);
}

void GkApp_Check(short menu, short item, int on)
{
    (void)menu;
    (void)item;
    (void)on;
}

int GkApp_Speed(void)
{
    return GK_FAST;
}

int GkApp_Owner(char *out, int size, int last)
{
    const char *name = SDL_getenv("USER");

    if (!name) name = SDL_getenv("USERNAME");
    if (!name) name = "";
    return GkName_Tidy(out, size, name, (int)strlen(name), last);
}

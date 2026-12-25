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
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0) return 1;
    GkApp_Say(SDL_GetError());
    return 0;
}

void GkApp_End(void)
{
    SDL_Quit();
}

void GkApp_Say(const char *line)
{
    SDL_Window *over = SDL_GetKeyboardFocus();
    char *text = SDL_strdup(line), *p;

    SDL_Log("%s", line);        /* where no window can be */
    if (!text) return;
    for (p = text; *p; p++) if (*p == '\r') *p = '\n';
    (void)SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION,
                                   over ? SDL_GetWindowTitle(over) : "", text, over);
    SDL_free(text);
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

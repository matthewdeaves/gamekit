/* gk_screen.c -- see gk_screen.h. A window of any size, or the whole screen
 * (Alt-Return); SDL shows the picture once, twice, three times as large, black
 * around it, and tells the mouse in its pixels.
 *
 * GAMEKIT_SCREEN=se gives the 1-bit picture of a Mac SE, so that this half of
 * a game can be seen and tested here too. */
#include <SDL.h>
#include <string.h>
#include "gk_dirty.h"
#include "gk_screen.h"
#include "gk_sdl.h"

static SDL_Window *sWindow;
static SDL_Renderer *sRenderer;
static SDL_Texture *sTexture;
static Uint32 sColour[256];
static GkPic sPic;
static GkDirty sChanged;
static int sFailed;             /* the last Open */

/* A small picture has two colours, white and black. */
static void Set_Colours(const unsigned char (*rgb)[3])
{
    int i;

    sColour[GK_WHITE] = 0xFFFFFFFFU;
    sColour[GK_BLACK] = 0xFF000000U;
    for (i = 0; sPic.deep && i < 256; i++)      /* mull-ignore: cxx_lt_to_le, the sanitizer stops */
        sColour[i] = 0xFF000000U | (Uint32)rgb[i][0] << 16
                   | (Uint32)rgb[i][1] << 8 | rgb[i][2];
}

static int Open_Window(const char *title)
{
    sWindow = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED,
                               SDL_WINDOWPOS_CENTERED, sPic.w, sPic.h,
                               SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
    if (!sWindow) return 0;
    sRenderer = SDL_CreateRenderer(sWindow, -1, 0);
    if (!sRenderer) return 0;
    SDL_RenderSetLogicalSize(sRenderer, sPic.w, sPic.h);
    SDL_RenderSetIntegerScale(sRenderer, SDL_TRUE);     /* else some dots are wider */
    sTexture = SDL_CreateTexture(sRenderer, SDL_PIXELFORMAT_ARGB8888,
                                 SDL_TEXTUREACCESS_STREAMING, sPic.w, sPic.h);
    return sTexture != NULL;
}

int GkScreen_Open(const GkScreenAsk *ask, GkPic *out)
{
    const char *as = SDL_getenv("GAMEKIT_SCREEN");

    sPic.deep = (short)(ask->colours && !(as && !strcmp(as, "se")));
    sPic.w = (short)(sPic.deep ? GK_BIG_W : GK_SMALL_W);
    sPic.h = (short)(sPic.deep ? GK_BIG_H : GK_SMALL_H);
    sPic.rowBytes = (short)(sPic.deep ? sPic.w : sPic.w / 8);
    sPic.bits = (unsigned char *)SDL_calloc((size_t)sPic.h, (size_t)sPic.rowBytes);
    sFailed = 1;
    if (!sPic.bits) return SDL_OutOfMemory(), 0;
    sChanged.w = sPic.w;
    sChanged.h = sPic.h;
    Set_Colours(ask->colours);
    *out = sPic;
    sFailed = !Open_Window(ask->title);
    if (sFailed) GkScreen_Close();
    return !sFailed;
}

const char *GkScreen_Why(void)
{
    return sFailed ? SDL_GetError() : "";
}

void GkScreen_Close(void)
{
    if (sRenderer) SDL_DestroyRenderer(sRenderer);      /* and its texture */
    if (sWindow) SDL_DestroyWindow(sWindow);
    SDL_free(sPic.bits);
    sRenderer = NULL;
    sWindow = NULL;
    sPic.bits = NULL;
    sChanged.n = 0;
}

int GkScreen_Direct(void)
{
    return 0;
}

void GkScreen_Touched(short x, short y, short w, short h)
{
    GkDirty_Add(&sChanged, x, y, w, h);
}

void GkScreen_Colours(const unsigned char (*colours)[3])
{
    if (!sPic.deep) return;
    Set_Colours(colours);
    GkDirty_Add(&sChanged, 0, 0, sPic.w, sPic.h);
}

static void Convert(const GkArea *a)
{
    SDL_Rect r;
    void *pixels;
    int pitch, x, y;

    r.x = a->x;
    r.y = a->y;
    r.w = a->w;         /* mull-ignore: cxx_assign_const, leave-out: only a graphics card minds */
    r.h = a->h;         /* mull-ignore: cxx_assign_const, leave-out: only a graphics card minds */
    if (SDL_LockTexture(sTexture, &r, &pixels, &pitch) != 0) return;
    for (y = 0; y < a->h; y++) {
        const unsigned char *from = sPic.bits + (long)(a->y + y) * sPic.rowBytes;
        Uint32 *to = (Uint32 *)((char *)pixels + (long)y * pitch);

        for (x = a->x; x < a->x + a->w; x++)    /* mull-ignore: cxx_lt_to_le, the sanitizer stops */
            *to++ = sColour[sPic.deep ? from[x] : from[x >> 3] >> (7 - (x & 7)) & 1];
    }
    SDL_UnlockTexture(sTexture);    /* mull-ignore: cxx_remove_void_call, leave-out: only a graphics card minds */
}

void GkSdl_Exposed(void)
{
    SDL_SetRenderDrawColor(sRenderer, 0, 0, 0, 255);
    SDL_RenderClear(sRenderer);
    SDL_RenderCopy(sRenderer, sTexture, NULL, NULL);
    SDL_RenderPresent(sRenderer);
}

void GkScreen_Show(void)
{
    short i;

    if (!sChanged.n) return;
    for (i = 0; i < sChanged.n; i++) Convert(&sChanged.a[i]);   /* mull-ignore: cxx_lt_to_le, an old one again */
    sChanged.n = 0;
    GkSdl_Exposed();
}

void GkScreen_Show_From(const GkPic *from, short x, short y, const GkArea *to)
{
    const int dots = sPic.deep ? 1 : 8;         /* in a byte */
    short i;

    for (i = 0; i < to->h; i++)
        memcpy(sPic.bits + (long)(to->y + i) * sPic.rowBytes + to->x / dots,
               from->bits + (long)(y + i) * from->rowBytes + x / dots, (size_t)(to->w / dots));
    GkDirty_Add(&sChanged, to->x, to->y, to->w, to->h);
    GkScreen_Show();
}

int GkScreen_Covered(void)
{
    return (SDL_GetWindowFlags(sWindow)
            & (SDL_WINDOW_MINIMIZED | SDL_WINDOW_HIDDEN)) != 0;
}

int GkScreen_Pointer(int show)
{
    const int was = SDL_ShowCursor(SDL_QUERY) == SDL_ENABLE;

    SDL_ShowCursor(show ? SDL_ENABLE : SDL_DISABLE);
    return was;
}

void GkSdl_Whole_Screen(void)
{
    int whole = SDL_GetWindowFlags(sWindow) & SDL_WINDOW_FULLSCREEN;

    SDL_SetWindowFullscreen(sWindow, whole ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
}

/* gk_input.c -- see gk_input.h. The way from SDL's keys to a Mac's is that of
 * FuseBots src/input_sdl.c 1f7223f, for every key. */
#include <SDL.h>
#include "gk_input.h"
#include "gk_sdl.h"
#include "gk_time.h"

/* A Mac's key codes 0 to 0x3A, and SDL's for them */
static const unsigned char kCode[] = {
    SDL_SCANCODE_A, SDL_SCANCODE_S, SDL_SCANCODE_D, SDL_SCANCODE_F,
    SDL_SCANCODE_H, SDL_SCANCODE_G, SDL_SCANCODE_Z, SDL_SCANCODE_X,
    SDL_SCANCODE_C, SDL_SCANCODE_V, SDL_SCANCODE_NONUSBACKSLASH, SDL_SCANCODE_B,
    SDL_SCANCODE_Q, SDL_SCANCODE_W, SDL_SCANCODE_E, SDL_SCANCODE_R,
    SDL_SCANCODE_Y, SDL_SCANCODE_T, SDL_SCANCODE_1, SDL_SCANCODE_2,
    SDL_SCANCODE_3, SDL_SCANCODE_4, SDL_SCANCODE_6, SDL_SCANCODE_5,
    SDL_SCANCODE_EQUALS, SDL_SCANCODE_9, SDL_SCANCODE_7, SDL_SCANCODE_MINUS,
    SDL_SCANCODE_8, SDL_SCANCODE_0, SDL_SCANCODE_RIGHTBRACKET, SDL_SCANCODE_O,
    SDL_SCANCODE_U, SDL_SCANCODE_LEFTBRACKET, SDL_SCANCODE_I, SDL_SCANCODE_P,
    SDL_SCANCODE_RETURN, SDL_SCANCODE_L, SDL_SCANCODE_J, SDL_SCANCODE_APOSTROPHE,
    SDL_SCANCODE_K, SDL_SCANCODE_SEMICOLON, SDL_SCANCODE_BACKSLASH,
    SDL_SCANCODE_COMMA, SDL_SCANCODE_SLASH, SDL_SCANCODE_N, SDL_SCANCODE_M,
    SDL_SCANCODE_PERIOD, SDL_SCANCODE_TAB, SDL_SCANCODE_SPACE,
    SDL_SCANCODE_GRAVE, SDL_SCANCODE_BACKSPACE, 0, SDL_SCANCODE_ESCAPE, 0,
    SDL_SCANCODE_LGUI, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_CAPSLOCK,
    SDL_SCANCODE_LALT
};
#define CODES ((int)sizeof(kCode))

/* The keys that type no letter, and the arrows' codes on a Mac */
static const struct { unsigned char scan, key, code; } kOther[] = {
    { SDL_SCANCODE_RETURN, GK_RETURN, 0x24 },
    { SDL_SCANCODE_KP_ENTER, GK_ENTER, 0x4C },
    { SDL_SCANCODE_ESCAPE, GK_ESC, 0x35 },
    { SDL_SCANCODE_BACKSPACE, GK_DELETE, 0x33 },
    { SDL_SCANCODE_TAB, GK_TAB, 0x30 },
    { SDL_SCANCODE_LEFT, GK_LEFT, GK_CODE_LEFT },
    { SDL_SCANCODE_RIGHT, GK_RIGHT, GK_CODE_RIGHT },
    { SDL_SCANCODE_UP, GK_UP, GK_CODE_UP },
    { SDL_SCANCODE_DOWN, GK_DOWN, GK_CODE_DOWN }
};
#define OTHERS ((int)(sizeof(kOther) / sizeof(kOther[0])))

/* The key whose letter comes next, and whether it is only being held */
static unsigned char sTyping, sAgain;

static int Take_Key(GkEvent *out, const SDL_KeyboardEvent *e)
{
    SDL_Keycode key = e->keysym.sym;
    int mod = e->keysym.mod, i;

    if ((mod & (KMOD_CTRL | KMOD_GUI)) && key == SDLK_q) {
        out->what = GK_QUIT;
        return 1;
    }
    if ((mod & KMOD_ALT) && key == SDLK_RETURN) {
        if (!sAgain) GkSdl_Whole_Screen();
        return 0;
    }
    out->what = GK_KEY;
    out->again = sAgain;
    for (i = 0; i < OTHERS; i++) {      /* mull-ignore: cxx_lt_to_le, the sanitizer stops */
        if (e->keysym.scancode != kOther[i].scan) continue;
        out->key = kOther[i].key;
        out->code = kOther[i].code;
        return 1;
    }
    /* mull-ignore-next: cxx_lt_to_le,cxx_assign_const, code 0 is there already */
    for (i = 0; i < CODES; i++)
        if (kCode[i] == e->keysym.scancode) out->code = (unsigned char)i;
    sTyping = out->code;
    out->key = (unsigned char)key;      /* with these keys no text comes */
    return (out->held & GK_OPTION) && key >= ' ' && key <= '~';
}

static int Take_Text(GkEvent *out, const char *text)
{
    unsigned char c = (unsigned char)text[0];

    if (c < ' ' || c > '~' || (out->held & GK_OPTION)) return 0;
    out->what = GK_KEY;
    out->key = (unsigned char)(c == '`' ? GK_ESC : c);
    out->code = sTyping;
    out->again = sAgain;
    return 1;
}

/* A letter is two events of SDL, the key and what it types. In play neither
 * comes while the key is only being held. */
static int Take_Typed(GkEvent *out, const SDL_Event *e, int busy)
{
    if (e->type == SDL_KEYDOWN) sAgain = (unsigned char)(e->key.repeat != 0);
    if (sAgain && busy) return 0;
    return e->type == SDL_KEYDOWN ? Take_Key(out, &e->key) : Take_Text(out, e->text.text);
}

static int Take_Window(GkEvent *out, int what)
{
    switch (what) {
    case SDL_WINDOWEVENT_EXPOSED:
    case SDL_WINDOWEVENT_SIZE_CHANGED:
        GkSdl_Exposed();
        return 0;
    case SDL_WINDOWEVENT_FOCUS_LOST:
        out->what = GK_AWAY;
        return 1;
    case SDL_WINDOWEVENT_FOCUS_GAINED:
        out->what = GK_BACK;
        return 1;
    }
    return 0;
}

static int At(GkEvent *out, short what, int x, int y)
{
    out->what = what;
    out->x = (short)x;
    out->y = (short)y;
    return 1;
}

static int Take(GkEvent *out, const SDL_Event *e, int flags)
{
    switch (e->type) {
    case SDL_KEYDOWN:
    case SDL_TEXTINPUT:
        return Take_Typed(out, e, flags & GK_BUSY);
    case SDL_MOUSEMOTION:
        return (flags & GK_MOUSE) && At(out, GK_MOVE, e->motion.x, e->motion.y);
    case SDL_MOUSEBUTTONDOWN:
        return e->button.button == SDL_BUTTON_LEFT
            && At(out, GK_PRESS, e->button.x, e->button.y);
    case SDL_MOUSEBUTTONUP:
        return (flags & GK_MOUSE) && e->button.button == SDL_BUTTON_LEFT
            && At(out, GK_RELEASE, e->button.x, e->button.y);
    case SDL_WINDOWEVENT:
        return Take_Window(out, e->window.event);
    case SDL_QUIT:
        out->what = GK_QUIT;
        return 1;
    }
    return 0;
}

static unsigned char Held(void)
{
    int mod = SDL_GetModState();

    return (unsigned char)((mod & KMOD_SHIFT ? GK_SHIFT : 0)
                           | (mod & (KMOD_ALT | KMOD_CTRL) ? GK_OPTION : 0));
}

int GkInput_Next(GkEvent *out, int flags)
{
    static int began;           /* a pass that is not busy waits once */
    SDL_Event e;

    while (began || (flags & GK_BUSY) ? SDL_PollEvent(&e)
                                      : SDL_WaitEventTimeout(&e, 16)) {
        began = 1;                      /* mull-ignore: cxx_assign_const, yes is yes */
        SDL_zerop(out);
        out->held = Held();
        out->when = GkTime_Ticks();
        if (Take(out, &e, flags)) return 1;
    }
    began = 0;
    return 0;
}

static void Set(GkKeys keys, int code)
{
    /* mull-ignore-next: cxx_rshift_to_lshift, the sanitizer stops */
    keys[code >> 3] |= (unsigned char)(1 << (code & 7));
}

void GkInput_Keys(GkKeys keys)
{
    const Uint8 *down = SDL_GetKeyboardState(NULL);
    int i;

    SDL_memset(keys, 0, sizeof(GkKeys));
    for (i = 0; i < CODES; i++)         /* mull-ignore: cxx_lt_to_le, the sanitizer stops */
        if (kCode[i] && down[kCode[i]]) Set(keys, i);
    /* mull-ignore-next: cxx_lt_to_le,cxx_assign_const, the first, Return, is in both */
    for (i = 0; i < OTHERS; i++)
        if (down[kOther[i].scan]) Set(keys, kOther[i].code);
}

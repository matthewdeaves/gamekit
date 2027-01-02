/* gk_input.c -- see gk_input.h. The way from SDL's keys to a Mac's is that of
 * FuseBots src/input_sdl.c 1f7223f, for every key. */
#include <SDL.h>
#include "gk_input.h"
#include "gk_sdl.h"
#include "gk_time.h"

/* A Mac's key codes 0 to 0x7E, and SDL's for them; 0: none */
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
    SDL_SCANCODE_LALT, SDL_SCANCODE_LCTRL, 0, 0, 0, 0,
    0, SDL_SCANCODE_KP_PERIOD, 0, SDL_SCANCODE_KP_MULTIPLY,             /* 0x40 */
    0, SDL_SCANCODE_KP_PLUS, 0, SDL_SCANCODE_NUMLOCKCLEAR, 0, 0, 0,
    SDL_SCANCODE_KP_DIVIDE, SDL_SCANCODE_KP_ENTER, 0, SDL_SCANCODE_KP_MINUS, 0,
    0, SDL_SCANCODE_KP_EQUALS, SDL_SCANCODE_KP_0, SDL_SCANCODE_KP_1,    /* 0x50 */
    SDL_SCANCODE_KP_2, SDL_SCANCODE_KP_3, SDL_SCANCODE_KP_4, SDL_SCANCODE_KP_5,
    SDL_SCANCODE_KP_6, SDL_SCANCODE_KP_7, 0, SDL_SCANCODE_KP_8,
    SDL_SCANCODE_KP_9, 0, 0, 0,
    SDL_SCANCODE_F5, SDL_SCANCODE_F6, SDL_SCANCODE_F7, SDL_SCANCODE_F3, /* 0x60 */
    SDL_SCANCODE_F8, SDL_SCANCODE_F9, 0, SDL_SCANCODE_F11,
    0, SDL_SCANCODE_F13, 0, SDL_SCANCODE_F14,
    0, SDL_SCANCODE_F10, 0, SDL_SCANCODE_F12,
    0, SDL_SCANCODE_F15, SDL_SCANCODE_INSERT, SDL_SCANCODE_HOME,        /* 0x70 */
    SDL_SCANCODE_PAGEUP, SDL_SCANCODE_DELETE, SDL_SCANCODE_F4, SDL_SCANCODE_END,
    SDL_SCANCODE_F2, SDL_SCANCODE_PAGEDOWN, SDL_SCANCODE_F1, SDL_SCANCODE_LEFT,
    SDL_SCANCODE_RIGHT, SDL_SCANCODE_DOWN, SDL_SCANCODE_UP
};
#define CODES ((int)sizeof(kCode))
#ifdef __APPLE__
#define NUM_LOCK KMOD_NONE      /* there is none: the keypad always types */
#else
#define NUM_LOCK KMOD_NUM
#endif

/* The keys that type no letter */
static const struct { unsigned char scan, key; } kOther[] = {
    { SDL_SCANCODE_RETURN, GK_RETURN }, { SDL_SCANCODE_KP_ENTER, GK_ENTER },
    { SDL_SCANCODE_ESCAPE, GK_ESC }, { SDL_SCANCODE_BACKSPACE, GK_DELETE },
    { SDL_SCANCODE_TAB, GK_TAB }, { SDL_SCANCODE_LEFT, GK_LEFT },
    { SDL_SCANCODE_RIGHT, GK_RIGHT }, { SDL_SCANCODE_UP, GK_UP },
    { SDL_SCANCODE_DOWN, GK_DOWN }
};
#define OTHERS ((int)(sizeof(kOther) / sizeof(kOther[0])))

/* The key whose letter comes next, whether it is only being held, and what with it */
static unsigned char sTyping = GK_CODE_NONE, sAgain, sWith;

/* The right one of Shift, Control and Option is the left one, as a Mac tells it. */
static unsigned char Code_Of(int scan)
{
    int i;

    /* mull-ignore-next: cxx_le_to_lt, the last is the Command key, which no game sees */
    if (scan >= SDL_SCANCODE_RCTRL && scan <= SDL_SCANCODE_RGUI)
        scan -= SDL_SCANCODE_RCTRL - SDL_SCANCODE_LCTRL;
    /* mull-ignore-next: cxx_lt_to_le, the sanitizer stops */
    for (i = 0; scan && i < CODES; i++) if (kCode[i] == scan) return (unsigned char)i;
    return GK_CODE_NONE;
}

/* 1: no text will come with it, so the key itself is told. Not Shift and its like,
 * nor what is for the system alone, as the volume. */
static int Is_Mute(int scan, int mod, int option)
{
    if (scan >= SDL_SCANCODE_MUTE || scan == SDL_SCANCODE_CAPSLOCK) return 0;
    if (scan >= SDL_SCANCODE_KP_1 && scan <= SDL_SCANCODE_KP_PERIOD)
        return option || (mod & NUM_LOCK) != NUM_LOCK;
    return option || (scan >= SDL_SCANCODE_F1 && scan <= SDL_SCANCODE_NUMLOCKCLEAR)
        || (scan >= SDL_SCANCODE_APPLICATION && scan <= SDL_SCANCODE_F24 && scan != SDL_SCANCODE_KP_EQUALS);
}

static int At(GkEvent *out, short what, int x, int y)
{
    out->what = what;
    out->x = (short)x;
    out->y = (short)y;
    return 1;
}

static int Take_Key(GkEvent *out, const SDL_KeyboardEvent *e)
{
    SDL_Keycode key = e->keysym.sym;
    int mod = e->keysym.mod, i;

    if ((mod & (KMOD_CTRL | KMOD_GUI)) && key == SDLK_q) return At(out, GK_QUIT, 0, 0);
    if ((mod & KMOD_ALT) && key == SDLK_RETURN) {
        if (!sAgain) GkSdl_Whole_Screen();
        return 0;
    }
    out->what = GK_KEY;
    out->again = sAgain;
    out->code = Code_Of(e->keysym.scancode);
    for (i = 0; i < OTHERS; i++) {
        if (e->keysym.scancode != kOther[i].scan) continue;
        out->key = kOther[i].key;
        return 1;
    }
    sTyping = out->code;
    out->key = (unsigned char)(key == '`' ? GK_ESC : key <= '~' ? key : 0);   /* with these keys no text comes */
    return Is_Mute(e->keysym.scancode, mod, out->held & GK_OPTION);
}

static int Take_Text(GkEvent *out, const char *text)
{
    unsigned char c = (unsigned char)text[0];

    if (c < ' ' || (out->held & GK_OPTION)) return 0;
    out->what = GK_KEY;
    out->key = (unsigned char)(c == '`' ? GK_ESC : c <= '~' ? c : 0);
    out->code = sTyping;
    out->again = sAgain;
    return 1;
}

static unsigned char Held(int mod)
{
    return (unsigned char)(((mod & KMOD_SHIFT) ? GK_SHIFT : 0)
                           | ((mod & (KMOD_ALT | KMOD_CTRL)) ? GK_OPTION : 0));
}

/* A letter is two events of SDL, the key and what it types. In play neither
 * comes while the key is only being held. */
static int Take_Typed(GkEvent *out, const SDL_Event *e, int busy)
{
    if (e->type == SDL_KEYDOWN) {
        sAgain = (unsigned char)(e->key.repeat != 0);
        sWith = Held(e->key.keysym.mod);
    }
    out->held = sWith;
    if (sAgain && busy) return 0;
    return e->type == SDL_KEYDOWN ? Take_Key(out, &e->key) : Take_Text(out, e->text.text);
}

/* cppcheck-suppress-begin knownConditionTrueFalse ; At gives 1, always */
static int Take_Window(GkEvent *out, int what)
{
    GkSdl_Exposed();                    /* exposed, or larger; for the others once too often */
    if (what == SDL_WINDOWEVENT_FOCUS_LOST) return At(out, GK_AWAY, 0, 0);
    return what == SDL_WINDOWEVENT_FOCUS_GAINED && At(out, GK_BACK, 0, 0);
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
        return At(out, GK_QUIT, 0, 0);
    }
    return 0;
}
/* cppcheck-suppress-end knownConditionTrueFalse */

int GkInput_Next(GkEvent *out, int flags)
{
    static int began;           /* a pass that is not busy waits once */
    SDL_Event e;

    while (began || (flags & GK_BUSY) ? SDL_PollEvent(&e)
                                      : SDL_WaitEventTimeout(&e, 16)) {
        began = 1;
        SDL_zerop(out);
        out->held = Held(SDL_GetModState());
        out->when = GkTime_Ticks();
        if (Take(out, &e, flags)) return 1;
    }
    began = 0;
    return 0;
}

int GkInput_Waits(void)
{
    SDL_PumpEvents();                   /* mull-ignore: cxx_remove_void_call, leave-out: a test has no keyboard */
    return SDL_HasEvent(SDL_KEYDOWN) || SDL_HasEvent(SDL_MOUSEBUTTONDOWN);
}

/* SDL itself lets go of all keys when another program comes in front. */
void GkInput_Keys(GkKeys keys)
{
    const Uint8 *down = SDL_GetKeyboardState(NULL);
    int scan;

    SDL_memset(keys, 0, sizeof(GkKeys));
    /* mull-ignore-next: cxx_assign_const,cxx_le_to_lt, 0 is no key; the last no game sees */
    for (scan = 0; scan <= SDL_SCANCODE_RGUI; scan++) {
        const int code = down[scan] ? Code_Of(scan) : GK_CODE_NONE;

        if (code != GK_CODE_NONE) keys[code >> 3] |= (unsigned char)(1 << (code & 7));
    }
}

void GkInput_Meanwhile(void (*work)(void)) { (void)work; }

/* test_sdl.c -- The SDL platform without a screen or a loudspeaker: pixels
 * read back, events put in, a disk that is full. The environment (see
 * cmake/tests.cmake) says which picture. */
#define _GNU_SOURCE             /* RTLD_NEXT */
#include <SDL.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <unistd.h>
#include "events.h"
#include "gk_app.h"
#include "gk_data.h"
#include "gk_into.h"
#include "gk_file.h"
#include "gk_font.h"
#include "gk_sound.h"
#include "gk_time.h"
#include "open.h"

static GkPic sPic;
static int sPresents, sWaits, sLong;      /* the last wait, in ms */

/* Text goes through SDL's queue as a number: sdl2-compat, which a new Mac has for
 * SDL2, crashes when a program pushes text. */
static char sText[8][SDL_TEXTINPUTEVENT_TEXT_SIZE];
static int sTexts;

static int With_Text(int got, SDL_Event *e)
{
    int which;

    if (!got || e->type != SDL_USEREVENT) return got;
    which = e->user.code;
    SDL_zerop(e);
    e->type = SDL_TEXTINPUT;
    SDL_strlcpy(e->text.text, sText[which], sizeof(e->text.text));
    return got;
}

/* Some of SDL's calls lead through here, as the program comes before the
 * library: what a player sees and hears of them no other call tells. */
void SDL_RenderPresent(SDL_Renderer *r)
{
    void (*real)(SDL_Renderer *);

    *(void **)&real = dlsym(RTLD_NEXT, "SDL_RenderPresent");
    sPresents++;
    real(r);
}

int SDL_PollEvent(SDL_Event *e)
{
    int (*real)(SDL_Event *);

    *(void **)&real = dlsym(RTLD_NEXT, "SDL_PollEvent");
    return With_Text(real(e), e);
}

int SDL_WaitEventTimeout(SDL_Event *e, int ms)
{
    int (*real)(SDL_Event *, int);

    *(void **)&real = dlsym(RTLD_NEXT, "SDL_WaitEventTimeout");
    CHECK(ms > 0 && ms <= 17);          /* a tick, not for ever */
    sWaits++;
    sLong = ms;
    return With_Text(real(e, ms), e);
}

static char sSaid[200], sOver[20];      /* what the box says, and its title */

int SDL_ShowSimpleMessageBox(Uint32 kind, const char *title, const char *line, SDL_Window *w)
{
    CHECK(kind == SDL_MESSAGEBOX_INFORMATION && (title[0] != 0) == (w != NULL));
    SDL_strlcpy(sOver, title, sizeof(sOver));
    SDL_strlcpy(sSaid, line, sizeof(sSaid));
    return 0;
}

/* A save is on the disk itself before it takes the old one's place. */
static int sSynced, sNoSync;
static int sFolder;                     /* as fsync got it: closed again? */
static int sFolders, sNoFolder;         /* its folder too, once the name is in it; or errno */
static off_t sOnDisk;

int fsync(int f)
{
    struct stat s;

    CHECK(fstat(f, &s) == 0);
    if (S_ISDIR(s.st_mode)) {
        CHECK(!sSynced);                /* after the rename */
        sFolders++;
        sFolder = f;
        errno = sNoFolder;
        return sNoFolder ? -1 : 0;
    }
    sOnDisk = s.st_size;
    sSynced = !sNoSync;
    return sSynced - 1;
}

int rename(const char *from, const char *to)
{
    int (*real)(const char *, const char *);
    struct stat s;

    *(void **)&real = dlsym(RTLD_NEXT, "rename");
    CHECK(sSynced && stat(from, &s) == 0 && s.st_size == sOnDisk);      /* all of it */
    sSynced = 0;
    return real(from, to);
}

static int sLogged;

static void SDLCALL Log(void *n, int category, SDL_LogPriority p, const char *line)
{
    (void)category;
    (void)p;
    *(int *)n += !strcmp(line, GkScreen_Why());
}

/* ---- Screen ---- */

/* SDL numbers its windows, the second one of a program too. */
static SDL_Window *Ours(void)
{
    SDL_Window *w = NULL;
    Uint32 i;

    for (i = 1; i < 30 && !w; i++) w = SDL_GetWindowFromID(i);
    return w;
}

static int Dot(const GkPic *p, int x, int y)
{
    const unsigned char *row = p->bits + (long)y * p->rowBytes;

    return p->deep ? row[x] : row[x >> 3] >> (7 - (x & 7)) & 1;
}

/* The window's pixels are the picture's, in its colours. */
static int Seen(void)
{
    static Uint32 got[480][640];
    SDL_Renderer *r = SDL_GetRenderer(Ours());
    int x, y, bad = 0;

    if (SDL_RenderReadPixels(r, NULL, SDL_PIXELFORMAT_ARGB8888, got,
                             (int)sizeof(got[0])) != 0) return 0;
    for (y = 0; y < sPic.h; y++)
        for (x = 0; x < sPic.w; x++) {
            int c = Dot(&sPic, x, y);
            Uint32 want = !sPic.deep ? (c ? 0 : 0xFFFFFF)
                : (Uint32)(sColours[c][0] << 16 | sColours[c][1] << 8 | sColours[c][2]);

            bad += got[y][x] != (want | 0xFF000000U);           /* nothing shines through */
        }
    return bad == 0;
}

static void Screen(void)
{
    CHECK(Open(1, &sPic));
    CHECK(sPic.deep == !!strcmp(SDL_getenv("GAMEKIT_SCREEN"), "se"));
    CHECK(sPic.rowBytes == (sPic.deep ? 640 : 64));
    CHECK(sPic.w == (sPic.deep ? 640 : 512) && sPic.h == (sPic.deep ? 480 : 320));
    CHECK(!GkScreen_Direct() && !GkScreen_Covered());
    GkPic_Fill(&sPic, 0, 0, sPic.w, sPic.h, GK_WHITE);
    GkScreen_Touched(0, 0, sPic.w, sPic.h);
    GkScreen_Show();
    CHECK(Seen());
    GkPic_Fill(&sPic, 33, 50, 100, 20, GK_BLACK);
    GkFont_Text(&sPic, 40, 52, "Hello", GK_WHITE, GK_NO_PAPER, 2);
    CHECK(!Seen());
    GkScreen_Show();                    /* nobody said it was touched */
    CHECK(!Seen());
    GkScreen_Touched(33, 50, 100, 20);
    GkScreen_Show();
    CHECK(Seen());
}

/* A part of another picture is in the window at once, and nothing beside it changed. */
static void Shown_From(void)
{
    static unsigned char bits[90 * 704], was[480 * 640];
    static const GkArea to = { 64, 50, 32, 20 };
    const size_t all = (size_t)sPic.h * (size_t)sPic.rowBytes;
    GkPic from;
    int x, y, bad = 0;

    for (x = 0; x < (int)sizeof(bits); x++) bits[x] = (unsigned char)Roll(256);
    from = sPic;
    from.bits = bits;
    from.w = 704;
    from.h = 90;
    from.rowBytes = (short)(sPic.deep ? 704 : 88);
    memcpy(was, sPic.bits, all);
    GkScreen_Show_From(&from, 48, 7, &to);
    CHECK(Seen());
    GkPic_Fill(&sPic, 300, 200, 8, 8, GK_BLACK);
    GkPic_Fill(&sPic, 308, 200, 8, 8, GK_WHITE);
    GkScreen_Touched(300, 200, 16, 8);
    GkScreen_Show_From(&from, 48, 7, &to);
    CHECK(!Seen());                     /* the game has yet to show what it drew */
    GkScreen_Show();
    CHECK(Seen());
    for (y = 200; y < 208; y++) memcpy(sPic.bits + y * sPic.rowBytes, was + y * sPic.rowBytes, (size_t)sPic.rowBytes);
    GkScreen_Touched(300, 200, 16, 8);
    for (y = 0; y < 20; y++)
        for (x = 0; x < 32; x++) bad += Dot(&sPic, 64 + x, 50 + y) != Dot(&from, 48 + x, 7 + y);
    GkPic_Fill(&sPic, 64, 50, 32, 20, GK_WHITE);
    for (y = 0; y < 20; y++) memset(was + (50 + y) * sPic.rowBytes + (sPic.deep ? 64 : 8), sPic.bits[50 * sPic.rowBytes + (sPic.deep ? 64 : 8)], sPic.deep ? 32 : 4);
    CHECK(!bad && !memcmp(was, sPic.bits, all));
    GkScreen_Touched(64, 50, 32, 20);
    GkScreen_Show();
    CHECK(Seen());
}

/* The numbers stay, all of them are shown in the new colours. */
static void Other_Colours(void)
{
    unsigned char was[256][3];
    int i;

    memcpy(was, sColours, sizeof(was));
    for (i = 0; i < 256; i++) sColours[i][2] = (unsigned char)(255 - was[i][2]);
    GkScreen_Colours((const unsigned char (*)[3])sColours);
    if (sPic.deep) CHECK(!Seen());
    GkScreen_Show();
    CHECK(Seen());
    memcpy(sColours, was, sizeof(was));
    GkScreen_Colours((const unsigned char (*)[3])sColours);
    GkScreen_Show();
    CHECK(Seen());
}

/* A dot that was drawn, and nobody said so; and at first nothing is there to show. */
static int Untouched_Is_Shown(void)
{
    int before, after, shown = sPresents;

    GkScreen_Show();
    CHECK(sPresents == shown);
    GkPic_Fill(&sPic, 0, 0, sPic.w, sPic.h, GK_WHITE);
    GkScreen_Touched(0, 0, sPic.w, sPic.h);
    GkScreen_Show();
    CHECK(sPresents == shown + 1);
    GkPic_Fill(&sPic, 0, 0, 16, 16, GK_BLACK);
    before = Seen();
    GkScreen_Show();
    after = Seen();
    return before || after;
}

/* A game without colours has the small picture, whatever the screen. */
static void No_Colours(void)
{
    static unsigned char red[256][3];
    GkScreenAsk ask;

    red[GK_WHITE][0] = red[GK_BLACK][0] = 255;  /* they stay with the large one */
    GkScreen_Colours((const unsigned char (*)[3])red);
    GkScreen_Touched(0, 0, sPic.w, sPic.h);     /* of the large one: more than the small one has */
    GkScreen_Close();
    ask.title = "Test";
    ask.colours = NULL;
    ask.direct = 0;
    CHECK(GkScreen_Open(&ask, &sPic));
    CHECK(!sPic.deep && sPic.w == GK_SMALL_W && sPic.h == GK_SMALL_H);
    CHECK(!Untouched_Is_Shown());
    GkScreen_Touched(0, 0, 16, 16);
    GkScreen_Show();
    CHECK(Seen());                              /* and is black */
    GkScreen_Close();
    CHECK(Open(0, &sPic));
    GkScreen_Touched(0, 0, sPic.w, sPic.h);
    GkScreen_Show();
    CHECK(Seen());
}

static void Window_And_Pointer(void)
{
    SDL_Window *w = Ours();

    CHECK(GkScreen_Pointer(0) == 1);
    CHECK(SDL_ShowCursor(SDL_QUERY) == SDL_DISABLE);
    CHECK(GkScreen_Pointer(1) == 0);
    CHECK(SDL_ShowCursor(SDL_QUERY) == SDL_ENABLE);
    SDL_HideWindow(w);
    CHECK(GkScreen_Covered());
    SDL_ShowWindow(w);
    CHECK(!GkScreen_Covered());
    SDL_RaiseWindow(w);
    GkApp_Say("The game\r2026");
    CHECK(!strcmp(sSaid, "The game\n2026") && !strcmp(sOver, "Test"));
}

/* ---- Input ---- */

/* SDL ends a pass where the last one ended: what came since is in the next. */
static int Next(GkEvent *e, int flags)
{
    return Take_One(e, flags) || Take_One(e, flags);
}

static void Push_Key(SDL_Scancode scan, int mod, int repeat)
{
    SDL_Event e;

    SDL_zero(e);
    e.type = SDL_KEYDOWN;
    e.key.keysym.scancode = scan;
    e.key.keysym.sym = SDL_GetKeyFromScancode(scan);
    e.key.keysym.mod = (Uint16)mod;
    e.key.repeat = (Uint8)repeat;
    SDL_SetModState((SDL_Keymod)mod);
    SDL_PushEvent(&e);
}

/* With Option no text comes: the key says which letter it is. */
static void Push_Letter(int letter, int mod)
{
    SDL_Event e;

    SDL_zero(e);
    e.type = SDL_KEYDOWN;
    e.key.keysym.scancode = SDL_SCANCODE_SPACE;
    e.key.keysym.sym = letter;
    e.key.keysym.mod = (Uint16)mod;
    SDL_SetModState((SDL_Keymod)mod);
    SDL_PushEvent(&e);
}

static void Push_Text(const char *text)
{
    SDL_Event e;

    SDL_zero(e);
    e.type = SDL_USEREVENT;
    e.user.code = sTexts;
    SDL_strlcpy(sText[sTexts], text, sizeof(sText[0]));
    sTexts = (sTexts + 1) % 8;
    SDL_PushEvent(&e);
}

static void Push_Button(Uint32 type, int button, int x, int y)
{
    SDL_Event e;

    SDL_zero(e);
    e.type = type;
    e.button.windowID = SDL_GetWindowID(Ours());
    e.button.button = (Uint8)button;
    e.button.x = x;
    e.button.y = y;
    SDL_PushEvent(&e);
}

/* A letter held down: twice more, and in play not at all. */
static void Held_Letter(void)
{
    static const int kFlags[3] = { 0, 0, GK_BUSY };
    GkEvent e;
    int i;

    Push_Key(SDL_SCANCODE_P, 0, 0);
    Push_Text("p");
    CHECK(Next(&e, GK_BUSY) && e.key == 'p' && !e.again);
    for (i = 0; i < 3; i++) {
        Push_Key(SDL_SCANCODE_P, 0, 1);
        Push_Text("p");
        Push_Key(SDL_SCANCODE_LEFT, 0, 1);
        if (kFlags[i] == 0) {
            CHECK(Next(&e, 0) && e.key == 'p' && e.code == 0x23 && e.again);
            CHECK(Next(&e, 0) && e.key == GK_LEFT && e.again);
        }
        CHECK(!Next(&e, kFlags[i]));
    }
    Push_Key(SDL_SCANCODE_P, 0, 0);
    Push_Text("p");
    CHECK(Next(&e, GK_BUSY) && e.key == 'p' && !e.again);
}

/* Shift and Option are those of when the key went down, not of when it is asked for. */
static void Held_Then(void)
{
    static const int kMod[2] = { KMOD_LSHIFT, KMOD_LALT };
    static const int kHeld[2] = { GK_SHIFT, GK_OPTION };
    GkEvent e;
    int i;

    for (i = 0; i < 2; i++) {
        Push_Key(SDL_SCANCODE_LEFT, kMod[i], 0);
        Push_Key(SDL_SCANCODE_RIGHT, 0, 0);
        CHECK(Next(&e, GK_BUSY) && e.key == GK_LEFT && e.held == kHeld[i]);
        CHECK(Next(&e, GK_BUSY) && e.key == GK_RIGHT && e.held == 0);
    }
    Push_Key(SDL_SCANCODE_P, KMOD_LSHIFT, 0);
    Push_Text("P");
    SDL_SetModState(KMOD_LALT);         /* Option came after the letter */
    CHECK(Next(&e, GK_BUSY) && e.key == 'P' && e.held == GK_SHIFT);
    SDL_SetModState(KMOD_NONE);
    Push_Letter('`', KMOD_LALT);
    CHECK(Next(&e, GK_BUSY) && e.key == GK_ESC && e.held == GK_OPTION);
    SDL_SetModState(KMOD_NONE);
}

/* Something is there, before it is asked for. */
static void In_Line(void)
{
    GkEvent e;

    while (Next(&e, GK_BUSY)) {}
    CHECK(!GkInput_Waits());
    Push_Key(SDL_SCANCODE_LEFT, 0, 0);
    CHECK(GkInput_Waits() && GkInput_Waits() && Next(&e, GK_BUSY) && !GkInput_Waits());
    Push_Button(SDL_MOUSEBUTTONUP, SDL_BUTTON_LEFT, 1, 1);
    CHECK(!GkInput_Waits());
    Push_Button(SDL_MOUSEBUTTONDOWN, SDL_BUTTON_LEFT, 1, 1);
    CHECK(GkInput_Waits());
    while (Next(&e, GK_BUSY)) {}
}

/* A pass of a game that is not busy waits once, and only when nothing is there. */
static void Waits(void)
{
    GkEvent e;

    while (Next(&e, GK_BUSY)) {}
    sWaits = 0;
    CHECK(!Take_One(&e, GK_BUSY) && sWaits == 1 && sLong == 1);
    CHECK(!Take_One(&e, 0) && sWaits == 2 && sLong == 16);
    CHECK(!Take_One(&e, GK_BUSY) && sWaits == 3 && sLong == 1);
    Push_Key(SDL_SCANCODE_TAB, 0, 0);
    Push_Key(SDL_SCANCODE_TAB, 0, 0);
    CHECK(Take_One(&e, 0) && Take_One(&e, 0) && !Take_One(&e, 0));
    CHECK(sWaits == 4);
}

/* Every letter and digit has the code it has on a Mac. */
static void Codes(void)
{
    Uint8 *down = (Uint8 *)(size_t)SDL_GetKeyboardState(NULL);
    GkEvent e;
    GkKeys keys;
    int i, k, on;

    for (i = 0; i < 36; i++) {
        const char name[2] = { (char)(i < 26 ? 'A' + i : '0' + i - 26), 0 };
        SDL_Scancode scan = SDL_GetScancodeFromName(name);

        Push_Key(scan, KMOD_LALT, 0);
        CHECK(Next(&e, GK_BUSY) && e.code == kCodeOf[i]);
        down[scan] = 1;
        GkInput_Keys(keys);
        for (k = on = 0; k < 128; k++) on += GK_IS_DOWN(keys, k);
        CHECK(on == 1 && GK_IS_DOWN(keys, kCodeOf[i]));
        down[scan] = 0;
    }
    while (Next(&e, GK_BUSY)) {}
    SDL_SetModState(KMOD_NONE);
}

/* The next is a key, and this one */
static int Key(int key, int code)
{
    GkEvent e;

    return Next(&e, GK_BUSY) && e.what == GK_KEY && e.key == key
        && e.code == code;
}

static int None(int flags)
{
    GkEvent e;

    return !Next(&e, flags);
}

static int Whole(void)
{
    return (SDL_GetWindowFlags(Ours()) & SDL_WINDOW_FULLSCREEN) != 0;
}

/* Those that are the platform's, and those that only look like them */
static void Own_Keys(void)
{
    Push_Key(SDL_SCANCODE_RETURN, KMOD_LALT, 0);
    CHECK(None(GK_BUSY) && Whole());
    Push_Key(SDL_SCANCODE_RETURN, KMOD_LALT, 1);
    CHECK(None(GK_BUSY) && Whole());
    Push_Key(SDL_SCANCODE_RETURN, KMOD_LALT, 0);
    CHECK(None(GK_BUSY) && !Whole());
    Push_Key(SDL_SCANCODE_Q, 0, 0);
    Push_Text("q");
    CHECK(Key('q', 0x0C));
    Push_Key(SDL_SCANCODE_SPACE, KMOD_LCTRL, 0);
    CHECK(Key(' ', GK_CODE_SPACE));
    Push_Key(SDL_SCANCODE_SPACE, 0, 0);
    Push_Text(" ");
    CHECK(Key(' ', GK_CODE_SPACE));
    Push_Text("~");
    CHECK(Key('~', GK_CODE_SPACE));
    Push_Letter('~', KMOD_LALT);
    CHECK(Key('~', GK_CODE_SPACE));
    Push_Letter(0xE9, KMOD_LALT);
    CHECK(Key(0, GK_CODE_SPACE));
    Push_Key(SDL_SCANCODE_LALT, KMOD_LALT, 0);
    CHECK(None(GK_BUSY));
    SDL_SetModState(KMOD_NONE);
}

static void Keys(void)
{
    GkEvent e;
    unsigned long from = GkTime_Ticks();

    while (Next(&e, GK_BUSY)) {}
    Push_Key(SDL_SCANCODE_A, 0, 0);
    Push_Text("a");
    CHECK(Key('a', 0x00));
    Push_Key(SDL_SCANCODE_P, KMOD_LSHIFT, 0);
    Push_Text("P");
    CHECK(Next(&e, GK_BUSY) && e.key == 'P' && e.held == GK_SHIFT);
    CHECK(!e.again && GkTime_Ticks() - e.when <= GkTime_Ticks() - from);
    Push_Key(SDL_SCANCODE_LEFT, 0, 0);
    CHECK(Next(&e, GK_BUSY) && e.key == GK_LEFT && !e.again);
    Push_Key(SDL_SCANCODE_DOWN, 0, 0);
    CHECK(Next(&e, GK_BUSY) && e.key == GK_DOWN && e.code == GK_CODE_DOWN && !e.again);
    Push_Key(SDL_SCANCODE_RETURN, 0, 0);
    CHECK(Key(GK_RETURN, 0x24));
}

static void Mute_Keys(void)
{
    static const struct { SDL_Scancode scan; int code; } kNone[] = {    /* no letter, no text */
        { SDL_SCANCODE_KP_1, 0x53 }, { SDL_SCANCODE_KP_0, 0x52 }, { SDL_SCANCODE_KP_PERIOD, 0x41 },
        { SDL_SCANCODE_NUMLOCKCLEAR, 0x47 }, { SDL_SCANCODE_PRINTSCREEN, GK_CODE_NONE },
        { SDL_SCANCODE_SCROLLLOCK, GK_CODE_NONE }, { SDL_SCANCODE_PAUSE, GK_CODE_NONE },
        { SDL_SCANCODE_HOME, 0x73 }, { SDL_SCANCODE_F1, 0x7A }, { SDL_SCANCODE_F12, 0x6F },
        { SDL_SCANCODE_F13, 0x69 }, { SDL_SCANCODE_F16, GK_CODE_NONE },
        { SDL_SCANCODE_F24, GK_CODE_NONE }, { SDL_SCANCODE_APPLICATION, GK_CODE_NONE }
    };
    int i;

    for (i = 0; i < (int)(sizeof(kNone) / sizeof(kNone[0])); i++) {
        Push_Key(kNone[i].scan, 0, 0);
#ifdef __APPLE__
        if (kNone[i].scan >= SDL_SCANCODE_KP_1 && kNone[i].scan <= SDL_SCANCODE_KP_PERIOD) {
            CHECK(None(GK_BUSY));       /* a Mac's keypad always types: it waits for the text */
            continue;
        }
#endif
        CHECK(Key(0, kNone[i].code) && None(GK_BUSY));
    }
    Push_Key(SDL_SCANCODE_KP_7, KMOD_NUM | KMOD_LCTRL, 0);      /* no text comes with it */
    CHECK(Key(0, 0x59) && None(GK_BUSY));
    SDL_SetModState(KMOD_NONE);
    for (i = 0; i < 8; i++) {                   /* they do something else than being a key */
        Push_Key((SDL_Scancode)(SDL_SCANCODE_LCTRL + i), KMOD_LCTRL, 0);
        CHECK(None(GK_BUSY));
    }
    Push_Key(SDL_SCANCODE_CAPSLOCK, KMOD_LCTRL, 0);
    Push_Key(SDL_SCANCODE_MUTE, KMOD_LCTRL, 0);
    Push_Key(SDL_SCANCODE_VOLUMEUP, 0, 0);
    CHECK(None(GK_BUSY));
    SDL_SetModState(KMOD_NONE);
}

static void More_Keys(void)
{
    GkEvent e;

    Push_Text("`");
    CHECK(Next(&e, GK_BUSY) && e.key == GK_ESC);
    Push_Key(SDL_SCANCODE_E, 0, 0);
    Push_Text("\xC3\xA9");               /* an accent: a key, and no letter */
    CHECK(Key(0, 0x0E) && None(GK_BUSY));
    Push_Key(SDL_SCANCODE_F5, 0, 0);    /* the first and the last such code but the arrows */
    CHECK(Key(0, 0x60) && None(GK_BUSY));
    Push_Key(SDL_SCANCODE_F1, 0, 0);
    CHECK(Key(0, 0x7A) && None(GK_BUSY));
    Push_Key(SDL_SCANCODE_F1, KMOD_LALT, 0);
    CHECK(Key(0, 0x7A));
    SDL_SetModState(KMOD_NONE);
    Push_Key(SDL_SCANCODE_KP_PLUS, 0, 0);
    Push_Text("+");
    CHECK(Key('+', 0x45) && None(GK_BUSY));
    Push_Key(SDL_SCANCODE_KP_EQUALS, 0, 0);
    Push_Text("=");
    CHECK(Key('=', 0x51) && None(GK_BUSY));
    Push_Key(SDL_SCANCODE_KP_9, KMOD_NUM, 0);   /* it types, and that comes by itself */
    Push_Text("9");
    CHECK(Key('9', 0x5C) && None(GK_BUSY));
    Push_Key(SDL_SCANCODE_5, KMOD_LCTRL, 0);
    CHECK(Next(&e, GK_BUSY) && e.key == '5' && e.code == 23
          && e.held == GK_OPTION);
    Push_Key(SDL_SCANCODE_Q, KMOD_LCTRL, 0);
    CHECK(Next(&e, GK_BUSY) && e.what == GK_QUIT);
    Push_Key(SDL_SCANCODE_LSHIFT, 0, 0);
    CHECK(None(GK_BUSY));
    Push_Key(SDL_SCANCODE_TAB, 0, 0);
    CHECK(Next(&e, 0) && e.key == GK_TAB);
}

static void Mouse(void)
{
    SDL_Event move;
    GkEvent e;

    SDL_zero(move);
    move.type = SDL_MOUSEMOTION;
    move.motion.x = 7;
    move.motion.y = 9;
    SDL_PushEvent(&move);
    CHECK(None(GK_BUSY));
    SDL_PushEvent(&move);
    CHECK(Next(&e, GK_BUSY | GK_MOUSE) && e.what == GK_MOVE && e.x == 7 && e.y == 9);
    Push_Button(SDL_MOUSEBUTTONDOWN, SDL_BUTTON_RIGHT, 1, 1);
    CHECK(None(GK_BUSY | GK_MOUSE));
    Push_Button(SDL_MOUSEBUTTONDOWN, SDL_BUTTON_LEFT, 100, 50);
    CHECK(Next(&e, GK_BUSY) && e.what == GK_PRESS && e.x == 100 && e.y == 50 && !e.held);
    SDL_SetModState(KMOD_LSHIFT);
    Push_Button(SDL_MOUSEBUTTONDOWN, SDL_BUTTON_LEFT, 100, 50);
    CHECK(Next(&e, GK_BUSY) && e.what == GK_PRESS && e.held == GK_SHIFT);
    SDL_SetModState(KMOD_NONE);
    Push_Button(SDL_MOUSEBUTTONUP, SDL_BUTTON_LEFT, 101, 51);
    CHECK(Next(&e, GK_BUSY | GK_MOUSE) && e.what == GK_RELEASE && e.x == 101);
    Push_Button(SDL_MOUSEBUTTONUP, SDL_BUTTON_LEFT, 101, 51);
    CHECK(None(GK_BUSY));
}

static void Window(void)
{
    SDL_Renderer *r = SDL_GetRenderer(Ours());
    SDL_Event push;
    GkEvent e;

    SDL_SetRenderDrawColor(r, 1, 2, 3, 255);
    SDL_RenderClear(r);
    CHECK(!Seen());
    SDL_zero(push);
    push.type = SDL_WINDOWEVENT;
    push.window.windowID = SDL_GetWindowID(Ours());
    push.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    SDL_PushEvent(&push);
    push.window.event = SDL_WINDOWEVENT_EXPOSED;
    SDL_PushEvent(&push);
    push.window.event = SDL_WINDOWEVENT_FOCUS_GAINED;
    SDL_PushEvent(&push);
    CHECK(Next(&e, GK_BUSY) && e.what == GK_AWAY);
    CHECK(Next(&e, GK_BUSY) && e.what == GK_BACK);
    CHECK(Seen());                      /* drawn again by itself */
    push.type = SDL_QUIT;
    SDL_PushEvent(&push);
    CHECK(Next(&e, GK_BUSY) && e.what == GK_QUIT);
}

static void Held(void)
{
    GkKeys keys;
    Uint8 *down = (Uint8 *)(size_t)SDL_GetKeyboardState(NULL);

    GkInput_Keys(keys);
    CHECK(!GK_IS_DOWN(keys, GK_CODE_LEFT) && !GK_IS_DOWN(keys, GK_CODE_SPACE));
    down[SDL_SCANCODE_LEFT] = down[SDL_SCANCODE_SPACE] = down[SDL_SCANCODE_W] = 1;
    GkInput_Keys(keys);
    CHECK(GK_IS_DOWN(keys, GK_CODE_LEFT) && GK_IS_DOWN(keys, GK_CODE_SPACE));
    CHECK(GK_IS_DOWN(keys, 0x0D) && !GK_IS_DOWN(keys, GK_CODE_RIGHT));
    CHECK(!GK_IS_DOWN(keys, 0));
    down[SDL_SCANCODE_A] = 1;
    GkInput_Keys(keys);
    CHECK(GK_IS_DOWN(keys, 0));
    down[SDL_SCANCODE_A] = 0;
    down[SDL_SCANCODE_LEFT] = down[SDL_SCANCODE_SPACE] = down[SDL_SCANCODE_W] = 0;
}

/* In a window of twice the size and 100 more across, the picture is twice as
 * large in the middle, black on both sides, and a click is where it was made. */
static void Resized(void)
{
    static Uint32 got[640 * 2 * 480];
    SDL_Window *w = Ours();
    SDL_Renderer *r = SDL_GetRenderer(w);
    int wide = sPic.w * 2 + 100;
    SDL_Rect strip;
    GkEvent e;

    SDL_SetWindowSize(w, wide, sPic.h * 2);
    while (Next(&e, GK_BUSY)) {}
    Push_Button(SDL_MOUSEBUTTONDOWN, SDL_BUTTON_LEFT, 50 + 2 * 30, 2 * 40);
    CHECK(Next(&e, GK_BUSY) && e.x == 30 && e.y == 40);
    GkPic_Fill(&sPic, 0, 0, sPic.w, sPic.h, GK_WHITE);
    GkScreen_Touched(0, 0, sPic.w, sPic.h);
    SDL_SetRenderDrawColor(r, 1, 200, 3, 255);
    SDL_RenderClear(r);
    GkScreen_Show();
    SDL_RenderSetLogicalSize(r, 0, 0);
    strip.x = 0;
    strip.y = 100;
    strip.w = wide;
    strip.h = 1;
    CHECK(SDL_RenderReadPixels(r, &strip, SDL_PIXELFORMAT_ARGB8888, got, wide * 4) == 0);
    CHECK((got[0] & 0xFFFFFF) == 0 && (got[49] & 0xFFFFFF) == 0);
    CHECK((got[51] & 0xFFFFFF) != 0 && (got[wide - 52] & 0xFFFFFF) != 0);
    CHECK((got[wide - 49] & 0xFFFFFF) == 0 && (got[wide - 1] & 0xFFFFFF) == 0);
    SDL_RenderSetLogicalSize(r, sPic.w, sPic.h);
    SDL_SetWindowSize(w, sPic.w * 3 / 2, sPic.h * 3 / 2);       /* no half dots: once */
    while (Next(&e, GK_BUSY)) {}
    Push_Button(SDL_MOUSEBUTTONDOWN, SDL_BUTTON_LEFT, sPic.w / 4 + 30, sPic.h / 4 + 40);
    CHECK(Next(&e, GK_BUSY) && e.x == 30 && e.y == 40);
    SDL_SetWindowSize(w, sPic.w, sPic.h);
    while (Next(&e, GK_BUSY)) {}
}

/* ---- Files and sound ---- */

/* What an earlier run left, one with a mutant perhaps */
static void Tidy_Up(void)
{
    static const char *const kLeft[] = { "None", "Settings", "Settings.new", "Folder.new", "A name that has 27 letters", "A name that has 27 letters," };
    char path[300];
    int i;

    for (i = 0; i < 6; i++) {
        SDL_snprintf(path, sizeof(path), "%s/%s", SDL_getenv("GAMEKIT_SAVES"), kLeft[i]);
        remove(path);
    }
}

static void Files(void)
{
    char b[8];

    Tidy_Up();
    CHECK(!GkFile_Write("Early", "a", 1) && GkFile_Read("Early", b, 8) == 0);
    GkFile_Open("GameKit test", GK_TYPE('G', 'K', 't', 's'));
    CHECK(GkFile_Read("None", b, 8) == 0);
    CHECK(GkFile_Write("Settings", "abcdef", 6));
    CHECK(GkFile_Write("Settings", "xyz", 3));
    CHECK(GkFile_Read("Settings", b, 8) == 3 && !memcmp(b, "xyz", 3));
    CHECK(GkFile_Read("Settings", b, 2) == 2);
    CHECK(GkFile_Read("None", b, 8) == 0);
    CHECK(GkFile_Write("A name that has 27 letters", "1", 1) && GkFile_Write("A name that has 27 letters, and more", "22", 2));
    CHECK(GkFile_Write("A name that has 27 letters,", "333", 3));
    CHECK(GkFile_Read("A name that has 27 letters, another", b, 8) == 3 && GkFile_Read("A name that has 27 letters", b, 8) == 1);
    sNoSync = 1;
    sFolders = 0;
    CHECK(!GkFile_Write("Settings", "lost", 4) && GkFile_Read("Settings", b, 8) == 3 && !sFolders);
    sNoSync = 0;
    CHECK(GkFile_Write("Settings", "xyz", 3) && sFolders == 1 && fcntl(sFolder, F_GETFD) == -1);
    sNoFolder = EINVAL;                 /* this disk knows no such thing */
    CHECK(GkFile_Write("Settings", "xyz", 3));
    sNoFolder = EIO;
    CHECK(!GkFile_Write("Settings", "xyz", 3));
    sNoFolder = 0;
}

/* It is written beside the old one, never into it. */
static void Beside(void)
{
    char path[300], b[8];

    SDL_snprintf(path, sizeof(path), "%s/Settings.new", SDL_getenv("GAMEKIT_SAVES"));
    mkdir(path, 0700);                  /* no file can be there */
    CHECK(!GkFile_Write("Settings", "12345", 5));
    CHECK(GkFile_Read("Settings", b, 8) == 3 && !memcmp(b, "xyz", 3));
    rmdir(path);
}

/* A file that cannot take its place leaves nothing behind. */
static void No_File(void)
{
    char path[300], b[8];

    SDL_snprintf(path, sizeof(path), "%s/Folder", SDL_getenv("GAMEKIT_SAVES"));
    mkdir(path, 0700);
    CHECK(!GkFile_Write("Folder", "abc", 3));
    CHECK(GkFile_Read("Folder.new", b, 8) == 0);
}

/* Without GAMEKIT_SAVES, where the system keeps such things. On a Mac that is
 * always the user's own Library: a test has no business there. */
static void Files_At_Home(void)
{
    char b[8];

    if (strcmp(SDL_GetPlatform(), "Linux")) return;
    setenv("XDG_DATA_HOME", SDL_getenv("GAMEKIT_SAVES"), 1);
    unsetenv("GAMEKIT_SAVES");
    GkFile_Open("GameKit test", 0);
    CHECK(GkFile_Read("Settings", b, 8) != 3 || memcmp(b, "xyz", 3));
    CHECK(GkFile_Write("Settings", "home", 4));
    CHECK(GkFile_Read("Settings", b, 8) == 4);
}

/* A write that the disk cuts short leaves the file as it was; and nothing
 * stays open. */
static void Full_Disk(void)
{
    static char much[100000];
    struct rlimit was, now;
    char b[8];
    int i;

    getrlimit(RLIMIT_FSIZE, &was);
    now = was;
    signal(SIGXFSZ, SIG_IGN);
    now.rlim_cur = 2;                   /* bytes a file */
    setrlimit(RLIMIT_FSIZE, &now);
    CHECK(!GkFile_Write("Settings", "abc", 3));
    CHECK(!GkFile_Write("Settings", much, (long)sizeof(much)));
    setrlimit(RLIMIT_FSIZE, &was);
    CHECK(GkFile_Read("Settings", b, 8) == 3 && !memcmp(b, "xyz", 3));
    getrlimit(RLIMIT_NOFILE, &was);
    now = was;
    now.rlim_cur = 50;
    setrlimit(RLIMIT_NOFILE, &now);
    CHECK(GkFile_Text("text", "a", 1, 1));
    for (i = 0; i < 100; i++) (void)GkFile_Read("Settings", b, 8);
    for (i = 0; i < 100; i++) (void)GkFile_Text("text", "a", 1, 0);
    CHECK(GkFile_Read("Settings", b, 8) == 3);
    setrlimit(RLIMIT_NOFILE, &was);
}

/* All keys that a Mac's keyboard has more than letters: on the keypad and the
 * right hand's Shift. One that no Mac has is not A. */
static void Other_Keys(void)
{
    static const struct { short scan, code; } kKey[] = {
        { SDL_SCANCODE_KP_0, 0x52 }, { SDL_SCANCODE_KP_7, 0x59 }, { SDL_SCANCODE_KP_8, 0x5B },
        { SDL_SCANCODE_KP_9, 0x5C }, { SDL_SCANCODE_KP_PLUS, 0x45 }, { SDL_SCANCODE_KP_ENTER, 0x4C },
        { SDL_SCANCODE_KP_MINUS, 0x4E }, { SDL_SCANCODE_KP_MULTIPLY, 0x43 },
        { SDL_SCANCODE_KP_PERIOD, 0x41 }, { SDL_SCANCODE_F5, 0x60 }, { SDL_SCANCODE_F15, 0x71 },
        { SDL_SCANCODE_F1, 0x7A }, { SDL_SCANCODE_LEFT, GK_CODE_LEFT }, { SDL_SCANCODE_UP, GK_CODE_UP },
        { SDL_SCANCODE_LSHIFT, 0x38 }, { SDL_SCANCODE_RSHIFT, 0x38 }, { SDL_SCANCODE_RALT, 0x3A },
        { SDL_SCANCODE_RCTRL, 0x3B }, { SDL_SCANCODE_LCTRL, 0x3B }
    };
    Uint8 *down = (Uint8 *)(size_t)SDL_GetKeyboardState(NULL);
    GkEvent e;
    GkKeys keys;
    int i, k, on;

    for (i = 0; i < (int)(sizeof(kKey) / sizeof(kKey[0])); i++) {
        down[kKey[i].scan] = 1;
        GkInput_Keys(keys);
        for (k = on = 0; k < 128; k++) on += GK_IS_DOWN(keys, k);
        CHECK(on == 1 && GK_IS_DOWN(keys, kKey[i].code));
        down[kKey[i].scan] = 0;
    }
    Push_Key(SDL_SCANCODE_KP_5, KMOD_NUM, 0);
    Push_Text("5");
    CHECK(Next(&e, GK_BUSY) && e.key == '5' && e.code == 0x57);
    Push_Key(SDL_SCANCODE_INTERNATIONAL1, 0, 0);
    Push_Text("u");
    CHECK(Next(&e, GK_BUSY) && e.key == 'u' && e.code == GK_CODE_NONE);
    Push_Key(SDL_SCANCODE_UNKNOWN, 0, 0);
    Push_Text("u");
    CHECK(Next(&e, GK_BUSY) && e.key == 'u' && e.code == GK_CODE_NONE);
    down[SDL_SCANCODE_INTERNATIONAL1] = down[SDL_SCANCODE_UNKNOWN] = 1;
    GkInput_Keys(keys);
    for (k = on = 0; k < 128; k++) on += GK_IS_DOWN(keys, k);
    CHECK(on == 0);
    down[SDL_SCANCODE_INTERNATIONAL1] = down[SDL_SCANCODE_UNKNOWN] = 0;
}

/* In the folder the program was started in, which ctest makes the test's */
static void Text(void)
{
    char b[8] = "";
    FILE *f;

    remove("text");
    CHECK(!GkFile_Text("text", "hello", 5, 0) && access("text", F_OK) != 0);
    CHECK(GkFile_Text("text", "hello", 5, 1) && GkFile_Text("text", "bye", 3, 0));
    f = fopen("text", "rb");
    CHECK(f && fread(b, 1, 8, f) == 3 && !strcmp(b, "bye"));
    if (f) fclose(f);
    remove("text");
}

/* Without a loudspeaker: SDL's dummy. What is played, test_sdl_sound.c hears. */
static void Sound(void)
{
    static const unsigned char kRank[1] = { 1 };

    CHECK(GkSound_Open(1000, kRank, 1) == 3 && SDL_WasInit(SDL_INIT_AUDIO));
    GkSound_Play(0);
    GkSound_Close();
    CHECK(!SDL_WasInit(SDL_INIT_AUDIO));
}

/* Read into the test's own memory, as it ships, and the file closed again */
static void Data_Into(void)
{
    const unsigned long type = GK_TYPE('T', 'E', 'S', 'T');
    int next = dup(0);                  /* the number of the next file */
    char into[6];

    close(next);
    memset(into, '.', sizeof(into));
    CHECK(GkData_Into(type, 129, NULL, 0) == 4);
    CHECK(GkData_Into(type, 129, into, 3) == 0 && into[0] == '.');
    CHECK(GkData_Into(type, 129, into, 4) == 4);
    CHECK(!memcmp(into, "data.", 5));
    CHECK(GkData_Into(type, 130, into, 6) == 0);
    CHECK(dup(0) == next && close(next) == 0);
}

static void Write_Data(const char *name, const char *four)
{
    char path[300];
    FILE *f;

    SDL_snprintf(path, sizeof(path), "%s/%s", SDL_getenv("GAMEKIT_DATA"), name);
    f = fopen(path, "wb");
    CHECK(f && fwrite(four, 1, 4, f) == 4);
    if (f) fclose(f);
}

static void Data(void)
{
    const unsigned long type = GK_TYPE('T', 'E', 'S', 'T');
    unsigned char *p, *other;
    long size = 77;

    Write_Data("TEST-129", "data");
    Write_Data("TEST-128", "more");
    p = GkData_Load(type, 129, &size);
    CHECK(p && size == 4 && !memcmp(p, "data", 4));
    p[0] = 'D';                         /* as on a Mac: the same twice is one */
    other = GkData_Load(type, 128, &size);
    CHECK(other && other != p);
    size = 0;
    CHECK(GkData_Load(type, 129, &size) == p && size == 4 && p[0] == 'D');
    CHECK(!GkData_Load(type, 130, &size) && size == 0);
    CHECK(!GkData_Load(GK_TYPE('T', 'E', 'S', 'U'), 129, &size));
    Data_Into();
    GkData_Free(NULL);
    GkData_Free(p);                     /* once, for all */
    CHECK(GkData_Load(type, 128, &size) == other);
    GkData_Free(other);
    p = GkData_Load(type, 129, &size);
    CHECK(p && p[0] == 'd');
    GkData_Free(p);
    unsetenv("GAMEKIT_DATA");           /* then beside the program: not there */
    CHECK(!GkData_Load(type, 129, &size));
}

/* Each between two looks at the clock it comes from, in its own unit */
static void Time(void)
{
    static const struct { unsigned long (*now)(void); double a_second; } kClock[3] = {
        { GkTime_Ticks, 60 }, { GkTime_Ms, 1e3 }, { GkTime_Micros, 1e6 }
    };
    double rate = (double)SDL_GetPerformanceFrequency();
    int i;

    for (i = 0; i < 3; i++) {
        double before = (double)SDL_GetPerformanceCounter(), after;
        double now = (double)kClock[i].now();

        after = (double)SDL_GetPerformanceCounter();
        CHECK(now >= before / rate * kClock[i].a_second - 1);
        CHECK(now <= after / rate * kClock[i].a_second + 1);
    }
}

/* All that is opened is given back: the second time takes no more memory than
 * the first; and nothing of the first is seen in it. */
static void Again(void)
{
    static const unsigned char kRank[1] = { 1 };
    int i, was = 0;

    for (i = 0; i < 3; i++) {
        long size;

        GkScreen_Touched(0, 0, 100, 100);
        GkScreen_Close();
        GkFile_Open("GameKit test", 0);
        GkData_Free(GkData_Load(GK_TYPE('T', 'E', 'S', 'T'), 129, &size));
        (void)GkSound_Open(1000, kRank, 1);
        GkSound_Close();
        SDL_FlushEvents(SDL_FIRSTEVENT, SDL_LASTEVENT);
        if (i == 2) CHECK(SDL_GetNumAllocations() == was);
        was = SDL_GetNumAllocations();
        CHECK(Open(0, &sPic));
        CHECK(!Untouched_Is_Shown());
    }
}

/* No screen: what was made before is given back. */
static void No_Window(void)
{
    char driver[20];
    int i, was = 0;

    SDL_strlcpy(driver, SDL_getenv("SDL_VIDEODRIVER"), sizeof(driver));
    GkScreen_Close();
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    setenv("SDL_VIDEODRIVER", "none of them", 1);
    for (i = 0; i < 3; i++) {
        CHECK(!Open(0, &sPic) && strstr(GkScreen_Why(), "none of them"));
        SDL_LogSetOutputFunction(Log, &sLogged);
        GkApp_Say(GkScreen_Why());
        SDL_LogSetOutputFunction(NULL, NULL);
        CHECK(sSaid[0] && sLogged == i + 1);
        if (i == 2) CHECK(SDL_GetNumAllocations() == was);
        was = SDL_GetNumAllocations();
    }
    sSaid[0] = 0;
    CHECK(!GkApp_Start(32768L, 0) && sSaid[0] && !sOver[0]);    /* it says so by itself */
    setenv("SDL_VIDEODRIVER", driver, 1);
    CHECK(SDL_InitSubSystem(SDL_INIT_VIDEO) == 0 && Open(0, &sPic));
}

static void *SDLCALL Nothing(size_t n, size_t size) { (void)n; (void)size; return NULL; }

/* No memory: SDL has not failed, so that nobody else has the words for it. */
static void No_Room(void)
{
    SDL_malloc_func m;
    SDL_calloc_func c;
    SDL_realloc_func r;
    SDL_free_func f;

    SDL_ClearError();
    GkScreen_Close();
    GkScreen_Close();                           /* it was closed already */
    CHECK(!SDL_GetError()[0]);
    SDL_GetMemoryFunctions(&m, &c, &r, &f);
    SDL_SetMemoryFunctions(m, Nothing, r, f);
    CHECK(!Open(0, &sPic) && strstr(GkScreen_Why(), "memory"));
    SDL_SetMemoryFunctions(m, c, r, f);
    CHECK(Open(0, &sPic) && !GkScreen_Why()[0]);
}

TESTS(Sdl)
{
    char name[30];

    CHECK(GkApp_Start(32768L, 0) && SDL_WasInit(SDL_INIT_VIDEO));
    CHECK(GkApp_Speed() == GK_FAST);
    CHECK(GkApp_Owner(name, 6, 126) == 5 && !strcmp(name, "Teste"));
    CHECK(GkApp_Owner(name, sizeof(name), 126) == 6 && !strcmp(name, "Tester"));
    GkApp_Check(129, 1, 1);             /* no menus here, and no harm */
    Screen();
    Shown_From();
    Other_Colours();
    Window_And_Pointer();
    Resized();
    No_Colours();
    Keys();
    Held_Letter();
    Held_Then();
    In_Line();
    Waits();
    Codes();
    Mute_Keys();
    More_Keys();
    Own_Keys();
    Other_Keys();
    Mouse();
    Window();
    Held();
    Files();
    Beside();
    No_File();
    Full_Disk();
    Text();
    Data();
    Files_At_Home();
    Sound();
    Time();
    Again();
    No_Window();
    No_Room();
    GkScreen_Close();
    CHECK(Ours() == NULL);
    GkApp_End();
    CHECK(SDL_WasInit(0) == 0);
}

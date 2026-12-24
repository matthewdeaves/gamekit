/* test_sdl.c -- The SDL platform without a screen or a loudspeaker: pixels
 * read back, events put in, sound written to a file. The environment (see
 * cmake/tests.cmake) says which picture. */
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "check.h"
#include "gk_app.h"
#include "gk_data.h"
#include "gk_file.h"
#include "gk_font.h"
#include "gk_input.h"
#include "gk_screen.h"
#include "gk_sound.h"
#include "gk_time.h"

static unsigned char sColours[256][3];
static GkPic sPic;

/* ---- Screen ---- */

/* The window's pixels are the picture's, in its colours. */
static int Seen(void)
{
    static Uint32 got[480][640];
    SDL_Renderer *r = SDL_GetRenderer(SDL_GetWindowFromID(1));
    int x, y, bad = 0;

    if (SDL_RenderReadPixels(r, NULL, SDL_PIXELFORMAT_ARGB8888, got,
                             (int)sizeof(got[0])) != 0) return 0;
    for (y = 0; y < sPic.h; y++)
        for (x = 0; x < sPic.w; x++) {
            const unsigned char *at = sPic.bits + y * sPic.rowBytes;
            int c = sPic.deep ? at[x] : at[x >> 3] >> (7 - (x & 7)) & 1;
            Uint32 want = !sPic.deep ? (c ? 0 : 0xFFFFFF)
                : (Uint32)(sColours[c][0] << 16 | sColours[c][1] << 8 | sColours[c][2]);

            bad += (got[y][x] & 0xFFFFFF) != want;
        }
    return bad == 0;
}

static void Screen(void)
{
    GkScreenAsk ask;
    int i;

    for (i = 0; i < 256; i++) {
        sColours[i][0] = (unsigned char)i;
        sColours[i][1] = (unsigned char)(255 - i);
        sColours[i][2] = (unsigned char)(i * 7);
    }
    ask.title = "Test";
    ask.colours = (const unsigned char (*)[3])sColours;
    ask.direct = 1;
    CHECK(GkScreen_Open(&ask, &sPic));
    CHECK(sPic.deep == !SDL_getenv("GAMEKIT_SCREEN"));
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

static void Window_And_Pointer(void)
{
    SDL_Window *w = SDL_GetWindowFromID(1);

    GkScreen_Pointer(0);
    CHECK(SDL_ShowCursor(SDL_QUERY) == SDL_DISABLE);
    GkScreen_Pointer(1);
    CHECK(SDL_ShowCursor(SDL_QUERY) == SDL_ENABLE);
    SDL_HideWindow(w);
    CHECK(GkScreen_Covered());
    SDL_ShowWindow(w);
    CHECK(!GkScreen_Covered());
}

/* ---- Input ---- */

/* SDL ends a pass where the last one ended: what came since is in the next. */
static int Next(GkEvent *e, int flags)
{
    return GkInput_Next(e, flags) || GkInput_Next(e, flags);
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

static void Push_Text(const char *text)
{
    SDL_Event e;

    SDL_zero(e);
    e.type = SDL_TEXTINPUT;
    SDL_strlcpy(e.text.text, text, sizeof(e.text.text));
    SDL_PushEvent(&e);
}

static void Push_Button(Uint32 type, int button, int x, int y)
{
    SDL_Event e;

    SDL_zero(e);
    e.type = type;
    e.button.windowID = 1;
    e.button.button = (Uint8)button;
    e.button.x = x;
    e.button.y = y;
    SDL_PushEvent(&e);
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
    return (SDL_GetWindowFlags(SDL_GetWindowFromID(1)) & SDL_WINDOW_FULLSCREEN) != 0;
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
    SDL_SetModState(KMOD_NONE);
    Push_Text(" ");
    CHECK(Key(' ', GK_CODE_SPACE));
    Push_Text("~");
    CHECK(Key('~', GK_CODE_SPACE));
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
    Push_Key(SDL_SCANCODE_LEFT, 0, 1);
    CHECK(Next(&e, GK_BUSY) && e.key == GK_LEFT && e.again);
    Push_Key(SDL_SCANCODE_DOWN, 0, 0);
    CHECK(Next(&e, GK_BUSY) && e.key == GK_DOWN && e.code == GK_CODE_DOWN && !e.again);
    Push_Key(SDL_SCANCODE_RETURN, 0, 0);
    CHECK(Key(GK_RETURN, 0x24));
}

static void More_Keys(void)
{
    GkEvent e;

    Push_Text("`");
    CHECK(Next(&e, GK_BUSY) && e.key == GK_ESC);
    Push_Text("\xC3\xA9");
    CHECK(None(GK_BUSY));
    Push_Key(SDL_SCANCODE_5, KMOD_LCTRL, 0);
    CHECK(Next(&e, GK_BUSY) && e.key == '5' && e.code == 23
          && e.held == GK_OPTION);
    Push_Key(SDL_SCANCODE_Q, KMOD_LCTRL, 0);
    CHECK(Next(&e, GK_BUSY) && e.what == GK_QUIT);
    Push_Key(SDL_SCANCODE_LSHIFT, 0, 0);
    CHECK(None(GK_BUSY));
    CHECK(None(0));                     /* waits a moment, not for ever */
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
    CHECK(Next(&e, GK_BUSY) && e.what == GK_PRESS && e.x == 100 && e.y == 50);
    Push_Button(SDL_MOUSEBUTTONUP, SDL_BUTTON_LEFT, 101, 51);
    CHECK(Next(&e, GK_BUSY | GK_MOUSE) && e.what == GK_RELEASE && e.x == 101);
    Push_Button(SDL_MOUSEBUTTONUP, SDL_BUTTON_LEFT, 101, 51);
    CHECK(None(GK_BUSY));
}

static void Window(void)
{
    SDL_Renderer *r = SDL_GetRenderer(SDL_GetWindowFromID(1));
    SDL_Event push;
    GkEvent e;

    SDL_SetRenderDrawColor(r, 1, 2, 3, 255);
    SDL_RenderClear(r);
    CHECK(!Seen());
    SDL_zero(push);
    push.type = SDL_WINDOWEVENT;
    push.window.windowID = 1;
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
    down[SDL_SCANCODE_LEFT] = down[SDL_SCANCODE_SPACE] = down[SDL_SCANCODE_W] = 0;
}

/* ---- Files and sound ---- */

static void Files(void)
{
    char b[8];

    GkFile_Open("GameKit test", GK_TYPE('G', 'K', 't', 's'));
    CHECK(GkFile_Read("None", b, 8) == 0);
    CHECK(GkFile_Write("Settings", "abcdef", 6));
    CHECK(GkFile_Write("Settings", "xyz", 3));
    CHECK(GkFile_Read("Settings", b, 8) == 3 && !memcmp(b, "xyz", 3));
    CHECK(GkFile_Read("Settings", b, 2) == 2);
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

/* Without GAMEKIT_SAVES, where the system keeps such things */
static void Files_At_Home(void)
{
    char b[8];

    setenv("XDG_DATA_HOME", SDL_getenv("GAMEKIT_SAVES"), 1);
    unsetenv("GAMEKIT_SAVES");
    GkFile_Open("GameKit test", 0);
    CHECK(GkFile_Read("Settings", b, 8) != 3 || memcmp(b, "xyz", 3));
    CHECK(GkFile_Write("Settings", "home", 4));
    CHECK(GkFile_Read("Settings", b, 8) == 4);
}

/* A sound as tools make them, `size` samples of one height, whose header says
 * `said` */
static void Make_Sound(int id, int height, int size, int said)
{
    static unsigned char b[42 + 12000];
    char path[300];
    FILE *f;

    memset(b, 0, 42);
    memset(b + 42, height, (size_t)size);
    b[26] = (unsigned char)(said >> 8);
    b[27] = (unsigned char)said;
    SDL_snprintf(path, sizeof(path), "%s/snd -%d", SDL_getenv("GAMEKIT_DATA"), id);
    f = fopen(path, "wb");
    CHECK(f != NULL);
    if (!f) return;
    fwrite(b, 1, 42 + (size_t)size, f);
    fclose(f);
}

static int How_Often(const Sint16 *p, long n, int v)
{
    int found = 0;

    while (n-- > 0) found += *p++ == v;
    return found;
}

static void Wait(unsigned long ms)
{
    unsigned long from = GkTime_Ms();

    while (GkTime_Ms() - from < ms) SDL_Delay(10);
}

/* Each sound has a height of its own, so that what was played can be counted
 * in the file that SDL writes. */
static void Play(void)
{
    static const unsigned char kRank[6] = { 1, 2, 3, 1, 5, 2 };

    Make_Sound(1000, 128 + 100, 500, 500);
    Make_Sound(1001, 128 - 50, 500, 500);
    Make_Sound(1003, 128 + 20, 12000, 12000);
    Make_Sound(1004, 128 + 7, 500, 300);        /* says less than it has */
    Make_Sound(1005, 128 + 11, 300, 500);       /* and more */
    CHECK(GkSound_Open(1000, kRank, 6) == 3);   /* the third is missing */
    GkSound_Play(2);
    GkSound_Play(7);
    GkSound_On(0);
    GkSound_Play(1);
    GkSound_On(1);
    GkSound_Play(0);
    Wait(300);
    GkSound_Play(4);
    Wait(200);
    GkSound_Play(5);
    Wait(200);
    GkSound_Play(3);                    /* a second long, but cut off */
    Wait(200);
    GkSound_On(0);
    Wait(200);
    GkSound_Close();
    GkSound_Play(0);
}

static void Sound(void)
{
    static Sint16 got[200000];
    long n;
    FILE *f;

    Play();
    f = fopen(SDL_getenv("SDL_DISKAUDIOFILE"), "rb");
    CHECK(f != NULL);
    if (!f) return;
    n = (long)fread(got, sizeof(got[0]), sizeof(got) / sizeof(got[0]), f);
    fclose(f);
    CHECK(How_Often(got, n, 100 * 85) == 500);
    CHECK(How_Often(got, n, -50 * 85) == 0);
    CHECK(How_Often(got, n, 7 * 85) == 300);
    CHECK(How_Often(got, n, 11 * 85) == 300);
    CHECK(How_Often(got, n, 20 * 85) > 500 && How_Often(got, n, 20 * 85) < 11000);
}

static void Time(void)
{
    unsigned long ms = GkTime_Ms(), us = GkTime_Micros(), ticks = GkTime_Ticks();

    CHECK(us - (unsigned long)((double)SDL_GetPerformanceCounter() * 1e6
                               / (double)SDL_GetPerformanceFrequency())
          + 1000000 < 1000100);         /* the counter's own time */
    SDL_Delay(100);
    CHECK(GkTime_Ms() - ms >= 100 && GkTime_Ms() - ms < 5000);
    CHECK(GkTime_Micros() - us >= 99000 && GkTime_Micros() - us < 5000000);
    CHECK(GkTime_Ticks() - ticks >= 5 && GkTime_Ticks() - ticks < 300);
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
    Window_And_Pointer();
    Keys();
    More_Keys();
    Own_Keys();
    Mouse();
    Window();
    Held();
    Files();
    No_File();
    Files_At_Home();
    if (sPic.deep) {                    /* once is enough: these take a second */
        Sound();
        Time();
    }
    GkScreen_Close();
    CHECK(SDL_GetWindowFromID(1) == NULL);
    GkApp_End();
    CHECK(SDL_WasInit(0) == 0);
}

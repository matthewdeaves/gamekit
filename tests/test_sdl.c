/* test_sdl.c -- The SDL platform without a screen or a loudspeaker: pixels
 * read back, events put in, sound written to a file. The environment (see
 * cmake/tests.cmake) says which picture. */
#include <SDL.h>
#include <stdio.h>
#include <string.h>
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

static void Keys(void)
{
    GkEvent e;

    while (Next(&e, GK_BUSY)) {}
    Push_Key(SDL_SCANCODE_A, 0, 0);
    Push_Text("a");
    CHECK(Key('a', 0x00));
    Push_Key(SDL_SCANCODE_P, KMOD_LSHIFT, 0);
    Push_Text("P");
    CHECK(Next(&e, GK_BUSY) && e.key == 'P' && e.held == GK_SHIFT);
    CHECK(!e.again && GkTime_Ticks() - e.when < 60);
    Push_Key(SDL_SCANCODE_LEFT, 0, 1);
    CHECK(Next(&e, GK_BUSY) && e.key == GK_LEFT && e.again);
    Push_Key(SDL_SCANCODE_DOWN, 0, 0);
    CHECK(Key(GK_DOWN, GK_CODE_DOWN));
    Push_Key(SDL_SCANCODE_RETURN, 0, 0);
    CHECK(Key(GK_RETURN, 0x24));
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
}

static void Mouse(void)
{
    GkEvent e;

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
    SDL_Event push;
    GkEvent e;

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

/* A sound as tools make them, 500 samples of one height */
static void Make_Sound(int id, int height)
{
    unsigned char b[42 + 500];
    char path[300];
    FILE *f;

    memset(b, 0, 42);
    memset(b + 42, height, 500);
    b[26] = 500 >> 8;
    b[27] = 500 & 255;
    SDL_snprintf(path, sizeof(path), "%s/snd -%d", SDL_getenv("GAMEKIT_DATA"), id);
    f = fopen(path, "wb");
    CHECK(f != NULL);
    if (!f) return;
    fwrite(b, 1, sizeof(b), f);
    fclose(f);
}

static int How_Often(const Sint16 *p, long n, int v)
{
    int found = 0;

    while (n-- > 0) found += *p++ == v;
    return found;
}

static void Sound(void)
{
    static const unsigned char kRank[3] = { 1, 2, 3 };
    static Sint16 got[200000];
    unsigned long from;
    long n;
    FILE *f;

    Make_Sound(1000, 128 + 100);
    Make_Sound(1001, 128 - 50);
    CHECK(GkSound_Open(1000, kRank, 3) == 3);       /* the third is missing */
    GkSound_Play(2);
    GkSound_Play(7);
    GkSound_On(0);
    GkSound_Play(1);
    GkSound_On(1);
    GkSound_Play(0);
    for (from = GkTime_Ms(); GkTime_Ms() - from < 300;) SDL_Delay(10);
    GkSound_Close();
    GkSound_Play(0);
    f = fopen(SDL_getenv("SDL_DISKAUDIOFILE"), "rb");
    CHECK(f != NULL);
    if (!f) return;
    n = (long)fread(got, sizeof(got[0]), sizeof(got) / sizeof(got[0]), f);
    fclose(f);
    CHECK(How_Often(got, n, 100 * 85) >= 400);
    CHECK(How_Often(got, n, -50 * 85) == 0);
}

static void Time(void)
{
    unsigned long ms = GkTime_Ms(), us = GkTime_Micros(), ticks = GkTime_Ticks();

    SDL_Delay(100);
    CHECK(GkTime_Ms() - ms >= 100 && GkTime_Ms() - ms < 5000);
    CHECK(GkTime_Micros() - us >= 99000 && GkTime_Micros() - us < 5000000);
    CHECK(GkTime_Ticks() - ticks >= 5 && GkTime_Ticks() - ticks < 300);
}

TESTS(Sdl)
{
    char name[6];

    CHECK(GkApp_Start(32768L, 0));
    CHECK(GkApp_Speed() == GK_FAST);
    CHECK(GkApp_Owner(name, sizeof(name), 126) == 5 && !strcmp(name, "Teste"));
    GkApp_Check(129, 1, 1);             /* no menus here, and no harm */
    Screen();
    Keys();
    Mouse();
    Window();
    Held();
    Files();
    Sound();
    Time();
    GkScreen_Close();
    GkApp_End();
}

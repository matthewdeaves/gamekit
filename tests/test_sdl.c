/* test_sdl.c -- The SDL platform without a screen or a loudspeaker: pixels
 * read back, events put in, a disk that is full. The environment (see
 * cmake/tests.cmake) says which picture. */
#include <SDL.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <unistd.h>
#include "check.h"
#include "gk_look.h"
#include "gk_app.h"
#include "gk_data.h"
#include "gk_file.h"
#include "gk_font.h"
#include "gk_input.h"
#include "gk_sound.h"
#include "gk_time.h"
#include "open.h"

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
            int c = GkLook_Dot(&sPic, x, y);
            Uint32 want = !sPic.deep ? (c ? 0 : 0xFFFFFF)
                : (Uint32)(sColours[c][0] << 16 | sColours[c][1] << 8 | sColours[c][2]);

            bad += (got[y][x] & 0xFFFFFF) != want;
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

/* A dot that was drawn comes into the window. */
static int Touched_Is_Shown(void)
{
    int before, after;

    GkPic_Fill(&sPic, 0, 0, sPic.w, sPic.h, GK_WHITE);
    GkScreen_Touched(0, 0, sPic.w, sPic.h);
    GkScreen_Show();
    GkPic_Fill(&sPic, 0, 0, 16, 16, GK_BLACK);
    before = Seen();
    GkScreen_Show();
    after = Seen();
    return before || after;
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
    Push_Letter('~', KMOD_LALT);
    CHECK(Key('~', GK_CODE_SPACE));
    Push_Letter(127, KMOD_LALT);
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
    SDL_Window *w = SDL_GetWindowFromID(1);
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
    SDL_SetWindowSize(w, sPic.w, sPic.h);
    while (Next(&e, GK_BUSY)) {}
}

/* ---- Files and sound ---- */

/* What an earlier run left, one with a mutant perhaps */
static void Tidy_Up(void)
{
    static const char *const kLeft[4] = { "None", "Settings", "Settings.new", "Folder.new" };
    char path[300];
    int i;

    for (i = 0; i < 4; i++) {
        SDL_snprintf(path, sizeof(path), "%s/%s", SDL_getenv("GAMEKIT_SAVES"), kLeft[i]);
        remove(path);
    }
}

static void Files(void)
{
    char b[8];

    Tidy_Up();
    GkFile_Open("GameKit test", GK_TYPE('G', 'K', 't', 's'));
    CHECK(GkFile_Read("None", b, 8) == 0);
    CHECK(GkFile_Write("Settings", "abcdef", 6));
    CHECK(GkFile_Write("Settings", "xyz", 3));
    CHECK(GkFile_Read("Settings", b, 8) == 3 && !memcmp(b, "xyz", 3));
    CHECK(GkFile_Read("Settings", b, 2) == 2);
    CHECK(GkFile_Read("None", b, 8) == 0);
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

static void Data(void)
{
    char path[300];
    unsigned char *p;
    long size = 77;
    FILE *f;

    SDL_snprintf(path, sizeof(path), "%s/TEST-129", SDL_getenv("GAMEKIT_DATA"));
    f = fopen(path, "wb");
    CHECK(f && fwrite("data", 1, 4, f) == 4);
    if (f) fclose(f);
    p = GkData_Load(GK_TYPE('T', 'E', 'S', 'T'), 129, &size);
    CHECK(p && size == 4 && !memcmp(p, "data", 4));
    GkData_Free(p);
    CHECK(!GkData_Load(GK_TYPE('T', 'E', 'S', 'T'), 130, &size) && size == 0);
    unsetenv("GAMEKIT_DATA");           /* then beside the program: not there */
    CHECK(!GkData_Load(GK_TYPE('T', 'E', 'S', 'T'), 129, &size));
}

/* Each between two looks at the clock it comes from */
static void Time(void)
{
    double before = (double)SDL_GetPerformanceCounter(), after, us;
    Uint32 from = SDL_GetTicks();
    unsigned long ticks = GkTime_Ticks(), ms = GkTime_Ms();
    Uint32 to = SDL_GetTicks();

    CHECK(ms >= from && ms <= to);
    CHECK(ticks >= from * 60UL / 1000 && ticks <= to * 60UL / 1000);
    us = (double)GkTime_Micros();
    after = (double)SDL_GetPerformanceCounter();
    CHECK(us >= before * 1e6 / (double)SDL_GetPerformanceFrequency() - 1);
    CHECK(us <= after * 1e6 / (double)SDL_GetPerformanceFrequency() + 1);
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
        CHECK(!Touched_Is_Shown());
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
        CHECK(!Open(0, &sPic));
        if (i == 2) CHECK(SDL_GetNumAllocations() == was);
        was = SDL_GetNumAllocations();
    }
    setenv("SDL_VIDEODRIVER", driver, 1);
    CHECK(SDL_InitSubSystem(SDL_INIT_VIDEO) == 0 && Open(0, &sPic));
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
    Resized();
    Keys();
    More_Keys();
    Own_Keys();
    Mouse();
    Window();
    Held();
    Files();
    No_File();
    Full_Disk();
    Text();
    Data();
    Files_At_Home();
    Sound();
    Time();
    Again();
    No_Window();
    GkScreen_Close();
    CHECK(SDL_GetWindowFromID(1) == NULL);
    GkApp_End();
    CHECK(SDL_WasInit(0) == 0);
}

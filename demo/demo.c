/*
 * demo.c -- Takes the screen, moves cells, plays a sound, keeps a number in a
 * file and gives everything back; the same file on every platform. It shows
 * what the kit tells it, so that a picture of it is a test, and measures.
 */
#include <stdlib.h>
#include <string.h>
#include "gk_app.h"
#include "gk_bits1.h"
#include "gk_data.h"
#include "gk_into.h"
#include "gk_file.h"
#include "gk_font.h"
#include "gk_input.h"
#include "gk_mem.h"
#include "gk_name.h"
#include "gk_report.h"
#include "gk_screen.h"
#include "gk_sound.h"
#include "gk_text.h"
#include "gk_time.h"
#include "gk_tune.h"
#include "music.h"

#define CELLS  6
#define SIDE   24
#define LETTERS 64              /* in a line */
#define FIELD  112              /* the first row of pixels below the text */
#define EVENTS 4                /* the last ones shown */
#define BENCHES 14              /* things measured besides the cells */
#define SETTINGS "GameKit Demo Settings"
#define REPORT "GameKit Demo Report"

enum { BLUE = 2, GOLD };        /* after GK_WHITE and GK_BLACK */
enum { ON_A_PAGE = 400, IN_PLAY = 125 };        /* time for music, thousandths */
enum { LINE_TITLE, LINE_WHO, LINE_KEYS, LINE_MUSIC, LINE_EVENTS = 5 };
enum { ITEM_SOUND = 1, ITEM_BENCH, ITEM_BUFFER, ITEM_MUSIC };

typedef struct { short x, y, dx, dy; } Mover;

static const short kMenus[] = { 128, 129, 0 };
static unsigned char sColours[256][3], sEvening[256][3];
static short sLate;             /* the evening's are shown */
static GkPic sPic, sBack;       /* sBack: what lies behind the cells, in 1 bit */
static Mover sMover[CELLS];
static short sBall[SIDE][4];    /* 4 bytes of mask, 4 of ink; as short: even */
static char sEvent[EVENTS][LETTERS + 1];
static int sQuit, sDirect = 1, sSound = 1, sRedraw, sMusic, sLayer = 1;
static short sGear;
static int sTunes;              /* what music costs here */
static unsigned char sLaunches;

/* ---- Text ---- */

static void Write_Line(short line, const char *text)
{
    short y = (short)(line * 12), w = (short)(LETTERS * 8);

    GkPic_Fill(&sPic, 0, y, w, 8, GK_WHITE);
    GkFont_Text(&sPic, 0, y, text, GK_BLACK, GK_WHITE, 1);
    GkScreen_Touched(0, y, w, 8);
}

/* ---- The page ---- */

static void Make_Ball(void)
{
    short x, y;

    for (y = 0; y < SIDE; y++)
        for (x = 0; x < SIDE; x++) {
            short dx = (short)(2 * x - SIDE + 1), dy = (short)(2 * y - SIDE + 1);
            short far = (short)(dx * dx + dy * dy);
            unsigned char bit = (unsigned char)(0x80 >> (x & 7));
            unsigned char *at = (unsigned char *)sBall[y] + (x >> 3);

            if (far > SIDE * SIDE) continue;
            *at |= bit;
            if (far > 440 || (dx > 4 && ((x ^ y) & 1))) at[4] |= bit;
        }
}

static void Behind(short x, short y, short w, short h)
{
    if (sPic.deep) {
        GkPic_Fill(&sPic, x, y, w, h, BLUE);
        return;
    }
    GkBits1_Copy(sPic.bits + (long)y * sPic.rowBytes, sPic.rowBytes,
                 sBack.bits + (long)y * sBack.rowBytes, sBack.rowBytes,
                 (short)(x >> 3), (short)((x + w + 7) >> 3), h);
}

static void Draw_Page(void)
{
    static const char *const kMusic[] = {
        "No music here: too little memory, or no Sound Manager 3",
        "M: music, slow here  L: its layer  E: its end",
        "M: music  L: its layer  E: its end"
    };
    char line[LETTERS + 1], name[24];
    const char *why = GkScreen_Why();
    short i;

    GkPic_Fill(&sPic, 0, 0, sPic.w, FIELD, GK_WHITE);
    Behind(0, FIELD, sPic.w, (short)(sPic.h - FIELD));
    GkScreen_Touched(0, 0, sPic.w, sPic.h);
    (void)GkText_Form(GK_FIELD(line), "GameKit demo: %d x %d, %s, %s buffer", sPic.w, sPic.h,
                      sPic.deep ? "colours" : "1 bit", GkScreen_Direct() ? "no" : "a");
    Write_Line(LINE_TITLE, line);
    (void)GkText_Form(GK_FIELD(line), "Launch %d, speed class %d, owner %s", sLaunches,
                      GkApp_Speed(), GkApp_Owner(name, sizeof(name), GK_ASCII) ? name : "unknown");
    Write_Line(LINE_WHO, line);
    Write_Line(LINE_KEYS, "Space: bell  H: hum  S: sound  B: bench  D: buffer  C: evening");
    Write_Line(LINE_MUSIC, why[0] ? why : kMusic[sTunes]);
    for (i = 0; i < EVENTS; i++) Write_Line((short)(LINE_EVENTS + i), sEvent[i]);
    sRedraw = 0;
}

/* ---- The cells ---- */

static void Start_Cells(void)
{
    short i;

    for (i = 0; i < CELLS; i++) {
        sMover[i].x = (short)(20 + i * 70);
        sMover[i].y = (short)(FIELD + 4 + i * 14);
        sMover[i].dx = (short)(i & 1 ? 3 : -2);
        sMover[i].dy = (short)(i & 2 ? 2 : -3);
    }
}

static void Draw_Cell(const Mover *m)
{
    GkCell1 c;

    if (sPic.deep) {
        GkPic_Fill(&sPic, m->x, m->y, SIDE, SIDE, GOLD);
        GkPic_Frame(&sPic, m->x, m->y, SIDE, SIDE, GK_BLACK);
        return;
    }
    c.mask = (const unsigned char *)sBall;
    c.bits = c.mask + 4;
    c.step = 8;
    c.w = c.h = SIDE;
    GkBits1_Cell(&sPic, m->x, m->y, &c);
}

static void Step(Mover *m)
{
    m->x = (short)(m->x + m->dx);
    m->y = (short)(m->y + m->dy);
    if (m->x < 0 || m->x > sPic.w - SIDE) {
        m->dx = (short)-m->dx;
        m->x = (short)(m->x + 2 * m->dx);
    }
    if (m->y < FIELD || m->y > sPic.h - SIDE) {
        m->dy = (short)-m->dy;
        m->y = (short)(m->y + 2 * m->dy);
    }
}

static void Frame(void)
{
    short i;

    for (i = 0; i < CELLS; i++) {
        Mover *m = &sMover[i];

        Behind(m->x, m->y, SIDE, SIDE);
        GkScreen_Touched(m->x, m->y, SIDE, SIDE);
        Step(m);
    }
    for (i = 0; i < CELLS; i++) {
        Draw_Cell(&sMover[i]);
        GkScreen_Touched(sMover[i].x, sMover[i].y, SIDE, SIDE);
    }
    GkScreen_Show();
}

/* ---- What it measures ---- */

/* The player may quit meanwhile. */
static void Pass(int flags)
{
    GkEvent e;

    while (GkInput_Next(&e, flags)) if (e.what == GK_QUIT) sQuit = 1;
}
static void Pass_Keys(void) { Pass(GK_BUSY); }
static void Pass_Mouse(void) { Pass(GK_BUSY | GK_MOUSE); }
static void Pass_Idle(void) { Pass(0); }
static void Held_Keys(void) { GkKeys k; GkInput_Keys(k); }
static void Read_Bell(void)
{
    static unsigned char bell[6000];

    (void)GkData_Into(GK_TYPE('s', 'n', 'd', ' '), 1000, bell, sizeof(bell));
}
static void Is_Covered(void) { (void)GkScreen_Covered(); }
static void Show_One(void) { GkScreen_Touched(100, 200, SIDE, SIDE); GkScreen_Show(); }
static void Bell(void) { GkSound_Play(0); }     /* each cuts off the one before */
static void Show_All(void) { GkScreen_Touched(0, 0, sPic.w, sPic.h); GkScreen_Show(); }

/* The bell sounds for 54 of them on a Mac SE. */
static void Frame_And_Bell(void)
{
    static short n;

    if ((n++ & 31) == 0) Bell();
    Frame();
}

/* A motor in three gears, 120 to 240 turns a second; 0: it stands. */
static void Motor(short gear)
{
    static signed char turns[3][GK_SND_TICK];
    signed char *at = NULL;
    short i;

    if (gear > 0) {
        at = turns[gear - 1];
        /* made once; begun anew at each turn, so that every one is alike */
        for (i = (short)(at[0] ? GK_SND_TICK : 0); i < GK_SND_TICK; i++)
            at[i] = (signed char)(60 - 120L * (i * (gear + 1) % GK_SND_TICK) / GK_SND_TICK);
    }
    GkSound_Hum(at, 1);
}

static void Shift_Gear(void)
{
    static short gear;

    gear ^= 1;
    Motor((short)(gear + 1));
}

/* From day to evening and back: the ball and all behind it as they were */
static void Evening(void)
{
    sLate = (short)!sLate;
    GkScreen_Colours((const unsigned char (*)[3])(sLate ? sEvening : sColours));
    GkScreen_Show();
}

/* How often in a second and a half */
static long Count(void (*what)(void), unsigned long *ticks)
{
    unsigned long from = GkTime_Ticks();
    long n = 0;

    while (GkTime_Ticks() == from) {}           /* from the edge of a tick */
    from++;
    do {
        what();
        n++;
        *ticks = GkTime_Ticks() - from;
    } while (*ticks < 90);
    return n;
}

static void Bench(void)
{
    static const struct { const char *name; void (*what)(void); } kWhat[BENCHES] = {
        { "input, keys", Pass_Keys }, { "input, mouse too", Pass_Mouse },
        { "input, not busy", Pass_Idle }, { "keys held", Held_Keys },
        { "covered?", Is_Covered }, { "show 24 x 24", Show_One },
        { "show all", Show_All }, { "a sound begun", Bell },
        { "a frame", Frame }, { "a frame, a sound playing", Frame_And_Bell },
        { "another hum", Shift_Gear }, { "a frame, a hum", Frame },
        { "other colours", Evening }, { "5 KB read", Read_Bell }
    };
    char line[LETTERS + 1];
    unsigned long ticks;
    long n;
    short i;

    GkTune_Spare(IN_PLAY);
    n = Count(Frame, &ticks);
    (void)GkText_Form(GK_FIELD(line), "cells a second: %ld", n * CELLS * 60 / (long)ticks);
    GkReport_Line(line);
    for (i = 0; i < BENCHES; i++) {
        Pass_Idle();
        if (sQuit) return;
        n = Count(kWhat[i].what, &ticks);
        (void)GkText_Form(GK_FIELD(line), "%s: %ld us", kWhat[i].name,
                          (long)(ticks * 16626UL / (unsigned long)n));
        GkReport_Line(line);
    }
    for (n = 256L * 1024; n > 0 && !GkMem_Spare(n); n -= 1024) {}
    (void)GkText_Form(GK_FIELD(line), "free in one piece: %ld KB, and 1 GB: %s", n / 1024,
                      GkMem_Spare(1L << 30) ? "yes" : "no");
    GkReport_Line(line);
    GkReport_Line(GkReport_Save(REPORT) & GK_REPORT_SAVED
                  ? "Saved as " REPORT ". A key goes on." : "It cannot be saved.");
    Motor(0);
    GkTune_Spare(ON_A_PAGE);
    if (sLate) Evening();
    GkSound_Play(0);
    if (GkReport_Show(&sPic, 36000L) == GK_QUIT) sQuit = 1;
    sRedraw = 1;
}

/* ---- What happened ---- */

static unsigned long sHeldFrom, sHeldLast;
static long sCalls;

/* A menu is held: a game would hear its network here. */
static void Held(void)
{
    sHeldLast = GkTime_Ticks();
    if (sCalls++ == 0) sHeldFrom = sHeldLast;
}

static void Note(const GkEvent *e)
{
    static const char *const kWhat[] = {
        "?", "key ", "press ", "release ", "move ", "menu ", "away", "back",
        "redraw", "quit"
    };
    char line[LETTERS + 1] = "";
    short i;

    if (e->what == GK_MOVE) return;
    (void)GkText_Copy(GK_FIELD(line), kWhat[e->what]);
    if (e->what == GK_KEY)
        (void)GkText_Form(GK_FIELD(line), "key %d, code %d%s", e->key, e->code, e->again ? " again" : "");
    if (e->what == GK_MENU)
        (void)GkText_Form(GK_FIELD(line), "menu %d, %d, held for %ld ticks, %ld calls", e->menu,
                          e->item, (long)(sHeldLast - sHeldFrom), sCalls);
    sCalls = 0;
    if (e->what == GK_PRESS || e->what == GK_RELEASE)
        (void)GkText_Form(GK_FIELD(line), "%s%d, %d", kWhat[e->what], e->x, e->y);
    for (i = 0; i < EVENTS - 1; i++) (void)GkText_Copy(GK_FIELD(sEvent[i]), sEvent[i + 1]);
    (void)GkText_Copy(GK_FIELD(sEvent[i]), line);
    if (GkScreen_Covered()) return;
    for (i = 0; i < EVENTS; i++) Write_Line((short)(LINE_EVENTS + i), sEvent[i]);
}

/* The whole of 1 bit's background: a fine check */
static int Make_Back(void)
{
    short x, y;

    if (sPic.deep || sBack.bits) return 1;
    sBack = sPic;
    sBack.rowBytes = (short)(sPic.w / 8);
    sBack.bits = (unsigned char *)malloc((size_t)sBack.rowBytes * (size_t)sBack.h);
    if (!sBack.bits) return 0;
    for (y = 0; y < sBack.h; y++)
        for (x = 0; x < sBack.rowBytes; x++)
            sBack.bits[y * (long)sBack.rowBytes + x] =
                (unsigned char)(y & 3 ? 0 : (y & 4 ? 0x88 : 0x22));
    return 1;
}

static int Open(void)
{
    GkScreenAsk ask;

    ask.title = "GameKit Demo";
    ask.colours = (const unsigned char (*)[3])sColours;
    ask.direct = sDirect;
    sRedraw = 1;
    if (!GkScreen_Open(&ask, &sPic)) {
        GkApp_Say(GkScreen_Why());
        return 0;
    }
    if (!Make_Back()) return 0;
    GkScreen_Pointer(!GkScreen_Direct());
    return 1;
}

static void Do_Music(int c)
{
    switch (c) {
    case 'm':
        sMusic = !sMusic;
        GkTune_Play(sMusic ? MUSIC_BALL : GK_SILENCE, 30);
        break;
    case 'l':
        sLayer = !sLayer;
        GkTune_Layers(sLayer ? 3 : 1);
        break;
    case 'e':
        sMusic = 0;
        GkTune_Play(MUSIC_END, 10);
        break;
    }
}

static void Do(int c)
{
    switch (c) {
    case ' ': GkSound_Play(0); break;
    case 'b': Bench(); break;
    case GK_ESC: sQuit = 1; break;
    case 'm': case 'l': case 'e': Do_Music(c); break;
    case 'h':
        sGear = (short)((sGear + 1) & 3);
        Motor(sGear);
        break;
    case 's':
        sSound = !sSound;
        GkSound_On(sSound);
        GkApp_Check(129, ITEM_SOUND, sSound);
        break;
    case 'c': Evening(); break;
    case 'd':
        sDirect = !sDirect;
        GkScreen_Close();
        if (!Open()) sQuit = 1;
        break;
    }
}

/* The Apple menu's own two */
static void Tell(int item)
{
    if (item == 1)
        GkApp_Say("GameKit Demo, what the classic Mac games share: a screen, sound, music and "
                  "input for every Mac from the SE to Mac OS 9.\r"
                  "By Matthew Deaves, 2026. Free to use, copy and change. "
                  "And this is the last word.");
    else GkApp_Say("Every item of the File menu has its letter as a key. Esc: quit");
    sRedraw = 1;
}

static void Take(const GkEvent *e)
{
    static const char kItem[] = { 0, 's', 'b', 'd', 'm' };

    Note(e);
    if (e->what == GK_KEY) Do(e->key);
    if (e->what == GK_MENU && e->menu == 129) Do(kItem[e->item]);
    if (e->what == GK_MENU && e->menu == 128) Tell(e->item);
    if (e->what == GK_BACK || e->what == GK_REDRAW) sRedraw = 1;
    if (e->what == GK_BACK || e->what == GK_MENU)   /* shown for the other */
        GkScreen_Pointer(!GkScreen_Direct());
    if (e->what == GK_AWAY || e->what == GK_BACK) {
        GkTune_Away(e->what == GK_AWAY);
        GkSound_Away(e->what == GK_AWAY);
    }
    if (e->what == GK_QUIT) sQuit = 1;
}

static void Make_Colours(void)
{
    static const unsigned char kFirst[4][3] = {
        { 255, 255, 255 }, { 0, 0, 0 }, { 40, 70, 140 }, { 240, 190, 60 }
    };
    int i;

    for (i = 4; i < 255; i++) sColours[i][1] = (unsigned char)i;
    memcpy(sColours, kFirst, sizeof(kFirst));
    sColours[30][1] = sColours[31][1] = 0;      /* black again, as in our games' lists */
    for (i = 1; i < 256; i++) {
        sEvening[i][0] = (unsigned char)(sColours[i][0] / 3);
        sEvening[i][1] = (unsigned char)(sColours[i][1] / 3);
        sEvening[i][2] = (unsigned char)(sColours[i][2] / 2);
    }
    memcpy(sEvening[0], sColours[0], sizeof(sEvening[0]));
}

int main(int argc, char **argv)
{
    static const unsigned char kRank[1] = { 1 };
    GkEvent e;

    (void)argc;
    (void)argv;
    if (!GkApp_Start(32768L, kMenus)) return 1;
    GkFile_Open("GameKit Demo", GK_TYPE('G', 'K', 'd', 'm'));
    (void)GkFile_Read(SETTINGS, &sLaunches, 1);
    sLaunches++;
    if (!GkFile_Write(SETTINGS, &sLaunches, 1)) (void)GkText_Copy(GK_FIELD(sEvent[1]), "the disk is full or locked");
    Make_Colours();
    Make_Ball();
    Start_Cells();
    sQuit = !Open();
    GkInput_Meanwhile(Held);
    if (!GkSound_Open(1000, kRank, 1)) (void)GkText_Copy(GK_FIELD(sEvent[0]), "no sound here, or no bell");
    sTunes = GkTune_Open();
    GkTune_Spare(ON_A_PAGE);
    while (!sQuit) {
        int covered = GkScreen_Covered();

        /* in colour not busy, as a title: there the menu bar comes to the pointer */
        while (GkInput_Next(&e, covered ? 0 : sPic.deep ? GK_MOUSE : GK_BUSY | GK_MOUSE)) Take(&e);
        if (sQuit || GkScreen_Covered()) continue;
        if (sRedraw) Draw_Page();
        Frame();
    }
    GkTune_Close();
    GkSound_Close();
    GkScreen_Close();
    GkApp_End();
    return 0;
}

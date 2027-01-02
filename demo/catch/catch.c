/*
 * catch.c -- Your first game: catch the stars. It has what most games have: sprites,
 * sounds, a page with buttons, a card, a best score that is kept. Copy the folder and
 * change it. The guide is beside it, in README.md.
 */
#include <stdlib.h>
#include <string.h>
#include "gk_app.h"
#include "gk_bits1.h"
#include "gk_buttons.h"
#include "gk_file.h"
#include "gk_font.h"
#include "gk_input.h"
#include "gk_record.h"
#include "gk_screen.h"
#include "gk_sound.h"
#include "gk_text.h"
#include "gk_time.h"
#include "sounds.h"             /* of gk_sounds in CMakeLists.txt: a name for each file */

/* ---- Pictures: # is black, o is white, . is not drawn ---- */

#define SIDE 16
static const char *const kStar[SIDE] = {
    ".......##.......", "......#oo#......", "......#oo#......", ".....#oooo#.....",
    "######oooo######", "#oooooooooooooo#", ".#oooooooooooo#.", "..##oooooooo##..",
    "....#oooooo#....", "....#oooooo#....", "...#oooooooo#...", "...#ooo##ooo#...",
    "..#ooo#..#ooo#..", "..#o##....##o#..", "..##........##..", "................"
};
static const char *const kBasket[SIDE] = {
    "################", "#oooooooooooooo#", "################", "#o##o##oo##o##o#",
    "##oo##oooo##oo##", "#o##o##oo##o##o#", ".##oo##oo##oo##.", ".#o##o##o##o##o#",
    ".##oo##oo##oo##.", ".#o##o##o##o##o#", "..##oo####oo##..", "..#o##oooo##o#..",
    "..##oo####oo##..", "...############.", "................", "................"
};
typedef struct { short row[SIDE][4]; } Sprite;      /* 4 bytes of mask, 4 of ink */
static Sprite sStar, sBasket;

static void Make(Sprite *s, const char *const *art)
{
    short x, y;

    for (y = 0; y < SIDE; y++)
        for (x = 0; x < SIDE; x++) {
            unsigned char *at = (unsigned char *)s->row[y] + x / 8;

            if (art[y][x] != '.') at[0] |= (unsigned char)(0x80 >> x % 8);
            if (art[y][x] == '#') at[4] |= (unsigned char)(0x80 >> x % 8);
        }
}

/* ---- What is kept ---- */

enum { BEST, KEPT };                                /* a name for each, and how many */
static unsigned short sKept[KEPT];
static int sSaved = 1;
static const GkNumbers kKept[] = {                  /* for each name one row: 1, least, most, at first */
    { 1, 0, 9999, 0 },                              /* the best score */
    { 0, 0, 0, 0 }                                  /* the end */
};
typedef char One_Row_For_Each_Name[sizeof(kKept) / sizeof(kKept[0]) == KEPT + 1 ? 1 : -1];
static const GkRecord kRecord = { "Catch Best", 1, kKept };

static void Save(void)
{
    sSaved = GkRecord_Write(&kRecord, GK_NUMBERS(sKept));
}

/* ---- The game ---- */

#define GROUND 300                                  /* where the basket stands; the picture is 512 x 320 */
#define BUTTONS 2
enum { PLAY = 1, QUIT };
enum { TITLE, GAME, CARD };
static const GkButton kButtons[BUTTONS] = {
    { 176, 200, 160, 24, PLAY },
    { 176, 236, 160, 24, QUIT },
};

static GkPic sPic;
static GkButtons sButtons;
static unsigned long sCard;                         /* when its first picture was there */
static short sPage, sBasketX, sStarX, sStarY, sScore;
static int sQuit, sFresh;                           /* sFresh: the page is to be drawn whole */

static void Turn_To(short page)
{
    sPage = page;
    sFresh = 1;
    if (page == TITLE) GkButtons_Open(&sButtons, kButtons, BUTTONS, 0);
}

static void New_Star(void)
{
    sStarX = (short)(rand() % (sPic.w - SIDE));
    sStarY = 24;
}

static void Draw(const Sprite *s, short x, short y)
{
    GkCell1 cell;

    cell.mask = (const unsigned char *)s->row;
    cell.bits = cell.mask + 4;
    cell.step = 8;
    cell.w = cell.h = SIDE;
    GkBits1_Cell(&sPic, x, y, &cell);
    GkScreen_Touched(x, y, SIDE, SIDE);
}

static void Wipe(short x, short y, short w, short h)
{
    GkPic_Fill(&sPic, x, y, w, h, GK_WHITE);
    GkScreen_Touched(x, y, w, h);
}

static void Middle(short y, const char *text, short size, short ink)
{
    const short w = (short)((short)strlen(text) * 8 * size);

    GkFont_Text(&sPic, (short)((sPic.w - w) / 2), y, text, ink, (short)!ink, size);
}

static void Score(void)
{
    char line[40];

    (void)GkText_Form(GK_FIELD(line), "Stars: %d   Best: %d ", sScore, sKept[BEST]);
    GkFont_Text(&sPic, 8, 8, line, GK_BLACK, GK_WHITE, 1);
    GkScreen_Touched(0, 8, sPic.w, 8);
}

static void Begin(void)
{
    sScore = 0;
    sBasketX = (short)(sPic.w / 2);
    New_Star();
    Turn_To(GAME);
}

static void Over(void)
{
    (void)GkSound_Play(SOUND_MISSED);
    if ((unsigned short)sScore > sKept[BEST]) sKept[BEST] = (unsigned short)sScore;
    Save();
    Turn_To(CARD);
}

/* A star falls faster with each one that is caught. */
static void Step_Game(void)
{
    GkKeys keys;

    Wipe(sStarX, sStarY, SIDE, SIDE);
    Wipe(sBasketX, GROUND, SIDE, SIDE);
    GkInput_Keys(keys);
    if (GK_IS_DOWN(keys, GK_CODE_LEFT) && sBasketX > 0) sBasketX -= 8;
    if (GK_IS_DOWN(keys, GK_CODE_RIGHT) && sBasketX < sPic.w - SIDE) sBasketX += 8;
    sStarY = (short)(sStarY + 4 + sScore / 4);
    if (sStarY > GROUND - SIDE) {
        if (abs(sStarX - sBasketX) < SIDE) {
            sScore++;
            Score();
            (void)GkSound_Play(SOUND_CAUGHT);
            New_Star();
        } else {
            Over();
            return;
        }
    }
    Draw(&sStar, sStarX, sStarY);
    Draw(&sBasket, sBasketX, GROUND);
}

/* All of a page, when it begins and when the system lost the picture */
static void Draw_Page(void)
{
    sFresh = 0;
    Wipe(0, 0, sPic.w, sPic.h);
    Score();
    if (sPage == GAME) GkFont_Text(&sPic, 344, 8, "Left and right arrow", GK_BLACK, GK_WHITE, 1);
    if (sPage == TITLE) Middle(80, "Catch the stars", 2, GK_BLACK);
    if (sPage == CARD) Middle(120, "Missed!", 2, GK_BLACK);
    if (!sSaved) Middle(160, GK_NOT_SAVED, 1, GK_BLACK);
}

static void Draw_Buttons(void)
{
    static const char *const kName[BUTTONS] = { "Play", "Quit" };
    short i;

    for (i = 0; i < BUTTONS; i++) {
        const GkButton *b = &kButtons[i];
        const short down = GK_BUTTON_DOWN(&sButtons, i), ink = down ? GK_WHITE : GK_BLACK;

        GkPic_Fill(&sPic, b->x, b->y, b->w, b->h, down ? GK_BLACK : GK_WHITE);
        GkPic_Frame(&sPic, b->x, b->y, b->w, b->h, GK_BLACK);
        if (sButtons.chosen == i) GkPic_Frame(&sPic, (short)(b->x + 2), (short)(b->y + 2),
                                              (short)(b->w - 4), (short)(b->h - 4), ink);
        Middle((short)(b->y + 8), kName[i], 1, ink);
        GkScreen_Touched(b->x, b->y, b->w, b->h);
    }
}

static void Pressed(short id)
{
    if (id == QUIT) sQuit = 1;
    if (id == PLAY) Begin();
}

static void Take(const GkEvent *e)
{
    if (e->what == GK_QUIT || (e->what == GK_KEY && e->key == GK_ESC)) sQuit = 1;
    if (e->what == GK_REDRAW) sFresh = 1;
    if (e->what == GK_AWAY || e->what == GK_BACK) GkSound_Away(e->what == GK_AWAY);
    if (sPage == TITLE) Pressed(GkButtons_Take(&sButtons, e));
}

static void Picture(void)
{
    const int first = sFresh;

    if (sFresh) Draw_Page();
    if (sPage == TITLE) Draw_Buttons();
    if (sPage == GAME) Step_Game();
    GkScreen_Show();
    if (first) sCard = GkTime_Ticks();
    if (sPage == CARD && GkTime_Ticks() - sCard >= 2 * GK_TICKS_A_SEC) Turn_To(TITLE);
}

static void Play(void)
{
    unsigned long last = GkTime_Ticks();

    while (!sQuit) {
        /* 30 pictures a second. Other programs get the time on all pages but the game */
        const int covered = GkScreen_Covered(), due = GkTime_Ticks() - last >= 2 && !covered;
        GkEvent e;

        while (GkInput_Next(&e, (sPage == GAME && !covered ? GK_BUSY : 0) | GK_MOUSE)) Take(&e);
        if (!due) continue;
        last += 2;
        if (GkTime_Ticks() - last > 10) last = GkTime_Ticks();      /* a slow Mac, or it was away */
        (void)GkScreen_Pointer(sPage != GAME);
        Picture();
    }
}

int main(int argc, char **argv)
{
    GkScreenAsk ask = { "Catch", 0, 0 };            /* black and white on every screen */

    (void)argc; (void)argv;
    if (!GkApp_Start(32768L, 0)) return 1;          /* the stack; no menus */
    if (!GkScreen_Open(&ask, &sPic)) {
        GkApp_Say(GkScreen_Why());
        return 1;
    }
    GkFile_Open("Catch", GK_TYPE('C', 't', 'c', 'h'));
    (void)GkRecord_Read(&kRecord, GK_NUMBERS(sKept));
    (void)GkSound_Open(1000, NULL, SOUND_COUNT);
    srand((unsigned)GkTime_Ticks());
    Make(&sStar, kStar);
    Make(&sBasket, kBasket);
    Turn_To(TITLE);
    Play();
    GkSound_Close();
    GkScreen_Close();                               /* the Mac is as it was */
    GkApp_End();
    return 0;
}

/* ball.c -- The smallest whole program: a ball that rolls to and fro until Esc. */
#include "gk_app.h"
#include "gk_font.h"
#include "gk_input.h"
#include "gk_screen.h"
#include "gk_time.h"

int main(int argc, char **argv)
{
    static const unsigned char colours[256][3] = { { 255, 255, 255 } };
    GkScreenAsk ask = { "Ball", 0, 0 };
    GkPic pic;
    GkEvent e;
    short x = 0, step = 2, quit = 0;
    unsigned long last;

    (void)argc; (void)argv;
    ask.colours = colours;                      /* white, and 255 times black */
    if (!GkApp_Start(32768L, 0)) return 1;      /* the stack; no menus */
    if (!GkScreen_Open(&ask, &pic)) {
        GkApp_Say(GkScreen_Why());
        return 1;
    }
    GkPic_Fill(&pic, 0, 0, pic.w, pic.h, GK_WHITE);
    GkFont_Text(&pic, 16, 16, "Esc ends it", GK_BLACK, GK_WHITE, 1);
    GkScreen_Touched(0, 0, pic.w, pic.h);
    last = GkTime_Ticks();
    while (!quit) {
        /* 30 pictures a second on every machine that can. Other programs get the time
         * while something covers ours: in play one of them could keep it too long */
        const int covered = GkScreen_Covered(), due = GkTime_Ticks() - last >= 2 && !covered;

        while (GkInput_Next(&e, covered ? 0 : GK_BUSY))
            if (e.what == GK_QUIT || (e.what == GK_KEY && e.key == GK_ESC)) quit = 1;
        if (!due) continue;
        last += 2;
        if (GkTime_Ticks() - last > 10) last = GkTime_Ticks();  /* it was away */
        GkPic_Fill(&pic, x, 100, 16, 16, GK_WHITE);
        GkScreen_Touched(x, 100, 16, 16);
        if (x + step < 0 || x + step > pic.w - 16) step = (short)-step;
        x = (short)(x + step);
        GkPic_Fill(&pic, x, 100, 16, 16, GK_BLACK);
        GkScreen_Touched(x, 100, 16, 16);
        GkScreen_Show();
    }
    GkScreen_Close();                           /* the Mac is as it was */
    GkApp_End();
    return 0;
}

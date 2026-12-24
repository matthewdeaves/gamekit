# GameKit

What our classic Mac games have in common: the screen, keys and mouse, sounds,
files, the clock, 1-bit cells and letters, and the bytes of a message. In C89,
from a Mac SE (68000, 8 MHz, 1 bit a pixel, 4 MB) to Mac OS 9. The same game
runs on Linux and modern Macs, where the same calls go to SDL2.

It is not an engine. The game has its own loop and calls GameKit; GameKit never
calls the game. Everything in it came out of a game, and every function has two
games that want it.

## A game's loop

```c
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
    if (!GkScreen_Open(&ask, &pic)) return 1;
    GkPic_Fill(&pic, 0, 0, pic.w, pic.h, GK_WHITE);
    GkFont_Text(&pic, 16, 16, "Esc ends it", GK_BLACK, GK_WHITE, 1);
    GkScreen_Touched(0, 0, pic.w, pic.h);
    last = GkTime_Ticks();
    while (!quit) {
        /* 30 pictures a second on every machine that can. Until the next is due,
         * or while something covers ours, other programs get the time */
        int due = GkTime_Ticks() - last >= 2 && !GkScreen_Covered();

        while (GkInput_Next(&e, due ? GK_BUSY : 0))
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
```

This program is compiled with the tests. The game keeps the time: nothing in
GameKit waits for the screen, and a loop without a clock runs a thousand times a
second on a PC. `demo/demo.c` shows the rest: menus, sounds, music, a kept file,
drawing without a buffer, and what each call costs.

## What there is

Each header is one screen long and is the manual of its part.

| Plain C, `src/core` | |
|---|---|
| `gk_pic` | a picture in memory, 1 or 8 bits a pixel; fill, frame |
| `gk_bits1` | cells with a mask, and copies, in 1 bit |
| `gk_font` | text in one 8 x 8 font |
| `gk_dirty` | what changed, as a few rectangles |
| `gk_voice` | which voice plays the next sound |
| `gk_wire` | numbers and names to and from a message, with a limit |
| `gk_snd` | the samples in a sound's data |
| `gk_name` | players' names, made fit to show |
| `tune` | the notes of a piece made into samples, a tick at a time |

| Platform, `src/platform` | |
|---|---|
| `gk_app` | start and end, menus, how fast the machine is, whose it is |
| `gk_screen` | the picture on the screen; the monitor and menu bar given back |
| `gk_input` | what the player and the system did; which keys are down |
| `gk_sound` | short sounds, the more important one wins |
| `gk_tune` | music: pieces with layers, figures in their harmony, fades |
| `gk_data`, `gk_file` | what ships with the game; what it keeps |
| `gk_time` | ticks, milliseconds, microseconds |
| `gk_report` | what a timing build found, on the screen and in a file |
| `mac/gk_stack`, `mac/gk_full`, `mac/gk_mac` | a Mac only: the stack, the menu bar, the window for dialogs |

What the calls cost on a 68000 is in `tests/cycles.txt` (processor cycles, a
Mac SE has some 7.8 million a second) and `demo/bench-se.txt` (an emulated SE).

## Taking it into a game

```cmake
add_subdirectory(${GAMEKIT_DIR} ${CMAKE_BINARY_DIR}/gamekit)
target_link_libraries(MyGame gk_platform)       # or gk_core alone
```

For tests that need no screen, set `GAMEKIT_SDL` to `OFF`: SDL2 is then not
looked for, and there is only `gk_core`. For a game's own tests on a PC there is
`gk_help`, never linked into a game: `tests/help/gk_net.h`, a network that loses
and delays, and `gk_look.h`, which compares and saves pictures.

A game never edits its copy: a fix is made here. [MIGRATION.md](MIGRATION.md)
says what each of our games deletes and calls instead, and lists the changes of
each version. Crown and Tusk draws its cells and makes its copies with it (its
0e72aba): the one worked example so far.

Music: `gk_music(MUSIC folder)` takes what the composer's program wrote, makes
`music.h` with the numbers of the pieces, and `${MUSIC}` goes into the program
with its sources (`cmake/music.cmake`, `cmake/demo.cmake`). A Mac plays the notes
with short waves; a PC makes the same piece with room and more voices when the
game starts, so no recording is shipped.

## Building and testing

Everything runs in containers; `tools/box.sh` names the images.

```sh
tools/check.sh                  # all that must pass before a commit:
tools/check.sh pc sanitize      #   the tests on Linux, without and with sanitizers
tools/check.sh 68k              #   the plain part on a simulated 68000; the cycles
tools/check.sh ppc              #   that it builds for a PowerPC
tools/box.sh pc cmake --build out/pc --target health    # sizes, dead code, copies
tools/box.sh pc cmake --build out/pc --target mutants   # do the tests notice a change? 15 minutes
```

The demo is then `out/68k/GameKitDemo.bin`, `out/ppc/GameKitDemo.bin` and
`out/pc/GameKitDemo`. On Linux `GAMEKIT_SCREEN=se` gives the Mac SE's picture.

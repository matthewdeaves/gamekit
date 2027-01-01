# GameKit

What our classic Mac games have in common: the screen, keys and mouse, sounds,
files, the clock, 1-bit cells and letters, and the bytes of a message. In C89,
from a Mac SE (68000, 8 MHz, 1 bit a pixel, 4 MB) to Mac OS 9. The same game
runs on Linux and modern Macs, where the same calls go to SDL2.

It is not an engine. The game has its own loop and calls GameKit. GameKit calls one
function of the game's, and only while the player holds a menu or drags a window: the
one given to `GkInput_Meanwhile`. It hears and answers the network; it may not draw, and
not ask for events. Everything in it came out of a game, and what fewer than two use
goes back to it: [MAINTAINING.md](MAINTAINING.md) has the count.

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
    if (!GkScreen_Open(&ask, &pic)) {
        GkApp_Say(GkScreen_Why());
        return 1;
    }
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

The game keeps the time: nothing in GameKit waits for the screen, and a loop
without a clock runs a thousand times a second on a PC. `demo/demo.c` shows the
rest: menus, sounds, music, a kept file, drawing without a buffer, and what each
call costs.

## From nothing to a running program

The program above is `ball.c`. Beside it goes `CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.15)
project(Ball C)
set(GAMEKIT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/gamekit CACHE PATH "GameKit's folder")
if(CMAKE_SYSTEM_NAME STREQUAL "Retro68")    # GCC 16.1 for the 68000 has a fault
    add_compile_options($<$<COMPILE_LANGUAGE:C>:-fno-fold-mem-offsets>)
endif()
add_subdirectory(${GAMEKIT_DIR} ${CMAKE_BINARY_DIR}/gamekit)
if(COMMAND add_application)             # Retro68: a Mac program
    add_application(Ball ball.c ball.r CREATOR Ball)
else()
    add_executable(Ball ball.c)
endif()
target_link_libraries(Ball gk_platform)
```

and `ball.r`, what a Mac asks of the program. Without `acceptSuspendResumeEvents`
the next program would have no menu bar; the numbers are its memory, here room
for the large picture (310 KB), and the least it starts with, enough on a Mac SE:

```rez
#include "Retro68APPL.r"

resource 'SIZE' (-1) {
    dontSaveScreen, acceptSuspendResumeEvents, enableOptionSwitch,
    canBackground, multiFinderAware, backgroundAndForeground,
    dontGetFrontClicks, ignoreChildDiedEvents, is32BitCompatible,
    reserved, reserved, reserved, reserved, reserved, reserved, reserved,
    1024 * 1024,
    256 * 1024
};
```

With GameKit in the folder `gamekit`, for Linux or a modern Mac (it needs
`cmake`, `pkg-config` and SDL2: `apt install build-essential cmake libsdl2-dev
pkg-config`, or `brew install cmake pkgconf sdl2`):

```sh
cmake -B build && cmake --build build && build/Ball
```

and for classic Macs, in the image that has [Retro68](https://github.com/autc04/Retro68),
a compiler for them; for a PowerPC the last folder names are
`powerpc-apple-macos/cmake/retroppc.toolchain.cmake`:

```sh
docker run --rm -v "$PWD:/ball" -w /ball ghcr.io/matthewdeaves/retro68 sh -c '
    cmake -B build68k -DCMAKE_TOOLCHAIN_FILE=/Retro68-build/toolchain/m68k-apple-macos/cmake/retro68.toolchain.cmake &&
    cmake --build build68k'
```

`build68k/Ball.dsk` is an 800 KB disk with the program on it. In the emulator
[Mini vMac](https://www.gryphel.com/c/minivmac/) start a Mac Plus or SE from a
system disk (its ROM and System are yours to find: they are Apple's), drop
`Ball.dsk` on the window, open the disk and then Ball. For a real Mac there is
`Ball.bin`, a MacBinary file: bring it over by network or serial line and let
StuffIt Expander or the like open it.

These three files are built with GameKit's own tests, for every kind of machine.

## What there is

Each header is one screen long and is the manual of its part.

| Plain C, `src/core` | |
|---|---|
| `gk_pic` | a picture in memory, 1 or 8 bits a pixel; fill, frame |
| `gk_bits1` | cells with a mask, and copies, in 1 bit |
| `gk_font` | text in one 8 x 8 font |
| `gk_dirty` | what changed, as a few rectangles |
| `gk_voice` | which voice plays the next sound |
| `gk_wire` | numbers to and from a message, with a limit |
| `gk_snd` | the samples in a sound's data, and a tick of them for an SE |
| `gk_name` | players' names, made fit to show |
| `gk_text` | text and numbers into a field, never past its end |
| `tune` | the notes of a piece made into samples, a tick at a time |

| Platform, `src/platform` | |
|---|---|
| `gk_app` | start and end, menus, how fast the machine is, whose it is |
| `gk_screen` | the picture on the screen; the monitor and menu bar given back |
| `gk_input` | what the player and the system did; which keys are down |
| `gk_sound` | short sounds, the more important one wins; a hum for a motor |
| `gk_tune` | music: pieces with layers, fades |
| `gk_data`, `gk_file` | what ships with the game; what it keeps |
| `gk_time` | ticks, milliseconds, microseconds |
| `gk_report` | what a timing build found, on the screen and in a file |
| `mac/enter` | a 68000 program with too little memory says so: CMake's `gk_enter()` |
| `mac/gk_full`, `mac/gk_mac`, `mac/gk_leave` | a Mac only: the menu bar, the window for dialogs, what is undone at the end |

The loops of `gk_pic`, `gk_bits1` and `gk_font` are written for a 68000 too, in the files
`*_68000.S`; the C beside them is what every other machine runs and what the
tests hold them to. What the calls cost on a 68000 is in `tests/cycles.txt`
(processor cycles, with those of the C; a Mac SE has some 7.8 million a second)
and `demo/bench-se.txt` (an emulated SE).

## Taking it into a game

`add_subdirectory` and `gk_platform` as above, or `gk_core` alone for the plain
part. A game names a folder that stands still, a clone at a commit or a git
worktree, and not one that is being worked in: CMake says which commit it took,
and warns when that folder has changes that are in none. Where git cannot tell, as with
a worktree whose repository is not in the container, CMake says that instead.

For tests that need no screen, set `GAMEKIT_SDL` to `OFF`: SDL2 is then not
looked for, and there is only `gk_core`. For a game's own tests on a PC there is
`gk_help`, never linked into a game: `tests/help/check.h`; `gk_net.h`, a pretended
network that delays, loses and repeats; and `gk_odds.h`, which plays rounds until it is
sure whether a habit beats play. The same test on a simulated 68000,
with its cycles: `cmake/sim68k.cmake`.

For a game's own CMake: `cmake/layers.cmake` (a library for each layer, which finds only
the headers of those below it), `cmake/health.cmake` (what a repo is measured by),
`cmake/bounded.cmake` (no text past its field), `cmake/bundle.cmake` (the Finder shows the
icon). Each says at its top how.

A game never edits its copy: a fix is made here. [MIGRATION.md](MIGRATION.md)
says why one may see or hear nothing, which traps there are, and what changed in each
version.

Sounds: `gk_sounds(SOUNDS 1000 step.wav bang.wav)` makes the sounds 0 and 1 of
`GkSound_Open(1000, ...)` out of WAV files with one channel, of any rate, and
`${SOUNDS}` goes into the program with its sources (`cmake/sounds.cmake`).

Music: a piece is a score, a text file as in `demo/music/scores`, and `compose`, the
composer's program, turns a folder of them into one with `macse`, `mac11`, `mac22` (notes
and short waves for three kinds of Mac) and `modern` (the same notes as C). `compose` is
in the repo of our games' music, not here, and not public; `demo/music` is such a folder
to begin with. `gk_music(MUSIC folder)` takes it: `${MUSIC}` goes into the program with
its sources, and `${MUSIC_DIR}` into its include folders, for `music.h` with the numbers
of the pieces (`cmake/music.cmake`, `cmake/demo.cmake`). Another tune in the folder, and
the next build has it. A Mac plays the notes
with short waves; a PC makes the same piece with room and more voices when the
game starts, so no recording is shipped. A slow Mac plays fewer voices, by what
it measures and what the game can spare: `GkTune_Spare`.

## Building and testing

Everything runs in containers. `tools/box.sh` names the two images; another one
goes in `GAMEKIT_MAC_IMAGE` (`ghcr.io/matthewdeaves/retro68` does) and
`GAMEKIT_PC_IMAGE`. Without them, on Debian or Ubuntu: what
`.github/workflows/ci.yml` installs, and then `cmake -B build && cmake --build
build && ctest --test-dir build`.

```sh
tools/check.sh                  # all that must pass before a commit:
tools/check.sh pc sanitize      #   the tests on Linux, without and with sanitizers
tools/check.sh 68k              #   the plain part on a simulated 68000; the cycles
tools/check.sh ppc              #   that it builds for a PowerPC
tools/box.sh pc cmake --build out/pc --target health    # sizes, dead code, copies
tools/box.sh pc cmake --build out/pc --target mutants   # do the tests notice a change?
tools/box.sh pc tools/leave-out.sh                      # and a line left out? With mac: the
                                                        # lines that only a 68000 has
```

Each of the last two takes an hour or two. `leave-out.sh` takes a word that a file's name has
in it, and `mutants` a commit: only what changed since then (`MUTANTS_SINCE`).

On an emulated Mac SE, for the games too (each says at its top how):
`tools/start-se.sh` runs a program as a script says, and brings back pictures and
its report (`MAC_IMAGE` names your container with hfsutils and the emulator maxivmac; there
is no public one). It fails when the program reads a word at an odd address, where a real
68000 would stop. `tools/start-os9.sh` does the same with a PowerPC program on Mac OS 9.
`demo/start.dbg` is such a script, and `demo/about.dbg`: About, the
Apple menu's second item, Quit. `tools/seprof.c` says from the same
run where the time went, by routine. `tools/alone.sh` is for builds with a library
whose version changes.

The demo is then `out/68k/GameKitDemo.bin`, `out/ppc/GameKitDemo.bin` and
`out/pc/GameKitDemo`. On Linux `GAMEKIT_SCREEN=se` gives the Mac SE's picture.

## Giving a game out

`tools/release` makes a game's downloads, all from one small table of the game's own,
`release.conf` (`tools/release/common.sh` says what stands in it):

```sh
tools/release/classic.sh GAME/release.conf BUILDS OUT        # MacBinary programs and an 800K floppy
tools/release/mac.sh GAME/release.conf 1.0.0 OUT PROGRAM...  # one signed, notarised disk image for
                                                             # PowerPC, Intel and Apple Silicon
tools/release/check.sh GAME/release.conf v1.0.0              # every file of the release, looked at
```

The first needs `hfsutils`, the other two a current Mac. Who signs is never in a repo:
`mac.sh` takes it from `SIGN_ID` and `NOTARY_PROFILE`. The floppy holds only the game, and
nothing of Apple's. `app.sh` makes the app alone, not signed, to try it.

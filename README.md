# GameKit

A small C library for writing games that run on classic Macs and on modern
computers from the same source.

It gives a game a screen to draw on, keyboard and mouse, sound, music, saved
files and a clock. It works on anything from a 1987 Mac SE (black and white,
8 MHz) to Mac OS 9. On Linux and modern macOS the same calls use SDL2, so you
can write and test most of a game without a Mac.

GameKit is a library, not an engine: you write the main loop and call it. This
is version 0.9, so calls may still change.

![The demo on a Mac SE: bouncing balls, and a few lines about the keys](demo/demo-se.png)

## Try it

`demo/ball` is a complete game loop in 50 lines: a square that moves to and fro
until you press Esc.

**On Linux or a modern Mac** you need git, CMake, pkg-config and SDL2:

```sh
sudo apt install git build-essential cmake pkg-config libsdl2-dev   # Debian, Ubuntu
brew install cmake pkgconf sdl2                                     # macOS

git clone https://github.com/matthewdeaves/gamekit
cd gamekit/demo/ball
cmake -B build && cmake --build build
build/Ball
```

**For a classic Mac** you need Docker, [Retro68](https://github.com/autc04/Retro68)
(a C compiler for old Macs, which Docker downloads), and Apple's own header
files, which neither Retro68 nor GameKit may ship. They are on the disk image of
Apple's Macintosh Programmer's Workshop, `MPW-GM.img.bin`; Retro68's README says
where to find it. Put it into the `gamekit` folder and run there:

```sh
docker run --rm -v "$PWD:/gamekit" -w /gamekit/demo/ball \
    -e INTERFACES=universal -e INTERFACESFILE=/gamekit/MPW-GM.img.bin \
    ghcr.io/autc04/retro68 sh -c '
    cmake -B build68k -DCMAKE_TOOLCHAIN_FILE=/Retro68-build/toolchain/m68k-apple-macos/cmake/retro68.toolchain.cmake &&
    cmake --build build68k'
```

You get two files in `demo/ball/build68k`:

- `Ball.dsk`, a floppy disk image. Drop it on the window of an emulator such as
  [Mini vMac](https://www.gryphel.com/c/minivmac/). You need your own Mac ROM
  and system disk.
- `Ball.bin`, for a real Mac. Copy it over and unpack it with StuffIt Expander.

For PowerPC Macs, use `powerpc-apple-macos/cmake/retroppc.toolchain.cmake`
instead.

`demo/catch` is a whole small game with pictures, sounds, buttons and a saved score.
Its page, [Your first game in ten minutes](demo/catch/README.md), shows how to change it
into your own.

`demo/demo.c` is a larger example with menus, sounds, music and a saved file.

## Use it in your game

Copy `demo/catch`, or the smaller `demo/ball`, and start from there. In your
`CMakeLists.txt`:

```cmake
add_subdirectory(path/to/gamekit ${CMAKE_BINARY_DIR}/gamekit)
target_link_libraries(MyGame gk_platform)
```

You draw into a picture in memory, tell GameKit which part changed, and show it:

```c
GkPic_Fill(&pic, x, 100, 16, 16, GK_BLACK);
GkScreen_Touched(x, 100, 16, 16);
GkScreen_Show();
```

Your loop has to keep time itself. Without a clock a game runs far too fast on a
modern computer. `demo/ball/ball.c` shows how to do it with `GkTime_Ticks`.

To add sounds, list your WAV files (one channel, any sample rate) and add
`${SOUNDS}` to the program's sources. `sounds.h` then has a name for each of them,
here `SOUND_STEP` and `SOUND_BANG`:

```cmake
gk_sounds(SOUNDS 1000 step.wav bang.wav)
```

When something stays white, silent or slow, look in [MIGRATION.md](MIGRATION.md):
it lists the usual causes.

To publish a game, `tools/release` makes the downloads: programs and a floppy
disk image for classic Macs, and a signed disk image for Mac OS X and macOS. It
reads one small table, described in `tools/release/common.sh`.

## What is in it

Every header is short and explains its own functions.

| Header | What it does |
|---|---|
| **`src/platform`** | |
| `gk_app.h` | start and quit, menus, how fast this machine is |
| `gk_screen.h` | open the screen, show what changed |
| `gk_input.h` | keys, mouse, quit |
| `gk_sound.h` | short sounds, and a hum for an engine |
| `gk_tune.h` | music |
| `gk_file.h`, `gk_data.h` | saved files; data that ships with the game |
| `gk_time.h` | ticks, milliseconds, microseconds |
| `mac/` | extras for Macs only: full screen, cleaning up on exit |
| **`src/extra`** | link `gk_extra` for these; the first two also without a platform, `gk_pages` |
| `gk_record.h` | settings and scores that stay: whole, or as new |
| `gk_buttons.h` | what a page's buttons do, with the mouse and with keys; the game draws them |
| `gk_into.h` | data that ships with the game, into memory that it has already |
| `gk_mem.h` | is enough memory left for something the game can do without? |
| **`src/bench`** | link `gk_bench` for these, in a build that measures |
| `gk_report.h` | show and save the results of a speed test |
| `gk_quiet.h` | sounds that cost the same and are not heard |
| `mac/gk_stack.h` | how deep the stack goes |
| **`src/core`** | |
| `gk_event.h`, `gk_numbers.h` | what an event is, and the numbers that code without a platform needs too |
| `gk_pic.h` | a picture in memory; filled areas and frames |
| `gk_bits1.h` | fast black and white sprites and copies |
| `gk_font.h` | text in an 8 x 8 font |
| `gk_text.h` | puts text and numbers together without overrunning |
| `gk_dirty.h` | keeps track of which parts of the picture changed |
| `gk_wire.h` | packs numbers and names into network messages |
| `gk_name.h` | makes player names safe to show |

`src/core` is plain C with no system calls. To use only that part, link
`gk_core` instead of `gk_platform`.

## Limits

- 1 bit (black and white) or 8 bits (256 colours) per pixel, nothing else.
- Fast sprites are for black and white only. In colour you copy the pixels yourself.
- One font, one screen.
- No tool for writing music yet. `demo/music` has the demo's tunes, ready to
  play, but the program that made them is not public.
- No networking. [PeerTalk](https://github.com/matthewdeaves/peertalk) does that.

How fast each call is on an old Mac is listed in `tests/cycles.txt` (processor
cycles; a Mac SE has about 7.8 million a second) and `demo/bench-se.txt`.

## Test it

With the packages above, in the `gamekit` folder:

```sh
cmake -B build && cmake --build build && ctest --test-dir build
```

GitHub runs these tests on Linux and macOS, and the plain C part on a simulated
68000. It does not build the classic Mac programs, because that needs Apple's
header files. `tools/check.sh` does, in Docker, with an image of yours that has
them: name it in `GAMEKIT_MAC_IMAGE`, and one with the Linux packages in
`GAMEKIT_PC_IMAGE`.

[CLAUDE.md](CLAUDE.md) has the rules for the code.

## Licence

[BSD Zero Clause](LICENSE): do what you like with it.

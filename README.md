# GameKit

A small C library for writing games that run on classic Macs and on modern
computers from the same source.

It gives a game a screen to draw on, keyboard and mouse, sound, music, saved
files and a clock. It works on anything from a 1987 Mac SE (black and white,
8 MHz) to Mac OS 9. On Linux and modern macOS the same calls use SDL2, so you
can write and test most of a game without a Mac.

GameKit is a library, not an engine: you write the main loop and call it.

We use it in our own games, and it is still at version 0.1, so calls may change.

## Try it

`demo/ball` is a complete game loop in 50 lines: a ball that rolls to and fro
until you press Esc.

**On Linux or a modern Mac** you need CMake, pkg-config and SDL2:

```sh
sudo apt install build-essential cmake pkg-config libsdl2-dev   # Debian, Ubuntu
brew install cmake pkgconf sdl2                                 # macOS

cd demo/ball
cmake -B build && cmake --build build
build/Ball
```

**For a classic Mac** you need Docker. The image contains
[Retro68](https://github.com/autc04/Retro68), a C compiler for old Macs. Run
this in GameKit's main folder:

```sh
docker run --rm -v "$PWD:/gamekit" -w /gamekit/demo/ball ghcr.io/matthewdeaves/retro68 sh -c '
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

`demo/demo.c` is a larger example with menus, sounds, music and a saved file.

## Use it in your game

Copy `demo/ball` and start from there. In your `CMakeLists.txt`:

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

Your loop has to keep time itself. GameKit never waits, so without a clock a
game runs far too fast on a modern computer. `demo/ball/ball.c` shows how to do
it with `GkTime_Ticks`.

To add sounds, list your WAV files (one channel, any sample rate) and add
`${SOUNDS}` to the program's sources. They become sounds 0, 1 and so on:

```cmake
gk_sounds(SOUNDS 1000 step.wav bang.wav)
```

## What is in it

Every header is short and explains its own functions.

| Header | What it does |
|---|---|
| **`src/platform`** | |
| `gk_app.h` | start and quit, menus, how fast this machine is |
| `gk_screen.h` | open the screen, show what changed |
| `gk_input.h` | keys, mouse, quit |
| `gk_sound.h` | short sounds |
| `gk_tune.h` | music |
| `gk_file.h`, `gk_data.h` | saved files; data that ships with the game |
| `gk_time.h` | ticks, milliseconds, microseconds |
| `gk_report.h` | show and save the results of a speed test |
| `mac/` | extras for Macs only: stack size, full screen, cleaning up on exit |
| **`src/core`** | |
| `gk_pic.h` | a picture in memory; filled areas and frames |
| `gk_bits1.h` | fast black and white sprites and copies |
| `gk_font.h` | text in an 8 x 8 font |
| `gk_dirty.h` | keeps track of which parts of the picture changed |
| `gk_wire.h` | packs numbers and names into network messages |
| `gk_name.h` | makes player names safe to show |

`src/core` is plain C with no system calls. To use only that part, link
`gk_core` instead of `gk_platform`.

## Limits

- 1 bit (black and white) or 8 bits (256 colours) per pixel, nothing else.
- One font, one screen.
- No networking. Our games use
  [PeerTalk](https://github.com/matthewdeaves/peertalk) for that.

How fast each call is on an old Mac is listed in `tests/cycles.txt` (processor
cycles; a Mac SE has about 7.8 million a second) and `demo/bench-se.txt`.

## Working on GameKit

The tests run in Docker:

```sh
tools/check.sh              # everything
tools/check.sh pc           # only the Linux tests
tools/check.sh 68k          # only the tests on a simulated 68000
```

The container images are set with `GAMEKIT_PC_IMAGE` and `GAMEKIT_MAC_IMAGE`.
Without Docker, install the packages named in `.github/workflows/ci.yml` and run:

```sh
cmake -B build && cmake --build build && ctest --test-dir build
```

[CLAUDE.md](CLAUDE.md) has the rules for the code. [MIGRATION.md](MIGRATION.md)
lists what changed for games that already use GameKit.

## Licence

See [LICENSE](LICENSE).

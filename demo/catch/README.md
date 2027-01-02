# Your first game in ten minutes

Catch is a whole small game in one file, `catch.c`: stars fall, you catch them in
a basket, and your best score is saved. You will build it, change it, and then have
a game of your own. It runs on Linux, on a modern Mac and on a Mac SE from 1987.

## 1. Play it

Install git, CMake, pkg-config and SDL2 as the [main page](../../README.md) says.
Then run:

```sh
cd gamekit/demo/catch
cmake -B build && cmake --build build
build/Catch
```

Press Return to play. The left and right arrow keys move the basket. Esc quits the program.

## 2. Change a picture

Find `kStar` near the top of `catch.c`. The pictures are typed as text: `#` is a black
pixel, `o` is a white one, and `.` lets the background show through. Change a few, build
again and play. Every row needs exactly 16 characters.

## 3. Change the rules

`Step_Game` is the game. It runs 30 times a second. This line makes the star fall, a
little faster for every four you have caught:

```c
sStarY = (short)(sStarY + 4 + sScore / 4);
```

Try `6` in place of the first `4`.

## 4. Change a sound

Replace `caught.wav` with a recording of your own: one channel, 8 or 16 bits, any sample
rate. Keep it under a second, because an old Mac has little memory.

To add a third sound, say `tick.wav`:

1. Put the file beside the other two and its name into the `gk_sounds` line in
   `CMakeLists.txt`. The build then writes `sounds.h`, in which the sound is called
   `SOUND_TICK`, after its file.
2. Play it where you want to hear it. To hear it whenever a game starts, put this line at
   the end of `Begin` in `catch.c`:

```c
(void)GkSound_Play(SOUND_TICK);
```

## 5. Make it your game

Copy the folder to a place of your own, without the `build` folder. CMake refuses a
`build` folder that was moved. Rename `catch.c` if you like, in `CMakeLists.txt` too.

Your copy does not build until it knows where GameKit is. In its `CMakeLists.txt`,
change the path after `set(GAMEKIT_DIR`. If your game lies beside the `gamekit`
folder, the line becomes:

```cmake
set(GAMEKIT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../gamekit)
```

Then give the game a name of its own:

| Where | What |
|---|---|
| `CMakeLists.txt` | `Catch`, three times, and `Ctch`, four letters that tell a Mac which program a file belongs to |
| `catch.c` | `"Catch"` in `main`, twice, and the same four letters in `GkFile_Open` |
| `catch.c` | `"Catch the stars"`, the heading on the first page |
| `catch.c` | `"Catch Best"`, the file with the score. All games on a Mac share one folder for such files, so it needs your game's name |

## 6. Add more to it

Both examples change only `catch.c`, or what you renamed it to.

**A button** that sets the best score back to 0:

1. Raise `BUTTONS` to 3, and add a name: `enum { PLAY = 1, QUIT, RESET };`
2. Add a row with its place at the end of `kButtons`, x, y, width, height and name:
   `{ 176, 272, 160, 24, RESET }`. `Draw_Buttons` writes its words in the middle of the
   picture, so leave x as it is.
3. Add its words to `kName`: `{ "Play", "Quit", "Reset" }`
4. Say in `Pressed` what it does:

```c
if (id == RESET) {
    sKept[BEST] = 0;
    Save();
    sFresh = 1;             /* draw the page again, with the new number */
}
```

**Another number that is saved,** how many games were played to the end:

1. Add its name before `KEPT`: `enum { BEST, GAMES, KEPT };`
2. Add a row to `kKept` before the end, in the same order as the names:
   `{ 1, 0, 9999, 0 },`. It says: one number, from 0 to 9999, and 0 at first.
3. Count it at the start of `Over`, which then saves all numbers:

```c
if (sKept[GAMES] < 9999) sKept[GAMES]++;
```

4. Show it: in `Score`, put this in place of the line with `GkText_Form`:

```c
(void)GkText_Form(GK_FIELD(line), "Stars: %d   Best: %d   Games: %d ",
                  sScore, sKept[BEST], sKept[GAMES]);
```

If you forget the name or the row, the compiler stops at `One_Row_For_Each_Name`. Scores
saved by the older game are forgotten, because the file now has another length.

## How it works

The picture is 512 pixels wide and 320 high on every machine. x counts from the left and
y from the top.

`Play` is the main loop, and it is yours: GameKit never calls your code.

1. Take every event that waits, with `GkInput_Next`.
2. If the next picture is not due yet, go back to 1.
3. Draw what has changed into `sPic`, and say where with `GkScreen_Touched`.
4. `GkScreen_Show` copies only those places to the screen. That is what makes it fast
   enough for an old Mac.

Some habits worth keeping:

- On a page with choices, use the events. Ask `GkInput_Keys` which keys are down only for
  things that move while a key is held, as the basket does.
- When `GK_REDRAW` comes, draw everything again. Something else was in front of your game.
- Call `GkSound_Away` when another program comes to the front, and again when yours is back.

## On an old Mac

Build it as the main page shows for `ball`, in the folder `demo/catch`. You get
`Catch.dsk`, a floppy disk image for an emulator, and `Catch.bin` for a real Mac.

If something stays white, silent or slow, look in [MIGRATION.md](../../MIGRATION.md).
Each header in `src` starts with a few lines on what it is for.

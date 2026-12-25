# GameKit: working notes

[README.md](README.md) says what it is, [MIGRATION.md](MIGRATION.md) how a game
takes it, what goes wrong and what changed.

## Constitution

1. **Two games or it does not ship.** Every function has two callers among our
   games, or one in a game and one in here. With one left it goes back to it.
2. **From a game, not from a plan.** Code comes from a game where it ran, and
   the top of the file says which file and commit.
3. **The game is in charge.** No callbacks, no loop, no game state. A game can
   leave out any part and keep the rest.
4. **The SE decides.** No change may cost a game time on a Mac SE. A call is for
   a cell or more. The cycles are part of the commit.
5. **No memory in play.** What must be allocated is allocated in an `Open` and
   does not move until `Close`.
6. **What it takes from the Mac it gives back**: menu bar, Control Strip,
   monitor, pointer, sound driver; also when the program is ended without a
   word (`mac/gk_leave.h`).
7. **The plain part knows no system.** `src/core` is C and `string.h`. GameKit
   depends on neither PeerTalk nor clog: results are return values.
8. **One C source for every machine.** What differs is behind the headers of
   `src/platform`, once for the Mac and once for SDL2, with the same meaning.
9. **One header a part, one screen each.**
10. **A limit for each part**, so that no game creeps in (the coordinator's
    decision of 24 December 2026; no part grows past its figure without asking,
    and what only one game uses goes back to it). `tools/parts.sh` counts them, in
    `health`:
    - the plain part and the Mac, without the font's table: under 3,450.
      The loops for a 68000, `*_68000.S`, are not in it and have 1,200 lines of
      their own together, and no more: what comes later takes the place of
      something. The condition: every routine there has its twin in C, the same
      tests run over both, and it stands in `tests/cycles.txt` beside what the C
      costs.
      It was 3,400 until 25 December 2026: faults were cured that every game had
      (the port, the box of `GkApp_Say`, the Apple menu, the menu bar in colour).
      That was the last time: what comes next takes something out first;
    - the music with `src/studio`: under 2,240, 40 more than before 25 December 2026
      for soft and short notes; the next wish takes lines out first. Five games order
      music, the same score is played in three ways, and one of them needs
      interrupts, which no game should have to get right twice;
    - SDL2: under 1,000.

Not in it: engines, scenes, widgets, sessions, matchmaking, rules, random
numbers.

## Code

- Every header says what each result means, 0 above all, and in which order its calls come.
- What a game gives a call lies within what the header names: that is not checked, and
  a wrong number is the game's fault. Where nothing would show it, `GK_GIVEN` stops a
  Debug build on a PC (`gk_given.h`). What comes from a network, a disk or a resource
  is checked, always, where it comes in.
- C89, 4 spaces, block comments. `short` and `long` for what is stored; `int`
  has 32 bits on every machine here, `long` 64 on a PC.
- The layers are CMake libraries: a file that reaches further does not compile.
- In what runs for each cell: no divide, no float, no Toolbox trap.
- On a 68k Mac never call a Toolbox routine that returns a struct: see
  `mac/gk_speaker.c`. The pretended Toolbox has such a call only for a PowerPC.
- Complexity 15, 80 lines, 7 parameters, no dead code, no copies: target
  `health`. Four in five changes to the code must make a test fail, in the plain
  part, the Mac's and SDL's each: target `mutants`. One that lives gets a test,
  or its code goes, or a `mull-ignore` with the reason why nothing differs. "The
  sanitizer stops" is one: `tools/check.sh sanitize` fails, and was seen to. That tool
  changes sums and comparisons; `tools/leave-out.sh` leaves out an assignment or a call,
  each in its turn, and all of them must be noticed, or say `leave-out: why`.
- `src/core/tune.*` came from the composer's repo and is changed here; so is
  `src/studio`, whose tests stay there. `demo/music` is made by its `compose`
  from `demo/music/scores`.
- Standard tools only; shell as short glue; no Python.
- All C for a 68000 is built with `-fno-fold-mem-offsets`: CMakeLists.txt says why.
  A new target for a 68000 needs it too, a new test `gk_limit`.
- A routine that got slower shows in `tests/cycles.txt`; where its cycles go,
  `WHERE=GkDirty_Add cmake --build out/68k --target profile` in the box `mac`. The PC never runs the
  68000's assembler: `tools/check.sh 68k` does.
- What a real or emulated Mac taught is said where the code is: read the
  comments of `gk_screen.c` and `gk_input.c` before changing them, and run the
  demo on both kinds of Mac after.

## Rules

- Run `tools/check.sh` and `health` before a commit. Commit files by name.
  GitHub's Actions are off while the repo is private: these two and `mutants`
  are the steps of `ci.yml`, in containers, all but macOS. There the mutants run once a week.
- `tools/box.sh`, `tools/mutants.cmake`, `tools/leave-out.sh`, `tools/leaveout.c`: the same
  file in every repo. `cmake/health.cmake`
  and `cmake/sim68k.cmake`: the games include them from here.
- A change of a header is a change in every game: say in the commit what they
  must do.
- No machine names, addresses, ROMs or system files here.

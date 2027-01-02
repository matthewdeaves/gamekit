# GameKit in a game: how, what goes wrong, and what changed

[demo/ball](demo/ball) is a whole small game. This page is for whoever brings a
game that exists, or takes a newer GameKit.

## How a game takes it

**Pin a folder that stands still**, a git worktree at one commit, mounted read only
in the container, and write the commit into the game's CLAUDE.md.

```cmake
add_subdirectory(${GAMEKIT_DIR} ${CMAKE_BINARY_DIR}/gamekit)
target_link_libraries(Game gk_platform peertalk clog)   # the Mac program
target_link_libraries(game_view PUBLIC gk_core)         # a plain layer
```

Tests on Linux that draw nothing on a screen: `set(GAMEKIT_SDL OFF CACHE BOOL "")`
before `add_subdirectory`. `gk_core`, `gk_pages` and `gk_help` are there all the same.

**One part, one commit, one bench.** The order that worked: cells and drawing
(`gk_bits1`, `gk_pic`, `gk_font`), the screen, input and start, sound, then files,
clock and wire. Run the game's bench on a Mac SE for the commit and for the one before
it, one after the other on the same machine; never compare with a figure of another
day. More than 1 % slower in any scene: do not commit it, and tell GameKit why. What
each call costs on a 68000 is in `tests/cycles.txt`, in cycles; the screen, input and
sounds, which need a Mac, in `demo/bench-se.txt`, in milliseconds.

**Screen before input.** With `gk_screen` but still its own events a game calls, all
in `gk_mac.h`: `GkMac_Exposed` between `BeginUpdate` and `EndUpdate` (1: the game draws
all of it again), `GkMac_Suspend`
when another program comes or goes, and `GkMac_ToPicture` for a click. With
`gk_input` these calls go.

**A game with a window of its own** takes what lies below the screen: `gk_core`,
`gk_app`, `gk_sound`, `gk_tune`, `gk_file`, `gk_time`, and `GkReport_Line` and `_Save`.

**Never edit GameKit from a game.** What is missing or wrong is changed there.

## Why do I see, hear or get nothing?

| What | Look here |
|---|---|
| The picture stays white, or old | `GkScreen_Touched` for what was drawn, then `GkScreen_Show`; not while `GkScreen_Covered` |
| Black and white, or slow, on a colour Mac | `ask.colours` is 0, or `GkScreen_Why()` says it: the monitor shows fewer than 256 colours, or thousands, or is smaller than 640 x 480; System 6 without 32-Bit QuickDraw |
| All of it in black, in colour | `GK_WHITE` is entry 0 of your list and `GK_BLACK` entry 1; a list of zeros is black |
| A system error on a Mac with 1 MB, before anything is seen | too little memory for Retro68's own start: `gk_enter()` |
| The game ends at once | `GkApp_Start` or `GkScreen_Open` gave 0: the first says why by itself, for the other show `GkScreen_Why()` with `GkApp_Say` |
| No sound | one sound: too little memory for it in the game, or its id is not in the program; `GkSound_Open` gave 0: none of them is there, or this Mac cannot play, or the system itself has no memory left for a channel, whatever the game has free: other programs must quit; the Mac's own volume is 0; `GkSound_On(0)`, or `GkSound_Away(1)` and no `GkSound_Away(0)` at `GK_BACK` |
| Some sounds, never this one | its rank is lower than what plays; a Mac SE has one voice |
| No music | `GkTune_Open` gave 0: 35 to 55 KB are not there, or a Mac II or later has no Sound Manager 3 (System 7.0 and before); `GkTune_Open` before `GkSound_Open`; `GkTune_On(0)` or `GkTune_Away(1)`; a tune of another bank, which is not loaded: all of a folder comes from one run of `compose`; a beep of the system's on an old Mac: `GkTune_On(1)` |
| Fewer voices than in the composer's | a slow Mac: `GkTune_Spare` |
| No music or sound on a PC | `data` is not beside the program, or `gk_music`'s files are not in its sources |
| No keys | another program is in front; `GkInput_Next` is not called until it gives 0 |
| No held key | `GK_BUSY` leaves out repeats: `GkInput_Keys` and `GK_IS_DOWN` |
| No `GK_MOVE`, no `GK_RELEASE` | they come only with `GK_MOUSE` |
| No menu bar | in colour it is away until the pointer touches the upper edge, on a page without `GK_BUSY` that shows the pointer |
| No About | item 1 of the first menu comes as `GK_MENU`, and that menu must be the first in the list |
| The other program has no menu bar | `acceptSuspendResumeEvents` in the `SIZE` resource |
| The settings are gone | `GkFile_Open` before the first read, with the same name: before it nothing is read or written, and both give 0; on System 7 they are in the Preferences folder, not beside the program |

## Traps

| Trap | What to do |
|---|---|
| In 1 bit a colour is `GK_WHITE` (0) or `GK_BLACK` (1; anything but 0 is black) | the game turns its own colour numbers into these |
| A `GkPic` has no clip, only its size | draw into a second `GkPic` that is the part: `bits` moved on by whole rows and an even number of bytes, `w` and `h` smaller |
| Every row of a cell is read 4 bytes wide, also when `w` is 16 | the picture data needs 2 bytes more after its last row |
| A click may lie outside the picture | on the black around it x or y is below 0, or past `w` or `h`: look before it becomes an index |
| Pictures, cells and `rowBytes` are even | our compiler puts a `char` array at any address, and a 68000 stops at an odd one. Allocate it, or declare it as `short`, or as a `union` of the bytes, first, and a `short` |
| A `long` has 8 bytes on a PC | picture data are bytes, not longs |
| `GkBits1_Copy` takes the same columns on both sides | for another place move the pointers by whole words |
| `kGkFont` starts at the space, and its highest bit is leftmost | other fonts of 8 x 8 often start at 0, lowest bit leftmost |
| After `GkScreen_Show_From` the picture of `GkScreen_Open` is old in that place | the game draws there before it touches it, and all after `GK_REDRAW`; `GkScreen_Colours` in thousands of colours shows the old one for a moment |
| Without a buffer what is drawn is seen being drawn | hide the pointer first; draw all after `GK_REDRAW` and after `GK_BACK` |
| `GkScreen_Covered` takes a Mac SE 0.4 ms | once a pass, not once a drawing |
| `GkInput_Next` must be called until it gives 0 | a loop that stops early leaves the pass open, and the next one is short |
| The Menu Manager holds the program while a menu is open, and one let go without a choice gives no event | the game's clock must catch up by itself. In a menu hook: no `GkInput`, no `GkScreen` |
| The items of the menu bar cannot be greyed at the click | grey them when the page changes |
| The third menu given to `GkApp_Start` is Edit | a game with other menus there puts an Edit before them |
| Code behind `#ifdef __powerpc__` is in no Power Mac program, and nothing says so | Retro68's compiler defines `__ppc__`, `__PPC__` and `__POWERPC__`: ask for `__ppc__`. `gk_health` refuses other names |
| The arrows of a Mac Plus have codes of their own | GameKit makes `GK_CODE_LEFT` and the others of them; a game with its own `GetKeys` must know 0x46, 0x42, 0x4D, 0x48 |
| `Alert` and dialogs of the game's own | `GkFull_MenuBar(1)`, the dialog, `GkFull_MenuBar(0)`, `SetPort(GkMac_Window())`, draw all |
| Sounds must have their header at byte 20 and 11127 Hz (`gk_snd.h`) | `gk_sounds()` makes them so from WAV files |
| `GkSound_Play` takes a number, not bits | go through the bits from the most important down, no more than there are voices |
| All sounds are in memory, 11 KB a second | a program that needs the memory opens them only while they are on |
| Packs that change in play, loaded and freed, cut the memory up: a Mac SE had 379 KB free after three races of a racing game, the largest piece 199, and the next pack needed 230 | memory for the largest is had once, at the start, and `GkData_Into` fills it. A squeezed pack is read to the end of that memory and unpacked to its beginning, if the unpacking never overtakes what it reads |
| A program that is measured at night must be silent | `GkQuiet_Sounds` before each `GkSound_Open`, and `GkTune_Volume(0)`; on a Mac SE, where that does nothing, no music |
| `GetGWorldPixMap` gives a wrong handle up to 32-Bit QuickDraw 1.2 | `world->portPixMap`, which is right wherever there is a `GWorld` |
| With MacTCP open, a Mac SE plays the first 1 ms of one sound tick in nine wrong, and all of a tick while AppleTalk sends | neither the game nor GameKit holds interrupts back there: open no network where none is wanted |
| The stack that `GkApp_Start` takes is all of it, not what is added | an SE gives 8 KB, and interrupts and MacTCP use the same |
| `GkFile_Write` wants all bytes at once | put head and game together first |
| `GkTime_Micros` wraps after 71 minutes, ticks do not | differences only, and none longer than an hour |
| GameKit logs nothing | log what a call returns |
| A bench of ticks times 16626 passes 32 bits after an hour | multiply differences only |

## Changes

Whoever changes a call says so here, under the version, with what a game must do. The
newest on top.

**1.0**, not out yet. What is gone, for it had one user or none, and that game has it
itself:

| Gone | Instead |
|---|---|
| `gk_clock.h`, `gk_moves1.h` (`GkKeep1`, `GkReady1`) | the game's own |
| `GkStack_Make` | `GkApp_Start`, which takes the stack's size; the rest of `gk_stack.h` is in `gk_bench` |
| `GkBits1_Pack`, `GkBits1_Packed` | `GkBits1_Cell` |
| `GkSnd_Add` | `GkSound_Hum`, which adds up its two loops |
| `GkSound_Take` | `GkSound_Play` with a number that the game picks |
| `GkTune_Take` | `GkTune_Begin_At` |
| `GkTune_Playing`, `GkTune_Figure` | nothing: the game knows what it began |
| `GkWire_PutText`, `GkWire_GetText` | `GkText_Copy` and the bytes one by one |
| `GkMac_Desk` | nothing: `gk_input` sees to the desk accessories |

What is new or other:

- `GkInput_Meanwhile(work)`, for each game in a network: `work` is called while the player
  holds a menu or drags a window. A game drops its own `LMSetMenuHook` and `LMSetDragHook`.
- `gk_enter(Game)` in CMake: a start that also fits a Mac with 1 MB. A game takes its own
  entry out. Then the least memory in the `SIZE` resource decides whether the
  game starts: see that the number is true.
- `GkInput_Keys` and `code` give the arrows of a Mac Plus as `GK_CODE_LEFT` and the others.
  A game drops its own 0x46, 0x42, 0x4D and 0x48, and `SystemEdit` for the third menu.
- `GkEvent` and the numbers of the keys are in `gk_event.h` of `gk_core`; `gk_input.h` brings it.
  `GkButtons` and `GkRecord` are in the layer `gk_pages`, which is there without a
  platform too. Whoever links `gk_extra` has it.
- `GK_SILENCE`, `GK_TICKS_A_SEC` and the sizes of the two pictures, `GK_BIG_W` and the others,
  are in `gk_numbers.h` of `gk_core`, for code without a platform. The old headers bring it.
- `gk_report.h` is in the layer `gk_bench`, which the build that measures links besides. The
  core was 33 lines over its limit of 3,535 and is within it because these 95 left; their
  own limit, 100, was set after counting them. It is 180 now, set before `gk_quiet.h` and
  `gk_stack.h` were written there: silent sounds, and how deep the stack goes on a Mac, which
  four games had each for itself. A game drops its own.
- Whoever links `gk_pages` sees `gk_file.h` too: a test of settings without a platform
  pretends those calls, and needs no path of GameKit's.
- Tunes of format 2 play as they are: nothing need be composed again.
- Quit in a Mac's File menu, the item with the key Q, comes as `GK_QUIT` and no longer as
  `GK_MENU`, also when the Mac is shut down. **What each game must do: every loop that takes
  events ends the program at `GK_QUIT`, wherever it is**; a page that waits, loads or connects
  too. It ends at once and never asks, for Shut Down chooses Quit as the player does, and
  would stand waiting for the answer; an item or a key that only leaves the round may ask.
  Long work that looks at no events asks `GkInput_Next` once a second. After a `GkApp_Say`
  that Quit ended, it comes as the next event. `tools/quits.sh` chooses it on each page of
  the game's tour and fails where the game goes on.
- With `GK_BUSY` a Mac's other programs get no time at all, not twice a second as before: on
  Power Macs one of them kept the machine for 0.1 to more than 1 second. Keys, clicks in the
  picture and Command-Q come as ever. A file copy or a server behind the game stands still
  for the whole round. The network does not need them: in 25 minutes of play between two
  real Power Macs, one with Open Transport and one with MacTCP, each of some 30,000 messages
  each way arrived, in order, with no silence above 7 ticks where one came every 6. (That
  build still gave the others one turn a minute, which is out again.)
  What a game must do: give time where nobody notices it, with `GkInput_Next` without
  `GK_BUSY` on each title, card, menu and pause, between two rounds, and while
  `GkScreen_Covered`. Waiting in play for the next picture is not such a moment. Also once
  the game has loaded, for what began with it. A long picture that is drawn before play is a
  page like the others.
- A game with a loop of its own, with the Mac's menus, dialogs and windows, does not use
  `GK_BUSY` at all, but keeps the same rule: while something slides it makes no event call
  and only looks whether a click or a key waits; in a long calculation it looks so about
  every 60 ms and makes an event call only when something waits; while the player thinks, or
  another program is in front, the others get their time as always.
- On a PC a pass with `GK_BUSY` waits for up to 1 ms too: a game in play no longer takes a
  whole processor. Nothing to do; a game that waited by itself there need not.
- With Sound Manager 3 one channel plays all, music, sounds and the hum, in place of five,
  at 22,050 samples a second: 0.9 % slower and lower than before. `GkTune_Spare` says
  nothing on a Power Mac any more, which always has the time for all voices.
  A game's busiest scene with music and sounds, without the loudspeaker, in pictures a
  second: 42.4 for 35.8 on a fast 603e, and 24.7 for 24.3 on a 603 of 75 MHz, where
  silence would give 29.7. Nobody has listened to it on a real Mac yet.
  Nothing to do. A game that plays sounds through channels of its own beside GameKit's
  music drops them for `gk_sound`, or it pays for each.
- `GkData_Into` is in `gk_into.h` of `gk_extra`.
- `GkTune_Away(1)` and `GkSound_Away(1)` at `GK_AWAY`, both with 0 at `GK_BACK`. `GkTune_On` and
  `GkSound_On` are the player's own switch alone. A game drops the flag that kept the
  two apart, and its `On` at `GK_AWAY` and `GK_BACK`.
- `GkInput_Waits()`: a key or a click is in line. A page takes all that waits
  and then draws once: `while (GkInput_Next(&e, 0)) ...`, then the picture. Choices
  come from `GK_KEY`, never from `GkInput_Keys`.
- `GkMem_Spare(bytes)` in `gk_mem.h`, for a program that links `gk_extra`. Whoever asked
  with `malloc` and `free` in a row asks here: a compiler leaves the two out. Open the
  network before what the game can do without.
- `gk_sounds(SOUNDS ...)` also writes `sounds.h` with a name for each sound, and
  `GkSound_Open` takes NULL for the ranks: all are equal.
- `gk_program(Game Gcre main.c ${SOUNDS})` in CMake makes a small game for a Mac or a PC,
  without an `.r` of its own.
- Whoever does not look at what `GkFile_Write` gives is warned. The answer is for the
  player: a save that failed says so on the screen, in one plain sentence, `GK_NOT_SAVED`
  of `gk_record.h`. A `(void)` in front is not the cure.
- Also of `gk_extra`: `GkRecord` keeps settings and scores, `GkButtons` says which button was
  pressed.
  A game drops its own code for these. What was saved in its old form counts as none.
- `GkScreen_Show_From` shows its own part only, on a PC too: what was touched before it
  waits for `GkScreen_Show`, as on a Mac.
- On a PC `held` is what was held when the key went down, and Option with the key left
  of 1 is Esc.
- A tune with 0 ticks a bar, or a bank whose instrument has the attack 0, is refused as damaged.
- GameKit and the layers of `gk_layer` are built with `-O2` where neither
  `CMAKE_BUILD_TYPE` nor `CMAKE_C_FLAGS` says anything.
- A game with its own driver for the sounds of an SE gives a `kGkSe` of its own, and
  `gk_se.c` is not in the program: see `mac/gk_music.h`.

**0.9.0** is the first version that has a number.

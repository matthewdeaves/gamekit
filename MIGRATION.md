# GameKit in a game: how, what goes wrong, and what changed

[README.md](README.md) has a whole small game. This page is for whoever brings a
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
before `add_subdirectory`.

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
| Black and white, or slow, on a colour Mac | `ask.colours` is 0, or `GkScreen_Why()` says it: the monitor shows fewer than 256 colours, or thousands; System 6 without 32-Bit QuickDraw |
| All of it in black, in colour | `GK_WHITE` is entry 0 of your list and `GK_BLACK` entry 1; a list of zeros is black |
| A system error on a Mac with 1 MB, before anything is seen | too little memory for Retro68's own start: `gk_enter()` |
| The game ends at once | `GkApp_Start` or `GkScreen_Open` gave 0: the first says why by itself, for the other show `GkScreen_Why()` with `GkApp_Say` |
| No sound | one sound: too little memory for it, or its id is not in the program; `GkSound_Open` gave 0: none of them is there, or this Mac cannot play; the Mac's own volume is 0; `GkSound_On(0)` since the last `GK_AWAY` |
| Some sounds, never this one | its rank is lower than what plays; a Mac SE has one voice |
| No music | `GkTune_Open` gave 0: 35 to 55 KB are not there, or a Mac II or later has no Sound Manager 3 (System 7.0 and before); `GkTune_Open` before `GkSound_Open`; `GkTune_On(0)`; a tune of another bank, which is not loaded: all of a folder comes from one run of `compose`; a beep of the system's on an old Mac: `GkTune_On(1)` |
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
| The arrows of a Mac Plus have codes of their own | GameKit makes `GK_CODE_LEFT` and the others of them; a game with its own `GetKeys` must know 0x46, 0x42, 0x4D, 0x48 |
| `Alert` and dialogs of the game's own | `GkFull_MenuBar(1)`, the dialog, `GkFull_MenuBar(0)`, `SetPort(GkMac_Window())`, draw all |
| Sounds must have their header at byte 20 and 11127 Hz (`gk_snd.h`) | `gk_sounds()` makes them so from WAV files |
| `GkSound_Play` takes a number, not bits | go through the bits from the most important down, no more than there are voices |
| All sounds are in memory, 11 KB a second | a program that needs the memory opens them only while they are on |
| A program that is measured at night must be silent | `GkData_Load` each `'snd '` before `GkSound_Open` and set its bytes from 42 on to 128: it is the same memory |
| `GetGWorldPixMap` gives a wrong handle up to 32-Bit QuickDraw 1.2 | `world->portPixMap`, which is right wherever there is a `GWorld` |
| With MacTCP open, a Mac SE plays the first 1 ms of one sound tick in nine wrong, and all of a tick while AppleTalk sends | neither the game nor GameKit holds interrupts back there: open no network where none is wanted |
| The stack that `GkApp_Start` takes is all of it, not what is added | an SE gives 8 KB, and interrupts and MacTCP use the same |
| `GkFile_Write` wants all bytes at once | put head and game together first |
| `GkTime_Micros` wraps after 71 minutes, ticks do not | differences only, and none longer than an hour |
| GameKit logs nothing | log what a call returns |
| A bench of ticks times 16626 passes 32 bits after an hour | multiply differences only |

## Who calls what

Rule 1 of [CLAUDE.md](CLAUDE.md): two users, or it goes back to the game it came from.
Counted on 25 December 2026 on each game's newest branch, by
`tools/parts.sh users FOLDER@BRANCH...`, and not the final count: Chess Barons and Battle
Clans have still to take most of it. "GameKit" is its demo or another of its parts. What
has one user when all six are on one version goes back.

| Header | Functions | Users |
|---|---|---|
| `gk_bits1.h` | `GkBits1_Cell`, `GkBits1_Copy` | FuseBots, Deep Ping, Battle Clans, Tiny Thunder, Midnight Freight, GameKit |
| `gk_dirty.h` | `GkDirty_Add` | GameKit |
| `gk_font.h` | `GkFont_Text` | Deep Ping, Battle Clans, Tiny Thunder, Midnight Freight, GameKit |
| `gk_name.h` | `GkName_Tidy` | GameKit, in `GkApp_Owner` |
| `gk_text.h` | `GkText_Add`, `GkText_Add_Number`, `GkText_Copy`, `GkText_Cut`, `GkText_Form` | GameKit (new; ordered for all six games) |
| `gk_pic.h` | `GkPic_Fill`, `GkPic_Frame` | Deep Ping, Battle Clans, Tiny Thunder, GameKit |
| `gk_snd.h` | `GkSnd_Read`, `GkSnd_Soft`, `GkSnd_Words` | GameKit |
| `gk_voice.h` | `GkVoice_Take` | GameKit, in `GkSound_Play` |
| `gk_wire.h` | `GkWire_Get16` | FuseBots, Tiny Thunder, Midnight Freight |
| `gk_wire.h` | `GkWire_Get32`, `GkWire_Put32` | Tiny Thunder, Midnight Freight, GameKit |
| `gk_wire.h` | `GkWire_Get8`, `GkWire_Put8` | Tiny Thunder, Midnight Freight |
| `gk_wire.h` | `GkWire_Open` | FuseBots, Tiny Thunder, Midnight Freight, GameKit |
| `gk_wire.h` | `GkWire_Put16`, `GkWire_Read` | FuseBots, Midnight Freight |
| `gk_app.h` | `GkApp_Check`, `GkApp_End`, `GkApp_Say`, `GkApp_Speed`, `GkApp_Start` | Deep Ping, Tiny Thunder, Midnight Freight, GameKit |
| `gk_app.h` | `GkApp_Owner` | Deep Ping, Midnight Freight, GameKit |
| `gk_data.h` | `GkData_Free` | Tiny Thunder, Midnight Freight, GameKit |
| `gk_data.h` | `GkData_Load` | Deep Ping, Tiny Thunder, Midnight Freight, GameKit |
| `gk_file.h` | `GkFile_Open`, `GkFile_Read`, `GkFile_Write` | FuseBots, Deep Ping, Battle Clans, Tiny Thunder, Midnight Freight, GameKit |
| `gk_file.h` | `GkFile_Text` | GameKit, in `GkReport_Save` |
| `gk_input.h` | `GkInput_Meanwhile` | GameKit (new; ordered for Deep Ping and Chess Barons) |
| `gk_input.h` | `GkInput_Keys` | Deep Ping, Tiny Thunder, GameKit |
| `gk_input.h` | `GkInput_Next` | Deep Ping, Tiny Thunder, Midnight Freight, GameKit |
| `gk_report.h` | `GkReport_Line`, `GkReport_Save` | FuseBots, Deep Ping, Tiny Thunder, Midnight Freight, GameKit |
| `gk_report.h` | `GkReport_Show` | Deep Ping, Tiny Thunder, GameKit |
| `gk_screen.h` | `GkScreen_Close`, `GkScreen_Covered`, `GkScreen_Direct`, `GkScreen_Open`, `GkScreen_Pointer`, `GkScreen_Show`, `GkScreen_Touched`, `GkScreen_Why` | Deep Ping, Tiny Thunder, Midnight Freight, GameKit |
| `gk_screen.h` | `GkScreen_Show_From` | nobody yet (new; Tiny Thunder's race, Chess Barons' pages) |
| `gk_screen.h` | `GkScreen_Colours` | Tiny Thunder, Midnight Freight, GameKit |
| `gk_sound.h` | `GkSound_Close`, `GkSound_On`, `GkSound_Open`, `GkSound_Play` | Deep Ping, Tiny Thunder, Midnight Freight, GameKit |
| `gk_sound.h` | `GkSound_Hum` | Tiny Thunder, Midnight Freight, GameKit |
| `gk_speaker.h` | `GkSpeaker_Close`, `GkSpeaker_Hum`, `GkSpeaker_Open`, `GkSpeaker_Start`, `GkSpeaker_Stop` | GameKit |
| `gk_time.h` | `GkTime_Micros` | FuseBots, Deep Ping, GameKit |
| `gk_time.h` | `GkTime_Ms` | Tiny Thunder, Midnight Freight |
| `gk_time.h` | `GkTime_Ticks` | Deep Ping, Tiny Thunder, Midnight Freight, GameKit |
| `gk_tune.h` | `GkTune_Begin_At` | nobody yet (`GkTune_Take` in Midnight Freight, until its next pin) |
| `gk_tune.h` | `GkTune_Break` | Deep Ping; ordered for Battle Clans, Tiny Thunder and Midnight Freight in the composer's contract |
| `gk_tune.h` | `GkTune_Close`, `GkTune_On`, `GkTune_Open`, `GkTune_Play`, `GkTune_Spare` | Deep Ping, Tiny Thunder, Midnight Freight, GameKit |
| `gk_tune.h` | `GkTune_Layers` | Deep Ping, Midnight Freight, GameKit |
| `gk_tune.h` | `GkTune_Volume` | Tiny Thunder; ordered for FuseBots and Battle Clans there |
| `gk_full.h` | `GkFull_Bar` | GameKit |
| `gk_full.h` | `GkFull_Enter`, `GkFull_Keep`, `GkFull_Leave`, `GkFull_MenuBar` | FuseBots, GameKit |
| `gk_leave.h` | `GkLeave_Do`, `GkLeave_Forget` | GameKit |
| `gk_mac.h` | `GkMac_Bar`, `GkMac_Command`, `GkMac_Exposed`, `GkMac_Gestalt`, `GkMac_Has`, `GkMac_Manager`, `GkMac_Mouse`, `GkMac_Suspend`, `GkMac_System`, `GkMac_ToPicture`, `GkMac_Window` | GameKit |
| `gk_net.h` | `GkNet_Clock`, `GkNet_Link`, `GkNet_Loss`, `GkNet_Next`, `GkNet_Open`, `GkNet_Rate`, `GkNet_Send`, `GkNet_Still` | Midnight Freight; ordered for the tests of the five games with a network |
| `gk_odds.h` | `GkOdds_Run`, `GkOdds_Seat`, `GkOdds_Share` | Tiny Thunder (its measuring tool, after its r2); open to Deep Ping and Battle Clans |

What a game still has of its own though GameKit has the same, and why:

| Game | Its own | GameKit's | Why, and what is to be done |
|---|---|---|---|
| FuseBots | `src/sound_mac.c`, the driver of the SE (`Fill` and around it) | `gk_sound`, `gk_se` | older than GameKit's, which came from it and takes 5 % of the time, not 20: move |
| FuseBots | `src/input*.c`, `src/renderer*.c` | `gk_input`, `gk_screen` | four players on one keyboard, and 64-pixel art on a PC: stay |
| Chess Barons | `mac/leave.c`, `mac/sound.c`, the opening half of `mac/gfx_mac.c`, `mac/files.c` | `gk_leave`, `gk_sound`, `gk_screen`, `gk_file` | written before GameKit: move, one part a commit; the games' files that a player names stay |
| Battle Clans | `mac/video.c`, `mac/fullscreen.c`, `mac/sound.c`, `src/rects.c` | `gk_screen`, `gk_full`, `gk_sound`, `gk_dirty` | copies out of FuseBots and Deep Ping from before GameKit: move |
| Deep Ping | `mac/enter.c` | `gk_enter()` | GameKit's came from it on 25 December: move |
| Deep Ping, Midnight Freight, Tiny Thunder, Battle Clans; FuseBots | `player/tune.[ch]`, `studio/` in `tools/music`; in `tools/art/music` | `src/core/tune.c`, `src/studio` | `compose` must play what ships: see under Changes |
| Battle Clans, Chess Barons | `tools/sim68k`; a `CHECK` of their own, as in Deep Ping and FuseBots | `cmake/sim68k.cmake`, `tests/help/check.h` | older copies: move with the pin |

## From f323945 or older to this, in the order to do it

One step, one commit, the game's tests after each. Whys and details are under Changes.

1. **The pins**, all at one time: GameKit here, clog, and PeerTalk 2.0.0 with the names it
   has now: `PT_GetPeerIP`, `PT_GetLocalIP` and `PT_GetPeerData` for `PT_PeerIP`,
   `PT_LocalIP` and `PT_PeerData`, same arguments. Its `PT_Status` names change too: its own
   notes say how. `PT_OnOtherApp` is in `src/platform/posix/pt_other_app.h`, for the hub
   only: a game does not include it.
2. **What does not build.** `GkTune_Take` is `GkTune_Begin_At`. `GkSound_Hum(loop, halves)`
   has one loop. Two programs with the same sounds, or a program of the game's own that
   takes them: `add_dependencies(... make_SOUNDS)`. `GkTune_Figure`, `GkTune_Playing`,
   `GkSound_Take`, `GkBits1_Pack` and `GkStack_*` are gone (Deep Ping keeps `gk_stack` of
   1841b8d in its `mac`). What was one game's comes home: Midnight Freight and Tiny Thunder
   have a patch, with its tests.
3. **What builds and would be wrong.** `GkFile_Open` before any other `GkFile` call.
   `GkScreen_Why` after a success is a hint, not a fault. The third menu is Edit, and GameKit
   serves it: `SystemEdit` goes. A game that draws to its window itself, or calls
   `GkScreen_Show_From`, draws all again on `GK_REDRAW`.
4. **The network while a menu is held**: `GkInput_Meanwhile(work)` after `GkScreen_Open`.
   Delete Deep Ping's `While_Menu`, `Watch_Menu` and `LMSetMenuHook`.
5. **Text**: `GkText_Form(GK_FIELD(line), ...)`, `GkText_Copy`, `GkText_Add` for every bare
   `sprintf`, `strcpy`, `strcat`; then `gk_bounded(...)`, so that none comes back. A test goes
   over all sentences with the longest names and asks `GkText_Cut() == 0`. Delete the
   game's own `text.[ch]`.
6. **What GameKit does now**: delete `mac/enter.c` for `gk_enter` (Deep Ping), `canvas.c`
   (Midnight Freight; `direct` is 0), `layer()` for `gk_layer`, `tools/set-bundle-bit.sh`
   for `gk_bundle_bit`, `se.sh` and the like for `tools/start-se.sh` and
   `tools/start-os9.sh`, `mac/leave.c` for `gk_leave`.
7. **Tests**: `tests/help/check.h`, `gk_net.h` and `gk_odds.h`, `tests/fake_mac/disk.h` (a disk
   whose calls fail when told to), and `gk_simulated_test` for the game's own `tools/sim68k`.
   Run the tests as 68000 code too: a field that overflows there may not on a PC.
8. **Look once**: `tools/start-se.sh` with the game's script, which fails at an odd address,
   and the bench beside the old one.

Not with the pin, but after it: `tools/music` out of GameKit, screens and sounds that two
games still have of their own (the table above).

## What the games asked for

The numbers are those of the wishes in the game's own `docs/library-wishes.md`; T is Tiny
Thunder, M Midnight Freight, D Deep Ping. *Next* comes as a part of its own.

| Wish | From | |
|---|---|---|
| A part of the game's own picture straight to the screen | T6 | `GkScreen_Show_From` |
| Other colours while the game runs | T5, M16, M31 | `GkScreen_Colours` |
| A motor | T8, M5 | `GkSound_Hum` |
| Short sounds with a strength | M5 | refused: near and far are two sounds, made so |
| A tune player that starts at a given time | M6 | `gk_tune` |
| The pointer not asked for at each area; a dear copy | M12, M14 | done in `GkScreen_Show` |
| A black window before the first picture | M34 | done |
| The network answered while a menu is held | M11 | `GkInput_Meanwhile` |
| The menu bar comes to the pointer in colour | M35 | done |
| A look at the memory before a 68000 program starts | D | `gk_enter` |
| The bundle bit, layers, the simulator in CMake | M18, M38, T10 | `cmake/` |
| Two programs with the same sounds in one build | T11 | `make_SOUNDS` |
| More machines, a clock each, one-way loss in the pretended network | M10, M25 | `tests/help/gk_net.h` |
| A masked, clipped cell in 8 bits | M1, M15 | next: five games have their own |
| Settings with a version and a sum | T13 | next, with it |
| One place for a talk between two machines | M9, M27 | next, on trial with two games |
| One tool that makes the music | all | next: `tools/music` |
| A ground that scrolls, cells made ready, packs of pictures | T1, T3, T4, M13 | refused: one game each; it moves here when a second needs it |
| Things that must be there once, the list of a whole picture, one clock over the network | M28, M4, M7 | refused for the same reason |
| The beam of a Mac SE; whole-number sine and root | T7, T12 | refused for the same reason |
| Another sound in a place, sounds for each kind of machine | M33, T9 | refused for the same reason |
| A net parted, a machine started anew by one call | M29 | refused: a loop over `GkNet_Link` in the one test that wants it |
| One bit on a screen of 8 made quicker | T14 | refused: 256 colours are the way there, and quicker |
| A clock finer than a tick on System 6 | M17, T14 | refused: it means a timer of the machine's own beside the system's, for benches alone; many rounds between two ticks tell as much |
| 32 bits and the screen's own size on a modern Mac | M2 | open: it doubles each game's pictures and drawing; no second game has asked |
| Greetings | M8 | refused: words are the game's |

## Changes

A game writes the commit it was built with into its CLAUDE.md. Whoever changes a
call here says so in this list, with what a game must do. What is new to a game:
`git diff ITS_COMMIT NEW_COMMIT -- MIGRATION.md`, run in this repo.

**0.1.0**, not released. The newest on top.

After 89f197c (26 December 2026).

*It does not build until this is done:*

- `GkSound_Missing` is gone: no game called it. `GkSound_Open` gives 0 when none of the
  sounds is there; a build that names a sound it lacks is caught by a test of the game's.

*It builds, and may do another thing:*

- Any key is a `GK_KEY`, on a Mac and a PC alike. F1 to F15, Home, End, Page Up and Down,
  Help, forward Delete and a letter with an accent have `key` 0, and `code` says which it
  is. On a PC they were not told at all, on a Mac `key` was a number that `gk_input.h` did not
  name. A name typed by the player must skip `key` 0; "press any key" is any key now.
- `GkText_Form` stops at `%lx` and `%lu`, and counts them as cut, as it did with `%x`;
  a form that ended in `%l` was read past its end.

*Cured or quicker, nothing to do:*

- On a black and white Mac with a buffer, what another window had covered stayed empty
  until the game drew there. GameKit now shows the whole picture as soon as it can.
- `GkInput_Meanwhile` gives back the hooks that a system extension had there, and touches
  no other's. A patch of `ExitToShell` that came after ours stays.
- `tests/help/gk_net.h`: `GkNet_Clock` goes on evenly when `now` goes over its end.
- Letters in 8 bits are drawn by rows, in half the time: 20 take a 68000 94,696 cycles, not 182,582.

*Said, and true before:*

- `GkFile_Write` gives 0 also when all is written and only the disk's last word failed. What
  is there is whole: the old file or the new.
- On a Mac all programs keep their files in one folder: a file's name must have the game's
  name in it, "Ball Settings".

After e8c3dd5 (26 December 2026).

*A game may now use:*

- `GkInput_Meanwhile(work)`: while a menu, a pop-up or a dragged window is held, a Mac's
  system keeps the program, and after 8 s the others take this player for gone. Now `work`
  runs meanwhile: it polls the network and answers, draws nothing and asks for no events.
  Deep Ping's `While_Menu` and `Watch_Menu` in `mac/main.c` go, with the `LMSetMenuHook` at
  its end; Chess Barons, whose event loop is its own, calls `GkInput_Meanwhile(0)` when it is suspended and
  `GkInput_Meanwhile(work)` at the start and when it is back: else its `work` would be called
  from the menus of the other program.
  While another program is in front `GkInput_Next` keeps the hooks out, so `work` runs only for the
  game's own menus; and it always has the game's A5.
- With no memory for its callback the Sound Manager's channel is not opened: `GkTune_Open`
  gives 0, where a Power Macintosh played 0.13 s and then nothing.
- `gk_net`: `net.now` may go over the end of an unsigned long. Set it before the first link.
- `GkText_Form(GK_FIELD(line), "%s: %d of %ld", name, n, all)` as `sprintf`, but it knows
  `%s`, `%d`, `%ld`, `%c` and `%%` only, and never writes past the field. The compiler
  checks the arguments. 33 letters take a Mac SE 0.9 ms. `GkText_Cut()` counts what was cut
  since the program began: a test goes over all sentences with the longest names, and asks
  that it is 0. For Chess Barons' and Tiny Thunder's `src/rules/text.[ch]`, Deep Ping's
  `src/text.[ch]` and every bare `sprintf`.
- `include(${GAMEKIT_DIR}/cmake/bounded.cmake)` and `gk_bounded(src mac server)` after the
  target `health`, whatever that is made of: a bare `strcpy`, `strcat`, `sprintf`, `strncpy`,
  `strncat` or `vsprintf` fails it. `snprintf` knows its end and may stay.
- `cmake/layers.cmake`: `gk_layer(NAME FROM src/rules ON ...)` for the `layer()` that three
  games have of their own. It turns warnings into faults, and gives a 68000 program the flag
  against GCC's fault; `${GK_68K_C}` has it for files outside a layer.
- `cmake/bundle.cmake`: `gk_bundle_bit(PROGRAM)` for a game's `tools/set-bundle-bit.sh`.
- `tools/start-se.sh` always reports words at odd addresses, and fails if the game's
  program reads or writes one: a real 68000 stops there with a bomb. `MODEL=MacII` starts
  another Mac. `tools/start-os9.sh` starts a PowerPC program on OS 9 as a script says.
  A game keeps its scripts, not its `se.sh`.
- `tests/help/gk_net.h`, the pretended network, is here again, as it was: five games need
  one. Midnight Freight deletes what it was given.

*Not needed any more:*

- Midnight Freight's `src/app/canvas.c`: `GkScreen_Show` no longer asks the system where
  the pointer is. Each further area costs 1,888 cycles, of which the copy of 32 x 24 takes
  some 1,550 (`tests/cycles.txt`). Open the screen with `direct` 0, and it has the buffer.

After 2543041 (25 December 2026).

*It does not build until this is done:*

- What one game alone called is back in it, as a patch with its tests, under the same
  names: Midnight Freight has `gk_clock`, `GkReady1`, the names in a message
  (`GkWire_PutText`, `_GetText`) and, for its tests, `gk_look` and `gk_net`; Tiny Thunder
  has `GkKeep1`.
- `GkTune_Figure` is gone, as no game called it: a figure in a tune bank is skipped, so
  every folder that `compose` wrote still plays. So are `Studio_MakeFigure` and
  `Studio_TriadAt`; `chord.h` is `touch.h`.

*It builds, and does the wrong thing:*

- `GkMac_Exposed` says whether the game must draw. Only a game with its own events calls it.

*A game may now use:*

- `GkScreen_Show_From`: a part of a picture of the game's own goes to the screen at once,
  in one copy: Tiny Thunder's 640 x 360 took an emulated Mac II 401 ms, not 462.
  Chess Barons has its pages in pictures with a colour table of their own, for which the
  system looks up every dot; through this call it does not.

*Cured, nothing to do:*

- The window is black until the first picture, not white (Midnight Freight, 2 s).
- System 6 before 6.0.4 has no Gestalt: the program stopped there. Now it is black and
  white on it.
- A tune whose tempo has a step of 0 ticks, or whose one note lasts longer than 32,767, is
  refused: the player would have run past its end. No tune of ours has either.
- A save on a Mac: the old file is put aside, the new one takes its name, then the old one
  goes. Before, a disk that refused the last step had already lost it. What a stop left
  half done is put right by the next save, and read right before that. Nothing to do; a
  file `NAME.old` may be seen after a crash.
- `GkTune_Break(0)` ends a silence on a Mac too, as on a PC.
- New: `gk_text.h`. `GkText_Copy(GK_FIELD(m.notice), words)`, `GkText_Add` and
  `GkText_Add_Number` in the place of every `strcpy`, `strcat` and `sprintf` into a field:
  they stop at its end and return 0 when the text was cut. `GK_FIELD` takes an array
  only; through a pointer, hand the size down. Have your health fail on a bare one, as
  `cmake/own_health.cmake` does here, and test the longest sentence with the longest names.
- Names of files are cut at 27 letters on a PC as on a Mac.
- On a Mac a press and its release between two looks are told as two events, once each;
  without `GK_MOUSE` no release comes later either. On a Mac SE a sound begins without
  1,480 bytes being filled first.

*For every repo's tests:*

- `tools/leave-out.sh` and `tools/leaveout.c`, the same files in every repo as `box.sh`: they
  leave out one assignment or call at a time and run the tests, which Mull never does. Copy
  both, and write `tests/leave-out.txt`: a line for each source file with the names of its
  tests, the quickest first. The program must be `test_NAME`, its test in ctest `NAME`, and
  `-DSANITIZE=ON` known to CMake or harmless. `tools/box.sh pc tools/leave-out.sh`, or with
  a word of a file's name. With `mac`, `tests/leave-out-68000.txt` and the tests of
  `gk_simulated_test`: what only a 68000 has. A line that lives gets a test, or goes, or
  says `leave-out: why`. The count goes beside Mull's in MUTANTS.md. Add the `.sh` to the
  SCRIPTS of `gk_health`.
- `gk_simulated(NAME LACKS FROM ...)`: a program for the simulator with a Mac's file in it,
  whose Toolbox is only there as far as it is reached: `tests/cycles_mac.c` is one, and
  counts what `GkInput_Next`, `GkScreen_Covered` and `GkScreen_Show` cost.
- `compose`, `tools/music` in Deep Ping, Midnight Freight, Tiny Thunder and Battle Clans,
  `tools/art/music` in FuseBots: its `make.sh` takes `$GAMEKIT_DIR/src/studio/studio.c`,
  `$GAMEKIT_DIR/src/core/tune.c` and `gk_voice.c`, with `-I` for both folders, at the pin.
  The copies `studio/` and `player/tune.[ch]` go. What it writes must be the same files.

After 426a4f8 (25 December 2026).

*It builds, and does the wrong thing:*

- `GkScreen_Why` after a success now also speaks of the monitor: "Set the monitor to 256
  colours ...". It is a hint, as before.
- `GkFile_Read` and `GkFile_Write` before `GkFile_Open` give 0; they used to take the
  folder that happened to be current.
- `gk_music` stops the build when a file of the music folder is missing, and takes a
  relative folder from the game's own.
- A tune or a bank that is damaged, or a tune of another bank, is not loaded: that piece
  is silent. Every folder that `compose` wrote with format 2 or 3 passes.

*A game may now delete, or use:*

- `GkSound_Hum` sees that a loop is another one though it lies at the same address: a
  game may fill one buffer anew, and need not change between two. The same again takes a
  Mac SE 0.1 ms.
- `gk_enter(TARGET)`, one line of CMake after `add_application`: a 68000 program that finds
  less memory than its `SIZE` names as the least says so, by the game's alert 128, and
  ends. Without it System 6 shows a system error before `main`. For every game with some
  300 KB of pictures; the least in `SIZE` must then be true. Deep Ping's `mac/enter.c` and
  its three lines go.
- For a game's CMake: `gk_health` and `gk_tidy` (`cmake/health.cmake`),
  `gk_simulated_budget` and the words DATA and AFTER (`cmake/sim68k.cmake`), and
  `tools/box.sh` and `tools/mutants.cmake`, the same files in every repo.

*Cured or quicker, nothing to do:*

- **A cell into a part of a picture** (a `GkPic` whose `w` is less than its `rowBytes`)
  touched up to 4 bytes to the right of the part, and past the last row of the memory.
  Whole pictures were right, and cost what they did.
- A changed tune is in the next build: before, only a clean build had it.

After 1841b8d and f323945 (25 December 2026).

*It does not build, or not always, until this is done:*

- `GkTune_Take` is `GkTune_Begin_At`: change the name (Midnight Freight, `band.c`). It
  is for the next `GkTune_Play`, on a PC too.
- `GkSound_Hum(loop, halves)` has one loop, not two. After `GkSound_On(1)` it hums
  again by itself, and what is asked for while it is off is kept.
- Gone, as no game called them or one alone: `GkTune_Playing`, `GkSound_Take` (the
  composer's `player/takes.c` has it), `GkBits1_Pack` and `GkBits1_Packed`, and
  `GkStack_Fill`, `_Used`, `_Size`: Deep Ping's `mac/bench.c` takes
  `src/platform/mac/gk_stack.[ch]` of 1841b8d into its own `mac` folder.
- `gk_sounds(SOUNDS ...)` makes a target `make_SOUNDS`. Two programs with the same sounds
  name it in `add_dependencies`, or `make -j2` fails with "Text file busy" (Tiny
  Thunder's `noises`).

*It builds, and does the wrong thing:*

- `GkScreen_Why` after a success is "", or a line for the player who could have
  colours: show it on the title, and never take it for a fault. Tiny Thunder's
  `Stage_Why` must ask it only when `GkScreen_Open` gave 0.
- The third menu is Edit, and its items go to a desk accessory in front; the game gets
  the others. Delete `SystemEdit` (Deep Ping's `Take_Menu`, Chess Barons' `EditMenu`,
  whose Copy stays). A game with another third menu tells us.
- `GkSound_Open` gives 0 when none of the sounds is there. A game puts that
  in its log, or tells the player to give it more memory.
- `GkApp_Start` tells the player itself why it gives 0: delete a game's own words for
  it, or he reads two boxes.
- Everything `gk_tune.h` lists holds when said before `GkTune_Open`, and over a
  `GkTune_Close`: a game that relied on a fresh start on a PC says it again. A break
  ends with its piece; a figure while music is off gives 0.
- `code` is `GK_CODE_NONE` for a key that no Mac has, not that of A. The keypad has its
  codes on a PC too.
- A PC build of type Debug stops at a volume outside 0 to 100 or a break below 0.

*A game may now delete, or use:*

- `GkInput_Keys` says 0 while another program is in front, and the arrows of a Mac Plus
  come as `GK_CODE_LEFT` and so on, in events too: delete a game's own codes (Deep Ping,
  `Held_Helm`; J and L stay).
- `GkApp_Say` leaves the pointer as it was before: a game need not hide it again. On a
  PC it puts no "Sorry" over About, and `\r` works there.
- `GkScreen_Pointer` gives back what was.
- A tune may be of format 3, with soft and short notes; those of 2 sound as before. On
  a PC `music.c` says how a note is touched; the old files fit.
- New for tests: `tests/help/gk_odds.h`, one player with a habit in every seat, and as many
  rounds as it takes to be sure (Deep Ping's `test_balance.c`, Battle Clans'
  `tools/habits.c`, Tiny Thunder's habits).

*Cured or quicker, nothing to do:*

- A Mac II with System 6 and 32-Bit QuickDraw no longer crashes in colour (f323945 has
  it). Only a game that calls `GetGWorldPixMap` itself takes `portPixMap` of the world.
- On the same Mac a list with black several times in it was translated dot by dot, until
  the first `GkScreen_Colours`: a frame of the demo took 848 ms, now 44 (f323945 has it).
- A game that gave other colours while another program was in front, and drew before it
  had its own again, had wrong ones or a slow screen.
- A tick of music lost at `GkSound_On(0)`, a hum two seconds after the last sound, a
  figure's low note and `GkClock_Part` after hours.
- A first save that was cut off is no save: before, a Mac read the part of it.
  `GkFile_Write` leaves a locked file and no copy beside it, and gives 0. On a PC a save
  is on the disk before it counts.
- On a PC the picture is shown once, twice, three times as large, black around it, and not
  in between.
- On a Mac SE music of one voice takes a quarter less time, and large letters half of it
  where they stand at a whole byte.
- Windows was never built or tried, so nothing pretends to know it any more.

Before that:

- `GkSound_Open` returns the number of voices, and copies the ranks.
- Names given to `GkFile` count 27 letters, not 31. `GkFile_Write` writes a new
  file first, which costs a Mac one more file for a moment; a save cut short
  between its last two calls is taken up by the next.
- `GkName_Number` is gone: one game wanted it.
- `colours` may be 0: a game in black and white. `GkScreen_Why` and `GkApp_Say`
  tell the player why a game does not start.
- On a Mac `GK_MOVE` and `GK_RELEASE` tell `held` and `when` too; a call to
  `GkInput_Next` that gives an event sets every field of it. `GK_BUSY` leaves
  out repeated keys on a PC as on a Mac.
- `GkTime_*` on a PC no longer begins again after 49 days.
- New: `gk_tune`, and `gk_music()` for a game's CMakeLists.txt. On a PC GameKit
  now needs a compiler with C11's atomics.
- `GkWire_Read` opens constant bytes. A `Put` costs 30 cycles more.
- The menu bar and the monitor come back on every way out. What a game must undo
  itself goes to `mac/gk_leave.h`: PeerChess's `mac/leave.c` is not needed.
- `gk_sounds()` makes the sounds from WAV files: of the games' `tools/sounds.c`
  only the making stays, not the header and the text for Rez.
- `cmake/sim68k.cmake` and `tools/sim68k` are for the games too: their copies
  can go. `check.h` is in `tests/help`.
- `GkNet` has 16 machines, a link may lose more than others, one way alone
  (`GkNet_Loss`), and a machine may stand still (`GkNet_Still`).
- `GkSound_Open` takes 96 sounds. `GkSound_Hum` keeps a motor going: choose its
  loop with the composer's `player/engine.c`, leave out its `Engine_Tick`.
- On a Mac SE a sound takes 5 % of the time while it lasts, not 20, and begins in
  0.3 ms, not 2.3. The driver is kept for two seconds after the last one, which
  costs nothing to speak of; music that ends does not wait for that. FuseBots'
  `Fill` and all around it can go. The sounds, too, end on every way out.
- `tools/start-se.sh` (with `tools/seprof.c`) and `tools/alone.sh` take the place
  of the games' own `start-se.sh`, `fastse.sh`, `seprof.py` and the lock in
  `build-classic.sh`. A game keeps its script for the emulator.
- New: `gk_clock`, one time for all machines of a game (Midnight Freight's
  `Pace`). `GkNet_Clock` gives a test
  each machine's own clock, wrong by up to a fifth: whoever keeps common time
  hands that to his session, and not `net.now`.
- **`-fno-fold-mem-offsets` for all C of a 68000 program.** GCC 16.1 has that pass
  on from `-O2`, and it writes to wrong addresses. GameKit's own targets and
  `gk_simulated` have it. A game says it before the first `add_subdirectory`, so
  that PeerTalk and clog get it too:
  `if(CMAKE_SYSTEM_NAME STREQUAL "Retro68")`
  `add_compile_options($<$<COMPILE_LANGUAGE:C>:-fno-fold-mem-offsets>)` `endif()`
- A `gk_simulated_test` ends after 15 minutes. Give the game's own tests a
  `TIMEOUT` too, but not in the mutants' build (`gk_limit` in CMakeLists.txt).
- New: `GkTune_Spare(thousandths)`. **Music is measured while it plays, and loses
  voices until it takes no more than 125 thousandths**, also in a game that says
  nothing. On titles, cards and in lobbies say `GkTune_Spare(400)`, before a race
  or a battle what it can spare. The composer's `player/speed.c` is not needed,
  nor is music in play forbidden on a Mac SE any more, if the piece is made for
  it: `macse/` must hold it, and its first voices must carry it alone.
- `GkBits1_Copy`, `GkBits1_Cell`, `GkPic_Fill` and `GkPic_Frame` cost a 68000 10 to
  60 % less (`tests/cycles.txt`) and draw the same. A game changes nothing, and
  its own loops for whole rows (`Moves_Rows` of the racer) can go. A cell whose
  rows are four bytes of mask and four of ink is the cheapest.
- `GkFont_Text` on a 68000 costs a third to four fifths of what it did. It takes 288
  bytes of stack while it draws. A game changes nothing; text may stand at any x now.
- New: `gk_moves1.h`. `GkKeep1` is Tiny Thunder's `Moves_Cell` and `Moves_Back`
  (24 rows at 12 pixels into a word: 4,338 cycles, not 6,276), `GkReady1` Midnight
  Freight's `Ready_Make` and `Ready_Draw`. `Patch.row` was a long and is a short.
- New: `GkScreen_Colours`, other 256 colours while the picture is there: Midnight
  Freight's evening, Tiny Thunder's pool and garden. A game calls it with its next
  list, then `GkScreen_Show`; it draws nothing again, and on a screen of 256
  colours nothing is copied. One change takes 16 ms on an emulated Mac II, most
  of it the wait for the blanking, and 7 on Mac OS 9; in thousands of colours all
  is copied. On the small picture it does nothing. A game that calls it and then
  opens the screen again gives its present list to `GkScreen_Open`.
- A game may have 64 tunes, not 32; with more, `gk_music` stops the build.
- `GkApp_Say` makes its box as high as the text and gives the port back, so it does
  for About too; `\r` begins a new line.
- The Apple menu: all items it has in the game's resource are the game's and come
  as `GK_MENU`, not the first alone.
- On a colour Mac the menu bar is away, and comes when the pointer touches the
  upper edge: on a page where the game calls `GkInput_Next` without `GK_BUSY` and
  shows the pointer. A title without a pointer must show it, or name the keys.
- The 256 colours: the first is white and the last black, in every list. Black or
  white once more in between was slow on a Mac II, where all was translated (7
  cells a second, not 150); GameKit now sees to that, no list has to change.
- A game that compiles the plain part by itself for a simulator takes the `.S`
  files too, and this simulator: it knows `movep`, which the text uses.
- Built for a 68000, GameKit's CMakeLists.txt turns on the language ASM. The
  toolchain of Retro68 has it.

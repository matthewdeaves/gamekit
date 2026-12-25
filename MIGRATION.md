# How the four games come to GameKit

Written against Crown and Tusk d1be8b9, Deep Ping 7a62e43, PeerChess f09ef92
and FuseBots 16d472d (its bench: eacd0f9), all read only. Crown and Tusk has taken step 1
(0e72aba: the same pictures, 5 to 7 % more of them a second while it scrolls).
Line counts are what goes, before the few lines that come.

Order: Crown and Tusk, Deep Ping, PeerChess, FuseBots. The first two have the
screen GameKit offers, one picture in the middle; the others have windows of
their own and take parts.

## The same for every game

**Pin.** Until there is a tag, by folder, as with PeerTalk and clog:
`GAMEKIT_DIR` for CMake and the build script, mounted read only in the
container. Write the commit into the game's CLAUDE.md.

```cmake
add_subdirectory(${GAMEKIT_DIR} ${CMAKE_BINARY_DIR}/gamekit)
target_link_libraries(Game gk_platform peertalk clog)   # the Mac program
target_link_libraries(game_view PUBLIC gk_core)         # a plain layer
```

Tests on Linux that draw nothing on a screen: `set(GAMEKIT_SDL OFF CACHE BOOL "")`
before `add_subdirectory`.

**One step, one commit, one bench.** Each numbered step below stands alone and
can be undone alone. Before the first: run the game's SE bench on the commit as
it is and keep the figures. After each: the host tests, the same pictures
where the game compares them, the bench again. More than 1 % slower in any
scene: do not commit it, and tell GameKit why.

A bench is the same `n` pictures, timed for the commit and for the one before
it, one after the other on the same machine. Never compare with a figure of
another day: the game, the emulator and the load of its host have changed. The
figures below only say what to expect.

**Screen before input.** If a game has `gk_screen` but still its own events, it
calls from them, all in `gk_mac.h`: `GkMac_Exposed` between `BeginUpdate` and
`EndUpdate`, `GkMac_Suspend` when another program comes or goes, and
`GkMac_ToPicture` for a click. With `gk_input` these calls go.

**Never edit GameKit from a game.** What is missing or wrong is changed there.

### Traps in more than one game

| Trap | What to do |
|---|---|
| In 1 bit a colour is `GK_WHITE` (0) or `GK_BLACK` (1; anything but 0 is black) | the game turns its own colour numbers into these |
| A `GkPic` has no clip, only its size | draw into a second `GkPic` that is the part: `bits` moved on by whole rows and an even number of bytes, `w` and `h` smaller |
| Every row of a cell is read 4 bytes wide, also when `w` is 16 | the picture data needs 2 bytes more after its last row |
| Pictures, cells and `rowBytes` are even | our compiler puts a `char` array at any address, and a 68000 stops at an odd one. Allocate it, or declare it as `short`, or as a `union` of the bytes, first, and a `short` |
| `kGkFont` starts at the space, and its highest bit is leftmost | the games' `kFont8x8` starts at 0 with the lowest bit leftmost |
| `GK_BUSY` leaves out repeated keys, on every machine | for what is held, `GkInput_Keys` and `GK_IS_DOWN`: also smoother |
| `GkInput_Next` must be called until it gives 0 | a loop that stops early leaves the pass open, and the next one is short |
| The menu bar's items cannot be greyed at the click | grey them when the page changes |
| Item 1 of the first menu (About) comes as `GK_MENU`; the other items there are opened by GameKit | delete the `OpenDeskAcc` code |
| The Menu Manager holds the program while a menu is open | the game's menu hook stays its own. In it: no `GkInput`, no `GkScreen` |
| `Alert` and dialogs | `GkFull_MenuBar(1)`, the dialog, `GkFull_MenuBar(0)`, `SetPort(GkMac_Window())`, draw all |
| Sounds must have their header at byte 20 and 11127 Hz (`gk_snd.h`) | true of `tools/sounds.c` in three games, not of FuseBots' |
| Music on a Mac SE takes a quarter of its time (`GK_TUNE_DEAR`) | on the title and the cards; in a lobby a switch that starts off; in play only pieces made for that, with `GkTune_Spare` |
| `GkTune_On(0)` at `GK_AWAY`, `GkTune_On(1)` at `GK_BACK` | other programs need the driver of an old Mac |
| `GkTune_Open` after `GkSound_Open`, closed before it; 35 KB more | FuseBots' SE has to find them |
| `GkSound_Play` takes a number, not bits | go through the bits from the most important down |
| `GkScreen_Open` that fails has put everything back by itself | `GkApp_Say(GkScreen_Why())`, and leave |
| GameKit logs nothing | log what a call returns |
| `GkFile` uses the Preferences folder where there is one | a file that lay beside the program is not found again |

## 1. Crown and Tusk

**The figure that must not fall**: pictures a second in all four scenes of
`mac/bench.c` on the emulated SE, with the longest gap. The last known, at
15eb569, are 19 / 12 / 8 for start, town and war, longest gap 315 ms. They are
from before planting and the fourth scene: measure d1be8b9 or later first, and
keep the figures in a file as Deep Ping does.

| Step | Goes | Comes |
|---|---|---|
| 1 cells | `src/blit1.c`, `include/blit1.h`, `coredefs.h`, `frameplan.h` (964 lines, of which `Gfx` calls two functions) | `GkBits1_Cell` in `Sprite1`, `GkBits1_Copy` in `Gfx_Copy`. The PC's own `Sprite1` goes too: one path everywhere |
| 2 drawing | `include/font8x8.h`; in `src/gfx.c` `Font_Init`, `Cut`, `Gfx_Fill`, `Gfx_Frame`, `Glyph`, `Gfx_Text`, `Gfx_Text2` (about 250) | `Surface` becomes `GkPic`; `GkPic_Fill`, `GkPic_Frame`, `GkFont_Text` with size 1 or 2 |
| 3 screen | `mac/video.[ch]`, `mac/fullscreen.[ch]`, `src/rects.c`, `include/rects.h` (695) | `GkScreen_Open` with `direct` 0, `Touched`, `Show`, `Covered`, `Close` |
| 4 input, start | in `mac/main.c` `Make_Room`, `Init_Toolbox`, `Init_Menus`, `Covered`, `Pointer`, `Take_Menu`'s Apple half, `Take_Key`, `Take_Event`, `Input_Waiting`, `Speed_Class`, `Own_Name` (about 230) | `GkApp_Start(32768L, menus)`, `GkInput_Next`, `GkApp_Speed`, `GkApp_Owner(name, sizeof(name), GK_ASCII)` |
| 5 sound | `mac/sound.[ch]` (226) | `GkSound_*`, ids from 1000 |
| 6 the rest | `Put16` to `Get_Name` in `src/wire.c`; `Clock` in `mac/bench.c`; `Art_Load`'s handles | `GkWire`, `GkTime_Micros`, `GkData_Load(GK_TYPE('A','R','T','S'), 128 + group, &size)` |

What it should gain, in cycles of the simulator: 20 letters 29,218 to 8,882, a
panel of 64 x 64 32,456 to 16,472, and the large letters, now 3 million for 20,
to 50,734. A rectangle noted takes about as long as now, though `GkDirty` also
cuts it at the left and the top, which `Rects_Add` does not. All figures of
GameKit here and below are those of `tests/cycles.txt`.

Traps:

- **Clip.** `Gfx_Clip` is used once, for the things on the field
  (`src/view.c:921`), from column 0. Make a `GkPic field` of it when the layout
  is made, and take `lay.fy` from every `y` that draws into it.
- **Cells.** A picture's rows are pairs of words, mask then ink. A column `k`
  is `mask = f + 4 * k`, `bits = mask + 2`, `step = 4 * words`, `w` 16. That is
  the first commit. A second one is worth it: let `tools/convert.c` weave 32
  pixels at a time as four bytes of mask and four of ink, and draw them as one
  cell. One of 32 x 32 then takes 4,544 cycles instead of 9,236 on the word
  grid, 8,034 instead of 11,528 beside it. The last sheet of a blob needs 2
  bytes after it (the 4 byte trap).
- `C_BLACK` is 255 and `C_WHITE` 0: in 1 bit both work as they are.
- `GkFont_Text` cuts nothing: a letter that does not wholly fit is left out,
  as now.
- `Gfx_Shade`, `Gfx_Tile`, `Gfx_Sprite` in colour, `Gfx_Art` and `Gfx_Sheet`
  stay: only this game has them. So does what moves the field when it scrolls.
- `ui->touched` keeps its `ctx`: three lines in `main.c` that call
  `GkScreen_Touched`.
- **Held arrows** come in play only through `GkInput_Keys` now. Before, a key
  that repeats was asked for with the other events.
- **The menu bar.** `Pointer` puts the pointer in the middle when it goes to
  the menus, so that nothing scrolls. Now: a `GK_MOVE` with `y` below 0 does
  not scroll. In colour the bar is away, and `y` never is.
- `GK_RELEASE` comes even if the button was up again before the game looked, so
  a short click is still a press and a release.
- With a buffer GameKit shows the picture again by itself when the system asks
  for it. The game may still draw all after `GK_BACK`, as the demo does.
- **The name's field** is 16 bytes with a 0 at the end, and `GkWire_GetText`
  writes one more than the field. Put and get 15, then one byte. The bytes
  stay the same, so `WIRE_VERSION` does.
- `sRank` for the sounds is the number itself: `{0, 1, ... 12}`.
- `GkApp_Owner` gives 0 where the game said "Captain".
- `tools/sim68k/draw.c` calls `Rects_Add` and `Gfx_*`: change it in the same
  commits, or the simulator's figures end there.

## 2. Deep Ping

**The figures that must not fall**: `tools/bench-se.txt`, quiet 72.7 and battle
36.6 pictures a second, slowest 66 and 100 ms. `tools/se.sh bench` fails by
itself at 1 %.

| Step | Goes | Comes |
|---|---|---|
| 1 screen | `mac/fullscreen.[ch]`, `mac/video.[ch]` (661) | `GkScreen_Open` with `direct` 1; `GkScreen_Direct` for `Video_Direct` |
| 2 sound, clock | `mac/sound.[ch]` (267); `Clock` in `mac/bench.c` | `GkSound_*`, `GkTime_Micros` |
| 3 input, start | in `mac/main.c` `Make_Room`, `Init_Toolbox`, `Init_Menus`, `Cursor_Show`, `Covered`, the Apple half of `Take_Menu`, `Take_Event`, `Key_Waiting`, `Down`, `Speed_Class`, `Own_Name` (about 210) | `GkApp_*`, `GkInput_*`, `GkScreen_Pointer` |
| 4 drawing | `include/font8x8.h`; in `src/gfx.c` the font, `Copy_Words`, `Gfx_Fill`, `Gfx_Frame`, the letters, `Gfx_Sprite1` and its two halves (about 300) | `GkPic_*`, `GkFont_Text`, `GkBits1_Cell`, `GkBits1_Copy` |
| 5 the rest | `Find` and the file calls in `mac/prefs.c`; `Put16` to `Get_Name` in `src/wire.c` | `GkFile_Read`, `GkFile_Write`; `GkWire` |

What it should gain, in cycles: a boat of 32 x 32 11,254 to 4,544 on the word
grid and 17,078 to 8,034 beside it, a copy of 64 x 64 7,746 to 5,854, 20 letters
11,092 to 8,882, letters between bytes 122,306 to 43,326. One thing is slower:
a line one pixel high, 1,424 to 1,554 for 60 pixels.

Traps:

- **Ink instead of light.** `kSub1` and the others are pairs of longs: a mask,
  and the bits that are lit. A `GkCell1` wants the bits that are black, and
  bytes, since `long` has 8 of them on a PC. Change `tools/art/cut.c` to write
  bytes, four of mask and four of `mask & ~lit`, in a union so that they start
  even: `const union { unsigned char at[32][24][8]; short even; } kSub1 = {{`.
  Then `mask = cell`, `bits = cell + 4`, `step` 8, `w` 32.
- **Colours.** In 1 bit, below `C_LIT` is black: `colour < C_LIT ? GK_BLACK :
  GK_WHITE`, in one small function. `C_NONE` as paper is `GK_NO_PAPER`; the
  replay also uses `C_NONE` as ink, to take away what it drew, and that stays
  the game's.
- **Copies between different places.** `GkBits1_Copy` takes the same columns on
  both sides. For another place move the pointers by whole words and give
  `first` 0 or 1. Where one side is at an odd byte and the other is not, the
  game's own loop stays.
- **Drawing without a buffer** shows everything at once: hide the pointer
  before drawing, as `Main_Draw` does, and draw all after `GK_REDRAW`, which
  comes only in this way, and after `GK_BACK`.
- `GkScreen_Covered` is also true while help or a menu lies over the picture.
  On an SE it costs 0.3 ms: once a pass, not once a drawing.
- **The helm**: `GkInput_Keys` at each pass, `sTap` from `GK_KEY` as now.
  `KEY_STALE` compares `GkTime_Ticks()` with the event's `when`.
- `Offer_Items` greys at the click: do it where the page changes.
- `While_Menu` and `Watch_Menu` stay. `sNext = TickCount()` after a menu: on
  `GK_MENU`, but a menu let go without a choice gives no event. The loop's own
  `CATCH_UP` covers that.
- **`Sound_Hush`**, so that the timing build is silent at night: before
  `GkSound_Open`, `GkData_Load` each `'snd '` and set its bytes from 42 on to
  128. It is the same memory GameKit then plays from. Do not free it. This is a
  must before the bench runs on a real Mac.
- `Sound_Played`: count where the game calls `GkSound_Play`.
- `gSoundRank` can be given as it is.
- `GkFile_Open("Deep Ping", GK_TYPE('D','P','N','G'))` and the file name
  "Deep Ping Preferences": players keep their settings.
- `GkWire_GetText(w, name, NAME_LEN)` fits `name[NAME_LEN + 1]`, and the bytes
  stay the same.
- The layer `dp_player` may now see `gk_core`, not `gk_platform`.

## 3. PeerChess

Its window has a title, can be dragged, and is drawn with QuickDraw's fonts; the
search calls the event loop from inside. So `gk_screen`, `gk_input` and
`gk_font` are not for it, nor `gk_dirty`. It takes what lies below.

**The figures that must not fall**: 271 nodes a second, the window drawn in
847 ms, a click to the marks in 99 ms, a slide in 432 ms, and the free memory,
2,227 K, on the emulated SE. All but the first are from an early commit: take
them again before step 1.

| Step | Goes | Comes |
|---|---|---|
| 1 wire | `src/rules/wire.[ch]` (105) | `GkWire`: the same cursor, it came from here. `Wire_PutName` and `Wire_GetName` stay, about 25 lines, beside `game.c` and `session.c` |
| 2 stack, clock | `mac/stack.c` (48), `Mac_Ms`'s body, `Mac_Micros` | `GkStack_*`, `GkTime_Ms`, `GkTime_Micros`, `GkTime_Ticks` in `Gfx_Ticks` |
| 3 start, names | `InitToolbox`, `OwnName` (about 45) | `GkApp_Start(49152L, menus)`, `GkApp_Owner(name, NAME_LEN, GK_MAC_ROMAN)` |
| 4 sound | `mac/sound.[ch]` (180) | `GkSound_*` |
| 5 files | `Files_Open`, `Put32`, `Get32`, and the writing in `Files_WriteSettings` and `Files_WriteGame` (about 60) | `GkFile_*` |

Traps:

- **The stack is a size, not an addition.** `STACK_MORE` 40960 comes on top of
  what the system gives, 8 KB on an SE; `GkApp_Start` takes the whole, 49152.
  On a Mac where the system gives more by itself the total is then smaller
  than now. The engine needs 9 KB. `Stack_Used(0)` was allowed;
  `GkStack_Used` always wants the address.
- Fill the stack after the window's first update, as `gk_stack.h` says.
- `GkApp_Start` puts in all menus; `OpenMenus` then only adds the lines of
  Level and Clock.
- `Numbered` in `session.c` stays: no other game tells equal names apart.
- **Sound by need.** The game loads the sounds only when they are on, to leave
  the memory to the search. So call `GkSound_Open` and `GkSound_Close` where it
  called `Sound_On`, not `GkSound_On`. Give all twelve the same rank: then the
  sound that ends first gives way, as now. Where
  `GkSound_Open` gives 0, "This Mac cannot play the sounds now".
- **Two files in turn, each with a number and a checksum**: this safety stays
  in the game, on top of `GkFile`. `GkFile_Write` wants all bytes at once: put
  the head and the game together in `sTwo[0]`, whose content is not needed
  after the reading.
- A new game file gets the type 'pref' instead of 'PCgm'. An old one keeps its
  own and is read as before.
- `Files_ReadText` and `Files_WriteText` with what they call stay: a game saved
  as text goes where the player says, and only this game does that.
- `linux/store.c` keeps its files and takes `GkWire`.
- `src/screen/gfx.h` has functions `Gfx_`, no longer the same as in the other
  games, and `mac.h` renames `Move` and `Button`: include the GameKit headers
  after it, they use neither.

## 4. FuseBots

The largest and the fastest: most of `gk_bits1`, `gk_full` and `gk_sound` came
from here. It keeps its picture of tiles (`Blit1_Pack`, `Blit1_DrawList`,
`Copy_Tiles`, `Show_Tiles`, `frameplan.c`, `Dirty_*`), its sound (volume, music,
the fast filler, 22 kHz), its input (accumulated presses, two players,
controllers), its window and its SDL2 renderer.

**The figures that must not rise**, ticks of `bench/fusebots.sh`: 515 quiet and
801 busy at eacd0f9, with everything merged.

| Step | Goes | Comes |
|---|---|---|
| 1 whole screen | `src/fullscreen.c`, `include/fullscreen.h` (324) | `GkFull_Enter`, `Leave`, `MenuBar`, `Keep` |
| 2 cells | in `src/blit1.c` `Blit1_Cell`, `Copy_Rect` and what only they call (about 370), with their tests | `GkBits1_Cell`, `GkBits1_Copy` |
| 3 font | `src/font8x8.h` (122) | `kGkFont`, in `renderer_sdl.c` only |
| 4 clock | the body of `Prof_Clock` | `GkTime_Micros` |
| 5 choices | `OpenChoices`, `App_ReadChoices`, `App_WriteChoices`, on the Mac and in `main_posix.c` (about 60) | one version over `GkFile` |
| 6 wire, last | `NetWire_Put*` and `Get*`; `NetWire_ParseIp` stays | `GkWire` |

Traps:

- `GkFull_Enter` has no `colour`: do not call it on the 1-bit Mac. It returns
  what became of the monitor: write the three log lines from that.
- `Blit1Surf` counts words, `GkPic` bytes: `rowBytes = 2 * rowWords`, and
  `Blit1Src.rowWords` becomes `step` in bytes. The game's `width` and `height`
  are the `w` and `h` of the `GkPic`.
- `Blit1_DrawList` keeps `Blit1Surf`. Make both from one place.
- The SE's tile is 24 pixels, 3 bytes, so every other one starts at an odd
  byte. `GkBits1_Copy` takes any `first` and `end`, but its quick case is whole
  words, as `BlitRect` gives it now.
- `renderer.c` is built with `-O3`, `blit1.c` and GameKit with `-O2`: no change.
- `Prof_Clock` in ticks overflows after five hours of uptime: ticks times
  16626 pass 32 bits. That is harmless in a difference, and wrong wherever a
  whole value is divided or compared. `GkTime_Micros` wraps in the same way.
- **The choices move.** They are in "FuseBots Prefs" beside the program; from
  System 7 on `GkFile` looks in the Preferences folder. Players choose once
  more, or the game reads the old place once by itself.
  With SDL2 the folder and the name change too.
- `GkApp_Start` is not for it: its menus are made in code. But it runs on the
  8 KB of stack an SE gives. `GkStack_Fill` and `GkStack_Used` in the timing
  build will say whether `GkStack_Make` instead of `MaxApplZone` is wise.
- **`GkWire` checks every byte**: 292 cycles for 16 bits. Measure it on the
  message that goes out in every frame. If the bench feels it, that message
  stays as it is, and only lobby and start change.
- The build for old Mac OS X uses an SDL2 of its own, 2.0.3 or near.
  `src/platform/sdl` was never compiled against that: until it was, link
  `gk_core` there, and leave step 5 out.

## Tests and benches, any time

These need no step before them, and no bench after them but a look at the report.

| Game | Goes | Comes |
|---|---|---|
| Crown and Tusk | in `tests/test_net.c` `Packet`, `Put_Packet`, `Deliver`, the dice; in `tools/render.c` `Shot`; in `tests/test_view.c` `Differing` | `gk_help`: `GkNet`, `GkLook_Save`, `GkLook_Differ` with the field as area |
| Deep Ping | `tests/pretend_net.h` but for what it checks of each message; `Pixel` and `Differ` in `tests/test_view.c`; `Save` in `tools/render.c` | the same |
| Crown and Tusk, PeerChess, railway | `tools/sim68k/sim.c`, `ask.h`, `link.ld`, and what compiles and links for them | `cmake/sim68k.cmake`: `gk_simulated`, `gk_simulated_test` |
| PeerChess | `Mac_Micros` (`mac/main.c`), `Mac_Ms`; in `mac/bench.c` `Write` and the lines it writes, `sLine`, `sLines`, `Add` | `GkTime_Micros`, `GkTime_Ms`; `GkReport_Line`, `GkReport_Save`. Its page stays, but reads its own few lines |
| Battle Clans (Crown and Tusk) | `Clock` in `mac/bench.c`, `Now` in `mac/main.c`; `Report`, `Write_To`, `Show_Report` | `GkTime_Micros`, `GkTime_Ms`; `GkReport_Line`, `GkReport_Save`, `GkReport_Show`. `Now` is wrong today: ticks times 50 pass 32 bits after 16 days, and the time jumps back |
| all four | the lines, the files and the page of their `bench.c`: `Write_To`, `Show_Report`, `Wait_Key`; `WriteReport` to `WaitForKey` in FuseBots; `Write`, `Show` in PeerChess | `GkReport_Line`, `GkReport_Save`, `GkReport_Show` |

- `GkNet` gives messages out one by one: the loop that calls the session stays in
  the test, and so do questions like "is this still a secret?".
- `GkNet_Link` with 0 loses what is under way. Tell both sessions yourself.
- Seeds give other games than before: a test that names one (Deep Ping) has to
  find a new one.
- `GkReport_Show` needs `gk_screen` and `gk_input`. PeerChess and FuseBots, with
  windows of their own, take `Line` and `Save` and keep their page.
- `GkFile_Text` writes beside the program, as the benches did, not in the
  Preferences folder.

## Changes

A game writes the commit it was built with into its CLAUDE.md. Whoever changes a
call here says so in this list.

**0.1.0**, not released:

- On the same Mac a list with black several times in it was translated dot by dot, until
  the first `GkScreen_Colours`: a frame of the demo 848 ms, now 44. Nothing to do.
- A Mac II with System 6 and 32-Bit QuickDraw no longer crashes in colour. A game that
  calls `GetGWorldPixMap` itself takes `portPixMap` of the world instead.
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
- `GkSound_Open` takes 96 sounds. `GkSound_Take(first, takes)` plays one of
  several, never the same twice running: the composer's `player/takes.c` is not
  needed. `GkSound_Hum` keeps a motor going, two loops of a tick each: choose
  them with the composer's `player/engine.c`, leave out its `Engine_Tick`.
- On a Mac SE a sound takes 5 % of the time while it lasts, not 20, and begins in
  0.3 ms, not 2.3. The driver is kept for two seconds after the last one, which
  costs nothing to speak of; music that ends does not wait for that. FuseBots'
  `Fill` and all around it can go. The sounds, too, end on every way out.
- `tools/start-se.sh` (with `tools/seprof.c`) and `tools/alone.sh` take the place
  of the games' own `start-se.sh`, `fastse.sh`, `seprof.py` and the lock in
  `build-classic.sh`. A game keeps its script for the emulator.
- New: `gk_clock`, one time for all machines of a game (Midnight Freight's
  `Pace`; Tiny Thunder's race is the second user). `GkNet_Clock` gives a test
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
- New: `GkBits1_Pack` and `GkBits1_Packed` for `Blit1_Pack` and `Blit1_DrawList`
  of FuseBots, which goes through its plan itself now: one call a sprite, cut at
  the sides by itself. The lower part of a sprite is a `GkPacked1` of its own.
- `GkFont_Text` on a 68000: 20 letters between bytes cost 12,300 cycles, not 43,300,
  on whole bytes 7,050, not 8,900, large ones half as much. It takes 288 bytes of
  stack while it draws. A game changes nothing; text may stand at any x now.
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

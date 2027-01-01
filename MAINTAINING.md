# For whoever changes GameKit

What [CLAUDE.md](CLAUDE.md) decides by: who calls what, what the games still have twice,
and what they asked for. A game's author needs [MIGRATION.md](MIGRATION.md), not this.

## Who calls what

Rule 1 of [CLAUDE.md](CLAUDE.md): two users, or it goes back to the game it came from.
Counted on 26 December 2026 on each game's newest branch, by
`tools/parts.sh users FOLDER@BRANCH...`. Chess Barons, on branch `next`, calls none of it
yet; the others are still taking 5b09fd7. "GameKit" is its demo or another of its parts.
What has one user when all six are on one version goes back.

| Header | Functions | Users |
|---|---|---|
| `gk_bits1.h` | `GkBits1_Cell`, `GkBits1_Copy` | FuseBots, Deep Ping, Battle Clans, Tiny Thunder, Midnight Freight, GameKit |
| `gk_dirty.h` | `GkDirty_Add` | Midnight Freight, GameKit |
| `gk_font.h` | `GkFont_Text` | Deep Ping, Battle Clans, Tiny Thunder, Midnight Freight, GameKit |
| `gk_name.h` | `GkName_Tidy` | GameKit |
| `gk_pic.h` | `GkPic_Fill`, `GkPic_Frame` | Deep Ping, Battle Clans, Tiny Thunder, Midnight Freight, GameKit |
| `gk_snd.h` | `GkSnd_Read`, `GkSnd_Soft`, `GkSnd_Words` | GameKit |
| `gk_text.h` | `GkText_Add` | FuseBots, Midnight Freight |
| `gk_text.h` | `GkText_Copy`, `GkText_Form` | FuseBots, Midnight Freight, GameKit |
| `gk_text.h` | `GkText_Cut` | FuseBots; the test of every game's sentences |
| `gk_voice.h` | `GkVoice_Take` | GameKit |
| `gk_wire.h` | `GkWire_Get16` | FuseBots, Tiny Thunder, Midnight Freight |
| `gk_wire.h` | `GkWire_Get32`, `GkWire_Put32` | Tiny Thunder, Midnight Freight, GameKit |
| `gk_wire.h` | `GkWire_Get8`, `GkWire_Put8` | Tiny Thunder, Midnight Freight |
| `gk_wire.h` | `GkWire_Open` | FuseBots, Tiny Thunder, Midnight Freight, GameKit |
| `gk_wire.h` | `GkWire_Put16`, `GkWire_Read` | FuseBots, Midnight Freight |
| `gk_app.h` | `GkApp_Check`, `GkApp_End`, `GkApp_Owner`, `GkApp_Say`, `GkApp_Speed`, `GkApp_Start` | Deep Ping, Tiny Thunder, Midnight Freight, GameKit |
| `gk_data.h` | `GkData_Free` | Tiny Thunder, Midnight Freight, GameKit |
| `gk_data.h` | `GkData_Into` | Tiny Thunder, whose races took 230 KB from a heap cut in pieces; Midnight Freight next, for its towns |
| `gk_data.h` | `GkData_Load` | Deep Ping, Tiny Thunder, Midnight Freight, GameKit |
| `gk_file.h` | `GkFile_Open`, `GkFile_Read`, `GkFile_Write` | FuseBots, Deep Ping, Battle Clans, Tiny Thunder, Midnight Freight, GameKit |
| `gk_file.h` | `GkFile_Text` | GameKit |
| `gk_input.h` | `GkInput_Keys` | Deep Ping, Tiny Thunder, GameKit |
| `gk_input.h` | `GkInput_Meanwhile` | Midnight Freight, GameKit |
| `gk_input.h` | `GkInput_Next` | Deep Ping, Tiny Thunder, Midnight Freight, GameKit |
| `gk_report.h` | `GkReport_Line`, `GkReport_Save` | FuseBots, Deep Ping, Tiny Thunder, Midnight Freight, GameKit |
| `gk_report.h` | `GkReport_Show` | Deep Ping, Tiny Thunder, GameKit |
| `gk_screen.h` | `GkScreen_Close`, `GkScreen_Covered`, `GkScreen_Open`, `GkScreen_Show`, `GkScreen_Touched`, `GkScreen_Why` | Deep Ping, Tiny Thunder, Midnight Freight, GameKit |
| `gk_screen.h` | `GkScreen_Colours` | Tiny Thunder, Midnight Freight, GameKit |
| `gk_screen.h` | `GkScreen_Direct`, `GkScreen_Pointer` | Deep Ping, Tiny Thunder, GameKit |
| `gk_screen.h` | `GkScreen_Show_From` | nobody yet; made for Tiny Thunder's race and Chess Barons' pages |
| `gk_sound.h` | `GkSound_Close`, `GkSound_On`, `GkSound_Open` | FuseBots, Deep Ping, Battle Clans, Tiny Thunder, Midnight Freight, GameKit |
| `gk_sound.h` | `GkSound_Quick` | FuseBots, 404 / 693 ticks in its bench, not 404 / 695 with its own filler; open to Battle Clans, 2 % while a blow sounds |
| `gk_sound.h` | `GkSound_Hum` | Tiny Thunder, Midnight Freight, GameKit |
| `gk_sound.h` | `GkSound_Play` | FuseBots, Deep Ping, Tiny Thunder, Midnight Freight, GameKit |
| `gk_speaker.h` | `GkSpeaker_Close`, `GkSpeaker_Hum`, `GkSpeaker_Open`, `GkSpeaker_Start`, `GkSpeaker_Stop` | GameKit |
| `gk_time.h` | `GkTime_Micros` | FuseBots, Deep Ping, GameKit |
| `gk_time.h` | `GkTime_Ms` | Tiny Thunder, Midnight Freight |
| `gk_time.h` | `GkTime_Ticks` | Deep Ping, Battle Clans, Tiny Thunder, Midnight Freight, GameKit |
| `gk_tune.h` | `GkTune_Begin_At` | Midnight Freight; only a network game that starts together needs it |
| `gk_tune.h` | `GkTune_Break` | Deep Ping; ordered for three more in the composer's contract |
| `gk_tune.h` | `GkTune_Close`, `GkTune_On`, `GkTune_Open`, `GkTune_Play`, `GkTune_Spare` | Deep Ping, Battle Clans, Tiny Thunder, Midnight Freight, GameKit |
| `gk_tune.h` | `GkTune_Layers` | Deep Ping, Battle Clans, Midnight Freight, GameKit |
| `gk_tune.h` | `GkTune_Volume` | Tiny Thunder; ordered for FuseBots and Battle Clans there |
| `gk_full.h` | `GkFull_Bar` | GameKit |
| `gk_full.h` | `GkFull_Enter`, `GkFull_Keep`, `GkFull_Leave`, `GkFull_MenuBar` | FuseBots, GameKit |
| `gk_leave.h` | `GkLeave_Do`, `GkLeave_Forget` | GameKit |
| `gk_mac.h` | `GkMac_Bar`, `GkMac_Command`, `GkMac_Exposed`, `GkMac_Gestalt`, `GkMac_Has`, `GkMac_Mend`, `GkMac_Mouse`, `GkMac_Suspend`, `GkMac_System`, `GkMac_ToPicture`, `GkMac_Window` | GameKit |
| `gk_mac.h` | `GkMac_Manager` | FuseBots, GameKit |
| `gk_net.h` | `GkNet_Clock`, `GkNet_Loss`, `GkNet_Rate`, `GkNet_Still` | nobody yet; ordered for the tests of the five games with a network |
| `gk_net.h` | `GkNet_Link`, `GkNet_Next`, `GkNet_Open`, `GkNet_Send` | Midnight Freight |
| `gk_odds.h` | `GkOdds_Run`, `GkOdds_Seat`, `GkOdds_Share` | nobody yet; ordered to stay for the games' balance |

What a game still has of its own though GameKit has the same, and why:

| Game | Its own | GameKit's | Why, and what is to be done |
|---|---|---|---|
| FuseBots | `src/input*.c`, `src/renderer*.c` | `gk_input`, `gk_screen` | four players on one keyboard, and 64-pixel art on a PC: stay |
| Chess Barons | `mac/leave.c`, `mac/sound.c`, the opening half of `mac/gfx_mac.c`, `mac/files.c` | `gk_leave`, `gk_sound`, `gk_screen`, `gk_file` | written before GameKit: move, one part a commit; the games' files that a player names stay |
| Battle Clans | `mac/video.c`, `mac/fullscreen.c`, `mac/sound.c`, `src/rects.c` | `gk_screen`, `gk_full`, `gk_sound`, `gk_dirty` | copies out of FuseBots and Deep Ping from before GameKit: move |
| Deep Ping | `mac/enter.c` | `gk_enter()` | GameKit's came from it on 25 December: move |
| Deep Ping, Midnight Freight, Tiny Thunder, Battle Clans; FuseBots | `player/tune.[ch]`, `studio/` in `tools/music`; in `tools/art/music` | `src/core/tune.c`, `src/studio` | `compose` must play what ships: see [MIGRATION.md](MIGRATION.md) under Changes |
| Battle Clans, Chess Barons | `tools/sim68k`; a `CHECK` of their own, as in Deep Ping and FuseBots | `cmake/sim68k.cmake`, `tests/help/check.h` | older copies: move with the pin |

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

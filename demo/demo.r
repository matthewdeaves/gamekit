/* demo.r -- Menus and memory; the sound is made by bell.c. */
#include "Retro68APPL.r"
#include "Menus.r"
#include "Dialogs.r"

resource 'MENU' (128, "Apple") {
    128, textMenuProc, 0x7FFFFFFB, enabled, apple,
    {
        "About GameKit Demo", noIcon, noKey, noMark, plain;
        "Its Keys", noIcon, noKey, noMark, plain;
        "-", noIcon, noKey, noMark, plain
    }
};

resource 'MENU' (129, "File") {
    129, textMenuProc, allEnabled, enabled, "File",
    {
        "Sound", noIcon, "S", check, plain;
        "Bench", noIcon, "B", noMark, plain;
        "Change Buffer", noIcon, "D", noMark, plain;
        "Music", noIcon, "M", noMark, plain;
        "-", noIcon, noKey, noMark, plain;
        "Quit", noIcon, "Q", noMark, plain
    }
};

/* Said before the program begins, where the memory is too small: gk_enter() */
resource 'ALRT' (128, purgeable) {
    { 90, 76, 200, 436 }, 128, beepStages, alertPositionMainScreen
};

resource 'DITL' (128, purgeable) {
    {
        { 78, 268, 98, 348 }, Button { enabled, "Quit" };
        { 12, 76, 66, 348 }, StaticText { disabled,
            "The GameKit Demo has too little memory here. It needs 384 KB for itself." }
    }
};

resource 'SIZE' (-1) {
    dontSaveScreen, acceptSuspendResumeEvents, enableOptionSwitch,
    canBackground, multiFinderAware, backgroundAndForeground,
    dontGetFrontClicks, ignoreChildDiedEvents, is32BitCompatible,
    reserved, reserved, reserved, reserved, reserved, reserved, reserved,
    1536 * 1024,
    384 * 1024
};

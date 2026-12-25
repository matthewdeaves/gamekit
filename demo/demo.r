/* demo.r -- Menus and memory; the sound is made by bell.c. */
#include "Retro68APPL.r"
#include "Menus.r"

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

resource 'SIZE' (-1) {
    dontSaveScreen, acceptSuspendResumeEvents, enableOptionSwitch,
    canBackground, multiFinderAware, backgroundAndForeground,
    dontGetFrontClicks, ignoreChildDiedEvents, is32BitCompatible,
    reserved, reserved, reserved, reserved, reserved, reserved, reserved,
    1536 * 1024,
    384 * 1024
};

/* program.r -- For gk_program(): what a Mac asks of a program. The last two numbers are its
 * memory: 1 MB if it can have it, room for 640 x 480 in 256 colours (310 KB), and 256 KB at
 * least, enough on a Mac SE. Without acceptSuspendResumeEvents the next program would have
 * no menu bar. */
#include "Retro68APPL.r"

resource 'SIZE' (-1) {
    dontSaveScreen, acceptSuspendResumeEvents, enableOptionSwitch,
    canBackground, multiFinderAware, backgroundAndForeground,
    dontGetFrontClicks, ignoreChildDiedEvents, is32BitCompatible,
    reserved, reserved, reserved, reserved, reserved, reserved, reserved,
    1024 * 1024,
    256 * 1024
};

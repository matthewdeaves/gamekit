/* fake_speaker.h -- SDL's way to a loudspeaker, pretended: whether there is one
 * is up to the test, and sSpec is how it was asked for. */
#ifndef FAKE_SPEAKER_H
#define FAKE_SPEAKER_H

#include <SDL.h>
#include "check.h"

static SDL_AudioSpec sSpec;
static int sNoAudio, sNoDevice, sRuns, sOpen;

int SDL_InitSubSystem(Uint32 what)
{
    CHECK(what == SDL_INIT_AUDIO);
    if (sNoAudio) return -1;
    sRuns++;
    return 0;
}

void SDL_QuitSubSystem(Uint32 what) { CHECK(what == SDL_INIT_AUDIO && !sOpen); sRuns--; }

SDL_AudioDeviceID SDL_OpenAudioDevice(const char *name, int record,
    const SDL_AudioSpec *want, SDL_AudioSpec *got, int changes)
{
    CHECK(!name && !record && !got && !changes && sRuns == 1);
    sSpec = *want;
    if (sNoDevice) return 0;
    sOpen++;
    return 7;
}

#endif

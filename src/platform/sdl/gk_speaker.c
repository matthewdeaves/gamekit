/* gk_speaker.c -- see gk_speaker.h. The voices are mixed here. */
#include <SDL.h>
#include "gk_speaker.h"
#include "gk_voice.h"

/* What a voice has yet to play; the audio thread's, so changed under a lock. */
static GkSnd sPlaying[GK_VOICES];
static unsigned char sLoop[GK_SND_TICK];        /* 128 all along: nothing */
static int sLoopAt;
static SDL_AudioDeviceID sDevice;

static void SDLCALL Mix(void *unused, Uint8 *stream, int bytes)
{
    Sint16 *out = (Sint16 *)stream;
    int n = bytes / (int)sizeof(*out), i, v;

    (void)unused;
    for (i = 0; i < n; i++) {
        int sum = sLoop[sLoopAt] - 128;

        sLoopAt = (sLoopAt + 1) % GK_SND_TICK;
        for (v = 0; v < GK_VOICES; v++) {
            if (sPlaying[v].length <= 0) continue;
            sPlaying[v].length--;
            sum += *sPlaying[v].at++ - 128;
        }
        sum *= 32767 / (128 * GK_VOICES);
        out[i] = (Sint16)SDL_clamp(sum, -32767, 32767);
    }
}

static void Set(short voice, unsigned char *at, long length)
{
    SDL_LockAudioDevice(sDevice);
    sPlaying[voice].at = at;
    sPlaying[voice].length = length;
    SDL_UnlockAudioDevice(sDevice);
}

int GkSpeaker_Hum(const unsigned char *loop)
{
    SDL_LockAudioDevice(sDevice);
    if (loop) SDL_memcpy(sLoop, loop, sizeof(sLoop));
    else SDL_memset(sLoop, 128, sizeof(sLoop));
    SDL_UnlockAudioDevice(sDevice);
    return 1;
}

short GkSpeaker_Open(void)
{
    static SDL_AudioSpec want;                  /* what is not said is 0 */

    want.freq = GK_SND_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 256;                         /* mull-ignore: cxx_assign_const, about that */
    want.callback = Mix;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return 0;
    sDevice = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (!sDevice) {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
        return 0;
    }
    SDL_zeroa(sPlaying);                        /* what an earlier one left */
    SDL_memset(sLoop, 128, sizeof(sLoop));
    SDL_PauseAudioDevice(sDevice, 0);
    return GK_VOICES;
}

unsigned char *GkSpeaker_Double(GkSnd *s, unsigned char *data)
{
    (void)s;
    return data;
}

void GkSpeaker_Start(short voice, const GkSnd *s)
{
    Set(voice, s->at, s->length);
}

void GkSpeaker_Stop(short voice)
{
    Set(voice, NULL, 0);
}

void GkSpeaker_Close(void)
{
    if (!sDevice) return;
    SDL_CloseAudioDevice(sDevice);
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    sDevice = 0;
}

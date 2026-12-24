/* gk_sound.c -- see gk_sound.h. The same voices and samples as on a Mac, mixed
 * here. */
#include <SDL.h>
#include "gk_data.h"
#include "gk_sound.h"
#include "gk_time.h"
#include "gk_voice.h"

#define DATA_AT 42              /* after the resource's and the sound's header */
#define RATE    11127

typedef struct {
    unsigned char *data;        /* as it was loaded */
    long length;                /* samples after DATA_AT */
} Sample;

/* What a voice has yet to play; the audio thread's, so changed under a lock. */
typedef struct {
    const unsigned char *at;
    long left;
} Playing;

static Sample sSample[GK_SOUND_MOST];
static const unsigned char *sRank;
static GkVoice sVoice[GK_VOICES];
static Playing sPlaying[GK_VOICES];
static SDL_AudioDeviceID sDevice;
static short sSamples;
static int sOff;

static void SDLCALL Mix(void *unused, Uint8 *stream, int bytes)
{
    Sint16 *out = (Sint16 *)stream;
    int n = bytes / (int)sizeof(*out), i, v;

    (void)unused;
    for (i = 0; i < n; i++) {
        int sum = 0;

        for (v = 0; v < GK_VOICES; v++) {
            if (sPlaying[v].left <= 0) continue;
            sPlaying[v].left--;
            sum += *sPlaying[v].at++ - 128;
        }
        out[i] = (Sint16)(sum * (32767 / (128 * GK_VOICES)));
    }
}

/* The length as its header has it, high byte first; not past the end. */
static void Load(Sample *s, short id)
{
    long size, said;
    unsigned char *p = GkData_Load(GK_TYPE('s', 'n', 'd', ' '), id, &size);

    s->data = p;
    s->length = 0;
    if (!p || size <= DATA_AT) return;          /* mull-ignore: cxx_le_to_lt, 0 samples */
    said = (long)p[24] << 24 | (long)p[25] << 16 | (long)p[26] << 8 | p[27];
    s->length = said < size - DATA_AT ? said : size - DATA_AT;  /* mull-ignore: cxx_lt_to_le, equal is equal */
}

static void Silence(void)
{
    short i;

    SDL_LockAudioDevice(sDevice);
    for (i = 0; i < GK_VOICES; i++) {           /* mull-ignore: cxx_lt_to_le, the sanitizer stops */
        sVoice[i].rank = -1;                    /* mull-ignore: cxx_assign_const, below all ranks */
        sPlaying[i].left = 0;
    }
    SDL_UnlockAudioDevice(sDevice);
}

short GkSound_Open(short first, const unsigned char *rank, short count)
{
    SDL_AudioSpec want;
    short i;

    SDL_zero(want);
    want.freq = RATE;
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
    Silence();                                  /* what an earlier one left */
    sRank = rank;
    sSamples = (short)(count < GK_SOUND_MOST ? count : GK_SOUND_MOST);  /* mull-ignore: cxx_lt_to_le, equal is equal */
    for (i = 0; i < sSamples; i++) Load(&sSample[i], (short)(first + i));
    SDL_PauseAudioDevice(sDevice, 0);
    return GK_VOICES;
}

void GkSound_Play(short sound)
{
    const Sample *s;
    short voice;

    if (sOff || sound < 0 || sound >= sSamples) return;
    s = &sSample[sound];
    if (s->length <= 0) return;                 /* it is not there */
    voice = GkVoice_Take(sVoice, GK_VOICES, sRank[sound], GkTime_Ticks(),
                         (unsigned long)(s->length * GK_TICKS_A_SEC / RATE + 1));
    if (voice < 0) return;
    SDL_LockAudioDevice(sDevice);
    sPlaying[voice].at = s->data + DATA_AT;
    sPlaying[voice].left = s->length;
    SDL_UnlockAudioDevice(sDevice);
}

void GkSound_On(int on)
{
    sOff = !on;
    if (sOff && sDevice) Silence();
}

void GkSound_Close(void)
{
    short i;

    if (!sDevice) return;
    SDL_CloseAudioDevice(sDevice);
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    sDevice = 0;
    for (i = 0; i < sSamples; i++) GkData_Free(sSample[i].data);
    sSamples = 0;
}

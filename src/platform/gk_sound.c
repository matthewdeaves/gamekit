/* gk_sound.c -- see gk_sound.h. From Deep Ping mac/sound.c eb48e4a, after
 * FuseBots. How long a voice stays busy comes from the length of its sample, so
 * no machine has to say when a sound ends. */
#include "gk_data.h"
#include "gk_snd.h"
#include "gk_sound.h"
#include "gk_speaker.h"
#include "gk_time.h"
#include "gk_voice.h"

typedef struct {
    unsigned char *data;        /* as it was loaded; 0: it is not there */
    GkSnd snd;
    short rank;
} Sample;

static Sample sSample[GK_SOUND_MOST];
static GkVoice sVoice[GK_VOICES];
static short sSamples, sVoices, sOff;

static void Load(Sample *s, short id)
{
    long size;

    s->data = GkData_Load(GK_TYPE('s', 'n', 'd', ' '), id, &size);
    if (s->data == 0 || GkSnd_Read(&s->snd, s->data, size)) return;
    GkData_Free(s->data);
    s->data = 0;
}

short GkSound_Open(short first, const unsigned char *rank, short count)
{
    short i;

    sVoices = GkSpeaker_Open();
    if (sVoices == 0) return 0;
    for (i = 0; i < sVoices; i++)               /* mull-ignore: cxx_lt_to_le, the sanitizer stops */
        sVoice[i].rank = -1;                    /* mull-ignore: cxx_assign_const, below all ranks */
    sSamples = (short)(count < GK_SOUND_MOST ? count : GK_SOUND_MOST);  /* mull-ignore: cxx_lt_to_le, equal is equal */
    for (i = 0; i < sSamples; i++) {
        Load(&sSample[i], (short)(first + i));
        sSample[i].rank = rank[i];
    }
    return sVoices;
}

void GkSound_Play(short sound)
{
    const Sample *s;
    short voice;

    if (sOff || sound < 0 || sound >= sSamples) return;
    s = &sSample[sound];
    if (s->data == 0) return;
    voice = GkVoice_Take(sVoice, sVoices, s->rank, GkTime_Ticks(),
        (unsigned long)(s->snd.length * GK_TICKS_A_SEC / GK_SND_RATE + 1));
    if (voice >= 0) GkSpeaker_Start(voice, &s->snd);
}

void GkSound_On(int on)
{
    short i;

    sOff = (short)!on;
    for (i = 0; sOff && i < sVoices; i++) {
        GkSpeaker_Stop(i);
        sVoice[i].rank = -1;                    /* mull-ignore: cxx_assign_const, below all ranks */
    }
}

void GkSound_Close(void)
{
    short i;

    GkSpeaker_Close();
    sVoices = 0;
    for (i = 0; i < sSamples; i++) GkData_Free(sSample[i].data);
    sSamples = 0;
}

/* gk_sound.c -- see gk_sound.h. From Deep Ping mac/sound.c eb48e4a, after
 * FuseBots. How long a voice stays busy comes from the length of its sample, so
 * no machine has to say when a sound ends. */
#include <stddef.h>
#include "gk_data.h"
#include "gk_snd.h"
#include "gk_sound.h"
#include "gk_speaker.h"
#include "gk_time.h"
#include "gk_voice.h"

typedef struct {
    unsigned char *data;        /* as it was loaded; 0: it is not there */
    GkSnd snd;
    unsigned long ticks;
    short rank;
    short last;                 /* of the takes that begin here */
} Sample;

static Sample sSample[GK_SOUND_MOST];
static GkVoice sVoice[GK_VOICES];
static short sSamples, sVoices, sOff;
static GkHum sHum[2];

static void Load(Sample *s, short id)
{
    long size;

    s->data = GkData_Load(GK_TYPE('s', 'n', 'd', ' '), id, &size);
    if (s->data == 0) return;
    if (GkSnd_Read(&s->snd, s->data, size)) {
        s->ticks = (unsigned long)(s->snd.length * GK_TICKS_A_SEC / GK_SND_RATE + 1);
        return;
    }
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
        sSample[i].last = 0;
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
    voice = GkVoice_Take(sVoice, sVoices, s->rank, GkTime_Ticks(), s->ticks);
    if (voice >= 0) GkSpeaker_Start(voice, &s->snd);
}

void GkSound_Take(short first, short takes)
{
    Sample *s;

    /* mull-ignore-next: cxx_ge_to_gt, GkSound_Play looks again, and 96 the sanitizer stops */
    if (first < 0 || first >= sSamples || takes < 1) return;
    s = &sSample[first];
    if (takes > 1) s->last = (short)((s->last + 1 + GkTime_Ticks() % (unsigned long)(takes - 1)) % takes);
    GkSound_Play((short)(first + s->last));
}

void GkSound_Hum(GkHum one, GkHum other)
{
    static const signed char kNone[GK_SND_TICK];
    const signed char *a = one.at ? one.at : kNone, *b = other.at ? other.at : kNone;
    unsigned char loop[GK_SND_TICK];

    if (sVoices == 0 || sOff) return;
    if (one.at == sHum[0].at && one.soft == sHum[0].soft
        && other.at == sHum[1].at && other.soft == sHum[1].soft) return;
    sHum[0] = one;
    sHum[1] = other;
    GkSnd_Add(loop, a, one.soft, b, other.soft);
    GkSpeaker_Hum(one.at || other.at ? loop : NULL);
}

static void No_Hum(void)
{
    sHum[0].at = sHum[1].at = NULL;
    GkSpeaker_Hum(NULL);
}

void GkSound_On(int on)
{
    short i;

    sOff = (short)!on;
    if (sOff && sVoices) No_Hum();
    for (i = 0; sOff && i < sVoices; i++) {
        GkSpeaker_Stop(i);
        sVoice[i].rank = -1;                    /* mull-ignore: cxx_assign_const, below all ranks */
    }
}

void GkSound_Close(void)
{
    short i;

    if (sVoices) No_Hum();
    GkSpeaker_Close();
    sVoices = 0;
    for (i = 0; i < sSamples; i++) GkData_Free(sSample[i].data);
    sSamples = 0;
}

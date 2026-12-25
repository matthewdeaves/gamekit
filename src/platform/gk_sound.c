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
} Sample;

static Sample sSample[GK_SOUND_MOST];
static GkVoice sVoice[GK_VOICES];
static short sSamples, sMissing, sVoices, sOff;
static short sHum, sHalves;     /* whether one was asked for, and how soft */
#define LOOKS (GK_SND_TICK / 23 + 1)
static signed char sLooks[LOOKS];       /* every 23rd sample of it, the last too */
static unsigned char sLoop[GK_SND_TICK];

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

    sMissing = 0;
    sVoices = GkSpeaker_Open();
    if (sVoices == 0) return 0;
    for (i = 0; i < sVoices; i++)               /* mull-ignore: cxx_lt_to_le, the sanitizer stops */
        sVoice[i].rank = -1;                    /* mull-ignore: cxx_assign_const, below all ranks */
    sSamples = (short)(count < GK_SOUND_MOST ? count : GK_SOUND_MOST);  /* mull-ignore: cxx_lt_to_le, equal is equal */
    for (i = 0; i < sSamples; i++) {
        Load(&sSample[i], (short)(first + i));
        sSample[i].rank = rank[i];
        sMissing = (short)(sMissing + (sSample[i].data == 0));
    }
    sMissing = (short)(sMissing + count - sSamples);
    if (count > 0 && sMissing == count) GkSound_Close();
    return sVoices;
}

short GkSound_Missing(void) { return sMissing; }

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

/* What was asked for last, unless all is off */
static void Give_Hum(void)
{
    GkSpeaker_Hum(sHum && !sOff ? sLoop : NULL);
}

void GkSound_Hum(const signed char *loop, short halves)
{
    const signed char *at = loop;
    int other = sHum != (loop != NULL) || halves != sHalves;
    signed char *was = sLooks;

    if (sVoices == 0) return;
    for (; loop && was < sLooks + LOOKS; was++, at += 23)  /* mull-ignore: cxx_lt_to_le, the sanitizer stops */
        if (*was != *at) {
            *was = *at;
            other = 1;
        }
    if (!other) return;
    sHum = loop != NULL;
    sHalves = halves;
    if (loop) GkSnd_Soft(sLoop, loop, halves);
    Give_Hum();
}

void GkSound_On(int on)
{
    short i;

    sOff = (short)!on;
    if (sVoices) Give_Hum();
    for (i = 0; sOff && i < sVoices; i++) {
        GkSpeaker_Stop(i);
        sVoice[i].rank = -1;                    /* mull-ignore: cxx_assign_const, below all ranks */
    }
}

void GkSound_Close(void)
{
    short i;

    sHum = 0;
    if (sVoices) Give_Hum();
    GkSpeaker_Close();
    sVoices = 0;
    for (i = 0; i < sSamples; i++) GkData_Free(sSample[i].data);
    sSamples = 0;
}

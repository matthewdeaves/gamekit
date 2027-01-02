/* gk_sound.c -- see gk_sound.h. After FuseBots. How long a voice stays busy comes from the length of its sample, so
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
static short sSamples, sVoices;
static short sOff;              /* 1: switched off, 2: another program is in front; or both */
static short sHum, sHalves = -1; /* whether one was asked for, and how soft */
static int sQuick, sHeard;      /* sHeard: this machine has a hum */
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
        if (sQuick) s->data = GkSpeaker_Double(&s->snd, s->data);
        return;
    }
    GkData_Free(s->data);
    s->data = 0;
}

void GkSound_Quick(int on) { sQuick = on; }

short GkSound_Open(short first, const unsigned char *rank, short count)
{
    short i, there = 0;

    sVoices = GkSpeaker_Open();
    if (sVoices == 0) return 0;
    for (i = 0; i < sVoices; i++)               /* mull-ignore: cxx_lt_to_le, the sanitizer stops */
        sVoice[i].rank = -1;                    /* mull-ignore: cxx_assign_const, below all ranks */
    sSamples = (short)(count < GK_SOUND_MOST ? count : GK_SOUND_MOST);  /* mull-ignore: cxx_lt_to_le, equal is equal */
    for (i = 0; i < sSamples; i++) {
        Load(&sSample[i], (short)(first + i));
        sSample[i].rank = rank ? rank[i] : 0;
        there |= sSample[i].data != 0;
    }
    if (count > 0 && !there) GkSound_Close();
    return sVoices;
}

int GkSound_Play(short sound)
{
    const Sample *s;
    short voice;

    if (sound < 0 || sound >= sSamples || sSample[sound].data == 0) return 0;
    if (sOff) return 1;
    s = &sSample[sound];
    voice = GkVoice_Take(sVoice, sVoices, s->rank, GkTime_Ticks(), s->ticks);
    if (voice >= 0) GkSpeaker_Start(voice, &s->snd);
    return 1;
}

/* What was asked for last, unless all is off */
static void Give_Hum(void)
{
    sHeard = GkSpeaker_Hum(sHum && !sOff ? sLoop : NULL);
}

int GkSound_Hum(const signed char *loop, short halves)
{
    const signed char *at = loop;
    int other = sHum != (loop != NULL) || halves != sHalves;
    signed char *was = sLooks;

    if (sVoices == 0) return 0;
    for (; loop && was < sLooks + LOOKS; was++, at += 23)  /* mull-ignore: cxx_lt_to_le, the sanitizer stops */
        if (*was != *at) {
            *was = *at;
            other = 1;
        }
    if (!other) return sHeard;
    sHum = loop != NULL;
    sHalves = halves;
    if (loop) GkSnd_Soft(sLoop, loop, halves);
    Give_Hum();
    return sHeard;
}

static void Hush(short why, int silent)
{
    short i;

    sOff = (short)(silent ? sOff | why : sOff & ~why);
    if (sVoices) Give_Hum();
    for (i = 0; sOff && i < sVoices; i++) {
        GkSpeaker_Stop(i);
        sVoice[i].rank = -1;                    /* mull-ignore: cxx_assign_const, below all ranks */
    }
}

void GkSound_On(int on) { Hush(1, !on); }
void GkSound_Away(int away) { Hush(2, away); }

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

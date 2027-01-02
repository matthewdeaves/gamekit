/* gk_channel.c -- see gk_mac.h and gk_music.h. All that is heard with Sound Manager 3, added
 * up here: each channel more that plays costs a Power Mac as much as the music itself. The
 * Sound Manager asks for one of its two buffers, a tick each, while it plays the other: a
 * sound is heard at once if nothing sounds, else after one to two, 17 to 33 ms. Measured on
 * two of them, in parts of 1000 of the time: the music took 180 to 200 with a bufferCmd and a
 * callBackCmd for each tick and samples of 16 bits at the 22,254 a second of an SE, and 120
 * so, with 8 bits, which all our sounds have; 22,050, which goes evenly into the rate of
 * nearly every later Mac, takes 10 more off, and is a sixth of a semitone lower. */
#include <Memory.h>
#include <Sound.h>
#include <string.h>
#include "gk_mac.h"
#include "gk_music.h"
#include "gk_voice.h"

#define BUFFERS 2
#define MOST    370             /* samples a tick */

typedef struct { SndDoubleBuffer b; unsigned char more[MOST]; } Buffer;  /* its samples go on */

static SndChannelPtr sChannel;
static SndDoubleBackUPP sEmpty;
static GkNextTick sNext;
static SndDoubleBufferHeader sHead;
static Buffer *sAt;             /* a Mac SE does without */
static short sUsers, sSamples, sLoud = 256;     /* sSamples: a tick; 256: as loud as an effect */
static volatile short sRunning, sSilent;        /* sSilent: so many buffers, one after the other */
static volatile GkSnd sEffect[GK_VOICES + 1];           /* the last one is the hum */

static int Effects(void)
{
    short i;

    for (i = 0; i <= GK_VOICES; i++) if (sEffect[i].length > 0) return 1;
    return 0;
}

static void Make(SndDoubleBufferPtr b)
{
    unsigned char *to = (unsigned char *)b->dbSoundData;
    const int music = sNext && (*sNext)(to, 0), samples = sSamples, loud = sLoud;
    int i;

    sSilent = (short)(music || Effects() ? 0 : sSilent + 1);
    if (!music) memset(to, 128, samples);
    else if (loud != 256)
        for (i = 0; i < samples; i++) to[i] = (unsigned char)(((to[i] - 128) * loud >> 8) + 128);
    for (i = 0; i <= GK_VOICES; i++) {
        const GkSnd now = sEffect[i];
        const long done = now.length > 0 ? GkSnd_Mix(to, (short)samples, &now) : 0;

        if (i == GK_VOICES) break;      /* the hum: this tick again and again */
        sEffect[i].at += done;
        sEffect[i].length -= done;
    }
    b->dbNumFrames = samples;
    b->dbFlags = dbBufferReady | (sSilent < BUFFERS ? 0 : dbLastBuffer);
}

/* At interrupt level: this one was played. */
static pascal void Empty(SndChannelPtr channel, SndDoubleBufferPtr b)
{
    (void)channel;
    if (!sRunning) return;
    Make(b);
    if (sSilent >= BUFFERS) sRunning = 0;
}

static void Stop(void)
{
    SndCommand c = { flushCmd, 0, 0 };

    sRunning = 0;
    (void)SndDoImmediate(sChannel, &c);
    c.cmd = quietCmd;
    (void)SndDoImmediate(sChannel, &c);
}

/* Both are made before the first is played, or one is asked for while it is made. */
static void Begin(void)
{
    short i;

    Stop();                     /* silent buffers may still be there */
    for (i = 0; i < BUFFERS; i++) Make(sHead.dbhBufferPtr[i]);
    sRunning = (short)(sSilent < BUFFERS);
    if (sRunning) (void)SndPlayDoubleBuffer(sChannel, &sHead);
}

/* Between any two of these lines an interrupt may come. */
void GkChannel_Mix(short voice, const GkSnd *s)
{
    volatile GkSnd *e = &sEffect[voice];

    e->length = 0;
    if (s == NULL) return;
    e->at = s->at;
    e->tick = s->tick;
    e->length = s->length;
    if (!sRunning) Begin();
}

static int New_Channel(void)
{
    short i;

    sAt = (Buffer *)(void *)NewPtrClear(BUFFERS * sizeof(Buffer));
    if (sAt == NULL) return 0;
    for (i = 0; i < BUFFERS; i++) sHead.dbhBufferPtr[i] = &sAt[i].b;
    sEmpty = NewSndDoubleBackUPP(Empty);
    sHead.dbhDoubleBack = sEmpty;
    sHead.dbhNumChannels = 1;
    sHead.dbhSampleSize = 8;
    sChannel = NULL;            /* else it takes this for memory to use */
    if (sEmpty && SndNewChannel(&sChannel, sampledSynth, initMono, NULL) == noErr) return 1;
    if (sEmpty) {               /* on a 68000 there is nothing to do */
        DisposeSndDoubleBackUPP(sEmpty);
    }
    DisposePtr((Ptr)sAt);
    return 0;
}

int GkChannel_Open(short samples)
{
    if (!GkMac_Manager() || (sUsers == 0 && !New_Channel())) return 0;
    sUsers++;
    if (samples <= sSamples) return 1;
    sSamples = samples;         /* from here on at the music's rate */
    sHead.dbhSampleRate = samples == MOST ? rate22050hz : rate11025hz;
    Begin();
    return 1;
}

void GkChannel_Close(void)
{
    if (--sUsers > 0) return;
    Stop();                     /* leave-out: SndDisposeChannel does it too, by its book */
    sSamples = 0;
    (void)SndDisposeChannel(sChannel, true);
    DisposeSndDoubleBackUPP(sEmpty);
    DisposePtr((Ptr)sAt);
}

/* ---- The music ---- */

static void Go(GkNextTick next)
{
    sNext = next;
    if (!sRunning) Begin();
}

static int Running(void) { return sRunning && sNext; }

/* While an effect sounds only the music ends, for sNext gives 0. */
static void Halt(void)
{
    if (!Effects()) Stop();
}

static void Close(void)
{
    Halt();
    GkChannel_Close();
}

static void Volume(short percent) { sLoud = (short)(256L * percent / 100); }

const GkMusicOut kGkChannel = { GkChannel_Open, Close, Go, Halt, Running, Volume };

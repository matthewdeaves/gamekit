/* gk_channel.c -- see gk_mac.h and gk_music.h. All that is heard with Sound Manager 3, added
 * up here: each channel more that plays costs a Power Mac as much as the music itself. Two
 * buffers of a tick: a sound is heard at once if nothing sounds, else after one to two, 17 to
 * 33 ms. Behind each in the queue stands a callBackCmd, at which the buffer that was played
 * is filled again, while the other plays. */
#include <Memory.h>
#include <Sound.h>
#include "gk_mac.h"
#include "gk_music.h"
#include "gk_voice.h"

#define BUFFERS 2
#define MOST    370             /* samples a tick */

static SndChannelPtr sChannel;
static SndCallBackUPP sPlayed;
static GkNextTick sNext;
static ExtSoundHeader sHead[BUFFERS];
static Ptr sAt;                 /* all of them and sSum; a Mac SE does without */
static short sUsers, sSamples, sLoud = 256;     /* sSamples: a tick; 256: as loud as an effect */
static volatile short sRunning, sSilent;        /* sSilent: so many buffers, one after the other */
static volatile GkSnd sEffect[GK_VOICES + 1];           /* the last one is the hum */
static unsigned char sTick[MOST];
static int *sSum;

static int Effects(void)
{
    short i;

    for (i = 0; i <= GK_VOICES; i++) if (sEffect[i].length > 0) return 1;
    return 0;
}

static void Make(short n)
{
    short *to = (short *)sHead[n].samplePtr;
    const int music = sNext && (*sNext)(sTick, 0);
    int i;

    sSilent = (short)(music || Effects() ? 0 : sSilent + 1);
    for (i = 0; i < sSamples; i++) sSum[i] = music ? (sTick[i] - 128) * sLoud : 0;
    for (i = 0; i <= GK_VOICES; i++) {
        const GkSnd now = sEffect[i];
        const long done = now.length > 0 ? GkSnd_Mix(sSum, sSamples, &now) : 0;

        if (i == GK_VOICES) break;      /* the hum: this tick again and again */
        sEffect[i].at += done;
        sEffect[i].length -= done;
    }
    for (i = 0; i < sSamples; i++) {
        const int s = sSum[i];

        *to++ = (short)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
    }
}

static void Send(short n)
{
    SndCommand c;

    c.cmd = bufferCmd;
    c.param1 = 0;               /* leave-out: the system does not look at it */
    c.param2 = (long)&sHead[n];
    (void)SndDoCommand(sChannel, &c, true);
    c.cmd = callBackCmd;
    c.param1 = n;
    (void)SndDoCommand(sChannel, &c, true);
}

/* At interrupt level: buffer param1 was played. */
/* cppcheck-suppress constParameterCallback ; the system's type */
static pascal void Played(SndChannelPtr channel, SndCommand *c)
{
    const short n = c->param1;

    (void)channel;
    if (!sRunning) return;
    Make(n);
    if (sSilent < BUFFERS) Send(n);
    else sRunning = 0;
}

static void Stop(void)
{
    SndCommand c = { flushCmd, 0, 0 };

    sRunning = 0;
    (void)SndDoImmediate(sChannel, &c);
    c.cmd = quietCmd;
    (void)SndDoImmediate(sChannel, &c);
}

/* All are made before the first is sent, or its callback could come while another is made. */
static void Begin(void)
{
    short i;

    Stop();                     /* silent buffers may still be there */
    sSilent = 0;
    for (i = 0; i < BUFFERS; i++) Make(i);
    sRunning = (short)(sSilent < BUFFERS);
    for (i = 0; sRunning && i < BUFFERS; i++) Send(i);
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
    sAt = NewPtrClear((2L * BUFFERS + 4) * MOST);
    if (sAt == NULL) return 0;
    sSum = (int *)(void *)sAt;
    sPlayed = NewSndCallBackUPP(Played);
    sChannel = NULL;            /* else it takes this for memory to use */
    if (sPlayed && SndNewChannel(&sChannel, sampledSynth, initMono, sPlayed) == noErr) return 1;
    if (sPlayed) {              /* on a 68000 there is nothing to do */
        DisposeSndCallBackUPP(sPlayed);
    }
    DisposePtr(sAt);
    return 0;
}

int GkChannel_Open(short samples)
{
    short i;

    if (!GkMac_Manager() || (sUsers == 0 && !New_Channel())) return 0;
    sUsers++;
    if (samples <= sSamples) return 1;
    Stop();                     /* from here on at the music's rate */
    sSamples = samples;
    for (i = 0; i < BUFFERS; i++) {
        sHead[i].samplePtr = sAt + (2L * i + 4) * MOST;
        sHead[i].numChannels = 1;
        sHead[i].numFrames = (unsigned long)samples;
        sHead[i].sampleRate = samples == MOST ? rate22khz : rate11khz;
        sHead[i].encode = extSH;
        sHead[i].baseFrequency = kMiddleC;
        sHead[i].sampleSize = 16;
    }
    Begin();
    return 1;
}

void GkChannel_Close(void)
{
    if (--sUsers > 0) return;
    Stop();
    sSamples = 0;
    (void)SndDisposeChannel(sChannel, true);
    DisposeSndCallBackUPP(sPlayed);
    DisposePtr(sAt);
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
    sNext = NULL;
    Halt();
    GkChannel_Close();
}

static void Volume(short percent) { sLoud = (short)(256L * percent / 100); }

const GkMusicOut kGkChannel = { GkChannel_Open, Close, Go, Halt, Running, Volume };

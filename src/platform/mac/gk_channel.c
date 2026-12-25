/*
 * gk_channel.c -- see gk_music.h. Music with Sound Manager 3: a channel of its
 * own and two buffers of four ticks. Behind each in the queue stands a
 * callBackCmd, at which the buffer that was played is filled again.
 */
#include <Memory.h>
#include <Sound.h>
#include <string.h>
#include "gk_mac.h"
#include "gk_music.h"

#define TICKS 4
#define MOST  370               /* samples a tick */

static SndChannelPtr sChannel;
static SndCallBackUPP sPlayed;
static GkNextTick sNext;
static SoundHeader sHead[2];
static Ptr sAt;                 /* both; a Mac SE does without them */
static short sSamples;
static volatile short sRunning;

/* 0: nothing is left to be heard. */
static int Make(short n)
{
    unsigned char *at = (unsigned char *)sHead[n].samplePtr;
    int some = 0, i;

    for (i = 0; i < TICKS; i++, at += sSamples)
        if ((*sNext)(at, 0)) some = 1;
    return some;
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
    if (Make(n)) Send(n);
    else sRunning = 0;
}

static void Now(unsigned short what, long param)
{
    SndCommand c;

    c.cmd = what;
    c.param1 = 0;               /* leave-out: the system does not look at it */
    c.param2 = param;
    (void)SndDoImmediate(sChannel, &c);
}

static void Halt(void)
{
    sRunning = 0;
    Now(flushCmd, 0);
    Now(quietCmd, 0);
}

static void Close(void)
{
    Halt();
    (void)SndDisposeChannel(sChannel, true);
    DisposeSndCallBackUPP(sPlayed);
    DisposePtr(sAt);
}

static int Open(short samples)
{
    short i;

    if (!GkMac_Manager()) return 0;
    sAt = NewPtr(2L * TICKS * samples);
    if (sAt == NULL) return 0;
    sPlayed = NewSndCallBackUPP(Played);
    sChannel = NULL;            /* else it takes this for memory to use */
    if (SndNewChannel(&sChannel, sampledSynth, initMono, sPlayed) != noErr) {
        DisposePtr(sAt);
        DisposeSndCallBackUPP(sPlayed);
        return 0;
    }
    sSamples = samples;
    for (i = 0; i < 2; i++) {
        sHead[i].samplePtr = sAt + i * TICKS * samples;
        sHead[i].length = (unsigned long)(TICKS * samples);
        sHead[i].sampleRate = samples == MOST ? rate22khz : rate11khz;
        sHead[i].baseFrequency = kMiddleC;
    }
    return 1;
}

/* Both are made before the first is sent, or its callback could come while the
 * second is being made. */
static void Go(GkNextTick next)
{
    Halt();                     /* the end of what played may still be there */
    sNext = next;
    if (!Make(0)) return;
    (void)Make(1);
    sRunning = 1;
    Send(0);
    Send(1);
}

static int Running(void) { return sRunning; }

static void Volume(short percent)
{
    const long side = 256L * percent / 100;

    Now(volumeCmd, side << 16 | side);
}

const GkMusicOut kGkChannel = { Open, Close, Go, Halt, Running, Volume };

/*
 * gk_speaker.c -- see gk_speaker.h. From Deep Ping mac/sound.c eb48e4a, after
 * FuseBots. With Sound Manager 3: three channels, bufferCmd. Before it, a Mac
 * SE with System 6 above all: straight to the Sound Driver, one voice, an
 * asynchronous Write of a free-form record and KillIO to stop it. There is no
 * interrupt code here; while music plays on such a Mac, gk_se_music.c has the
 * driver and is lent the effects.
 */
#include <Devices.h>
#include <Files.h>
#include <Patches.h>
#include <Sound.h>
#include <Traps.h>
#include <string.h>
#include "gk_mac.h"
#include "gk_speaker.h"
#include "gk_time.h"
#include "gk_voice.h"

#define DRIVER (-4)             /* .Sound */

static SndChannelPtr sChannel[GK_VOICES];
static short sVoices, sDriver;
static ParamBlockRec sWrite;    /* the driver's one request */
static GkSnd sWritten;          /* what it plays, from tick sBegan on */
static unsigned long sBegan;
static volatile GkSnd sLent;
static volatile short sLending;

/* Not SndSoundManagerVersion() on a 68k Mac. It returns a 4-byte struct, which
 * the trap leaves on the stack as Pascal does, but which the compiler expects
 * at an address of its own: it leaves no room, and the trap then writes over
 * the first register the caller saved. The same four bytes as a long are safe. */
#if defined(__powerpc__) || defined(__ppc__)
#define MANAGER_VERSION() SndSoundManagerVersion().majorRev
#else
pascal long Version_Long(void) FOURWORDINLINE(0x203C, 0x000C, 0x0008, 0xA800);
#define MANAGER_VERSION() ((Version_Long() >> 24) & 0xFF)
#endif

int GkMac_Manager(void)
{
    return NGetTrapAddress(_SoundDispatch, ToolTrap)
               != NGetTrapAddress(_Unimplemented, ToolTrap)
        && MANAGER_VERSION() >= 3;
}

short GkSpeaker_Open(void)
{
    sDriver = (short)!GkMac_Manager();
    if (sDriver) return 1;
    for (sVoices = 0; sVoices < GK_VOICES; sVoices++) {
        sChannel[sVoices] = NULL;
        if (SndNewChannel(&sChannel[sVoices], sampledSynth, initMono, NULL)
            != noErr) break;
    }
    return sVoices;
}

/* Changed by the driver at interrupt level. */
static int Writing(void)
{
    return *(volatile short *)&sWrite.ioParam.ioResult > 0;
}

static void Command(short voice, unsigned short what, long at)
{
    SndCommand c;

    c.cmd = what;
    c.param1 = 0;
    c.param2 = at;
    (void)SndDoImmediate(sChannel[voice], &c);
}

void GkSpeaker_Stop(short voice)
{
    if (!sDriver) {
        Command(voice, quietCmd, 0);
        Command(voice, flushCmd, 0);
    } else if (sLending) {
        sLent.length = 0;
    } else if (Writing()) {
        (void)KillIO(DRIVER);
    }
}

/* A free-form record: a mode and a step, in place of the last six bytes of the
 * header, and then the samples. */
static void Write_Out(const GkSnd *s)
{
    short *form = (short *)(void *)(s->at - 6);

    form[0] = 0;                                /* free form */
    form[1] = 0;                                /* half speed: 11127 Hz */
    form[2] = (short)0x8000;
    memset(&sWrite, 0, sizeof(sWrite));
    sWrite.ioParam.ioRefNum = DRIVER;
    sWrite.ioParam.ioBuffer = (Ptr)form;
    sWrite.ioParam.ioReqCount = (s->length + 6) & ~1L;
    (void)PBWriteAsync(&sWrite);
    sWritten = *s;
    sBegan = GkTime_Ticks();
}

/* The interrupt may look between any two of these. */
static void Lend(unsigned char *at, long length)
{
    sLent.length = 0;                   /* mull-ignore: cxx_assign_const, only an interrupt here could tell */
    sLent.at = at;
    sLent.length = length;
}

/* An effect that plays goes on where it is. */
void GkMac_Lend(int on)
{
    const long gone = (long)(GkTime_Ticks() - sBegan) * GK_SND_TICK;

    sLending = (short)on;
    sLent.length = 0;
    if (!on || !Writing()) return;
    (void)KillIO(DRIVER);
    /* mull-ignore-next: cxx_lt_to_le, 0 samples are none */
    if (gone < sWritten.length) Lend(sWritten.at + gone, sWritten.length - gone);
}

volatile GkSnd *GkMac_Lent(void) { return &sLent; }

void GkSpeaker_Start(short voice, const GkSnd *s)
{
    GkSpeaker_Stop(voice);
    if (!sDriver) Command(voice, bufferCmd, (long)(s->at - GK_SND_HEAD));
    else if (sLending) Lend(s->at, s->length);
    else if (!Writing()) Write_Out(s);
}

void GkSpeaker_Close(void)
{
    /* the request and the samples go away with the program: it must end first */
    while (sDriver && Writing()) (void)KillIO(DRIVER);
    for (; sVoices > 0; sVoices--)
        (void)SndDisposeChannel(sChannel[sVoices - 1], true);
}

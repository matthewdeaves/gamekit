/*
 * gk_speaker.c -- see gk_speaker.h. From Deep Ping mac/sound.c eb48e4a, after
 * FuseBots. With Sound Manager 3: three channels, bufferCmd. Before it, a Mac
 * SE with System 6 above all: straight to the Sound Driver, one voice, an
 * asynchronous Write of a free-form record and KillIO to stop it. Where gk_se.c
 * knows the driver, as on an SE, that plays them for a quarter of the work.
 */
#include <Devices.h>
#include <Files.h>
#include <Sound.h>
#include <Traps.h>
#include <string.h>
#include "gk_leave.h"
#include "gk_mac.h"
#include "gk_se.h"
#include "gk_speaker.h"
#include "gk_voice.h"

#define DRIVER (-4)             /* .Sound */

static SndChannelPtr sChannel[GK_VOICES];
static short sVoices, sDriver, sSe;
static SndChannelPtr sHum;      /* one more, once there is something for it */
static SoundHeader sHumHead;
static unsigned char sLoop[GK_SND_TICK];
static short sHums;
static ParamBlockRec sWrite;    /* the driver's one request */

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
    return GkMac_Has(_SoundDispatch) && MANAGER_VERSION() >= 3;
}

short GkSpeaker_Open(void)
{
    GkLeave_Do(GkSpeaker_Close);
    sDriver = (short)!GkMac_Manager();
    if (sDriver) {
        sSe = (short)GkSe_Open();
        return 1;
    }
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

void GkMac_Command(SndChannelPtr channel, unsigned short what, long at)
{
    SndCommand c;

    c.cmd = what;
    c.param1 = 0;               /* leave-out: the system does not look at it */
    c.param2 = at;
    (void)SndDoImmediate(channel, &c);
}

void GkSpeaker_Stop(short voice)
{
    if (!sDriver) {
        GkMac_Command(sChannel[voice], quietCmd, 0);
        GkMac_Command(sChannel[voice], flushCmd, 0);
    } else if (sSe) {
        GkSe_Effect(NULL);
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
}

unsigned char *GkSpeaker_Double(GkSnd *s, unsigned char *data)
{
    return sSe ? GkSe_Double(s, data) : data;
}

void GkSpeaker_Start(short voice, const GkSnd *s)
{
    if (sSe) {
        GkSe_Effect(s);
        return;
    }
    GkSpeaker_Stop(voice);
    if (!sDriver) GkMac_Command(sChannel[voice], bufferCmd, (long)(s->at - GK_SND_HEAD));
    else if (!Writing()) Write_Out(s);
}

/* The Sound Manager repeats what lies between the loop's points while a note
 * plays. New samples are put where it reads, with no new command. Nobody has
 * heard this yet: the emulated Mac OS 9 has no loudspeaker. */
int GkSpeaker_Hum(const unsigned char *loop)
{
    if (sSe) GkSe_Hum(loop);
    if (sDriver) return sSe;
    if (loop == NULL) {
        if (sHums) GkMac_Command(sHum, quietCmd, 0);
        sHums = 0;
        return 1;
    }
    memcpy(sLoop, loop, sizeof(sLoop));
    if (sHums) return 1;
    if (sHum == NULL && SndNewChannel(&sHum, sampledSynth, initMono, NULL) != noErr) return 0;
    sHumHead.samplePtr = (Ptr)sLoop;
    sHumHead.length = sHumHead.loopEnd = sizeof(sLoop);
    sHumHead.sampleRate = rate11khz;
    sHumHead.baseFrequency = kMiddleC;
    GkMac_Command(sHum, soundCmd, (long)&sHumHead);
    GkMac_Command(sHum, freqCmd, kMiddleC);
    return sHums = 1;
}

void GkSpeaker_Close(void)
{
    GkLeave_Forget(GkSpeaker_Close);
    if (sSe) {
        GkSe_Effect(NULL);
        GkSe_Hum(NULL);
        GkSe_Close();
        sSe = 0;
    }
    /* the request and the samples go away with the program: it must end first */
    while (sDriver && Writing()) (void)KillIO(DRIVER);
    for (; sVoices > 0; sVoices--)
        (void)SndDisposeChannel(sChannel[sVoices - 1], true);
    if (sHum) (void)SndDisposeChannel(sHum, true);
    sHum = NULL;                /* GkSound_Close has ended what hummed there */
}

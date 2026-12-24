/*
 * gk_sound.c -- see gk_sound.h. From Deep Ping mac/sound.c eb48e4a, after
 * FuseBots. With Sound Manager 3: three channels, bufferCmd. Before it, a Mac
 * SE with System 6 above all: straight to the Sound Driver, one voice, an
 * asynchronous Write of a free-form record and KillIO to stop it.
 *
 * How long a voice stays busy comes from the length of its sample, so there
 * is no interrupt code here.
 */
#include <Devices.h>
#include <Files.h>
#include <Patches.h>
#include <Sound.h>
#include <Traps.h>
#include <string.h>
#include "gk_data.h"
#include "gk_sound.h"
#include "gk_time.h"
#include "gk_voice.h"

#define HEADER_AT  20
#define HEADER_LEN 22
#define RATE       11127L
#define DRIVER     (-4)         /* .Sound */

typedef struct {
    unsigned char *data;
    Ptr start;                  /* SoundHeader, or free-form record */
    long bytes, ticks;
} Sample;

static Sample sSample[GK_SOUND_MOST];
static const unsigned char *sRank;
static SndChannelPtr sChannel[GK_VOICES];
static GkVoice sVoice[GK_VOICES];
static short sSamples, sVoices, sDriver, sOff;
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

static int Has_Manager(void)
{
    return NGetTrapAddress(_SoundDispatch, ToolTrap)
               != NGetTrapAddress(_Unimplemented, ToolTrap)
        && MANAGER_VERSION() >= 3;
}

static void Load(Sample *s, short id)
{
    long size, length;
    unsigned char *data = GkData_Load(GK_TYPE('s', 'n', 'd', ' '), id, &size);

    s->data = NULL;
    if (data == NULL) return;
    if (size <= HEADER_AT + HEADER_LEN) {
        GkData_Free(data);
        return;
    }
    s->data = data;
    s->start = (Ptr)data + HEADER_AT;
    length = *(int *)(s->start + 4);
    size -= HEADER_AT + HEADER_LEN;
    /* mull-ignore-next: cxx_gt_to_ge, equal is equal */
    if ((unsigned long)length > (unsigned long)size) *(int *)(s->start + 4) = (int)(length = size);
    s->ticks = length * GK_TICKS_A_SEC / RATE + 1;
    if (sDriver) {
        /* a mode and a step in place of the header's last six bytes */
        short *form = (short *)(s->start += HEADER_LEN - 6);

        form[0] = 0;                            /* free form */
        form[1] = 0;                            /* half speed: 11127 Hz */
        form[2] = (short)0x8000;
        s->bytes = (length + 6) & ~1L;
    }
}

short GkSound_Open(short first, const unsigned char *rank, short count)
{
    short i;

    sDriver = (short)!Has_Manager();
    if (sDriver) {
        sVoices = 1;
    } else {
        for (sVoices = 0; sVoices < GK_VOICES; sVoices++) {
            sChannel[sVoices] = NULL;
            if (SndNewChannel(&sChannel[sVoices], sampledSynth, initMono, NULL)
                != noErr) break;
        }
    }
    if (sVoices == 0) return 0;
    /* mull-ignore-next: cxx_assign_const,cxx_lt_to_le, below all ranks; the sanitizer stops */
    for (i = 0; i < GK_VOICES; i++) sVoice[i].rank = -1;
    sRank = rank;
    sSamples = (short)(count < GK_SOUND_MOST ? count : GK_SOUND_MOST);  /* mull-ignore: cxx_lt_to_le, equal is equal */
    for (i = 0; i < sSamples; i++) Load(&sSample[i], (short)(first + i));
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

static void Stop(short voice)
{
    if (!sDriver) {
        Command(voice, quietCmd, 0);
        Command(voice, flushCmd, 0);
    } else if (Writing()) {
        (void)KillIO(DRIVER);
    }
}

static void Start(short voice, const Sample *s)
{
    Stop(voice);
    if (!sDriver) {
        Command(voice, bufferCmd, (long)s->start);
        return;
    }
    if (Writing()) return;
    memset(&sWrite, 0, sizeof(sWrite));
    sWrite.ioParam.ioRefNum = DRIVER;
    sWrite.ioParam.ioBuffer = s->start;
    sWrite.ioParam.ioReqCount = s->bytes;
    (void)PBWriteAsync(&sWrite);
}

void GkSound_Play(short sound)
{
    const Sample *s;
    short voice;

    if (sOff || sound < 0 || sound >= sSamples) return;
    s = &sSample[sound];
    if (s->data == NULL) return;                /* it is not there */
    voice = GkVoice_Take(sVoice, sVoices, sRank[sound], GkTime_Ticks(),
                         (unsigned long)s->ticks);
    if (voice >= 0) Start(voice, s);
}

void GkSound_On(int on)
{
    short i;

    sOff = (short)!on;
    for (i = 0; sOff && i < sVoices; i++) {
        Stop(i);
        sVoice[i].rank = -1;                    /* mull-ignore: cxx_assign_const, below all ranks */
    }
}

void GkSound_Close(void)
{
    short i;

    /* the request and the samples go away with the program: it must end first */
    if (sDriver) while (Writing()) (void)KillIO(DRIVER);
    for (i = 0; !sDriver && i < sVoices; i++)
        (void)SndDisposeChannel(sChannel[i], true);
    sVoices = 0;
    for (i = 0; i < sSamples; i++) GkData_Free(sSample[i].data);
    sSamples = 0;
}

/*
 * gk_speaker.c -- see gk_speaker.h. After FuseBots. With Sound Manager 3: gk_channel.c. Before it, a Mac
 * SE with System 6 above all: straight to the Sound Driver, one voice, an
 * asynchronous Write of a free-form record and KillIO to stop it. Where gk_se.c
 * knows the driver, as on an SE, that plays them for a quarter of the work.
 */
#include <Devices.h>
#include <Files.h>
#include <Sound.h>
#include <string.h>
#include "gk_leave.h"
#include "gk_mac.h"
#include "gk_se.h"
#include "gk_speaker.h"
#include "gk_voice.h"

#define DRIVER (-4)             /* .Sound */

static short sDriver, sSe, sOpen;       /* sOpen: gk_channel.c is */
static unsigned char sLoop[GK_SND_TICK + 1];
static const GkSnd kHum = { sLoop, GK_SND_TICK + 1, GK_SND_TICK };
static ParamBlockRec sWrite;    /* the driver's one request */

short GkSpeaker_Open(void)
{
    GkLeave_Do(GkSpeaker_Close);
    sDriver = (short)!GkMac_Manager();
    if (sDriver) {
        sSe = (short)GkSe_Open();
        return 1;
    }
    sOpen = (short)GkChannel_Open(GK_SND_TICK);
    return (short)(sOpen ? GK_VOICES : 0);
}

/* Changed by the driver at interrupt level. */
static int Writing(void)
{
    return *(volatile short *)&sWrite.ioParam.ioResult > 0;
}

void GkSpeaker_Stop(short voice)
{
    if (!sDriver) {
        GkChannel_Mix(voice, NULL);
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
    if (!sDriver) {
        GkChannel_Mix(voice, s);
        return;
    }
    GkSpeaker_Stop(voice);
    if (!Writing()) Write_Out(s);
}

int GkSpeaker_Hum(const unsigned char *loop)
{
    if (sSe) GkSe_Hum(loop);
    if (!sOpen) return sSe;
    if (loop) {
        memcpy(sLoop, loop, GK_SND_TICK);
        sLoop[GK_SND_TICK] = loop[0];
    }
    GkChannel_Mix(GK_VOICES, loop ? &kHum : NULL);
    return 1;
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
    if (!sOpen) return;
    for (sOpen = 0; sOpen <= GK_VOICES; sOpen++) GkChannel_Mix(sOpen, NULL);
    sOpen = 0;
    GkChannel_Close();
}

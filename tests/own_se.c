/* own_se.c -- A program with music and a driver of its own for the sounds of an SE. That it
 * links is the test: with gk_se.c in it there would be two of kGkSe. */
#include "gk_music.h"
#include "gk_tune.h"

static int Not_Here(short samples) { (void)samples; return 0; }

const GkMusicOut kGkSe = { Not_Here, 0, 0, 0, 0, 0 };

int main(void)
{
    (void)GkTune_Open();
    GkTune_Close();
    return 0;
}

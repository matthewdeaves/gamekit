/* gk_quiet.h -- For a bench that runs at night: sounds cost what they cost, and nobody
 * hears them. Music has GkTune_Volume. */
#ifndef GK_QUIET_H
#define GK_QUIET_H

/* The sounds with so many ids from `first` on are silence, until GkSound_Close. Before
 * each GkSound_Open, which then finds them in memory. A hum is the game's own to silence. */
void GkQuiet_Sounds(short first, short count);

#endif

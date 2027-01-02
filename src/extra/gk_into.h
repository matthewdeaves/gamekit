/* gk_into.h -- What ships with the game, as gk_data.h has it, into memory of the game's own.
 * Of gk_extra. */
#ifndef GK_INTO_H
#define GK_INTO_H

#include "gk_data.h"            /* GK_TYPE */

/* Into memory that the game has already, if there is `room`: how many bytes. `to` 0: how
 * many there are. 0: it is not there, does not fit or cannot be read; nothing is written
 * past `room`. For what comes and goes while the game runs: pieces of other sizes, each
 * loaded and freed, cut a Mac's memory up until none is large enough. It takes no memory of
 * its own; on a Mac it reads the program's file, as the system's call for it came with 7.
 * With the disk out of the drive the Mac asks for it; a player who will not gives 0. */
long GkData_Into(unsigned long type, short id, void *to, long room);

#endif

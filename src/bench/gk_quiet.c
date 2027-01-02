/* gk_quiet.c -- see gk_quiet.h. */
#include <string.h>
#include "gk_data.h"
#include "gk_quiet.h"
#include "gk_snd.h"

void GkQuiet_Sounds(short first, short count)
{
    GkSnd s;
    long size;

    for (; count > 0; count--, first++) {
        unsigned char *data = GkData_Load(GK_TYPE('s', 'n', 'd', ' '), first, &size);

        if (data && GkSnd_Read(&s, data, size)) memset(s.at, 128, (size_t)s.length);
    }
}

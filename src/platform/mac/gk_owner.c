/* gk_owner.c -- see gk_app.h. Apart from gk_app.c, which brings the window and the screen:
 * 13 KB that a game with a window of its own does not want for a name. */
#include <TextUtils.h>
#include "gk_app.h"
#include "gk_name.h"

/* As given in the Chooser or in File Sharing, else the name of the Mac. */
int GkApp_Owner(char *out, int size, int last)
{
    static const short kFrom[2] = { -16096, -16413 };
    int i, n = 0;

    out[0] = 0;
    for (i = 0; i < 2 && n == 0; i++) {
        StringHandle h = GetString(kFrom[i]);

        if (h && *h) n = GkName_Tidy(out, size, (const char *)*h + 1, (*h)[0], last);
    }
    return n;
}

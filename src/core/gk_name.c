/* gk_name.c -- see gk_name.h. Tidy from Own_Name in Deep Ping mac/main.c
 * 8a3c798 and PeerChess mac/main.c b16b04a; Number from Numbered in PeerChess
 * src/session/session.c 181fb24. */
#include "gk_name.h"

int GkName_Tidy(char *out, int size, const char *from, int n, int last)
{
    int len = 0;

    for (; n > 0 && len < size - 1; n--) {
        int c = (unsigned char)*from++;

        if (c < ' ' || c == 127 || c > last || (c == ' ' && len == 0)) continue;
        out[len++] = (char)c;
    }
    while (len > 0 && out[len - 1] == ' ') len--;
    out[len] = 0;
    return len;
}

void GkName_Number(char *out, int size, const char *name, int place)
{
    int room = place > 1 ? size - 3 : size - 1, len = 0;

    for (; len < room && name[len]; len++) out[len] = name[len];
    if (place > 1) {
        out[len++] = ' ';
        out[len++] = (char)('0' + (place < 9 ? place : 9));     /* mull-ignore: cxx_lt_to_le, 9 is 9 */
    }
    out[len] = 0;
}

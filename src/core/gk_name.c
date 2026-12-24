/* gk_name.c -- see gk_name.h. From Own_Name in Deep Ping mac/main.c 8a3c798
 * and PeerChess mac/main.c b16b04a. */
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

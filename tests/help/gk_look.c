/* gk_look.c -- see gk_look.h. From tests/test_view.c and tools/render.c of
 * Deep Ping 7a62e43 and Crown and Tusk 7376174. */
#include <stdio.h>
#include "gk_look.h"

int GkLook_Dot(const GkPic *p, int x, int y)
{
    const unsigned char *row = p->bits + (long)y * p->rowBytes;

    return p->deep ? row[x] : row[x >> 3] >> (7 - (x & 7)) & 1;
}

long GkLook_Differ(const GkPic *a, const GkPic *b, const GkArea *in, int *x, int *y)
{
    GkArea all;
    long bad = 0;
    int i, j;

    all.x = all.y = 0;
    all.w = a->w;
    all.h = a->h;
    if (!in) in = &all;
    for (j = in->y; j < in->y + in->h; j++)
        for (i = in->x; i < in->x + in->w; i++) {
            if (GkLook_Dot(a, i, j) == GkLook_Dot(b, i, j)) continue;
            if (!bad++) {
                *x = i;
                *y = j;
            }
        }
    return bad;
}

int GkLook_Save(const GkPic *p, const unsigned char (*rgb)[3], const char *path)
{
    static const unsigned char kTwo[2][3] = { { 255, 255, 255 }, { 0, 0, 0 } };
    FILE *f = fopen(path, "wb");
    int x, y, ok;

    if (!f) return 0;
    fprintf(f, "P6 %d %d 255\n", p->w, p->h);
    for (y = 0; y < p->h; y++)
        for (x = 0; x < p->w; x++)
            fwrite((p->deep ? rgb : kTwo)[GkLook_Dot(p, x, y)], 1, 3, f);
    ok = !ferror(f);
    return fclose(f) == 0 && ok;
}

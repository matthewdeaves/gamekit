/* gk_record.c -- see gk_record.h. Out of a submarine hunt, a battle and a racing game. The
 * file: version, sum, and the numbers, high byte first. */
#include "gk_file.h"
#include "gk_record.h"
#include "gk_wire.h"

#define HEAD 4
#define ROOM (HEAD + 2 * GK_RECORD_MOST)

/* Of the bytes behind the head; two that changed places are seen too. */
static unsigned short Sum(const unsigned char *bytes, long size)
{
    unsigned short a = 1, all = 0;
    long i;

    for (i = HEAD; i < size; i++) {
        a = (unsigned short)(a + bytes[i]);
        all = (unsigned short)(all + a);
    }
    return all;
}

/* How long the file is; 0: the game's rows and its array do not fit each other. */
static long Size(const GkRecord *r, long many)
{
    const GkNumbers *of;
    long rows = 0;

    for (of = r->of; of->many; of++) rows += of->many;
    return rows == many && many <= GK_RECORD_MOST ? HEAD + 2 * many : 0;
}

int GkRecord_Read(const GkRecord *r, unsigned short *number, long many)
{
    unsigned char bytes[ROOM + 1] = { 0 };      /* a longer file is not ours */
    const long size = Size(r, many);
    const GkNumbers *of = r->of;
    GkWire w;
    unsigned short n;
    int kept = size && GkFile_Read(r->file, bytes, size + 1) == size;

    GkWire_Read(&w, bytes, size);
    kept = kept && GkWire_Get16(&w) == (unsigned short)r->version && GkWire_Get16(&w) == Sum(bytes, size);
    for (; of->many; of++)
        for (n = 0; n < of->many && many > 0; n++, many--, number++) {
            *number = (unsigned short)(kept ? GkWire_Get16(&w) : of->start);
            if (*number < of->least || *number > of->most) *number = of->start;
        }
    return kept;
}

int GkRecord_Write(const GkRecord *r, const unsigned short *number, long many)
{
    unsigned char bytes[ROOM];
    const long size = Size(r, many);
    GkWire w;

    if (!size) return 0;
    GkWire_Open(&w, bytes, size);
    GkWire_Put16(&w, (unsigned short)r->version);
    GkWire_Put16(&w, 0);
    while (w.at < size) GkWire_Put16(&w, *number++);
    w.at = 2;
    GkWire_Put16(&w, Sum(bytes, size));
    return GkFile_Write(r->file, bytes, size);
}

/* test_wire.c -- Bytes in their order, and nothing past the end. */
#include <string.h>
#include "check.h"
#include "gk_wire.h"

static void Order(void)
{
    static const unsigned char kWant[15] = {
        0xFE, 0x12, 0x34, 0x89, 0xAB, 0xCD, 0xEF,
        'A', 'n', 'n', 0, 0, 'E', 'v', 'a'
    };
    unsigned char b[40];
    char name[20];
    GkWire w;

    memset(b, '#', sizeof(b));
    memset(name, '#', sizeof(name));
    GkWire_Open(&w, b, 15);
    GkWire_Put8(&w, 0x3FE);
    GkWire_Put16(&w, 0x71234);
    GkWire_Put32(&w, 0x89ABCDEFUL);
    GkWire_PutText(&w, "Ann", 5);
    GkWire_PutText(&w, "Evander", 3);
    CHECK(!w.bad && w.at == 15);
    CHECK(!memcmp(b, kWant, 15) && b[15] == '#');

    GkWire_Read(&w, b, 15);
    CHECK(GkWire_Get8(&w) == 0xFE);
    CHECK(GkWire_Get16(&w) == 0x1234);
    CHECK(GkWire_Get32(&w) == 0x89ABCDEFUL);
    GkWire_GetText(&w, name, 5);
    CHECK(!strcmp(name, "Ann"));
    GkWire_GetText(&w, name, 3);
    CHECK(!strcmp(name, "Eva") && name[6] == '#');
    GkWire_GetText(&w, name, 0);        /* a field of nothing is there */
    CHECK(name[0] == 0);
    CHECK(!w.bad && w.at == 15);
    CHECK(GkWire_Get8(&w) == 0 && w.bad);
}

/* A field that does not fit is not begun, and what follows it is not read as
 * if it stood there. */
static void Past_The_End(void)
{
    unsigned char b[8];
    char name[9];
    GkWire w;
    int size;

    for (size = 0; size < 4; size++) {
        memset(b, 0x55, sizeof(b));
        GkWire_Open(&w, b, size);
        GkWire_Put32(&w, 0);
        CHECK(w.bad && w.at == 0 && b[0] == 0x55);
        GkWire_Put8(&w, 0);
        CHECK(b[0] == 0x55);
        GkWire_Open(&w, b, size);
        CHECK(GkWire_Get32(&w) == 0 && w.bad);
        CHECK(GkWire_Get8(&w) == 0 && GkWire_Get16(&w) == 0);
    }
    GkWire_Open(&w, b, 1);
    CHECK(GkWire_Get16(&w) == 0 && w.bad);
    GkWire_Open(&w, b, 1);
    GkWire_Put16(&w, 1);
    CHECK(w.bad && b[0] == 0x55);
    strcpy(name, "before");
    GkWire_Open(&w, b, 7);
    GkWire_GetText(&w, name, 8);
    CHECK(w.bad && name[0] == 0);
    GkWire_Open(&w, b, 7);
    GkWire_PutText(&w, "A", 8);
    CHECK(w.bad && b[0] == 0x55 && b[1] == 0x55);
    GkWire_Read(&w, b, 8);              /* a length from the network, below 0 */
    (void)GkWire_Get32(&w);
    GkWire_GetText(&w, name, -4);
    CHECK(w.bad && w.at == 4 && name[0] == 0);
}

/* What came over the network is shown to people. */
static void Letters(void)
{
    char out[8];
    GkWire w;

    GkWire_Read(&w, "\x1F ~\x7F\x80z", 7);
    GkWire_GetText(&w, out, 7);
    CHECK(!strcmp(out, "? ~??z"));
    GkWire_Read(&w, "abcd", 4);         /* a constant: a write would stop us */
    GkWire_Put8(&w, 1);
    CHECK(w.bad && w.at == 0 && GkWire_Get8(&w) == 0);
}

TESTS(Wire)
{
    Order();
    Past_The_End();
    Letters();
}

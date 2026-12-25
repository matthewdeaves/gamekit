/* test_wire.c -- Bytes in their order, and nothing past the end. */
#include <string.h>
#include "check.h"
#include "gk_wire.h"

static void Order(void)
{
    static const unsigned char kWant[7] = { 0xFE, 0x12, 0x34, 0x89, 0xAB, 0xCD, 0xEF };
    unsigned char b[40];
    GkWire w;

    memset(b, '#', sizeof(b));
    memset(&w, 0x55, sizeof(w));        /* it was something else before */
    GkWire_Open(&w, b, 7);
    GkWire_Put8(&w, 0x3FE);
    GkWire_Put16(&w, 0x71234);
    GkWire_Put32(&w, 0x89ABCDEFUL);
    CHECK(!w.bad && w.at == 7);
    CHECK(!memcmp(b, kWant, 7) && b[7] == '#');

    GkWire_Read(&w, b, 7);
    CHECK(GkWire_Get8(&w) == 0xFE);
    CHECK(GkWire_Get16(&w) == 0x1234);
    CHECK(GkWire_Get32(&w) == 0x89ABCDEFUL);
    CHECK(!w.bad && w.at == 7);
    CHECK(GkWire_Get8(&w) == 0 && w.bad);
}

/* A field that does not fit is not begun, and what follows it is not read as
 * if it stood there. */
static void Past_The_End(void)
{
    unsigned char b[8];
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
}

/* A length from the network, below 0; and a constant: a write would stop us */
static void Not_There(void)
{
    static unsigned char b[1] = { 0x55 };
    GkWire w;

    GkWire_Open(&w, b, -1);
    GkWire_Put8(&w, 1);
    CHECK(w.bad && w.at == 0 && b[0] == 0x55);
    GkWire_Read(&w, "abcd", 4);
    GkWire_Put8(&w, 1);
    CHECK(w.bad && w.at == 0 && GkWire_Get8(&w) == 0);
}

TESTS(Wire)
{
    Order();
    Past_The_End();
    Not_There();
}

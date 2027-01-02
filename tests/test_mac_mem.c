/* test_mac_mem.c -- What is asked for is given back, and the answer is the system's. */
#include "check.h"
#include "gk_mem.h"
#include "toolbox.h"

static char sPiece[1];
static long sFree, sOut;

Ptr NewPtr(long size) { return size <= sFree ? sOut++, sPiece : NULL; }
void DisposePtr(Ptr p) { CHECK(p == sPiece); sOut--; }

TESTS(Mac_Mem)
{
    sFree = 1000;
    CHECK(GkMem_Spare(1000) == 1 && sOut == 0);
    CHECK(GkMem_Spare(1001) == 0 && sOut == 0);
}

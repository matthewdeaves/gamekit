/* test_mac_leave.c -- What is undone when the program leaves, and in what order */
#include <string.h>
#include "check.h"
#include "gk_leave.h"
#include "toolbox.h"
#include "exit.h"

static char sDone[16];

static void A(void) { strcat(sDone, "a"); }
static void B(void) { strcat(sDone, "b"); GkLeave_Forget(B); }      /* as a Close does */
static void C(void) { strcat(sDone, "c"); }
static void Fails(void) { strcat(sDone, "!"); ExitToShell(); }      /* the system's way out */
static void D(void) { strcat(sDone, "d"); }
static void F(void) { strcat(sDone, "f"); }
static void E(void) { strcat(sDone, "e"); }

static int Ends(const char *done)
{
    const int exits = sExits;

    sDone[0] = 0;
    ExitToShell();
    return sExits > exits && sTrap == &sExit && !strcmp(sDone, done);
}

static UniversalProcPtr sBelow;
static void Another(void) { strcat(sDone, "o"); ((void (*)(void))sBelow)(); }

/* Somebody's patch over ours stays, and ours below it still does its work, or none. */
static void Under_Another(void)
{
    GkLeave_Do(A);
    sBelow = sTrap;
    sTrap = (UniversalProcPtr)Another;
    GkLeave_Forget(A);
    CHECK(Ends("o"));
    GkLeave_Do(A);
    sBelow = sTrap;
    sTrap = (UniversalProcPtr)Another;
    GkLeave_Forget(A);
    GkLeave_Do(B);
    CHECK(sTrap == (UniversalProcPtr)Another && Ends("ob"));
}

TESTS(Mac_Leave)
{
    CHECK(Ends(""));
    GkLeave_Do(A);
    CHECK(sTrap != &sExit);
    GkLeave_Do(B);
    GkLeave_Do(C);
    CHECK(Ends("cba") && sA5 == 1 && Ends(""));
    GkLeave_Do(A);
    GkLeave_Do(B);
    GkLeave_Do(C);
    GkLeave_Do(A);                      /* again: it is the last now */
    GkLeave_Forget(B);
    GkLeave_Forget(E);
    CHECK(Ends("ac"));
    GkLeave_Do(A);
    GkLeave_Do(B);
    GkLeave_Do(Fails);
    GkLeave_Do(C);
    GkLeave_Do(D);
    GkLeave_Do(F);
    GkLeave_Do(E);                      /* there is no room */
    CHECK(Ends("fdc!ba"));
    GkLeave_Do(A);
    GkLeave_Forget(A);
    CHECK(sTrap == &sExit && Ends(""));
    Under_Another();
}

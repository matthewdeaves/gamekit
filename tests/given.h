/* given.h -- Whether a call stops the program, as GK_GIVEN does in a build for tests. */
#include <setjmp.h>
#include <signal.h>

static sigjmp_buf sStopped;

static void Stopped(int signal)
{
    (void)signal;
    siglongjmp(sStopped, 1);
}

static int Stops(void (*call)(short), short with)
{
    int stops = 1;

    if (!sigsetjmp(sStopped, 1)) {
        (void)signal(SIGABRT, Stopped);
        (*call)(with);
        stops = 0;
    }
    (void)signal(SIGABRT, SIG_DFL);
    return stops;
}

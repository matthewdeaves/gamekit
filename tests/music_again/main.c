/* main.c -- see CMakeLists.txt. Which number a piece has is in the program too. */
#include "music.h"

extern volatile int gFirst;
volatile int gFirst;
int main(void);

int main(void)
{
    gFirst = MUSIC_BALL;
    return 0;
}

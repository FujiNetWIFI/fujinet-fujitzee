#ifdef __TRS80M4__

/*
  Sound - the 4's speaker, a square wave at a time through console.c's
  tone(), with interrupts on, so the keyboard is still read and the clock
  still runs while it plays. The notes are the MS-DOS port's (src/msdos/
  sound.c), which are the Atari's first voices, in Hz and 1/60 s frames.
*/

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include "console.h"
#include "../misc.h"
#include "../platform-specific/sound.h"

/*
 * A tone pass is 26 T-states, and a half cycle has about 40 more: at 4 MHz
 * a half cycle of f Hz is (2000000 / f - 40) / 26 passes. Constants, so
 * the arithmetic is the compiler's.
 */
#define HALF(f)       ((uint16_t)((2000000L / (f) - 40) / 26))
#define CYCLES(f, fr) ((uint16_t)(((long)(f) * (fr)) / 60))
#define NOTE(f, fr)   play(HALF(f), CYCLES(f, fr))

static bool keySounds = true;

static void play(uint16_t half, uint16_t cycles)
{
    if (prefs.disableSound)
        return;
    tone_half = half;
    tone_cycles = cycles;
    tone();
}

void initSound() {}
void soundStop() {}

void disableKeySounds()
{
    keySounds = false;
}

void enableKeySounds()
{
    keySounds = true;
}

void soundJoinGame()
{
    NOTE(390, 8);
    NOTE(329, 8);
    NOTE(390, 8);
}

void soundMyTurn()
{
    NOTE(390, 11);
}

void soundFujitzee()
{
    NOTE(415, 13);
    NOTE(551, 13);
    NOTE(695, 13);
    NOTE(841, 23);
    NOTE(695, 13);
    NOTE(841, 30);
}

void soundGameDone()
{
    NOTE(248, 30);
    NOTE(329, 52);
    NOTE(372, 30);
    NOTE(415, 62);
}

void soundRollDice()
{
    static uint8_t n;

    // A clatter: the Atari's 150-245 divisors, 63920 / (2 * (n + 1)) Hz,
    // which is about 2.4 * (n + 1) passes a half cycle
    n = 151 + (uint8_t)(rand() % 20) * 5;
    play((uint16_t)n * 12 / 5, 3);
}

void soundRollButton()
{
    NOTE(329, 2);
    NOTE(390, 2);
}

void soundCursor()
{
    if (keySounds)
        NOTE(310, 1);
}

void soundScoreCursor()
{
    NOTE(347, 1);
}

void soundTick()
{
    NOTE(159, 1);
}

void soundKeep()
{
    NOTE(159, 1);
    NOTE(167, 1);
    NOTE(176, 1);
    NOTE(187, 1);
    NOTE(198, 1);
}

void soundRelease()
{
    NOTE(141, 1);
    NOTE(138, 1);
    NOTE(135, 1);
    NOTE(132, 1);
    NOTE(130, 1);
    NOTE(127, 1);
    NOTE(125, 1);
}

void soundScore()
{
    NOTE(395, 1);
    NOTE(450, 1);
    NOTE(524, 1);
    NOTE(627, 1);
}

#endif /* __TRS80M4__ */

#ifdef __TRS80M4__

/*
  The clock is console.h's ticks(), 30 a second. waitvsync() paces frames at
  60 a second, as the shared code expects of pause(): one tick per two
  frames.
*/

#include <stdint.h>
#include <stdbool.h>
#include "console.h"
#include "../misc.h"
#include "../gamelogic.h"
#include "../platform-specific/graphics.h"
#include "../platform-specific/util.h"

/* The server sends the packed wire layout straight into clientState.game,
 * so sccz80 must not pad Game. Fails the build if it ever does (in which
 * case define FUJITZEE_PACK_STRUCTS - see misc.h). */
typedef char game_wire_size_check[(sizeof(Game) == 599) ? 1 : -1];

static uint16_t lastTick, timerBase;
static uint8_t framePhase;

void waitvsync()
{
    // Send what was drawn, then wait out the rest of the tick
    flush();
    framePhase ^= 1;
    if (framePhase)
        return;
    while (ticks() == lastTick)
        ;
    lastTick = ticks();
}

void resetTimer()
{
    timerBase = ticks();
}

uint16_t getTime()
{
    // Wraps after 36 minutes, longer than any move clock
    return ticks() - timerBase;
}

uint8_t getJiffiesPerSecond()
{
    return 30;
}

void housekeeping()
{
}

// Back to LS-DOS Ready: there is no Model 4 lobby to load
void quit()
{
    resetGraphics();
    dosExit();
}

#endif /* __TRS80M4__ */

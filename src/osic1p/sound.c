#ifdef BUILD_OSIC1P

#include <stdint.h>
#include <stdlib.h>
#include "vid.h"
#include "../platform-specific/sound.h"
#include "../platform-specific/graphics.h"
#include "../misc.h"

// The only sound is the 630 board's tone generator: a divisor at $F7C0 and
// its enable bit in $F7E0, a square wave of 49152 Hz over the divisor. With no
// 630 there is none, and the calls return at once. The cues are the ZX
// Spectrum port's, which are the Atari's: a POKEY AUDF f is 63921 / (2 (f + 1))
// Hz, so a divisor of about 1.54 (f + 1), and 255 is as low as it goes. One
// voice and no volume: a chord is its root, a fade a shorter note, and the
// dice rattle as a divisor picked at random every roll frame.
#define TONE_DIVISOR (*(volatile uint8_t *)0xF7C0)
#define TONE_CONTROL (*(volatile uint8_t *)0xF7E0)
#define TONE_ON 0x02

static bool quiet(void)
{
    return !vid_board || prefs.disableSound;
}

// Sound the POKEY's AUDF f until soundStop()
static void sound(uint8_t freq)
{
    if (quiet())
        return;
    TONE_DIVISOR = freq > 164 ? 255 : (uint8_t)(((uint16_t)freq + 1) * 197 >> 7);
    TONE_CONTROL = TONE_ON;
}

// A divisor itself, for the sweeps below 164's pitch
static void divisor(uint8_t value)
{
    if (quiet())
        return;
    TONE_DIVISOR = value;
    TONE_CONTROL = TONE_ON;
}

void soundStop()
{
    if (vid_board)
        TONE_CONTROL = 0;
}

static void tone(uint8_t freq, uint8_t frames)
{
    sound(freq);
    pause(frames);
    soundStop();
}

// The Spectrum's note(): HOLD frames, then a fade of FADE frames a step over
// eight steps, then REST quiet; here the note lasts half the fade
static void note(uint8_t root, uint8_t hold, uint8_t fade, uint8_t rest)
{
    if (quiet())
        return;
    tone(root, hold + fade * 4);
    pause(fade * 4 + rest);
}

void initSound()
{
    soundStop();
}

void disableKeySounds()
{
}

void enableKeySounds()
{
}

void soundJoinGame()
{
    note(81, 0, 1, 0);
    note(96, 0, 1, 0);
    note(81, 0, 1, 0);
}

void soundFujitzee()
{
    note(76, 5, 0, 0);
    note(57, 5, 0, 0);
    note(45, 5, 0, 0);
    note(37, 5, 1, 2);
    note(45, 5, 0, 0);
    note(37, 6, 2, 0);
}

void soundMyTurn()
{
    tone(81, 6);
}

void soundGameDone()
{
    note(128, 6, 2, 0);
    note(96, 25, 2, 3);
    note(85, 6, 2, 0);
    note(76, 30, 3, 0);
}

// Each roll frame: a random pitch while the dice are drawn (the core stops it)
void soundRollDice()
{
    divisor(128 + (uint8_t)(rand() & 127));
}

void soundRollButton()
{
    tone(96, 2);
    tone(81, 2);
}

void soundCursor()
{
    tone(102, 1);
}

void soundScoreCursor()
{
    tone(91, 1);
}

// The Atari's AUDF 200 down to 160, a frame each (rising)
void soundKeep()
{
    static uint8_t value;

    if (quiet())
        return;
    for (value = 250; value >= 190; value -= 15)
    {
        divisor(value);
        waitvsync();
    }
    soundStop();
}

// AUDF 225 up to 255 (falling)
void soundRelease()
{
    static uint8_t value;

    if (quiet())
        return;
    for (value = 225; value >= 225; value += 5)
    {
        divisor(value);
        waitvsync();
    }
    soundStop();
}

void soundTick()
{
    if (quiet())
        return;
    divisor(250);
    waitvsync();
    soundStop();
}

void soundScore()
{
    static uint8_t freq;

    for (freq = 80; freq > 50; freq -= 10)
        tone(freq, 1);
}

#endif /* BUILD_OSIC1P */

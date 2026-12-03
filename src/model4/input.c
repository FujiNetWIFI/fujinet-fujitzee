#ifdef __TRS80M4__

/*
  Input - the LS-DOS keyboard through @KBD, which does not wait. Reading the
  keyboard is also when the screen is sent: the shared code polls kbhit() in
  every input loop and blocks in cgetc().

  kbdPoll() is also called while a FujiNet request waits on the server
  (nio/fujinet.c), so a key pressed then is kept for the game.

  BREAK (80h) comes back as ESC (1Bh, also SHIFT+Up): the shared code looks
  only for KEY_ESCAPE when leaving player setup and name entry.
*/

#include <stdint.h>
#include "console.h"
#include "../misc.h"

static int pending = -1;

void kbdPoll(void)
{
    if (pending < 0)
    {
        pending = kbdRead();
        if (pending == 0x80)
            pending = KEY_ESCAPE;
    }
}

unsigned char kbhit(void)
{
    flush();
    kbdPoll();
    return pending >= 0;
}

unsigned char cgetc(void)
{
    static unsigned char k;

    while (!kbhit())
        ;
    k = (unsigned char)pending;
    pending = -1;
    return k;
}

unsigned char readJoystick()
{
    return 0;
}

#endif /* __TRS80M4__ */

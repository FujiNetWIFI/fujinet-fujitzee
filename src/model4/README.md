# Fujitzee for the TRS-80 Model 4/4P

LS-DOS 6.3, with a FujiNet on the RS-232 port. There are two builds of the same game, one for each kind of FujiNet:

- **fujinet-nio** (`FUJINET=nio`, the default): a [fujinet-nio](https://github.com/fujinet-nio/fujinet-nio) at 19200
  baud, 8 data bits, odd parity, as [boot-trs80-4p](https://github.com/fujinet-nio/boot-trs80-4p) sets it up: LS-DOS
  booted from the FujiNet with no floppy, or from a floppy.
- **FujiNet** (`FUJINET=fujinet`): a FujiNet running fujinet-firmware's RS-232 build, at 19200 baud, 8 data bits, no
  parity. LS-DOS boots from a floppy or hard disk, and the game has the serial port to itself.

## Building

    make model4 LSDOS_DSK=/path/to/L631NEW.DSK                  # r2r/model4/FUJITZEE.CMD and fujitzee.img
    make model4 FUJINET=fujinet LSDOS_DSK=/path/to/L631NEW.DSK  # the same in r2r/model4-fujinet/

Without `LSDOS_DSK` each build makes only `FUJITZEE.CMD`.

Needs z88dk (`zcc`, `z88dk-z80asm`), python3 and git, and sjasmplus for the fujinet-nio build.
`support/model4/build.sh` fetches checkouts at pinned commits into `_cache/model4/`; `NIO_LIB=<dir>`, `BOOT_4P=<dir>`
and `FN_LIB=<dir>` use local ones instead.

For fujinet-nio:

- **fujinet-nio-lib**: its headers, and the legacy appkey calls (`src/legacy/`) that keep the name, server and
  preferences in `persist:///FujiNet/*.key`, as fujinet-lib's appkeys do on other machines.
- **boot-trs80-4p**: `nioclient`, the Z80 FujiNet client that FMOUNT, FUJIDRV and CONFIG use. It is assembled for
  D000h and goes into FUJITZEE/CMD as a second segment.

For FujiNet:

- **fujinet-lib**: its FujiBus calls (`bus/fujiversal/`), network and appkey calls (`common/`), compiled into a
  library so only what the game calls is linked. fujinet-lib has no Model 4 platform: the build gives the 4 the Model
  II's settings (both are FujiBus over a serial port) in a copy of `fujinet-platform.h`, and `src/model4/fujinet/`
  supplies the port routines for the 4's UART (`portio.c`), as fujinet-lib's `bus/model2` does for the Model II's.

`fujitzee.img` is an LS-DOS data disk holding only FUJITZEE/CMD, as a raw 256-byte-sector image (184,320 bytes). It
is made from LS-DOS 6.3.1's own disk (`L631NEW.DSK`, from GmEsoft/LSDOS631L), which boot-trs80-4p uses but does not
carry, with boot-trs80-4p's `tools/make_data_image.py`. Without it, copy FUJITZEE.CMD over with `SERIAL` and
`trs80put.py` (see boot-trs80-4p's README).

## Running

For fujinet-nio, with `r2r/model4/fujitzee.img` in the FujiNet's `host:/images/`:

    FUJIDRV :1                                       (unless the drive already has the driver)
    FMOUNT :1 host:/images/fujitzee.img SS=256
    FUJITZEE

For FujiNet, copy FUJITZEE/CMD to an LS-DOS disk (`r2r/model4-fujinet/fujitzee.img` holds it) and run `FUJITZEE`.

Q at the table list returns to LS-DOS Ready: there is no Model 4 lobby to load.

Controls: the arrows (or `,` `.` `-` `=`, or F1/F2 for up/down) move, SPACE or ENTER selects, rolls and readies,
BREAK (or SHIFT+Up) opens the in-game menu, and `H` toggles help on your turn. Left arrow is also backspace when
typing a name.

## Memory

LS-DOS loads programs at 3000h. The FujiNet code takes the top 8K:

| Address     | What                                                                   |
|-------------|------------------------------------------------------------------------|
| 0000-2FFF   | LS-DOS                                                                 |
| 3000-CFFF   | FUJITZEE: code, data, bss, and its stack growing down from D000h (40K) |
| D000-DFFF   | nioclient: code from D000h, buffers D900h-DFFFh                        |
| E000-       | FUJIDRV (when LS-DOS was booted from the FujiNet; HIGH$ is DFFFh)       |

So the game has 40K, not 48K, and uses about 31K of it: 25K of code and data, 6K of bss (the screen and its saved
copy are 3.75K of that, the game state from the server 0.6K). `support/model4/mkcmd.py` fails the build if the
program would leave less than 512 bytes of stack below D000h, and prints what is free; at present that is about 9K.

Nothing else may live in D000h-DFFFh: an LS-DOS driver or filter loaded high (KSM, a spooler, MEMDISK) that sits
below E000h is overwritten when FUJITZEE loads. CONFIG/CMD has the same rule.

## How it works

The platform layer is battleship's Model 4 port (start-up, console, keyboard, clock and both FujiNet layers) with
the Model II's Fujitzee board (`src/model2/`), which is 80x24 too.

- **Screen** (`console.c`): a back buffer of video codes, sent a changed row at a time with `@VDCTL` function 9.
  The 4's character set has no line characters, and its reverse video would turn off the 2x3 block graphics
  (80h-BFh), so (`graphics.c`):
  - lines are blocks, joined where they meet: a line through a cell fills its middle left block, plus the top left
    going up, the bottom left going down and the middle right going right;
  - free dice are solid with the pips cut out, kept dice are dark with pips and a bar down each side, and the roll
    button is a solid frame round ROLL! with a pip cut out for each roll left;
  - what the Model II shows in reverse is inverted: spaces become solid and text stays as it is. The active
    player's tab is a bar with the initial cut out of it, and the your-turn flash fills the column's blank cells;
  - the scores you can choose, and the newest score of the player who just moved, have a `<` after them, as the
    Model II shows them in reverse. (A choice worth 0 is blank, as there.)
  - All text is in capitals, as on the Model II.
- **Keyboard** (`input.c`): `@KBD`, which does not wait and sees only the keys down when it is called. BREAK comes
  back as ESC. The keyboard is also read while a request waits on the server (below), so a key pressed then is
  kept.
- **Time**: a task in LS-DOS task slot 8, run every 33.33 ms, counts 30 ticks a second. It is taken out of the task
  table before the program leaves (`termExit`, also called if `main` ever returns).
- **Sound** (`sound.c`): a square wave on the speaker (port 90h) with interrupts on, so the keyboard and clock keep
  going. The notes are the MS-DOS port's; HALF() and CYCLES() turn Hz and 1/60 s frames into loop counts at 4 MHz.
- **fujinet-nio** (`nio/fujinet.c`): HTTP GET is the NetworkDevice's Open, Read (polled while the reply says "not
  ready") and Close, built by hand and sent through `nioclient`'s `nio_request` at D003h. Between polls it waits a
  tick with interrupts on, reading the keyboard: the server takes about half a second to answer each of the game's
  polls, and a key pressed in that time was lost before.
- **FujiNet** (`fujinet/fujinet.c`): fujinet-lib's `network_open`, `network_read` and `network_close`, and its
  appkey calls, as the Model II port makes them. `fujinet/portio.c` drives the UART: polling loops timed for the 4
  MHz Z80 count the timeouts in milliseconds, the SLIP framing is fujinet-lib's `bus/portslip`, and each exchange
  starts by reading the keyboard.
- In both builds interrupts are off during an exchange (the UART has no FIFO), so LS-DOS's clock and the game's
  countdown slow a little while the game talks to the server, and a key pressed and let go entirely within one
  exchange can still be missed. The program, its stack and its memory map are the same in both: 3000h-CFFFh. The
  FujiNet build leaves D000h and up alone, so it needs only that LS-DOS's HIGH$ is at least CFFFh.

## Testing without a 4P

MAME's `trs80m4p` with boot-trs80-4p's `tools/mame4p.py`, its serial port bridged (`tools/ptybridge.py`) to a pty
pair whose other end is the fujinet-nio POSIX build (`FN_SERIAL_PORT=<pty> ./fujinet-nio`), or for the FujiNet build
fujinet-firmware's PC build for RS-232 (`FUJINET_TARGET=RS232`, with `[Serial] port=<pty>` and `baud=19200`, and
`[BOIP] enabled=0`, in its `fnconfig.ini`; MAME's pty set to no parity). Both builds were played this way against the
live server: name entry, the help screens, the table list, readying up, rolling, keeping and scoring dice, the
in-game menu, and quitting to the table list and to LS-DOS. A MAME Lua tap on port 90h must be kept in a variable,
or it is collected and counts nothing.

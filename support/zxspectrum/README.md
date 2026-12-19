# Fujitzee on the ZX Spectrum

`src/zxspectrum` is the client for a ZX Spectrum (48K, 128K, +2, +2A, +3) with the FujiNet
card. It draws the Master System client's board, the MS-DOS art on the Adam's 32x24 layout,
on the Spectrum's own bitmap: a map holds a glyph code and an attribute a cell, and
`src/zxspectrum/screen.asm` draws runs of it, each glyph 8 bitmap bytes and one attribute
(one ink, one paper, BRIGHT). The active player's column turns its paper black, as MS-DOS
turns its blue black; the dice cursor is the MS-DOS checkerboard frame, ORed into the cells
around the die. The text is the Namco font.

    make zxspectrum         r2r/zxspectrum/fujitzee.tap: put it in slot 1 and boot it from CONFIG

The tape is a BASIC loader (`CLEAR 32767`) and the program at 8000h (code and data to
about EE0Ch, variables to about F516h, the stack from FF58h down). The cell map and its
saved copy live under the program, at 7000h-7BFFh. The FujiNet card boots only 16K
cartridges until it loads tapes; FujiNet Go ZX Spectrum boots the tape from CONFIG's
slot 1. The 128K and later play the sounds on the AY (found by reading a register back); a
48K plays the loudest voice on the beeper through each frame's wait.

Keys: CAPS SHIFT 5-8 (or 5-8 alone) move, ENTER or SPACE choose, keep, roll and score,
BREAK or EDIT opens the menu, DELETE in the name. A Kempston joystick works too. Q in the
table list boots the game lobby (`/zx-spectrum/lobby.rom` from the host slot that has
apps.irata.online, as CONFIG's L does); with no such slot, or no answer, the card resets
into CONFIG.

## The glyphs

`mkart.py` makes `src/zxspectrum/charset.c` and `charset.h` from the MS-DOS client's sheet
(`src/msdos/charset.c`, read by `src/nes/mkchr.py`, with `src/sms/mktiles.py`'s two
fixes) and the Namco font (`namco.fnt`, 96 glyphs from 20h). Each MS-DOS glyph gets a
bitmap and an attribute by what it is: dice (white paper, black pips and bands), board
rules (cyan on blue), the logo and icons (their commonest colour on blue); a highlighted
die is its die's bitmap on cyan. The Makefile runs it before every build. With Pillow it
draws pictures too, and `--report` lists the pixels each glyph loses to one ink and one
paper:

    support/zxspectrum/mkart.py --preview build/zxspectrum/preview.png --dice build/zxspectrum/dice.png

## The rig

The rig runs the tape on the FujiNet Go Spectrum desktop's core (FUSE, the card's own
firmware and the in-process FujiNet, in real time), never against the live server: a
private Fujitzee server runs in a network namespace with the probe. The tape is the
release's own; the probe sets the prefs appkey's debug flag, so the game plays on
`http://127.0.0.1:8080/` (`src/main.c`'s `localServer`).

    (cd ~/Workspace/fujinet-go-spectrum-desktop && cmake --build build-tests --target zx_headless)
    support/zxspectrum/build.sh                     build/zxspectrum/zxprobe
    make zxspectrum
    support/zxspectrum/zxprobe.sh OUT support/zxspectrum/steps/SCENARIO.steps

`zxprobe.sh` builds the server (`SERVER`, default
`~/Workspace/servers/fujinet-game-system/fujitzee/server`) and runs it on port 8080 in
`unshare -rn`. `OUT` gets `probe.txt` (the log, PASS or FAIL last), `server.log`, the
pictures as PNG and any recordings as WAV. Env: `MODEL` (48k 128k plus2 plus2a plus3),
`NAME` (`-` for none), `HELP=1` (the help not seen yet), `TMO`, `NETNS=0` (no namespace and
no server: the quit scenario).

    steps/tables       CONFIG boots the tape: the table list
    steps/name         NAME=- HELP=1: typing, DELETE, the first run's help, the turn help
    steps/play         AI ROOM - 2 BOTS: a whole game, keeping, rolling and scoring, to
                       the next game's waiting room
    steps/turns        the same for four of our turns
    steps/quad         AI ROOM - 4 BOTS: five players, three turns
    steps/checkpoint   pictures of every screen; held keys against the repeat (HOLDRATE)
    steps/timing       the answer to a key (KEYTIME), redraws and the roll (DRAWTIME)
    steps/leave        the menu: sound off and on, Q leaves the table
    steps/sound        the cues, recorded to sound.wav, and the game's end to sound-end.wav
    steps/joystick     the Kempston alone, through a turn
    steps/model        MODEL=...: three turns on that model
    steps/quit         NETNS=0: Q in the table list boots the lobby from irata

The steps' verbs are listed at the top of `zxprobe.c`. `play` and `turns` read the game
(`_clientState`) and the client's own view of whose move it is (`_state`) by the map, and
`_cursorPos` to steer. With `HELP=1` the prefs key starts with a 0, which the game takes
for no prefs at all, so `steps/name` pokes the rig's server into `_serverEndpoint`.

## Playing it

In FujiNet Go ZX Spectrum, put `r2r/zxspectrum/fujitzee.tap` on its SD, mount it in
CONFIG's slot 1 and boot it. It plays on the production server.

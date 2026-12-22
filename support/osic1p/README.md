# Fujitzee on the Ohio Scientific Challenger 1P

`src/osic1p` is the client for the C1P (and Superboard II) with the FujiNet card.
It draws with the character ROM's own glyphs: the board is text and rules, a die
is three by three cells with a pip a cell (the ROM's diamond), the roll button
says RO LL over the rolls left (`-` one, `=` two, `X` none), and the Fujitzee
row's name is a mountain and TZEE. Text is upper case. A 630 color board, when
the card's CONFIG has color on, colors it the MS-DOS way: drawTextAlt's lower
case, digits and punctuation cyan, the dice white tiles with black pips (the
630 inverts a cell: bit 0 of its nibble), kept dice grey, the roll button green,
the player to move's column grey (yellow for a moment when it's this player's
turn), the cursors yellow. The 630 draws a cell's background as a dim version
of its color, so plain text is color 0 (white on black), and a blank never takes
the other color. Without color, a kept die's pips are rings and the turn is the
arrow beside the mover's initial.

One source, two programs, `OSI_LAYOUT=24` (the stock 24x24 screen) and `48` (the
Series 2's 48x12). Both draw the same 24x24 screen: the 48x12 one shows it
folded (`src/osic1p/vid.c`), rows 0-11 on the left half and rows 12-23 on the
right, so the board's upper scores are on the left and the lower scores and
the dice on the right, under the initials again; the help reads as two columns.
A 48x12 cell is three times as tall as it is wide, so there a die is one row of
three cells, each a column of its pips as bars, a kept die sits a row up, and
the dice cursor is an arrow under the die. `boot.s` is the disk's track 0: it
asks the card for the layout CONFIG saved and loads that program (24x24 when no
card answers). The Superboard III's 32x28 runs the 24x24 one.

    make osic1p-dist        build/osic1p/fujitzee.65d   (FUJINET_LIB = fujinet-lib with the osic1p target)

Keys: `,` `.` left and right, `U` `D` up and down (or `-` `=`), RETURN or SPACE
to keep, roll and score, ESC for the menu, RUB OUT. The program loads at $1000
and needs the card's RAM at $2000-$7FFF (an 8K C1P). There is no lobby on the
C1P: Q at the table list puts CONFIG back as drive A and restarts the ROM, whose
D boots it.

The keyboard is a matrix that only the program scans, so it scans it while it
draws (every 16 cells), while it waits for a frame, and while it waits for the
card's answer to a server call (`src/osic1p/portio.c`, the lib's pipe module
with that one change): a quick tap is never lost. Held keys repeat as the ROM's
keyboard routine does: 8.7 steps a second along the dice and the scores, 7.3
down the table list.

The 630's tone generator plays the sounds: the ZX Spectrum port's cues (the
Atari's pitches), one voice, a chord as its root and a fade as a shorter note,
the dice rattling as a random pitch a roll frame. Without a 630 there is no
sound.

## The rig

`rig.sh STEPS OUTDIR` plays a scenario in FujiNet Go OSI's headless runner
(`osi_headless` of ~/Workspace/fujinet-go-osi-desktop: the C1P, the card and the
in-process FujiNet) against a private Fujitzee server in a network namespace,
never the live server. The disk is the release's own: the rig writes the prefs
appkey with debugFlag FFh, so the game plays `src/main.c`'s localServer
(`http://127.0.0.1:8080/`), and the name appkey. `PREFS=N` is CONFIG's saved
screen: 0 24x24, 1 48x12, 2 24x24 in color, 3 48x12 in color.
`scenarios/boot.inc` boots the disk from CONFIG; `shot @/NAME.ppm` in a scenario
writes OUTDIR/NAME.png, and `include FILE` takes the steps of scenarios/FILE.

    scenarios/tables   the table list
    scenarios/title    a first run (NAME=- HELP=1): the name prompt, the help, an empty list
    scenarios/play     AI ROOM - 2 BOTS: keep, roll, then a whole game      (real speed: minutes)
    scenarios/quad     AI ROOM - 4 BOTS: five players, three rounds, leave
    scenarios/screens  help, local players, the menus, the first turn's help (PLAYED=0), leave
    scenarios/quit     quitting on to CONFIG (needs fujinet-firmware #2839 in the card)
    scenarios/sound    the sounds through a first turn, recorded       (RUNNER= a recording runner)
    scenarios/hold     held keys on the dice, the scores and the list, recorded

`sound` and `hold` need a runner with `recstart FILE` and `recstop` steps (a
16-bit WAV of what the session plays; run with `--set enable_audio=0`, which
rig.sh passes): osi_headless doesn't have them.

`play.sh [24|48] [color]` plays it in the desktop's window against the same
private server. `boot.s` and `mkdisk.py` come from the card's `client/boot.s` and
`tools/mk65d.py`.

# Fujitzee for the Atari 2600

A 6502 client for the [Fujitzee server](https://fujitzee.carr-designs.com/),
running over the FujiNet cartridge mailbox from the 2600 bring-up at
`fujinet-firmware/pico/atari-2600`, in the `?bin=1` wire format the
Intellivision, Astrocade, Arcadia, ColecoVision and Channel F ports share.

**A whole scorecard, five dice and a table of players on a console with 128
bytes of RAM**, of which the stack owns the top, and no framebuffer. The
picture is the cartridge's: it writes Omegamatrix's 36-character kernel as
code, with this client's rows as its operands, and serves it as banks the
console runs a frame at a time (`fujinet-firmware` #2641). The dice are this
client's own pictures, loaded into the cartridge once (#2646).

```sh
make                # build/fujitzee.bin, 32768 bytes
make run            # in a window
```

`build.sh` needs Macroassembler AS and the firmware tree, and the image needs
firmware with `FN_BLIT_K36`, `FN_BLIT_K36BG` and `FN_BLIT_K36GLYPH`
(`fujinet-firmware` master from bddc0aa42, the Go 2600 desktop from v0.13.0).
On older firmware the first frame jumps into a kernel bank that is not there.

**Test it in Stella** -- the Go 2600 desktop's core. MAME's TIA mis-draws this
kernel. The MAME harnesses below still build and run, with `run.sh` and a
MAME that has `pico/atari-2600/emu/apply.sh` applied, against a fujinet-pc
and a server:

```sh
make shots          # every screen, row by row out of the cartridge's model
make drive          # headless: a game against a server
make frames         # every frame across that game must be 262 lines
make longframe      # ...and when one is not, which bank was mapped
make menu           # the SELECT menu and the help
make reveal         # a bot's chosen row, held up on their card
make stack          # the stack stays above its floor
make inplag         # a press begun mid-compose is latched within a frame
make holdkeep       # a die you hold stays held until you roll
make gameover       # all thirteen rounds, and what the server calls it
make sound          # a cue ends
```

## The screen

Fourteen rows of thirty-six columns, one ink colour and one background a row:

```
 [ROLL] X2 4:06 #2  #5 [=5] #1  =5      row 0, the tray
 ONES          1   ROUND  7 OF 13
 TWOS              CARD: alice          whose card the left is
 THREES        9  >alice        236     the seats: '>' is up, a running total
 FOURS        12   bob          120
 FIVES        15   carol         99
 SIXES        18   dave          45
 3 OF A KIND  24
 4 OF A KIND       UPPER         55     the shown card's upper total,
 FULL HOUSE   25   BONUS          0       its bonus
 SM STRAIGHT  30   TOTAL        236       and its running total
 LG STRAIGHT
 FUJITZEE     50   your turn            the server's prompt, word-wrapped
 CHANCE
```

**One category per row, and that is not a layout preference.** A row has one
ink, so a two-column card could not paint one category green without painting
its neighbour green too. The panel down the right shares those rows and takes
their colour: a green row is green all the way across.

| colour | meaning |
|--------|---------|
| white | an ordinary row; a filled score |
| **green** | an open row with a potential: what this roll would score there |
| red background | the card cursor, or the row a bot has just taken |

A zero potential is blank: an open card would otherwise be a wall of zeros.
The card follows whoever is up; while a bot's row is held up the turn has
already moved on, which is what row 2's `CARD:` is for.

The lobby is the same picture with an empty card, `RDY` against the seats
that are ready and the prompt over rows 9-13. Game over is the card with the
final totals, and the prompt that names the winner. Names and prompts show in
the server's lower case: the kernel's font has one.

## The dice

A die is ONE GLYPH: a 7x12 picture over a column pair, from
`tools/mkdice.py`, which the cold start hands to the cartridge with
`FN_BLIT_K36GLYPH` and the cartridge keeps. Nothing about dice is in the
firmware.

**A row has one ink, so held is a SHAPE.** An ordinary die is a solid body with
the pips punched through to the blue page -- which is what a die actually
looks like -- and a held one is a bar above and below with the pips drawn in
ink between them. A die not rolled yet is solid with no pips.

**The cursor is a pair of tall brackets**, 5 Card Stud's: a layer in the cell
either side of the die -- `[` in the odd column before it, `]` in the even one
after -- which the cartridge draws over whatever else is in that pair.

**Rolling** redraws the tray every three frames for eight flickers, with new
faces on **only the dice the wire's `keepRoll` says moved**, so an opponent's
roll rattles correctly and not just yours.

## Controls

| | table list | lobby | your turn | waiting |
|---|---|---|---|---|
| stick | up/down the tables | -- | left/right the dice, up to the card, up/down the rows | -- |
| FIRE | join | ready up (a toggle) | hold a die / roll / take a row | -- |
| SELECT | change your name | the menu | the menu | the menu |
| RESET | list the tables again | poll now | poll now | poll now |

The stick auto-repeats after a third of a second, then fifteen a second.
Every press is seen in the frame it is made, whatever the client happens to be
doing: see the input latch below.

The name keyboard is CONFIG's and the lobby's: thirty-two columns by three
rows of ASCII, a `^` under the cursor, ACCEPT / CANCEL / CLEAR on SELECT.

The cursor starts on ROLL, because rolling is always the first move, and after
the last roll it parks on the highest-paying open row -- so fire, fire, fire,
fire plays a legal, if artless, game.

## Banks

**Fifteen 2K banks and the fixed half, 32768 bytes; seven of them are real.**
Bank numbers `$0F` and up are the kernel's.

| | bank | |
|---|---|---|
| 0 | `fzlobby` | the cold start (the kernel on, the colours, the dice) and the table list |
| 1 | `fzgame` | the tray (row 0), the cursors, the clock, the cues |
| 2 | `fznet` | one request, with the picture up, and back |
| 3 | `fzmenu` | the SELECT menu and the help |
| 4 | `fzname` | the keyboard and the shared appkey username |
| 5 | `fzcard` | rows 1-13: the card and the panel, half a row at a time |
| 6 | stub | the old chrome bank, whose work bank 5 took |
| 7 | `fzedge` | what the reply CHANGED |

Every bank that draws ends in `fzdisp36.inc`, which ORGs `$17FD`: that is
where the kernel hands each frame back, so the code must stop before it.

## Traps paid for here

- **A row is two halves across frames.** A card row with a seat's running
  total in its panel is more than one vblank's work, so the composer sends
  columns 0-17 and ends the row with 18-35 a frame later. The cartridge holds
  a row it has been sent half of; nothing else may send one in between.
- **The cartridge has one row buffer.** `FNENDR` waits for `FNBTXG` to flip
  before the next row starts, or a row begun while the cart is rebuilding the
  kernel's code writes over the last one. Emulation never shows it.
- **A blank frame is timed from whenever `FNFCHK` notices the mark.** The
  table list streamed twenty-five reply characters a row with no checkpoint
  and the blank frame it started ran two lines long. `FNSTRA`, `FNRPLA` and
  every blit are checkpoints now.
- **The cart's ACKSEQ survives a console RESET and RAM does not.** `FNENDR`
  skips its wait while a transaction is out (ACKSEQ != FNSEQ), so the cold
  start sets `FNSEQ` from ACKSEQ, or every row after a RESET went unwaited.
- **Row backgrounds are cartridge state** and survive a bank switch, so the
  highlight's row (`FZHLA`) is in zero page and every screen puts it back.
- **A `>` in column 0 of rows 2-13 is the cartridge's own bar.** This client
  writes one only on purpose (the keyboard's ACCEPT / CANCEL / CLEAR); its
  other highlights are a background it sets on any row.
- **`$1F0E` is not the console's bank** while the kernel draws: it names the
  kernel's. The harnesses tap the bank select instead (`emu/k36.lua`).


- **`SCSCAN` arms `FZREVSL` as a side effect**, and the shadow it is about to
  replace still belongs to the seat whose turn just ended. Staging it before
  anything read the answer overwrote the real reveal: a bot that took ONE was
  correctly found, correctly drawn, and then reported as having taken CHANCE.
- **INPUT HAS TO BE SCANNED IN EVERY BANK, not just the ones that act on it.**
  This was the single worst bug in the port and it was entirely invisible from
  the code: the network bank and the composer banks are mapped for up to
  TWENTY-FOUR CONSECUTIVE FRAMES after every poll, and while one of them was
  mapped nothing updated what the edge detector compares against. A press made
  in that window was not there when it was looked for, and the first thing
  that moved the cursor was the auto-repeat, half a second later -- which is
  what "I had to hold the direction down for a while for it to move once"
  means. Resyncing the latch when the game bank came back made it worse, not
  better: a press begun during a compose was then guaranteed to be swallowed.
  `DFRAME` now scans once a frame in every bank and ORs the result into a
  latch, and whichever hook cares drains it. `make inplag` measures it:
  presses begun mid-compose are latched in ONE frame.
- **A compose budget that can stall is a HANG, not a slowdown.** On the old
  kernel a margin set too close to the whole vblank was never reachable, the
  bank never handed over, and the client sat in the composer with a frozen
  picture. The composer now asks for 16 timer units a half (`CDROOM`, which
  tests `TIMINT` before it reads `INTIM`); a half takes 9 to 14, so a fresh
  vblank always has room for one.
- **MAME's frame boundary is not the program's VSYNC.** Sampling zero page at
  `frame_done` can catch the client already a vblank into the next frame. An
  early test read the cursor as die 4, snapshotted a bar drawn under die 0,
  and looked exactly like a positioning bug -- for several rounds of chasing
  it. Wait for the value to be STILL before believing a snapshot of it.
- **`VALID8` returned the length that proved the reply, not zero.** A
  145-byte table listing came back as error `$91`.
- **`validScores[]` is fifteen zeros in the lobby** and zero is a legal
  potential, so an unguarded read paints the whole card green on the ready
  screen.
- **`keepRoll`'s `'1'` means RE-ROLL**, and it is an ECHO of the last roll
  that actually went out -- it does not move until the next one does. So on
  your own turn the BUTTON owns the mask and the wire must not be allowed to
  overwrite it. Restaging from the echo on every poll, which is what the first
  cut did while its own comment said otherwise, throws away every hold made
  since: the dice you picked sit there held and then deselect themselves a
  second and a half later, when the next poll lands. It is resynced only when
  a roll has just gone out, when the turn has changed, or when it is not your
  turn at all.
- **A test that does the right thing too quickly proves nothing.** The driver
  held a die and rolled again three frames later, so the hold never had to
  survive a poll and `make holdkeep` passed against code that was plainly
  broken. It sits on the hold for 150 frames now -- longer than the 90-frame
  poll -- and the gate was re-run against the broken version to watch it fail
  before it was believed. It also allows a few frames after a turn or roll
  change: the network bank caches the turn a frame or two before the edge
  bank resyncs the holds.
- **The lobby's ready toggle is sampled every frame**, not once per poll: the
  lobby is a panel the composer draws when a reply lands, so a press made
  between two polls would simply be dropped.
- Everything the two sibling 2600 ports learned still applies: RAM is not
  cleared by a reset and the cold stub forces a cold entry; the cartridge's
  four path buffers survive one too; SEQ comes from the cart's own persisted
  ACKSEQ and never from a counter in RAM; the trampoline resets the stack;
  never read `$1D00-$1EFF`; `p2bin` truncates an over-long bank in silence.

## Not here

- **PAL.** The line counts are NTSC.
- **More than seven tables in the lobby, or six seats on the panel.**
  `FNWRPL` and `FNRPLA` index the reply window with a single byte, so table
  7's record starts one byte past what they can reach; and the server seats
  six.

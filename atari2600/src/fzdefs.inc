; fzdefs.inc -- banks, entry codes, the wire format, the RAM ledger, colours.
;
; EQUATES ONLY, like fujinet.inc: included before the ORG.

; ---------------- banks ----------------
; Fifteen 2K banks and the fixed half: 32768 bytes, one of the four sizes
; MAME's cart slot accepts. A bank switch replaces every byte of $1000-$17FF,
; so each bank carries its own copy of every module it calls; only zero page,
; the cartridge's text rows, the reply window and the path buffers cross.
;
; BANK NUMBERS $0F AND UP ARE THE KERNEL'S. The cartridge serves the 36-column
; kernel's code as banks K36BK0 ($10) on, and $0F is how its last bank hands a
; frame back (fzdisp36.inc), so a client bank is 0-14.
BANKLOB EQU     0               ; the cold start and the table list
BANKGAM EQU     1               ; the tray, the cursors, the clock, the cues
BANKNET EQU     2               ; one request, with the picture up, and back
BANKMNU EQU     3               ; the SELECT menu: resume, help, leave
BANKNAM EQU     4               ; the keyboard and the shared username
BANKCRD EQU     5               ; compose rows 1-13: the card and the panel
BANKCHR EQU     6               ; retired: a stub, like 8-14
BANKEDG EQU     7               ; what the reply CHANGED: the edges, the
                                ;   reveal, the cursor, the cues
NBANKS  EQU     15              ; the image is (N+1)*2048 and MAME's cart slot
                                ;   takes only 4K, 8K, 16K and 32K. Seven are
                                ;   real and the rest are stubs back to bank 0

; The bank trampoline. Not a label: fzcore.inc ORGs to this, so the address
; here and the code there cannot drift. It must be the FIRST thing in the
; tail, because it is the one address a bank has to know before
; build/tail.inc -- which is generated from the tail's own listing -- exists.
FZGOTO  EQU     FNTAIL

; ---------------- entry codes ----------------
; What the bank being entered should do. FZENT is read once on entry and the
; bank dispatches on it; a bank reached by the trampoline never returns.
ENCOLD  EQU     0               ; bank 0: power-on
ENLOBBY EQU     1               ; bank 0: the table list is in the window
ENGAME  EQU     3               ; bank 5: back from a poll: recompose
ENFETCH EQU     4               ; bank 2: /state, or the staged request
ENTABLE EQU     5               ; bank 2: /tables, then the lobby
ENMENU  EQU     6               ; bank 3: the SELECT menu
ENLEAVE EQU     7               ; bank 2: /leave, /tables, then the lobby
ENNAME  EQU     8               ; bank 4: the keyboard
ENGRUN  EQU     9               ; bank 1: composed: finish the frame, run
ENGNEXT EQU     10              ; bank 1: a poll failed: run
ENEDIT  EQU     11              ; bank 4: the keyboard, from the table list
ENEDGE  EQU     16              ; bank 7: what the reply changed
ENCLRK  EQU     14              ; bank 4: clear the lobby's server key, then ENLEAVE

; ---------------- requests ----------------
RQTABLE EQU     0               ; /tables
RQSTATE EQU     1               ; /state
RQREADY EQU     2               ; /ready -- TOGGLES
RQROLL  EQU     3               ; /roll/MMMMM
RQSCORE EQU     4               ; /score/N
RQLEAVE EQU     5               ; /leave

; ---------------- the cartridge's path buffers ----------------
; Where the strings console RAM cannot hold live. They SURVIVE A CONSOLE
; RESET, so the cold start empties all four.
PBTABLE EQU     FP_SEL0         ; the joined table's id
PBNAME  EQU     FP_SEL1         ; the player name
PBROOM  EQU     FP_SEL2         ; "<endpoint>?table=<id>" for lobby appkey 3
PBEDIT  EQU     FP_SEL3         ; what the keyboard is typing into

; ---------------- the wire ( ?bin=1 ) ----------------
; /state, /ready, /roll/.., /score/.. and /leave all return the SAME state
; blob; a staged action rides the next request in place of /state and its
; reply IS the next state. /tables returns Tables. All strings are lowercased
; and NUL-padded, one byte longer than their content width.
;
; Header, always present (95 bytes):
GOPC    EQU     0               ; playerCount (spectators appended)
GOSRVNM EQU     1               ; serverName[21]
GOPRMPT EQU     22              ; prompt[41]
GORND   EQU     63              ; round: 0 lobby, 1-13 play, 99 gameover
GORLEFT EQU     64              ; rollsLeft this turn (3 down to 0)
GOACTPL EQU     65              ; signed; $FF = -1 nobody, 0 = your turn
                                ;   (the server rotates you to index 0)
GOMVTIM EQU     66              ; seconds left, 0-250
GOVIEW  EQU     67              ; 1 = YOU are a spectator: input disabled
GODICE  EQU     68              ; 5 ascii '1'-'6' + NUL; NULs at turn start
GOKEEP  EQU     74              ; 5 ascii '0'/'1' + NUL; '1' = RE-ROLL
GOVALID EQU     80              ; validScores[15], signed bytes: $FF = -1
                                ;   closed row, else the points that row
                                ;   would earn. ALL ZERO IN THE LOBBY --
                                ;   only rounds 1-13 may read it, because
                                ;   zero is itself a legal potential.
GOPLYRS EQU     95              ; playerCount x 42-byte records
PLSTRID EQU     42
PLNAME  EQU     0               ; name[9]
PLALIAS EQU     9               ; index of the highlight char in name
PLSCORS EQU     10              ; scores[16], u16 LE each: $FFFF = -1 unset,
                                ;   $FFFE = -2 spectator. A slot is FILLED iff
                                ;   its HIGH byte is not $FF -- those two are
                                ;   the only non-scores, and both carry $FF
                                ;   there, so the test is one byte.
                                ;   scores[0] doubles as the lobby ready flag.

; Score slots. 0-5 ones..sixes and 8-14 are the 13 SELECTABLE categories;
; 6, 7 and 15 are server-computed, never selectable, and must be excluded
; from the bot-reveal diff -- slot 6 fills the moment ANY upper row is taken,
; so being the lowest it would win every comparison.
SCONES  EQU     0
SCSIXES EQU     5
SCUPTOT EQU     6               ; upper total
SCBONUS EQU     7               ; upper bonus (35 at 63+)
SCSET3  EQU     8
SCSET4  EQU     9
SCHOUSE EQU     10
SCSRUN  EQU     11
SCLRUN  EQU     12
SCCHANC EQU     13
SCFUJI  EQU     14              ; five of a kind
SCGRAND EQU     15              ; grand total -- filled only at gameover
NSLOTS  EQU     16

; Round values.
RNLOBBY EQU     0
RNFINAL EQU     13
RNOVER  EQU     99

; /tables -- byte-identical to the card games' Tables struct.
TBSTRID EQU     36
TBID    EQU     0               ; table[9]
TBNAME  EQU     9               ; name[21]
TBPLYRS EQU     30              ; players[6], literal "cur / max"

GMINLEN EQU     95              ; the fixed header
GMAXLEN EQU     599             ; 95 + 12*42, the NREAD clamp
TMAXLEN EQU     361
PCMAX   EQU     12              ; the serializer's seat + spectator cap

; THE SEAT RENDER CAP, and why it is 9. The reply window is ONE 512-byte
; slice (FN_R_SLICE_LEN); the firmware sized it so the flagship client, whose
; worst case is 418, never pages. Fujitzee's 599 would cross. Record 8 ends at
; GOPLYRS + 9*PLSTRID = 473, so capping what we RENDER at nine seats keeps
; every offset we read below 473 -- inside slice 0, which the cartridge
; republishes after every transaction -- and FR_RXSL is never written. The
; server seats six (MAX_PLAYERS) and appends spectators, and the panel shows
; six seat rows; the server rotates you to index 0 so your own card is always
; readable. VALID8 still checks the full length.
PCREND  EQU     9
NAMEMAX EQU     8               ; the wire field is nine with the NUL

; ---------------- zero page ----------------
; $80-$CF, and the stack must stay above $D3. $80-$8B is the transport's, as
; is $A8/$A9 (fujinet.inc); $81, $82 and $8C are the frame engine's; the rest
; is ours.
;
; THE STACK MOVES. Both 2600 siblings put variables in $80-$BF and gave the
; stack 64 bytes for a measured depth of about sixteen. This client carries a
; 16-bit score shadow and the keyboard's cells on top, which will not fit in
; 51 bytes. 44 bytes of stack is still twenty-two levels, and emu/stack.lua
; watermarks it across a played game.
K36PAR  EQU     $81             ; the frame's parity: 0 or 4 (fzdisp36.inc)
SAVSP   EQU     $82             ; the stack pointer, parked across the kernel
FZIDX   EQU     $84             ; a render loop's index. Its own cell: FZTMP
                                ;   is not safe across a call
FZTMP   EQU     $85             ; scratch; any routine you call may clobber it
; THE FRAME ENGINE (NEWFRM and FNFCHK, in the fixed tail; DFRAME in
; fzdisp36.inc). VBTIM is TIM64T from the end of VSYNC to the end of line 39
; (the unblank is the WSYNC after it, on line 40). The timer is run to a MARK,
; VBTMIN short of the picture: work that is done by then gets its picture,
; work that is not keeps the frame blank (FNFCHK) and the picture waits for
; the next one. The picture is never late and VSYNC never stops.
FRMPH   EQU     $8C             ; 1 while a blank frame runs out (FNFCHK)
VBTIM   EQU     43              ; TIM64T from line 3 to the end of line 39
VBTMIN  EQU     9               ; its last stretch, kept for DFRAME: the mark
BLKT    EQU     17              ; T1024T from the mark to a blank frame's end
INRPT   EQU     $8D             ; INREPT's auto-repeat countdown
FZDGT   EQU     $8E             ; FZDEC's digit and leading-zero latch
FZREQ   EQU     $8F             ; the request in flight (RQ*)
FZTRIES EQU     $90             ; the settle loop's bound
FZDLY   EQU     $91             ; its inter-poll delay, in memory because
                                ;   NFRAME clobbers X and Y on both its paths
FZCIX   EQU     $90             ; a composer loop's index, and
FZCMOD   EQU    $91             ;   a second one.
                                ;   THE SETTLE LOOP'S TWO CELLS: a compose
                                ;   never runs inside a transaction
FZINP   EQU     $92             ; THIS FRAME'S input mask
FZAVL0  EQU     $92             ; NET_STATUS bytes waiting -- only ever live
FZAVL1  EQU     $93             ;   inside a transaction, when no input runs
FZPRV0  EQU     $94             ; the settle loop's previous reading
FZPRV1  EQU     $95
FZNUM0  EQU     $94             ; FZDEC's 16-bit number: never live with the
FZNUM1  EQU     $95             ;   settle loop, which composes nothing
FZRXL0  EQU     $96             ; the READ's reply length, captured at once
FZRXL1  EQU     $97
FZMIN0  EQU     $98             ; the length this request will settle for
FZMIN1  EQU     $99
FZERR   EQU     $9A             ; the last failure
SNDCNT  EQU     $9B             ; frames left on a cue. ITS OWN CELL: it was $AB,
                                ;   which is also FZCNT and FZNLEN, and every cue
                                ;   the lobby or the keyboard fired zeroed one of
                                ;   them -- and LCOUNT kept the cue from ever ending
FZERR2  EQU     $9C             ; APICALL's result, parked across a switch
; The text colour FNENDR gives the row it ends. Never 0, which the cartridge
; reads as "keep the row's colour". Set it before the first row of a screen.
FZINK   EQU     $9D
FZHL    EQU     $9E             ; the row to highlight, $FF for none, and
FZHLC   EQU     $9F             ;   its background. THESE TWO SERVE the score
                                ;   cursor, the bot reveal and the list and
                                ;   menu cursors, and HLSYNC (fzlib.inc) puts
                                ;   them on the screen. The cursor exists only
                                ;   on your turn and the reveal only on
                                ;   someone else's, so the two never collide.
FZHLA   EQU     $A0             ; the row HLSYNC last highlighted, $FF none.
                                ;   Row backgrounds are cartridge state and
                                ;   survive a bank switch, so every bank that
                                ;   moves the bar knows what to put back
FZTRAYD EQU     $A1             ; nonzero: the game bank redraws row 0
FZGEN   EQU     $A2             ; FNENDR's wait: FNBTXG (or FNBGEN) before
FZGCNT  EQU     $A3             ;   the row went, and the polls left
FZFRAME EQU     $A4             ; a free-running frame counter
FZENT   EQU     $A5             ; EN*: what the bank being entered should do
FZPOLL  EQU     $A6             ; frames until the next request
FZREVHD EQU     $A6             ; frames the bot reveal is held. DELIBERATE:
                                ;   the reveal's hold IS the poll being held
                                ;   off, so there is one counter, not two
FZCLS   EQU     $A7             ; the screen class (CL*)
FZSEL   EQU     $AA             ; list cursor / menu item
FZCNT   EQU     $AB             ; rows on the table list  -- LOBBY BANK ONLY
SNDPTR  EQU     $AC             ; the sound script step, 0 = silent
FZPCNT  EQU     $AD             ; playerCount from the last reply
FZRND   EQU     $AE             ; round: 0 lobby, 1-13, 99 over
FZACT   EQU     $AF             ; activePlayer, $FF = nobody
FZMYTRN EQU     $B0             ; ...and whether it is ours
FZVIEW  EQU     $B1             ; whose card is on screen
FZUIMD  EQU     $B2             ; 0 = the dice cursor, 1 = the score cursor
FZDCUR  EQU     $B3             ; 0-4 the dice, 5 = the ROLL tile
FZSCUR  EQU     $B4             ; the card ROW under the cursor, 1-13
FZKEEP  EQU     $B5             ; the STAGED re-roll mask, bit i = die i
                                ;   re-rolls. SAME SENSE AS THE WIRE, where
                                ;   '1' means re-roll; expanded to five ASCII
                                ;   bytes only on the way into the URL, so no
                                ;   six-byte buffer exists anywhere
FZRLEFT EQU     $B6             ; rollsLeft from the last reply
FZCLK   EQU     $B7             ; the local move clock, in seconds
FZTICK  EQU     $B8             ; frames until it ticks
FZPRVAC EQU     $B9             ; previous activePlayer -- the TURN edge
FZPRVRL EQU     $BA             ; previous rollsLeft -- the ROLL edge, which
                                ;   is a DECREASE; $FF mutes it
FZPRVPC EQU     $BB             ; previous playerCount -- the full-clear watch
FZPRVCL EQU     $BC             ; previous class
FZSCM0  EQU     $BD             ; the filled-slot shadow of whoever is up,
FZSCM1  EQU     $BE             ;   slots 0-7 then 8-15. One BIT per slot: a
                                ;   full shadow of sixteen 16-bit scores is 32
                                ;   bytes and this machine has not got them.
FZREVSL EQU     $BF             ; the slot a bot just took, $FF = none
FZANM   EQU     $C0             ; roll-animation frames left, 0 = the dice on
                                ;   screen are the truth
FZRSD0  EQU     $C1             ; the LFSR the animation shakes them with
FZRSD1  EQU     $C2
FZSCIX  EQU     $C3             ; the staged category for /score/N
FZREQ2  EQU     $C4             ; the request staged for the next fetch
FZREDRW EQU     $C5             ; the composer's step
FZNLEN  EQU     $C6             ; the name's length, for AKWRITE and a
                                ;   re-edit. Its own cell: it has to survive
                                ;   the table list, whose bank uses $AB
FZPOFF  EQU     $C7             ; where the prompt's second row starts: the
                                ;   composer works out the break on row 12 and
                                ;   row 13 picks it up a frame later
; The keyboard's -- NAME BANK ONLY, and dead across a bank switch.
EDCOL   EQU     $C8             ; the grid cursor's column, 0-31
EDROW   EQU     $C9             ; ...and row, 0-2
EDLEN   EQU     $CA             ; characters in the edit scratch
EDMENU  EQU     $CB             ; nonzero: ACCEPT / CANCEL / CLEAR is open
EDBEEP  EQU     $CC             ; frames left on the refusal's beep
FZILAT  EQU     $D2             ; THE INPUT LATCH: newly-pressed bits, OR'd in
                                ;   once a frame by DFRAME -- in EVERY bank --
                                ;   and drained by whichever hook cares.
                                ;   Nothing else keeps input alive while a
                                ;   poll or a compose is mapped, and those run
                                ;   for up to twenty frames at a stretch.
STKLOW  EQU     $D3             ; the stack must never reach below this

; ---------------- the dice, and the glyphs that draw them ----------------
; A die is ONE GLYPH: a 7x12 picture the cartridge draws over a column pair
; (FB_K36GLY in fujinet.inc). The pictures are src/diceglyph.inc, generated by
; tools/mkdice.py, and the cold start hands them to the cartridge once; they
; are its until the kernel goes off. A die goes in a pair's EVEN column and
; the odd column stays a space.
;
; Held is a SHAPE, not a colour, because a row has one ink: an ordinary die is
; solid with the pips punched through, a held one an outline with the pips in
; ink. The tray's cursor is a pair of tall brackets, each a layer in the cell
; beside the die: '[' in the odd column before it, ']' in the even one after.
GLDIE   EQU     K36USER         ; $80-$85: faces 1-6, in flight
GLHELD  EQU     K36USER+6       ; $86-$8B: faces 1-6, held
GLBLANK EQU     K36USER+12      ; $8C: a die not rolled yet
GLLB    EQU     K36USER+13      ; $8D: '[', the odd column's layer
GLRB    EQU     K36USER+14      ; $8E: ']', the even column's layer
NGLYPH  EQU     15
NDICE   EQU     5

; ---------------- colours (NTSC) ----------------
; Blue page, and the inks that read against it. A row has ONE ink, so a green
; potential turns its whole row green -- the panel's text on it too.
CBLACK  EQU     $00
CWHITE  EQU     $0E
CBG     EQU     $82             ; the page: blue
CTRAY   EQU     $84             ; row 0, the tray: a lighter blue
CGREEN  EQU     $C8             ; an open row with a potential
CCURSOR EQU     $44             ; the highlight: the cursor row, the row a bot
                                ;   just took, a list or menu selection. Dark
                                ;   enough that white and green both read on it
CDIM    EQU     $06             ; nothing to read on this row now. Not $00,
                                ;   which FNENDR's TEND reads as "keep"
CRED    EQU     $34             ; no cartridge at all

; ---------------- the screen ----------------
; 14 rows x 36 columns on the cartridge's kernel. Row 0 is the TRAY: the ROLL
; tile, the rolls left, the clock and the five dice. Rows 1-13 are one score
; category each -- one ink a row is what buys a green potential -- with a
; panel down the right that shares them: the round, whose card it is, the six
; seats, the shown card's totals and the server's prompt.
RTRAY   EQU     0
RCARD0  EQU     1               ; the thirteen card rows: 1-13
NCARDR  EQU     13
RSEAT0  EQU     3               ; the panel's six seat rows: 3-8
NSEATR  EQU     6
RUPPER  EQU     9               ; the shown card's upper total,
RBONUS  EQU     10              ;   its bonus,
RTOTAL  EQU     11              ;   and its running total
RPRMPT0 EQU     12              ; the prompt, wrapped over rows 12-13
NPRMPTR EQU     2
; The columns. A card row is a label, a gap and a three-column value; the
; panel starts at PCOL0. A seat is a marker, eight of name and a total that
; ends where the card's values would if the panel were a card.
CLAB0   EQU     1               ; the label
CLABW   EQU     11
CVAL0   EQU     13              ; the value, right-aligned
CVALW   EQU     3
PCOL0   EQU     18              ; the panel
PCOLW   EQU     18
PVAL0   EQU     32              ; a seat's total, and UPPER/BONUS/TOTAL's
; The tray. A die is a pair at TDIE0 + 4*i; its brackets sit in the cell
; either side.
TROLLC  EQU     2               ; "ROLL", with its brackets at 1 and 6
TDIE0   EQU     16

; ---------------- screen classes ----------------
CLLOBBY EQU     0
CLPLAY  EQU     1
CLOVER  EQU     2

; ---------------- timing, in frames ----------------
POLLFRM EQU     90              ; between /state polls in play, ~1.5s
LOBFRM  EQU     120             ; in the lobby, ~2s
OVERFRM EQU     180             ; at game over, ~3s: the server resets
MYFRM   EQU     240             ; on your own turn, ~4s: see NGOOD
FAILFRM EQU     150             ; after a failed poll
TURNFRM EQU     4               ; after a staged action: its reply IS the
                                ;   next state, so there is no second trip
REVFRM  EQU     90              ; how long a bot's chosen row is held up
ANMFRM  EQU     24              ; the roll animation: 8 flickers of 3 frames
ANMSTEP EQU     3

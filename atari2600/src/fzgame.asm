; fzgame.asm -- bank 1: the tray, the cursors, the clock and the cues. The
; bank the program sits in whenever it is not talking or composing.
;
; It owns ROW 0, the tray, outright: the dice, their holds and the cursor on
; them, the rolls left and the clock are all made of things the player just
; did or that tick here, so they are drawn here the frame they change. Rows
; 1-13 are the composer's (bank 5), redrawn when a reply lands; the card
; cursor is a row background (HLSYNC), so moving it redraws nothing.

        CPU     6502
        INCLUDE "vcs.inc"
        INCLUDE "fujinet.inc"
        INCLUDE "fzdefs.inc"
        INCLUDE "../build/tail.inc"
FZBANK  EQU     BANKGAM
FZHASUI EQU     0               ; the shadow and the diff are the edge bank's
FZHASSCR EQU    0
FZHASPICK EQU   1               ; ROWSLOT, to take a row (the edge bank parks)
FZHASCLS EQU    0
FZHASSTR EQU    1
FZHASRPL EQU    1               ; the server's name on row 0
FZHASED EQU     0
FZHASDEC EQU    0
FZHASNET EQU    0
FZHASHL EQU     1               ; the card cursor and the bot reveal
FZHASCUE EQU    1               ; this bank starts cues
SNDLAST EQU     SN_BAD          ; this bank fires every cue there is

        ORG     $1000

; Entered from the composer's vblank hook (ENGRUN), or between frames after a
; poll that failed (ENGNEXT). Either way DFRUN finishes or draws the frame in
; hand, and the program runs from here.
GENTRY: jsr     DFRUN
        jmp     DLOOP

; ---------------------------------------------------------------------------
; APPVBL -- the per-frame hook, inside the vblank.
APPVBL: jsr     SNDSTEP
        jsr     ANMTICK
        jsr     HLSYNC
; Drain the latch DFRAME filled in. Not a scan: the scan already happened
; this frame, in this bank or in whichever one was mapped when the button
; actually went down.
        lda     FZILAT
        ldx     #0
        stx     FZILAT
        sta     FZINP

        and     #IN_SEL
        beq     GA2
        lda     #ENMENU
        sta     FZENT
        lda     #BANKMNU
        jmp     FZGOTO

GA2:    lda     FZINP
        and     #IN_RST
        beq     GA3
        lda     #0              ; RESET is a SWITCH on this console and it
        sta     FZPOLL          ;   restarts nothing: poll now
        jmp     GA4

; READYING UP IS SAMPLED HERE, EVERY FRAME, and not in the lobby's own screen:
; the lobby is a panel the composer draws once a poll, so a press made between
; two polls would simply be dropped. Every port in this family ended up
; sampling the toggle in the wait loop for the same reason.
GA3:    lda     FZCLS
        cmp     #CLLOBBY
        bne     GA3B
        lda     FZINP
        and     #IN_FIRE
        beq     GA4
        lda     #RQREADY        ; a BARE /ready toggles; the seat's own flag
        sta     FZREQ2          ;   comes back in scores[0]
        lda     #SN_SEL
        jsr     SNDCUE
        jmp     GA4
GA3B:   lda     FZINP
        jsr     TURNIN

GA4:    jsr     GCLOCK
; The tray, when something on it moved. LAST, so a press this frame is in it.
        lda     FZTRAYD
        beq     GA5
        jsr     TRAYROW
; The poll clock stops AT zero and the switch is taken here, INSIDE the
; vblank, so the network bank finishes this frame. The test comes before the
; decrement, or a due poll would wrap the clock to 255.
GA5:    lda     FZREQ2
        bne     GAFETCH
        lda     FZPOLL
        beq     GAFETCH
        dec     FZPOLL
        rts
GAFETCH: lda    #ENFETCH
        sta     FZENT
        lda     #BANKNET
        jmp     FZGOTO

; ---------------------------------------------------------------------------
; GCLOCK -- the move clock, counted down LOCALLY.
;
; The reply window belongs to the cartridge, so counting down in place would
; go nowhere; and when it reaches zero the server has already force-scored and
; moved on, so the clock POLLS rather than waiting for a button that will
; never come.
GCLOCK: lda     FZMYTRN
        beq     GCL9
        lda     FZCLK
        beq     GCL9
        dec     FZTICK
        bne     GCL9
        lda     #60
        sta     FZTICK
        sta     FZTRAYD         ; the tray shows it
        dec     FZCLK
        bne     GCL1
        lda     #0              ; time up: find out where the game went
        sta     FZPOLL
        rts
GCL1:   lda     FZCLK           ; a click on the last few seconds
        cmp     #6
        bcs     GCL9
        lda     #SN_CLICK
        jmp     SNDCUE
GCL9:   rts

        INCLUDE "fzlib.inc"
        INCLUDE "state.inc"
        INCLUDE "dice.inc"
        INCLUDE "turn.inc"
        INCLUDE "sound.inc"
        INCLUDE "fzdisp36.inc"

        END

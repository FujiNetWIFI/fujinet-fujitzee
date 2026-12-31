; fzcard.asm -- bank 5: rows 1-13, the scorecard and the panel beside it.
;
; Entered from the edge bank's hook with everything already decided: whose
; card this is, whose turn, where the cursor is. It composes each row in TWO
; HALVES -- the card's columns 0-17 (card.inc), then the panel's 18-35
; (panel.inc) -- because a whole row with a running total in it is more than
; one vblank's work: the cartridge holds a row it has been sent half of, and
; nothing else sends one while this bank runs.
;
; As many halves a frame as the vblank has room for, which is usually two, so
; the thirteen rows take about thirteen frames. Then the tray is the game
; bank's, and it goes back there.

        CPU     6502
        INCLUDE "vcs.inc"
        INCLUDE "fujinet.inc"
        INCLUDE "fzdefs.inc"
        INCLUDE "../build/tail.inc"
FZBANK  EQU     BANKCRD
FZHASUI EQU     0               ; the edges are bank 7's
FZHASSCR EQU    1               ; scores and the running total
FZHASPICK EQU   0
FZHASCLS EQU    0
FZHASSTR EQU    1
FZHASRPL EQU    0
FZHASED EQU     0
FZHASDEC EQU    1
FZHASNET EQU    0
FZHASHL EQU     0
FZHASCUE EQU    0               ; this bank starts cues

CSDONE  EQU     2*NCARDR        ; the step after the last half
; Ticks of the timer a half needs before it may start. A card half is about
; 550 cycles and a panel half with a running total about 850, 14 ticks; this
; is generous, because the cost of being wrong is a frame that stays blank.
CSROOM  EQU     16

        ORG     $1000

; ENTERED MID-FRAME, from the edge bank's vblank hook, so this bank finishes
; that frame before starting one of its own.
CENTRY: lda     #0
        sta     FZREDRW
        sta     FZPOFF
        jsr     DFRUN
CLOOP:  jsr     DFRAME
        lda     FZREDRW
        cmp     #CSDONE
        bcc     CLOOP
; Composed. The tray is the game bank's to draw, and it does so the first
; frame it is back.
        lda     #1
        sta     FZTRAYD
        lda     #ENGRUN
        sta     FZENT
        lda     #BANKGAM
        jmp     FZGOTO

; ---------------------------------------------------------------------------
; APPVBL -- halves, while there is room.
APPVBL: jsr     SNDSTEP         ; a cue begun in the last bank keeps playing
CA1:    lda     FZREDRW
        cmp     #CSDONE
        bcs     CAX
        jsr     CDROOM
        bcc     CAX
        lda     FZREDRW
        lsr     a               ; the row's index; the half in the carry
        tax
        inx                     ; RCARD0 is 1
        bcs     CA2
        jsr     CHALFA
        jmp     CA3
CA2:    jsr     CHALFB
CA3:    inc     FZREDRW
        jmp     CA1
CAX:    rts

; CDROOM -- is there room for one more half before the mark? C set if so.
;
; TIMINT is tested BEFORE INTIM is read, because reading INTIM clears the
; latch DFRUN waits on, and clearing it past zero loses the mark: the timer
; free-runs, the latch is not set again until it wraps 256 ticks later, and
; the frame runs 213 scanlines on with no VSYNC. So the read is checked too:
; more than the timer was loaded with is a wrap. The latch it cleared is set
; again, and there is no room.
CDROOM: bit     TIMINT
        bmi     CDRNO
        lda     INTIM
        cmp     #VBTIM+1
        bcs     CDRWRAP
        cmp     #CSROOM
        rts
CDRWRAP: lda    #0
        sta     TIM1T           ; expires at once: the latch is set again
CDRNO:  clc
        rts

        INCLUDE "fzlib.inc"
        INCLUDE "state.inc"
        INCLUDE "card.inc"
        INCLUDE "panel.inc"
        INCLUDE "sound.inc"
        INCLUDE "fzdisp36.inc"

        END

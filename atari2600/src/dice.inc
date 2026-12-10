; dice.inc -- the tray: what the five dice are, and what is being done to them.
;
; A die on screen is one glyph code (fzdefs.inc GLDIE, GLHELD, GLBLANK) in
; row 0, which the game bank's TRAYROW writes. The edge bank decides what the
; dice ARE when a reply lands -- KEEPSYN, ROLLANM -- and the game bank draws
; them, and animates them, from that.

        IF      FZHASUI
; ---------------------------------------------------------------------------
; KEEPSYN -- restage FZKEEP from the wire's echo.
;
; THE SENSE IS THE TRAP THE WHOLE FAMILY WRITES DOWN: keepRoll's '1' means
; that die RE-ROLLS and '0' means it is held. FZKEEP carries the same sense,
; so a set bit is a die in flight.
;
; And it is an ECHO of the last roll that actually went out, not a live
; picture: it does not move until the next one does. So your own holds come
; from the button (FZKEEP is edited in place on your turn) and everybody
; else's come from here -- read the wire for your own and the tray lags a
; whole poll behind the press.
;
; An empty echo -- NULs, which is what a fresh turn carries -- means roll
; everything. That is also what makes a REJOIN work: your turn can arrive with
; the dice already on the table.
KEEPSYN: lda    #0
        sta     FZKEEP
        ldy     #0
KSY1:   lda     FNRPLY+GOKEEP,y
        beq     KSY3            ; NUL: nothing has been rolled yet
        cmp     #'1'
        bne     KSY2
        lda     BITTAB,y
        ora     FZKEEP
        sta     FZKEEP
KSY2:   iny
        cpy     #NDICE
        bne     KSY1
        rts
KSY3:   lda     #(1<<NDICE)-1   ; roll everything
        sta     FZKEEP
        rts

; ROLLANM -- arm the roll animation.
;
; Armed on the ROLL EDGE, which is a DECREASE in rollsLeft: a fresh turn
; RAISES it, and animating that would rattle dice that have not moved.
ROLLANM: lda   #ANMFRM
        sta     FZANM
        rts
        ENDIF

        IF      FZBANK=BANKGAM
; ---------------------------------------------------------------------------
; ANMTICK -- one frame of the roll animation, from the vblank hook.
;
; Arcadia's version is a blocking loop of eight flickers with a tone each. On
; this console there is no frame to block in: the display loop IS the program,
; so the animation is a countdown the hook steps, and every ANMSTEP frames the
; tray is redrawn with new faces on the dice in flight. The last frame redraws
; it with the truth.
ANMTICK: lda   FZANM
        beq     ANMT9
        dec     FZANM
        beq     ANMT8           ; the last frame: put the truth back
ANMT1:  sec                     ; every ANMSTEP frames, not every frame:
        sbc     #ANMSTEP        ;   eight flickers, not twenty-four, or the
        bcs     ANMT1           ;   dice are a grey blur
        adc     #ANMSTEP
        bne     ANMT9           ; not on a step boundary
ANMT8:  sta     FZTRAYD         ; A is nonzero on a step, zero on the last
        inc     FZTRAYD         ;   frame: either way, redraw
ANMT9:  rts

; DRAND -- a 16-bit LFSR. Seeded from the frame counter at the first roll, so
; two consoles watching the same table do not rattle in step.
DRAND:  lda     FZRSD1
        lsr     a
        ror     FZRSD0
        bcc     DRND1
        lda     FZRSD1
        eor     #$B4
        sta     FZRSD1
        lda     FZRSD0
        eor     #$01
        sta     FZRSD0
DRND1:  lda     FZRSD0
        ora     FZRSD1
        bne     DRND2
        lda     #$A5            ; never let it reach zero and stop
        sta     FZRSD0
DRND2:  lda     FZRSD0
        rts

; ---------------------------------------------------------------------------
; TRAYROW -- row 0.
;
; In play, fifteen columns of chrome and then the five dice:
;
;   col  0      space
;   col  1      '[' when the cursor is on ROLL
;   cols 2-5    ROLL
;   col  6      ']' when the cursor is on ROLL
;   cols 8-9    X and the rolls left
;   cols 11-14  the clock, m:ss
;   col  15+4i  '[' when the cursor is on die i
;   col  16+4i  die i, a glyph over the pair 16+4i / 17+4i
;   col  18+4i  ']' when the cursor is on die i
;
; so the pair after die i holds its ']' and die i+1's '[' at once: they are
; layers on opposite sides of the pair, and the cartridge draws the two as one.
;
; Anywhere else, the server's name. Ink is white, so FZINK is set here: a
; row's ink goes out with the row.
TRAYROW: lda   #0
        sta     FZTRAYD
        lda     #CWHITE
        sta     FZINK
        lda     #RTRAY
        jsr     FNROWA
        lda     #' '
        sta     FNRSEL+FH_TCHR
        lda     FZCLS
        cmp     #CLPLAY
        beq     TRP
        cmp     #CLOVER
        bne     TRN1
        ldx     #SGOVER&$FF
        ldy     #SGOVER>>8
        jsr     FNSTRP
TRN1:   ldx     #GOSRVNM
        ldy     #20
        jsr     FNRPLA
        jmp     FNENDR

TRP:    ldx     #NDICE          ; the ROLL tile is cursor stop NDICE
        jsr     TRLB
        ldx     #0
TRP1:   lda     SROLL,x
        sta     FNRSEL+FH_TCHR
        inx
        cpx     #4
        bne     TRP1
        ldx     #NDICE
        jsr     TRRB
        lda     #' '
        sta     FNRSEL+FH_TCHR
        lda     #'X'
        sta     FNRSEL+FH_TCHR
        lda     FZRLEFT
        cmp     #10
        bcc     TRP2
        lda     #9
TRP2:   ora     #'0'
        sta     FNRSEL+FH_TCHR
        lda     #' '
        sta     FNRSEL+FH_TCHR
; The clock, m:ss. It is never more than 250 seconds, and the server sends
; none for a bot: a zero is blank rather than a 0:00 that never moves.
        lda     FZCLK
        bne     TRC0
        lda     #4
        jsr     FNSPC
        jmp     TRD0
TRC0:   ldx     #'0'
TRC1:   cmp     #60
        bcc     TRC2
        sbc     #60             ; carry is set
        inx
        bne     TRC1
TRC2:   stx     FNRSEL+FH_TCHR
        ldx     #':'
        stx     FNRSEL+FH_TCHR
        ldx     #'0'
TRC3:   cmp     #10
        bcc     TRC4
        sbc     #10
        inx
        bne     TRC3
TRC4:   stx     FNRSEL+FH_TCHR
        ora     #'0'
        sta     FNRSEL+FH_TCHR

; The dice.
TRD0:   ldx     #0
TRD1:   stx     FZIDX
        jsr     TRLB
        ldx     FZIDX
        jsr     TRFACE
        sta     FNRSEL+FH_TCHR
        lda     #' '
        sta     FNRSEL+FH_TCHR
        ldx     FZIDX
        jsr     TRRB
        ldx     FZIDX
        inx
        cpx     #NDICE
        bne     TRD1
        jmp     FNENDR

; TRLB / TRRB -- append the cursor's '[' or ']' if it is on stop X, else a
; space. The cursor is shown only on the tray, on your own turn.
TRLB:   lda     #GLLB
        bne     TRB1            ; always
TRRB:   lda     #GLRB
TRB1:   cpx     FZDCUR
        bne     TRB2
        ldx     FZMYTRN
        beq     TRB2
        ldx     FZUIMD
        bne     TRB2
        ldx     FNRPLY+GOVIEW   ; a spectator has no cursor
        beq     TRB3
TRB2:   lda     #' '
TRB3:   sta     FNRSEL+FH_TCHR
        rts

; TRFACE -- A = the glyph for die X.
;
; While the animation runs, a die the wire says is in flight shows a random
; face. keepRoll names exactly the dice the last roll was made with, for
; everybody's rolls and not just ours, which is what makes an opponent's roll
; animate as well. A NUL there is a fresh turn: everything is in flight.
TRFACE: lda     FZANM
        beq     TRF2
        lda     FNRPLY+GOKEEP,x
        beq     TRF1
        cmp     #'1'
        bne     TRF2
TRF1:   jsr     DRAND
        and     #7
        cmp     #6
        bcc     TRF0
        and     #3
TRF0:   clc
        adc     #GLDIE
        rts
TRF2:   lda     FNRPLY+GODICE,x
        sec
        sbc     #'1'            ; ascii '1'-'6' -> 0-5
        bcc     TRF4            ; NUL at turn start: not rolled yet
        cmp     #6
        bcs     TRF4
        tay
        lda     BITTAB,x
        and     FZKEEP
        bne     TRF3            ; set = in flight = solid
        tya
        clc
        adc     #GLHELD
        rts
TRF3:   tya
        clc
        adc     #GLDIE
        rts
TRF4:   lda     #GLBLANK
        rts

SROLL:  DB      "ROLL"
SGOVER: DB      "GAME OVER   ",0
        ENDIF

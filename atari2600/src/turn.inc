; turn.inc -- your turn: where the cursor is, and what a press of it means.
;
; Two modes. FZUIMD 0 is the TRAY -- left and right walk the five dice and the
; ROLL tile, fire holds or rolls -- and 1 is the CARD, where up and down walk
; the thirteen category rows and fire takes one. Up from the tray crosses to
; the card and down from the card's last row drops back to the ROLL tile, so
; the two are one space and not two screens.
;
; THE CURSOR STARTS ON ROLL, because rolling is always the first move of a
; turn, and after the last roll PICKBEST parks it on the highest-paying open
; row -- so fire, fire, fire, fire plays a legal, if artless, game.
;
; Nothing here draws. The tray's cursor and holds are row 0, which TRAYROW
; redraws when FZTRAYD says so; the card's cursor is a row background, which
; HLSYNC moves to FZHL.

; TURNIN -- one frame of your turn. A = the newly-pressed mask.
; Leaves FZREQ2 set when a move has been staged, so the poll that follows
; carries it INSTEAD of /state and there is never a second round trip.
TURNIN: sta     FZTMP
        lda     FZMYTRN
        bne     TIN1
        rts
TIN1:   lda     FNRPLY+GOVIEW   ; a spectator watches and does not play
        beq     TIN2
        rts
TIN2:   lda     FZUIMD
        bne     TICARD

; ---- the tray ----
        lda     FZTMP
        and     #IN_LEFT
        beq     TIT1
        lda     FZDCUR
        beq     TIT9
        dec     FZDCUR
        jmp     TIMOVE
TIT1:   lda     FZTMP
        and     #IN_RIGHT
        beq     TIT2
        lda     FZDCUR
        cmp     #NDICE          ; NDICE is the ROLL tile, one past the dice
        bcs     TIT9
        inc     FZDCUR
        jmp     TIMOVE
TIT2:   lda     FZTMP
        and     #IN_UP
        beq     TIT3
        lda     #1              ; cross to the card
        sta     FZUIMD
        jsr     PICKBEST
        jmp     TIMOVE
TIT3:   lda     FZTMP
        and     #IN_FIRE
        beq     TIT9
        lda     FZDCUR
        cmp     #NDICE
        beq     TIROLL
; Hold or release the die under the cursor. FZKEEP carries the WIRE's sense --
; a set bit RE-ROLLS -- so this flips between held and in flight, and the
; glyph follows from the same bit.
        tay
        lda     BITTAB,y
        eor     FZKEEP
        sta     FZKEEP
        lda     #1
        sta     FZTRAYD
        lda     #SN_HOLD
        jmp     SNDCUE
TIROLL: lda     FZRLEFT
        beq     TIBAD           ; no rolls left: the only move now is a row
        lda     FZKEEP
        and     #(1<<NDICE)-1
        beq     TIBAD           ; every die held: there is nothing to roll
        lda     #RQROLL
        sta     FZREQ2
        lda     #SN_ROLL
        jmp     SNDCUE
TIT9:   rts
TIBAD:  lda     #SN_BAD
        jmp     SNDCUE

; ---- the card ----
TICARD: lda     FZTMP
        and     #IN_UP
        beq     TIC1
        lda     FZSCUR
        cmp     #RCARD0+1
        bcc     TIC9            ; already on the top row
        dec     FZSCUR
        jmp     TIMOVE
TIC1:   lda     FZTMP
        and     #IN_DOWN
        beq     TIC2
        lda     FZSCUR
        cmp     #RCARD0+NCARDR-1
        bcs     TIC1A
        inc     FZSCUR
        jmp     TIMOVE
TIC1A:  lda     #0              ; past the last row: back to the ROLL tile
        sta     FZUIMD
        lda     #NDICE
        sta     FZDCUR
        jmp     TIMOVE
TIC2:   lda     FZTMP
        and     #IN_FIRE
        beq     TIC9
; Taking a row. The server refuses a closed one silently and the turn simply
; never passes, so it is refused HERE instead, with a tone.
        ldx     FZSCUR
        lda     ROWSLOT-RCARD0,x
        tax
        lda     FNRPLY+GOVALID,x
        cmp     #$FF
        beq     TIBAD
        stx     FZSCIX
        lda     #RQSCORE
        sta     FZREQ2
        lda     #SN_SEL
        jmp     SNDCUE
TIC9:   rts

; TIMOVE -- the cursor moved: the tray redraws its brackets, the card's bar
; follows, and it clicks.
TIMOVE: lda     #1
        sta     FZTRAYD
        jsr     THLSET
        lda     #SN_CLICK
        jmp     SNDCUE

; THLSET -- the bar goes where the cursor is: a card row, or nowhere when the
; cursor is on the tray. HLSYNC puts it on the screen this frame.
THLSET: lda     #$FF
        ldx     FZUIMD
        beq     THL1
        lda     FZSCUR
THL1:   sta     FZHL
        lda     #CCURSOR
        sta     FZHLC
        rts

; turn.inc -- your turn: where the cursor is, and what a press of it means.
;
; Two modes, and the stick moves the cursor the way it points on the screen.
; FZUIMD 0 is the TRAY, row 0 at the top: left and right walk ROLL and the
; five dice in the order they are drawn -- ROLL on the left, then dice 0-4 --
; and fire holds or rolls. 1 is the CARD below it, where up and down walk the
; thirteen category rows and fire takes one. Down from the tray lands on the
; card's top row; up from the top row goes back to the tray stop it left. No
; move wraps: an edge of the screen is an edge.
;
; FZDCUR still counts ROLL as NDICE, one past the dice, because that is what
; the tray's drawing and the turn reset expect; only the walk is reordered.
;
; THE CURSOR STARTS ON ROLL, because rolling is always the first move of a
; turn, and when the last roll lands the edge bank parks it, once, on the
; highest-paying open row -- so fire, fire, fire, fire plays a legal, if
; artless, game.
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
; Left to right on the screen: ROLL, then dice 0-4.
        lda     FZTMP
        and     #IN_LEFT
        beq     TIT1
        lda     FZDCUR
        cmp     #NDICE
        beq     TIT9            ; ROLL is the leftmost stop
        cmp     #0
        bne     TITL1
        lda     #NDICE          ; die 0: ROLL is next to it, on the left
        sta     FZDCUR
        jmp     TIMOVE
TITL1:  dec     FZDCUR
        jmp     TIMOVE
TIT1:   lda     FZTMP
        and     #IN_RIGHT
        beq     TIT2
        lda     FZDCUR
        cmp     #NDICE
        bne     TITR1
        lda     #0              ; ROLL: die 0 is next to it, on the right
        sta     FZDCUR
        jmp     TIMOVE
TITR1:  cmp     #NDICE-1
        bcs     TIT9            ; die 4 is the rightmost stop
        inc     FZDCUR
        jmp     TIMOVE
TIT2:   lda     FZTMP
        and     #IN_DOWN
        beq     TIT3
        lda     #1              ; down onto the card's top row. FZDCUR is
        sta     FZUIMD          ;   kept, so up from there comes back to it
        lda     #RCARD0
        sta     FZSCUR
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
        bcc     TIC0A           ; the top row: up is the tray
        dec     FZSCUR
        jmp     TIMOVE
TIC0A:  lda     #0              ; back to the tray stop the cursor left
        sta     FZUIMD
        jmp     TIMOVE
TIC1:   lda     FZTMP
        and     #IN_DOWN
        beq     TIC2
        lda     FZSCUR
        cmp     #RCARD0+NCARDR-1
        bcs     TIC9            ; the bottom row: nothing below it
        inc     FZSCUR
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

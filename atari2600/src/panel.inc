; panel.inc -- the right of rows 1-13, columns 18-35: everything on the screen
; that is not the card or the tray.
;
;   row  1      ROUND n OF 13, or what the lobby or game over wants said
;   row  2      whose card the left of the screen is
;   rows 3-8    the seats: '>' on whoever is up, the name, the running total
;               (or RDY, in the lobby)
;   rows 9-11   the shown card's upper total, bonus and running total
;   rows 12-13  the server's prompt, word-wrapped; in the lobby it has rows
;               9-13, because "waiting for everyone to ready up" needs three
;
; A panel row SHARES ITS ROW WITH A CARD CATEGORY, and a row has one ink, so a
; green, scorable category turns the panel's text on that row green too.
;
; CHALFB appends it to the row CHALFA opened and ends the row.

; CHALFB -- compose columns 18-35 of row X, and end the row.
CHALFB: stx     FZIDX
        lda     FZCLS
        cmp     #CLLOBBY
        bne     CHB1
        cpx     #RUPPER
        bcs     CHBPR           ; the lobby's prompt is rows 9-13
CHB1:   cpx     #RCARD0
        beq     CHBHD
        cpx     #RCARD0+1
        beq     CHBWHO
        cpx     #RUPPER
        bcs     CHB2
        jmp     CHBSEAT
CHB2:   bne     CHB3
        jmp     CHBUP
CHB3:   cpx     #RTOTAL
        bcs     CHB4
        jmp     CHBBON
CHB4:   bne     CHBPR
        jmp     CHBTOT
CHBPR:  jsr     PLINE           ; rows 12-13, or 9-13 in the lobby
        jmp     FNENDR

; Row 1. In play, the round; elsewhere, what the screen is.
CHBHD:  lda     FZCLS
        cmp     #CLPLAY
        beq     CHBH1
        ldx     #SFIRE&$FF
        ldy     #SFIRE>>8
        cmp     #CLLOBBY
        beq     CHBH0
        ldx     #SFINAL&$FF
        ldy     #SFINAL>>8
CHBH0:  jsr     FNSTRP
        jmp     FNENDR
CHBH1:  ldx     #SROUND&$FF
        ldy     #SROUND>>8
        jsr     FNSTRP
        lda     FZRND
        sta     FZNUM0
        lda     #0
        sta     FZNUM1
        jsr     DEC3
        ldx     #SOF13&$FF
        ldy     #SOF13>>8
        jsr     FNSTRP
        jmp     FNENDR

; Row 2. Whose card this is: the turn moves on while a bot's row is held up,
; so the card on the left is not always the seat with the '>'.
CHBWHO: lda     FZCLS
        cmp     #CLLOBBY
        beq     CHBEND
        ldx     #SCARD&$FF
        ldy     #SCARD>>8
        jsr     FNSTRP
        ldx     FZVIEW
        jsr     SEATNM
CHBEND: jmp     FNENDR

; Rows 3-8, one seat each.
CHBSEAT: txa
        sec
        sbc     #RSEAT0
        cmp     FZPCNT
        bcs     CHBEND          ; nobody in this seat
        sta     FZCIX
        cmp     FZACT
        bne     CHBS1
        lda     #'>'            ; the seat to move
        bne     CHBS2           ; always
CHBS1:  lda     #' '
CHBS2:  sta     FNRSEL+FH_TCHR
        ldx     FZCIX
        jsr     SEATNM
        lda     #PVAL0-PCOL0-1-NAMEMAX
        jsr     FNSPC
        lda     FZCIX
        jsr     PLRECP
        lda     FZCLS
        cmp     #CLLOBBY
        beq     CHBRDY
        jsr     RUNTOT
        jmp     CHBNUM
; scores[0] DOUBLES AS THE LOBBY READY FLAG, which is why the lobby needs no
; field of its own on the wire at all.
CHBRDY: ldx     #SCONES
        jsr     RDSCOR
        bcs     CHBEND
        lda     FZNUM0
        cmp     #1
        bne     CHBEND
        ldx     #SRDY&$FF
        ldy     #SRDY>>8
        jsr     FNSTRP
        jmp     FNENDR

; Rows 9-11: the shown card's upper total, bonus and running total. The upper
; two are the server's; an unset one is a zero.
CHBUP:  ldx     #SUPPER&$FF
        ldy     #SUPPER>>8
        lda     #SCUPTOT
        bne     CHBSL           ; always
CHBBON: ldx     #SBONUS&$FF
        ldy     #SBONUS>>8
        lda     #SCBONUS
CHBSL:  sta     FZCIX
        jsr     FNSTRP
        lda     FZVIEW
        jsr     PLRECP
        ldx     FZCIX
        jsr     RDSCOR
        bcc     CHBNUM
        lda     #0
        sta     FZNUM0
        sta     FZNUM1
CHBNUM: jsr     DEC3
        jmp     FNENDR
CHBTOT: ldx     #STOTAL&$FF
        ldy     #STOTAL>>8
        jsr     FNSTRP
        lda     FZVIEW
        jsr     PLRECP
        jsr     RUNTOT
        jmp     CHBNUM

; ---------------------------------------------------------------------------
; SEATNM -- eight columns of seat X's name, padded, as the server sent it.
SEATNM: txa
        jsr     PLRECP
        ldy     #PLNAME
        ldx     #NAMEMAX
SNM1:   lda     (FNPTRL),y
        beq     SNM2
        sta     FNRSEL+FH_TCHR
        iny
        dex
        bne     SNM1
        rts
SNM2:   txa
        jmp     FNSPC

; ---------------------------------------------------------------------------
; PLINE -- the next line of the server's prompt, from offset FZPOFF: a space,
; to line up with the rest of the panel, and as much as fits in the PLINEW
; columns after it, broken at a space if the rest is longer. Leaves FZPOFF at
; the line after, past the space it broke on. At the end of the prompt it
; composes nothing, and the row ends blank.
;
; It is the only thing on the wire that names the winner, and "alice won with
; a score of 236" broken at column eighteen is "alice won with a s / core of
; 236". Breaking at spaces is the difference.
PLINEW  EQU     PCOLW-1
PLINE:  lda     #' '
        sta     FNRSEL+FH_TCHR
        ldy     FZPOFF
        ldx     #0
PL1:    lda     FNRPLY+GOPRMPT,y
        beq     PL4             ; the end: what is left fits
        cpx     #PLINEW
        bcs     PL2             ; a full line, and more after it
        iny
        inx
        bne     PL1
; Walk back to the last space in what we were going to take -- unless the
; line ends exactly on one.
PL2:    cmp     #' '
        beq     PL4
PL3:    dey
        dex
        beq     PL5             ; no space at all: take the whole width
        lda     FNRPLY+GOPRMPT,y
        cmp     #' '
        bne     PL3             ; on a space: X is the length before it
PL4:    ldy     FZPOFF          ; X is how many characters this line takes
PL6:    cpx     #0
        beq     PL7
        lda     FNRPLY+GOPRMPT,y
        sta     FNRSEL+FH_TCHR
        iny
        dex
        bne     PL6
PL7:    lda     FNRPLY+GOPRMPT,y
        cmp     #' '
        bne     PL8
        iny                     ; swallow the space we broke on
PL8:    sty     FZPOFF
        rts
PL5:    ldx     #PLINEW
        bne     PL4             ; always

SROUND: DB      " ROUND",0
SOF13:  DB      " OF 13",0
SFIRE:  DB      " FIRE: READY UP",0
SFINAL: DB      " GAME OVER",0
SCARD:  DB      " CARD: ",0
SRDY:   DB      "RDY",0
SUPPER: DB      " UPPER        ",0
SBONUS: DB      " BONUS        ",0
STOTAL: DB      " TOTAL        ",0

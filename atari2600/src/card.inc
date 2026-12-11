; card.inc -- the scorecard: rows 1-13, columns 0-17, one category a row.
;
; ONE CATEGORY PER ROW IS NOT A LAYOUT PREFERENCE. The cartridge's kernel has
; one ink colour a row, so a two-column card could not paint one category
; green without painting its neighbour green too -- and green is what says
; "this is what your roll scores here".
;
;   col  1-11  the label
;   col 13-15  the value, right-aligned: the score once the row is filled, or
;              on your own turn, on your own card, what this roll would score
;   col 16-17  spaces; the panel (panel.inc) takes the row from column 18
;
; CHALFA opens the row and leaves it open, with its ink in FZINK: the panel
; ends it a frame later, or the same one if there is room. Nothing else sends
; a row while the composer runs, so the cartridge holds the half it has.

; CHALFA -- open card row X (RCARD0..RCARD0+NCARDR-1) and compose columns
; 0-17 of it for the seat in FZVIEW. Sets FZINK for the whole row.
CHALFA: stx     FZIDX
        txa
        jsr     FNROWA
        lda     #CWHITE
        sta     FZINK
        lda     #' '
        sta     FNRSEL+FH_TCHR
        ldx     FZIDX
        ldy     CLABIX-RCARD0,x
        ldx     #CLABW
CHA1:   lda     CLABELS,y
        sta     FNRSEL+FH_TCHR
        iny
        dex
        bne     CHA1
        lda     #' '
        sta     FNRSEL+FH_TCHR
; The value. Nothing in the lobby: scores[0] is the ready flag there, and
; would read as a ONES of one.
        lda     FZCLS
        cmp     #CLLOBBY
        beq     CHABLK
        lda     FZVIEW
        jsr     PLRECP
        ldx     FZIDX
        lda     ROWSLOT-RCARD0,x
        sta     FZTMP           ; the slot
        tax
        jsr     RDSCOR
        bcc     CHANUM          ; filled: the score, in white
; Open. What goes here is the POTENTIAL, and only on your own card on your own
; turn: on anybody else's it is not yours to take and the number would be a
; lie about whose roll it is. THE LOBBY SENDS FIFTEEN ZEROS and zero is a
; legal potential, so it is read only in rounds 1-13.
        lda     FZRND
        beq     CHABLK
        cmp     #RNOVER
        beq     CHABLK
        lda     FZMYTRN
        beq     CHABLK
        lda     FZVIEW
        bne     CHABLK
        ldx     FZTMP
        lda     FNRPLY+GOVALID,x
        cmp     #$FF
        beq     CHADSH          ; closed: a dash
        cmp     #1
        bcc     CHABLK          ; a zero is not worth a number or a colour
        sta     FZNUM0
        lda     #0
        sta     FZNUM1
        lda     #CGREEN         ; something to score: the row goes green
        sta     FZINK
CHANUM: jsr     DEC3
        jmp     CHAEND
CHADSH: lda     #CVALW-1
        jsr     FNSPC
        lda     #'-'
        sta     FNRSEL+FH_TCHR
        jmp     CHAEND
CHABLK: lda     #CVALW
        jsr     FNSPC
CHAEND: lda     #PCOL0-CVAL0-CVALW
        jmp     FNSPC

; Eleven columns each, in row order. Fixed width and no terminator: the row
; wants exactly eleven characters and a table of pointers would cost more than
; the padding does.
CLABELS:
        DB      "ONES       "
        DB      "TWOS       "
        DB      "THREES     "
        DB      "FOURS      "
        DB      "FIVES      "
        DB      "SIXES      "
        DB      "3 OF A KIND"
        DB      "4 OF A KIND"
        DB      "FULL HOUSE "
        DB      "SM STRAIGHT"
        DB      "LG STRAIGHT"
        DB      "FUJITZEE   "
        DB      "CHANCE     "
CLABEND:
        IF      CLABEND-CLABELS<>NCARDR*CLABW
        FATAL   "CLABELS is not CLABW columns a row"
        ENDIF
CLABIX: DB      0*CLABW,1*CLABW,2*CLABW,3*CLABW,4*CLABW,5*CLABW,6*CLABW
        DB      7*CLABW,8*CLABW,9*CLABW,10*CLABW,11*CLABW,12*CLABW

; fzlib.inc -- the mailbox transport, the text ports, and the odd jobs.
;
; CODE. This file is included INSIDE the ORG; the equates are fujinet.inc and
; come before it.
;
; Transcribed from fujinet-firmware/pico/atari-2600/testrom/fujilib.inc by way
; of the 5 Card Stud port. Trimmed to what this program uses -- there is no
; boot, no ROM swap, no directory -- plus the wait (FNBLIT) that makes a burst
; of cartridge work safe on hardware as well as in emulation.
;
; TWO RULES ABOUT THE CONTROL PAGES, both enforced by tools/checkrom.py:
;
;   A register write is TWO stores on this console, not one:
;
;       lda #value
;       sta FNRSEL+reg          ; arm; this store's data is ignored
;       sta FNCMT               ; commit: register `reg` = value
;
;   And never a read-modify-write instruction on the control or TX pages.
;   INC/DEC/ASL/LSR/ROL/ROR absolute are three bus cycles at one address --
;   read, write old, write new -- and the cartridge's "last value before the
;   address changed" sampling has no defined answer in that burst. Only
;   STA/STX/STY, and never an indirect store anywhere, because an indirect
;   store performs a read at the address it writes.

; The transport core -- FNRW, FNBEG, FNPB, FNPW and FNACK -- is NOT here. It
; lives in the fixed tail (src/fzcore.inc, assembled by fztail.asm) and the
; banks reach it through build/tail.inc. FNGO is fzname.asm's, its one caller.
;
; That is worth the build machinery. Every bank is 2048 bytes and carries its
; own copy of everything it calls, so a byte in this file costs three; the
; transport is 137 of them and the game bank came in exactly full without the
; move it needed. The fixed tail at $1F20-$1FFB is the one region every bank
; sees at the same address, which is what makes sharing possible at all.

        IF      FZBANK=BANKLOB
; FNCHK -- Z set if a FujiNet cartridge is answering. The cold start is its
; one caller.
FNCHK:  lda     FNMAG0
        cmp     #'F'
        bne     FNCHK1
        lda     FNMAG1
        cmp     #'N'
FNCHK1: rts
        ENDIF

; -----------------------------------------------------------------------
; Text, composed by the cartridge for its 36-column kernel.
;
; FNROWA, FNCHR, FNENDR and FNSPC are in the fixed tail with the transport:
; every bank composes text. A row ends where its text does -- the cartridge
; fills the rest of the 36 columns with spaces -- and FNENDR gives it the
; colour in FZINK.

        IF      FZHASCLS
; FNCLS -- blank every text row, in colour FZINK.
;
; THE ROWS ARE CARTRIDGE STATE AND SURVIVE A BANK SWITCH, so a screen that
; simply does not paint a row inherits whatever the previous screen left
; there. Every full redraw starts here rather than each bank tracking which
; rows it owns -- that is exactly the bookkeeping that goes wrong when a menu
; of a different length opens over a screen of a different shape.
FNCLS:  ldx     #0
FNCLS1: txa
        jsr     FNROWA
        jsr     FNENDR          ; keeps X; waits for the cart to take the row
        inx
        cpx     #K36ROW
        bcc     FNCLS1
        rts
        ENDIF


        IF      FZHASSTR
; FNSTRA -- append the NUL-terminated string at FNPTRL/FNPTRH to the row
; being composed, without ending it. Clobbers Y.
;
; A frame-engine checkpoint every character, as FNCHRK is: a long string
; composed past the mark would otherwise start its blank frame late, and the
; frame runs that much long.
FNSTRA: ldy     #0
FNSA1:  lda     (FNPTRL),y
        beq     FNSA2
        jsr     FNCHRK
        iny
        cpy     #K36COL
        bne     FNSA1
FNSA2:  rts

; FNSTRP -- point at the string whose address is X (lo) / Y (hi) and append
; it. The pair is wanted at almost every call site, so it is one call.
FNSTRP: stx     FNPTRL
        sty     FNPTRH
        jmp     FNSTRA

; FNSROW -- the string at X (lo) / Y (hi) as the whole of row A, one column
; in from the edge.
FNSROW: jsr     FNROWA
        lda     #' '
        jsr     FNCHR
        jsr     FNSTRP
        jmp     FNENDR

; FNCHRK -- FNCHR, and a frame-engine checkpoint. A 36-column row is several
; scanlines of stores, so a loop that composes many of them past the mark has
; to notice it inside the row, or the blank frame it starts runs that much
; long. Keeps X and Y.
FNCHRK: sta     FNRSEL+FH_TCHR
        bit     TIMINT
        bpl     FNCK9
        jmp     FNFCHK
FNCK9:  rts

        ENDIF

; FNSETP -- point FNPTRL/H at the string whose address is X (lo) / Y (hi).
; Not guarded: url.inc needs it, and url.inc is in the bank that draws
; nothing.
FNSETP: stx     FNPTRL
        sty     FNPTRH
        rts

; FNBLIT -- fire blit transform A and wait for FNBGEN to say it has landed.
; A blit is a SINGLE-SLOT request on the cartridge -- there is no queue -- so
; the next one's argument stores would overwrite this one's before it ran.
; In emulation the blit is done inside the store and the loop exits at once.
; Clobbers X and Y.
FNBLIT: pha
        jsr     FNFCHK          ; a checkpoint: the cold start fires fifteen
        pla                     ;   in a row, and in emulation none of them
        ldx     FNBGEN          ;   ever reaches the wait below
        sta     FNRSEL+FH_BGO
        ldy     #0
FNBL1:  cpx     FNBGEN
        bne     FNBL2
        jsr     FNFCHK          ; the frames go on, blank, while it waits
        dey
        bne     FNBL1
FNBL2:  rts

        IF      FZHASHL
; ---------------------------------------------------------------------------
; HLSYNC -- put the highlight where FZHL says, in FZHLC: one row's background,
; set by the cartridge, so moving it costs two blits and no text at all.
;
; ROW BACKGROUNDS ARE CARTRIDGE STATE. They survive a bank switch, which is
; why FZHLA -- the row last highlighted -- is in zero page: whichever bank
; moves the bar next is the one that puts the old row back. A screen that
; wants no bar sets FZHL to $FF and calls this. Clobbers X and Y.
HLSYNC: lda     FZHL
        cmp     FZHLA
        beq     HLS9
        ldx     FZHLA
        bmi     HLS1            ; nothing highlighted: nothing to put back
        lda     #CBG
        jsr     K36BGX
HLS1:   ldx     FZHL
        stx     FZHLA
        bmi     HLS9
        lda     FZHLC
; K36BGX -- row X's background to colour A.
K36BGX: stx     FNRSEL+FH_BDL
        sta     FNRSEL+FH_BCNT
        lda     #FB_K36BG
        jmp     FNBLIT
HLS9:   rts
        ENDIF

; FNBARG -- the blit arguments: A = src low, X = dst low, Y = cnt; the two
; high bytes are zero, which every text and colour blit here wants. The glyph
; load is the one that does not, and sets its own. Nothing is fired.
FNBARG: sta     FNRSEL+FH_BSL
        stx     FNRSEL+FH_BDL
        sty     FNRSEL+FH_BCNT
        lda     #0
        sta     FNRSEL+FH_BSH
        sta     FNRSEL+FH_BDH
        rts

; FZHASRPL, not FZHASSTR: only the composer streams the reply window into a
; row. Every other bank that composes text composes it out of its own strings.
        IF      FZHASRPL
; FNRPLA -- append up to Y bytes of the reply window at offset X to the row
; being composed, stopping at NUL. Pads the rest with spaces so a shorter
; value leaves no debris behind it.
;
; This is the zero-copy path and on this console it is not an optimisation:
; the reply window is repainted only by a SEQ commit or a slice select, so it
; is stable while the row is streamed, and the bytes go from the cartridge
; back to the cartridge without ever occupying any of the 128 bytes.
; A checkpoint every character, as FNSTRA has.
FNRPLA: lda     FNRPLY,x
        beq     FNRPA2
        sta     FNRSEL+FH_TCHR
        bit     TIMINT
        bpl     FNRPA1
        jsr     FNFCHK          ; keeps X and Y
FNRPA1: inx
        dey
        bne     FNRPLA
        rts
FNRPA2: lda     #' '            ; NUL: pad out what is left of the field
        sta     FNRSEL+FH_TCHR
        dey
        bne     FNRPA2
        rts

        ENDIF

; -----------------------------------------------------------------------
; The cartridge's path buffers: where the player name and the table id live,
; because 128 bytes of console RAM cannot spare nineteen for them. They
; SURVIVE A CONSOLE RESET, so a cold start must empty all four.

; FNWSEL -- select path buffer A (FP_SEL0..SEL3).
FNWSEL: sta     FNRSEL+FH_PATHO
        rts

        IF      FZHASED
; FNWRST -- empty the selected buffer.
FNWRST: lda     #FP_RST
        sta     FNRSEL+FH_PATHO
        rts

; FNWPOP -- the text editor's backspace: drop the last character.
FNWPOP: lda     #FP_POPCH
        sta     FNRSEL+FH_PATHO
        rts

        ENDIF

; FNWRAW -- stream the selected buffer into TX exactly as it stands, with no
; padding. This is how a table id or a player name reaches a URL without ever
; crossing into console RAM.
FNWRAW: lda     #FP_TXRAW
        sta     FNRSEL+FH_PATHO
        rts

        IF      FZHASED
; FNWRPL -- append up to Y bytes of the reply window at offset X to the
; selected buffer, stopping at NUL.
;
; Fixed-width wire fields are pushed up to their NUL and never through it: the
; padding in the middle of a URL corrupts the request, which is the bug the
; Arcadia port calls out by name.
FNWRPL: lda     FNRPLY,x
        beq     FNWR2
        sta     FNRSEL+FH_PATHC
        inx
        dey
        bne     FNWRPL
FNWR2:  rts
        ENDIF

        IF      FZHASDEC
; -----------------------------------------------------------------------
; DEC3 -- FZNUM0/FZNUM1 (0-999) into the row being composed as exactly three
; columns, right-aligned: leading zeros are spaces and the units digit always
; prints. Clobbers X and Y.
;
; Every number on this screen fits: the thirteen categories cap at 50 and a
; running total at 375. Three digits by repeated subtraction, the hundreds in
; sixteen bits and the rest in eight, is a few hundred cycles -- the old
; five-power FZDEC was the most expensive thing in a seat row.
DEC3:   ldx     #0              ; the hundreds
DEC31:  lda     FZNUM0
        sec
        sbc     #100
        tay
        lda     FZNUM1
        sbc     #0
        bcc     DEC32
        sta     FZNUM1
        sty     FZNUM0
        inx
        bne     DEC31
DEC32:  lda     FZNUM0          ; < 100 now
        ldy     #0              ; the tens
DEC33:  cmp     #10
        bcc     DEC34
        sbc     #10             ; carry is set
        iny
        bne     DEC33
DEC34:  sta     FZDGT           ; the units
        txa
        bne     DEC35
        lda     #' '-'0'        ; no hundreds: a space
DEC35:  clc
        adc     #'0'
        sta     FNRSEL+FH_TCHR
        tya
        bne     DEC36
        txa                     ; no tens: a space, unless there were hundreds
        bne     DEC36
        lda     #' '-'0'
        bne     DEC37
DEC36:  tya
DEC37:  clc
        adc     #'0'
        sta     FNRSEL+FH_TCHR
        lda     FZDGT
        ora     #'0'
        sta     FNRSEL+FH_TCHR
        rts
        ENDIF

; UNGATED, and it used to be gated. The composer's hook is an rts and the
; network bank's is too, so neither of them wanted an input scanner -- and
; that was exactly the bug: while one of those banks is mapped nothing updates
; what the edge detector compares against, and they are mapped for up to
; twenty-four frames after every poll. A press made in that window was not
; there when it was looked for, and the first thing that moved the cursor was
; the auto-repeat, half a second later.
;
; So DFRAME scans once a frame in EVERY bank and latches the result, and the
; 164 bytes that costs the composer are the price of a stick that answers.
; -----------------------------------------------------------------------
; INSCAN -- fold the joystick and the console switches into one active-high
; byte in INCUR, and return only what is NEWLY pressed, so a held stick steps
; once.
;
; INCUR is left holding the LEVELS, which is what the purse overlay reads:
; "SELECT held" is a level and not an edge.
INSCAN: lda     SWCHA
        eor     #$FF            ; the port is active low
        and     #$F0            ; right, left, down, up in bits 7-4
        lsr     a
        lsr     a
        lsr     a
        lsr     a
        sta     INCUR
        lda     INPT4
        bmi     INSC1           ; bit 7 high = fire not pressed
        lda     INCUR
        ora     #IN_FIRE
        sta     INCUR
INSC1:  lda     SWCHB
        and     #$01
        bne     INSC2
        lda     INCUR
        ora     #IN_RST
        sta     INCUR
INSC2:  lda     SWCHB
        and     #$02
        bne     INSC3
        lda     INCUR
        ora     #IN_SEL
        sta     INCUR
; The left difficulty switch. It is a SWITCH, not a button: what it reports is
; a POSITION, so it can only ever be read as a level out of INCUR and never
; out of the newly-pressed byte INSCAN returns. Nothing reads it now.
INSC3:  lda     SWCHB
        and     #$40
        beq     INSC4
        lda     INCUR
        ora     #IN_DIFF
        sta     INCUR
INSC4:  lda     INPREV          ; newly pressed = current AND NOT previous
        eor     #$FF
        and     INCUR
        pha
        lda     INCUR
        sta     INPREV
        pla
        rts

; INREPT -- INSCAN, plus auto-repeat on the four DIRECTIONS only.
;
; FIRE, SELECT and RESET are deliberately not repeated: a repeating fire would
; submit a bet and then submit whatever the cursor landed on next.
;
; Repeat is affordable only because moving a cursor costs no round trip on any
; screen here -- the reply window is stable between transactions, so a redraw
; reads names the cartridge is already holding.
INDLAY  EQU     20              ; ~1/3s before the first repeat
INRATE  EQU     4               ; ~15 a second after that -- fifteen card
                                ;   rows at ten a second is a second and a
                                ;   half from end to end

INREPT: jsr     INSCAN
        beq     INRP1           ; nothing newly pressed: a repeat may be due
        pha                     ; something was: restart the delay
        lda     #INDLAY
        sta     INRPT
        pla
        rts
INRP1:  lda     INCUR
        and     #INDIRS
        beq     INRP2           ; no direction held: disarm
        lda     INRPT
        beq     INRPF           ; already expired -- fire now
        dec     INRPT
        bne     INRP3
INRPF:  lda     #INRATE
        sta     INRPT
        lda     INCUR
        and     #INDIRS
        rts
INRP2:  lda     #INDLAY
        sta     INRPT
INRP3:  lda     #0
        rts

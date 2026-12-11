; fzmenu.asm -- bank 3: the SELECT menu, and the help behind it.
;
; SELECT is a SWITCH on this console -- a bit in a RIOT register the program
; reads -- and what it means is the client's to choose. Here it opens the
; menu, because RESET is worth more as "poll now" than as anything else: a
; player who thinks the game has stalled wants the screen to catch up, and
; that is one switch away.
;
; LEAVE sends /leave and then a fresh /tables, so the seat is GIVEN UP rather
; than abandoned. An abandoned seat is held by the server until its clock runs
; out, and everyone else at the table waits for it.

        CPU     6502
        INCLUDE "vcs.inc"
        INCLUDE "fujinet.inc"
        INCLUDE "fzdefs.inc"
        INCLUDE "../build/tail.inc"
FZBANK  EQU     BANKMNU
FZHASUI EQU     0
FZHASSCR EQU    0
FZHASPICK EQU   0
FZHASCLS EQU    1
FZHASSTR EQU    1
FZHASRPL EQU    0
FZHASED EQU     0
FZHASDEC EQU    0
FZHASNET EQU    0
FZHASHL EQU     1               ; the selection bar
FZHASCUE EQU    1               ; this bank starts cues
SNDLAST EQU     SN_SEL

NITEMS  EQU     3
RITEM0  EQU     4               ; the items: rows 4, 6 and 8
RHELP0  EQU     2               ; the help: rows 2-12

        ORG     $1000

; Entered from the game bank's hook: finish that frame, then draw.
UENTRY: jsr     DFRUN
        lda     #0
        sta     FZSEL
        sta     FZCMOD          ; 0 = the menu, 1 = the help page
        jsr     UDRAW
        jmp     DLOOP

; UDRAW -- the whole menu, with the bar on the item. Moving the bar after this
; redraws nothing.
UDRAW:  lda     #CWHITE
        sta     FZINK
        jsr     FNCLS
        lda     #RTRAY
        ldx     #SMENUT&$FF
        ldy     #SMENUT>>8
        jsr     FNSROW
        lda     #0
        sta     FZCIX
UDR1:   lda     FZCIX
        asl     a
        tax
        lda     UITEMS+0,x
        ldy     UITEMS+1,x
        tax
        lda     FZCIX
        asl     a
        clc
        adc     #RITEM0
        jsr     FNSROW
        inc     FZCIX
        lda     FZCIX
        cmp     #NITEMS
        bne     UDR1
; USEL -- the bar on item FZSEL.
USEL:   lda     FZSEL
        asl     a
        clc
        adc     #RITEM0
        sta     FZHL
        lda     #CCURSOR
        sta     FZHLC
        jmp     HLSYNC

; UHELP -- the help page, which any press closes.
UHELP:  lda     #$FF            ; no bar on the help
        sta     FZHL
        jsr     HLSYNC
        jsr     FNCLS
        lda     #RTRAY
        ldx     #SHELPT&$FF
        ldy     #SHELPT>>8
        jsr     FNSROW
        lda     #0
        sta     FZCIX
UHL1:   lda     FZCIX
        asl     a
        tax
        lda     UHELPL+0,x
        ldy     UHELPL+1,x
        tax
        lda     FZCIX
        clc
        adc     #RHELP0
        jsr     FNSROW
        inc     FZCIX
        lda     FZCIX
        cmp     #NHELPL
        bne     UHL1
        rts

; ---------------------------------------------------------------------------
APPVBL: jsr     SNDSTEP
; Drain the latch DFRAME filled in. Not a scan: the scan already happened
; this frame, in this bank or in whichever one was mapped when the button
; actually went down.
        lda     FZILAT
        ldx     #0
        stx     FZILAT
        sta     FZTMP
        lda     FZCMOD
        beq     UA0
; In the help, any press goes back to the menu.
        lda     FZTMP
        beq     UAR
        lda     #0
        sta     FZCMOD
        lda     #SN_CLICK
        jsr     SNDCUE
        jmp     UDRAW
UA0:    lda     FZTMP
        and     #IN_UP
        beq     UA1
        lda     FZSEL
        beq     UAR
        dec     FZSEL
        jmp     UARD
UA1:    lda     FZTMP
        and     #IN_DOWN
        beq     UA2
        lda     FZSEL
        cmp     #NITEMS-1
        bcs     UAR
        inc     FZSEL
        jmp     UARD
UA2:    lda     FZTMP
        and     #IN_SEL         ; SELECT again closes it, unchanged
        bne     UARES
        lda     FZTMP
        and     #IN_FIRE
        beq     UAR
        lda     FZSEL
        beq     UARES           ; RESUME
        cmp     #1
        beq     UAHELP          ; HOW TO PLAY
        jmp     ULEAVE          ; LEAVE
UAR:    rts
UARD:   lda     #SN_CLICK
        jsr     SNDCUE
        jmp     USEL

UAHELP: lda     #1
        sta     FZCMOD
        lda     #SN_CLICK
        jsr     SNDCUE
        jmp     UHELP

; Resuming is a full recompose, because the menu has overwritten every row
; the game was using -- the rows are the cartridge's and survive a bank
; switch, so a screen that simply switched back would show the menu under the
; card. The bar comes off first: the card's cursor is the edge bank's to
; place.
UARES:  lda     #SN_SEL
        jsr     SNDCUE
        jsr     UHLOFF
        lda     #$FF            ; force the edge bank's full-clear path
        sta     FZPRVCL
        lda     #ENEDGE
        sta     FZENT
        lda     #BANKEDG
        jmp     FZGOTO

ULEAVE: lda     #SN_SEL
        jsr     SNDCUE
        jsr     UHLOFF
        lda     #ENCLRK         ; the lobby's server key first, or a reboot
        sta     FZENT           ;   would sit us back down at this table
        lda     #BANKNAM
        jmp     FZGOTO

UHLOFF: lda     #$FF
        sta     FZHL
        jmp     HLSYNC

SMENUT: DB      "MENU",0
SHELPT: DB      "HOW TO PLAY",0
UITEMS: DW      SRESUME,SHELPI,SLEAVE
SRESUME: DB     "RESUME",0
SHELPI: DB      "HOW TO PLAY",0
SLEAVE: DB      "LEAVE TABLE",0

NHELPL  EQU     11
UHELPL: DW      SH0,SH1,SH2,SH3,SH4,SH5,SH6,SH7,SH8,SH9,SH10
SH0:    DB      "ROLL THE DICE UP TO THREE TIMES,",0
SH1:    DB      "THEN SCORE THEM IN ONE ROW OF THE",0
SH2:    DB      "CARD. THIRTEEN ROUNDS, ONE A TURN.",0
SH3:    DB      0
SH4:    DB      "LEFT AND RIGHT PICK A DIE OR ROLL.",0
SH5:    DB      "FIRE HOLDS THAT DIE, OR ROLLS.",0
SH6:    DB      "DOWN GOES TO THE CARD, AND FIRE",0
SH7:    DB      "SCORES THE ROW UNDER THE BAR.",0
SH8:    DB      0
SH9:    DB      "A GREEN ROW SAYS WHAT IT SCORES.",0
SH10:   DB      "RESET ASKS THE SERVER NOW.",0

        INCLUDE "fzlib.inc"
        INCLUDE "sound.inc"
        INCLUDE "fzdisp36.inc"

        END

; fzlobby.asm -- bank 0: the cold start, and the table list.

        CPU     6502
        INCLUDE "vcs.inc"
        INCLUDE "fujinet.inc"
        INCLUDE "fzdefs.inc"
        INCLUDE "../build/tail.inc"
FZBANK  EQU     BANKLOB
FZHASUI EQU     0
FZHASSCR EQU    0
FZHASPICK EQU   0
FZHASCLS EQU    1
FZHASSTR EQU    1
FZHASRPL EQU    1
FZHASED EQU     1               ; the table id goes into a path buffer
FZHASDEC EQU    0
FZHASNET EQU    0
FZHASHL EQU     1               ; the selection bar
FZHASCUE EQU    1               ; this bank starts cues
SNDLAST EQU     SN_SEL

; THE TABLE LIST IS CAPPED AT SEVEN. FNWRPL and FNRPLA index the reply window
; with a single byte, and table 7's record starts at offset 1 + 7*36 = 253, so
; the eighth is the first one whose id could not be copied out.
NTABLE  EQU     7
RTAB0   EQU     2               ; the tables: rows 2-8
RHINTL  EQU     13

        ORG     $1000

LENTRY: lda     FZENT
        cmp     #ENLOBBY
        bne     LCOLD
        jmp     LLIST

; ---- ENCOLD: power-on, and the RESET switch ----
;
; The cold stub in the fixed tail has already armed the control page and
; forced this entry; everything that needs more than a handful of bytes is
; here.
LCOLD:  sei
        cld
        ldx     #$FF
        txs
        lda     #0
        tax
LCLR:   sta     $80,x           ; the 128 bytes of RAM, every one of them
        inx
        bpl     LCLR
        sta     AUDV0           ; a cue the RESET cut off would hold its note
        lda     #2
        sta     VBLANK
; THE CARTRIDGE'S ACKSEQ SURVIVES A CONSOLE RESET and the RAM just cleared did
; not. FNENDR skips its wait for the cart to take a row while a transaction is
; out -- ACKSEQ != FNSEQ -- so a zeroed FNSEQ would read as one out forever,
; and every row this program composed would go unwaited.
        lda     FNACKS
        sta     FNSEQ

        jsr     FNCHK
        beq     LGOT
; No cartridge answered. There is nothing this program can do and no way to
; say so in text, because the text is composed by the cartridge that is not
; there -- so it says it in colour.
        lda     #CRED
        sta     COLUBK
        lda     #0
        sta     VBLANK
LHALT:  jmp     LHALT

; THE FOUR PATH BUFFERS SURVIVE A CONSOLE RESET -- there is no reset line on
; this connector at all -- so a cold start must empty every one of them, or
; the first URL carries a table this program never joined.
LGOT:   ldx     #0
LPB1:   txa
        clc
        adc     #FP_SEL0
        jsr     FNWSEL
        jsr     FNWRST
        inx
        cpx     #4
        bne     LPB1

; The cartridge draws for the 36-column kernel from here on, and keeps it on
; across every bank switch, so this is the only bank that turns it on, lays
; the colours or loads the dice. A RESET comes back through here too; turning
; it on again keeps what it had, and the colours and dice are simply sent
; again.
        jsr     DINIT
        jsr     K36ON
        jsr     LFELT
        jsr     LDICE
        lda     #$FF            ; LFELT put every row's own colour back
        sta     FZHL
        sta     FZHLA
        lda     #CWHITE
        sta     FZINK
        jsr     FNCLS
        lda     #ENNAME
        sta     FZENT
        lda     #BANKNAM
        jmp     FZGOTO

; K36ON -- the cartridge renders for the 36-column kernel. No band.
;
; The first turn-on writes all fourteen banks of kernel code before the cart
; answers, and a kernel bank selected before then is open bus: the console
; would jump into nothing. So the wait does not stop at FNBLIT's 256 polls; it
; runs on, in blank frames, for a second and more.
K36ON:  lda     #1
        sta     FNRSEL+FH_BSL
        lda     #$FF
        sta     FNRSEL+FH_BSH
        lda     FNBGEN
        sta     FZGEN
        lda     #FB_K36
        sta     FNRSEL+FH_BGO
        ldx     #0
        ldy     #0
K36W1:  lda     FNBGEN
        cmp     FZGEN
        bne     K36W9
        jsr     FNFCHK          ; keeps X and Y
        dex
        bne     K36W1
        dey
        bne     K36W1
K36W9:  rts

; LFELT -- every row's background, and the colour of the cartridge's own bar
; (the keyboard's ACCEPT / CANCEL / CLEAR uses it). They are the cartridge's
; from here on.
LFELT:  lda     #0
        sta     FZIDX
LFE1:   ldx     FZIDX
        ldy     #CBG
        txa
        bne     LFE2
        ldy     #CTRAY          ; row 0 is the tray
LFE2:   lda     #0
        jsr     FNBARG
        lda     #FB_K36BG
        jsr     FNBLIT
        inc     FZIDX
        lda     FZIDX
        cmp     #K36ROW
        bcc     LFE1
        lda     #0
        ldx     #K36BAR
        ldy     #CCURSOR
        jsr     FNBARG
        lda     #FB_K36BG
        jmp     FNBLIT

; LDICE -- hand the cartridge this client's dice, from this bank. They are its
; until the kernel goes off, like the colours.
LDICE:  lda     #(DICEGLY)&$FF
        sta     FNRSEL+FH_BSL
        lda     #(DICEGLY)>>8
        sta     FNRSEL+FH_BSH
        lda     #GLDIE
        sta     FNRSEL+FH_BDL
        lda     #BANKLOB
        sta     FNRSEL+FH_BDH
        lda     #NGLYPH
        sta     FNRSEL+FH_BCNT
        lda     #FB_K36GLY
        jmp     FNBLIT

; ---- ENLOBBY: the listing is in the window ----
LLIST:  jsr     DFRUN           ; finish the frame the switch interrupted
        lda     #0
        sta     FZSEL
        lda     #CWHITE
        sta     FZINK
        jsr     FNCLS           ; the game's rows would stay under the list
; COUNT BEFORE DRAWING. The count was worked out in the hook and the first
; draw happened before the first hook, so the listing came up with a title, a
; hint, and no tables at all.
        jsr     LCOUNT
        jsr     LDRAW
        jsr     LHLSET
        jmp     DLOOP

; LCOUNT -- how many tables there are, from the listing's own count byte. A
; reply that was only length-checked would list whatever the last one left.
LCOUNT: lda     FNRPLY
        cmp     #NTABLE+1
        bcc     LCT1
        lda     #NTABLE
LCT1:   sta     FZCNT
        rts

; LDRAW -- the whole screen, once: the cursor is a row background after this,
; so moving it redraws nothing.
LDRAW:  lda     #RTRAY
        ldx     #STITLE&$FF
        ldy     #STITLE>>8
        jsr     FNSROW
        lda     #0
        sta     FZCIX
        lda     FZCNT
        bne     LDR1
        lda     #RTAB0          ; an empty server says so
        ldx     #SNONE&$FF
        ldy     #SNONE>>8
        jsr     FNSROW
        jmp     LDR9
LDR1:   lda     FZCIX
        cmp     FZCNT
        bcs     LDR9
        clc
        adc     #RTAB0
        jsr     FNROWA
        lda     #' '
        jsr     FNCHR
; name[21] at TBNAME, all twenty of it; then the seat count, which the wire
; sends as the literal "c / m".
        jsr     LDROFF
        clc
        adc     #TBNAME
        tax
        ldy     #20
        jsr     FNRPLA
        lda     #2
        jsr     FNSPC
        jsr     LDROFF
        clc
        adc     #TBPLYRS
        tax
        ldy     #5
        jsr     FNRPLA
        jsr     FNENDR
        inc     FZCIX
        jmp     LDR1
LDR9:   lda     #RHINTL
        ldx     #SHINTL&$FF
        ldy     #SHINTL>>8
        jmp     FNSROW

; LDROFF -- A = the reply offset of table FZCIX's record.
LDROFF: lda     #0
        ldx     FZCIX
        beq     LDRO2
LDRO1:  clc
        adc     #TBSTRID
        dex
        bne     LDRO1
LDRO2:  clc
        adc     #1              ; past the count byte
        rts

; LHLSET -- the bar on the selected table, or on nothing.
LHLSET: lda     #$FF
        ldx     FZCNT
        beq     LHL1
        lda     FZSEL
        clc
        adc     #RTAB0
LHL1:   sta     FZHL
        lda     #CCURSOR
        sta     FZHLC
        jmp     HLSYNC

; ---------------------------------------------------------------------------
APPVBL: jsr     SNDSTEP
; Drain the latch DFRAME filled in. Not a scan: the scan already happened
; this frame, in this bank or in whichever one was mapped when the button
; actually went down.
        lda     FZILAT
        ldx     #0
        stx     FZILAT
        sta     FZTMP

        and     #IN_RST
        beq     LAV0
        lda     #ENTABLE        ; RESET is a switch here: list them again
        bne     LAVGO           ; always
LAV0:   lda     FZTMP
        and     #IN_SEL
        beq     LAV1
        lda     #ENEDIT         ; SELECT: change the name
        sta     FZENT
        jsr     LHLOFF
        lda     #BANKNAM
        jmp     FZGOTO

LAV1:   lda     FZCNT
        beq     LAVR            ; an empty server: nothing to choose
        lda     FZTMP
        and     #IN_UP
        beq     LAV2
        lda     FZSEL
        beq     LAVR
        dec     FZSEL
        jmp     LAVRD
LAV2:   lda     FZTMP
        and     #IN_DOWN
        beq     LAV3
        lda     FZSEL
        clc
        adc     #1
        cmp     FZCNT
        bcs     LAVR
        sta     FZSEL
        jmp     LAVRD
LAV3:   lda     FZTMP
        and     #IN_FIRE
        beq     LAVR
        jmp     LJOIN
LAVR:   rts
LAVRD:  lda     #SN_CLICK
        jsr     SNDCUE
        jmp     LHLSET

LAVGO:  sta     FZENT
        lda     #BANKNET
        jmp     FZGOTO

; LHLOFF -- take the bar off: row backgrounds are the cartridge's, and the
; next screen does not want this one's.
LHLOFF: lda     #$FF
        sta     FZHL
        jmp     HLSYNC

; LJOIN -- take the highlighted table's id into the path buffer, and fetch.
; The id never enters console RAM: it goes from the reply window straight into
; the cartridge, and from there into every URL.
LJOIN:  lda     FZSEL
        sta     FZCIX
        lda     #PBTABLE
        jsr     FNWSEL
        jsr     FNWRST
        jsr     LDROFF
        clc
        adc     #TBID
        tax
        ldy     #9
        jsr     FNWRPL
        lda     #SN_SEL
        jsr     SNDCUE
        jsr     LHLOFF
        lda     #$FF            ; a joined table is a new game: mute every
        sta     FZPRVAC         ;   edge until the first reply has landed
        sta     FZPRVRL
        sta     FZPRVPC
        sta     FZPRVCL
        lda     #0
        sta     FZREQ2
        lda     #ENFETCH
        bne     LAVGO           ; always

STITLE: DB      "PICK A TABLE",0
SNONE:  DB      "NO TABLES: RESET TO LOOK AGAIN",0
SHINTL: DB      "FIRE=JOIN  SELECT=NAME  RESET=LIST",0

        INCLUDE "fzlib.inc"
        INCLUDE "sound.inc"

; The dice, which LDICE hands to the cartridge. ONE copy, in this bank: the
; cartridge keeps them, so no other bank carries them.
        INCLUDE "diceglyph.inc"
        IF      DICEEND-DICEGLY<>NGLYPH*K36GLEN
        FATAL   "diceglyph.inc is not NGLYPH glyphs"
        ENDIF

        INCLUDE "fzdisp36.inc"

        END

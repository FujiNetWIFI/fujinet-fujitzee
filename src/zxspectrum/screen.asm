; screen.asm -- the ZX Spectrum client's drawing: the cell map onto the screen.
;
; Cell n (row * 32 + column) has its attribute at 5800h + n, and its top bitmap line
; at a high byte of 40h + (row AND 18h) = 40h + (n's high byte AND 3) * 8 and a low
; byte of n's own (row AND 7) * 32 + column; each line down is the high byte plus one.
; graphics.c keeps the map: a glyph code (support/zxspectrum/mkart.py's glyphBits)
; and the attribute it is shown in, a cell each.
;
; The map and its saved copy live below the program, at 7000h-7BFFh: RAM the
; tape's BASIC loader leaves free under RAMTOP (CLEAR 32767; the BASIC stack is
; at the top, 7C00h-7FFFh is left to it), so the program and its variables fit
; above 8000h with room for the stack. Contended RAM, read once a cell: nothing.

    SECTION code_user

    PUBLIC  _zx_blit
    PUBLIC  _zx_cls
    PUBLIC  _zx_vsync
    PUBLIC  _zx_port

    PUBLIC  _zx_map
    PUBLIC  _zx_attr
    PUBLIC  _zx_map_copy
    PUBLIC  _zx_attr_copy
    PUBLIC  _zx_blit_off
    PUBLIC  _zx_blit_n
    PUBLIC  zx_no_console

    EXTERN  _glyphBits

BORDER      equ 1               ; blue, as beeper.asm keeps it

    defc    _zx_map = 7000h         ; the glyph a cell
    defc    _zx_attr = 7300h        ; the attribute it is shown in
    defc    _zx_map_copy = 7600h    ; saveScreenBuffer()'s copies
    defc    _zx_attr_copy = 7900h

; zx_blit(): zx_blit_n cells of the map from cell zx_blit_off (the caller keeps them
; on the screen: off + n <= 768, n > 0)
_zx_blit:
    ld      bc,(_zx_blit_n)
    ld      de,(_zx_blit_off)
blit_cell:
    push    bc
    ld      hl,_zx_attr
    add     hl,de
    ld      b,(hl)              ; B = the attribute
    ld      hl,_zx_map
    add     hl,de
    ld      c,(hl)              ; C = the glyph
    ld      a,d
    add     a,58h
    ld      h,a
    ld      l,e
    ld      (hl),b              ; 5800h + n
    ld      l,c
    ld      h,0
    add     hl,hl
    add     hl,hl
    add     hl,hl
    ld      bc,_glyphBits
    add     hl,bc               ; HL = the glyph's 8 bytes
    push    de
    ld      a,d
    and     3
    add     a,a
    add     a,a
    add     a,a
    or      40h
    ld      d,a                 ; DE = the cell's top line
    ld      b,8
blit_line:
    ld      a,(hl)
    ld      (de),a
    inc     hl
    inc     d
    djnz    blit_line
    pop     de
    inc     de
    pop     bc
    dec     bc
    ld      a,b
    or      c
    jr      nz,blit_cell
    ret

; zx_cls(): a blue border, and the screen cleared to blank bitmap and black
; attributes (initGraphics() then blits the map over it)
_zx_cls:
    ld      a,BORDER
    out     (0FEh),a
    ld      hl,4000h
    ld      de,4001h
    ld      bc,1AFFh
    ld      (hl),0
    ldir
    ret

; zx_vsync(): wait for the next frame's interrupt
_zx_vsync:
    ei
    halt
    ret

; z88dk's console, which nothing prints to: the Makefile redirects fputc_cons
; here, so its 64-column driver and font stay out of the program
zx_no_console:
    ret

; zx_port(port), fastcall: L = IN from the 16-bit port HL
_zx_port:
    ld      b,h
    ld      c,l
    in      l,(c)
    ld      h,0
    ret

    SECTION bss_user

_zx_blit_off:   defs 2
_zx_blit_n:     defs 2

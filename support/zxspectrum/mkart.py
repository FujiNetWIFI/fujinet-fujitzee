#!/usr/bin/env python3
"""mkart.py -- the ZX Spectrum glyphs for Fujitzee.

The art is the MS-DOS client's, as the NES and the Master System have it: the 8x8
CGA glyphs of src/msdos/charset.c, read by src/nes/mkchr.py's load_sheet(),
with the two fixes src/sms/mktiles.py makes (the highlighted dice get their
pips back, and the roll button's "cannot roll" X is the Atari's). The text is
the Namco arcade font (support/zxspectrum/namco.fnt, the 5CS Adam client's),
upper case only: Fujitzee draws case as colour, not as letters.

A Spectrum cell has one ink and one paper, so every art glyph becomes a
bitmap and an attribute, by what the glyph is:

  dice     white paper, black ink; the MS-DOS black (pips) and cyan (the kept
           dice's bands) are ink, the blue corners paper (square dice)
  lit      a die highlighted (a Fujitzee, all five kept) or the roll button
           pushed: the same bitmap on cyan paper
  rules    the board: blue paper, cyan ink; the black shadow beside each
           line drops to the paper
  other    the logo and the icons: blue paper, the glyph's commonest colour
           but black (black if it has nothing else) as the ink, and every
           colour but blue is ink

Every attribute is BRIGHT: white and cyan stay white and cyan, not grey.

Glyph codes: 20h-5Fh are the text (ASCII), the rest the art, each distinct
bitmap once; the attribute stays with the MS-DOS glyph, so a die and its lit
copy share a bitmap. graphics.c draws MS-DOS glyph g as sheetGlyph[g] in
sheetAttr[g], and text as the character's code in TEXT_ATTR or ALT_ATTR.

Also written: the dice cursor, the MS-DOS checkerboard frame one pixel
outside the die (mkchr.py's cursor_frame()), as the bitmap bytes to OR into
the cells around the die; its cyan squares are ink, its black ones paper.

Writes src/zxspectrum/charset.c and charset.h, each only when it changes.
--preview PNG draws every glyph in its colours, and --dice PNG every die and
roll button graphics.c's table draws (normal, kept, highlighted, highlighted
kept, the roll button's states and pushed), the cursor's frame round the
first; both need Pillow, which defoogi lacks: the build never asks for them.
"""

import argparse
import collections
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..'))
FONT = os.path.join(HERE, 'namco.fnt')
CHARSET_C = os.path.join(ROOT, 'src', 'zxspectrum', 'charset.c')
CHARSET_H = os.path.join(ROOT, 'src', 'zxspectrum', 'charset.h')
GRAPHICS_C = os.path.join(ROOT, 'src', 'zxspectrum', 'graphics.c')

# The NES and SMS scripts are in the tree; importing must not write bytecode.
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(ROOT, 'src', 'nes'))
sys.path.insert(0, os.path.join(ROOT, 'src', 'sms'))
from mkchr import load_sheet, cursor_frame  # noqa: E402
from mktiles import lit_dice, atari_glyph, NOROLL, NOROLL_HI  # noqa: E402

# CGA colour numbers in the sheet, and the Spectrum's
CGA_BLUE, CGA_CYAN, CGA_BLACK, CGA_WHITE = 0, 1, 2, 3
ZX_BLACK, ZX_BLUE, ZX_CYAN, ZX_WHITE = 0, 1, 5, 7
CGA_TO_ZX = {CGA_BLUE: ZX_BLUE, CGA_CYAN: ZX_CYAN, CGA_BLACK: ZX_BLACK, CGA_WHITE: ZX_WHITE}
BRIGHT = 0x40


def attr(ink, paper):
    return BRIGHT | (paper << 3) | ink


TEXT_ATTR = attr(ZX_WHITE, ZX_BLUE)
ALT_ATTR = attr(ZX_CYAN, ZX_BLUE)

# The MS-DOS glyphs graphics.c draws
DICE = (list(range(0x40, 0x4E))         # white dice, the kept dice's tabs
        + list(range(0x20, 0x2C))       # kept dice
        + list(range(0x2C, 0x31))       # the roll button
        + [NOROLL])                     # cannot roll
LIT = {}                                # lit glyph -> its die
for offset in range(0x0E):
    LIT[0xC0 + offset] = 0x40 + offset
for offset in range(0x11):
    LIT[0xA0 + offset] = 0x20 + offset
LIT[NOROLL_HI] = NOROLL
RULES = [0x4F, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x57, 0x58, 0x5A, 0x5B, 0x5F,
         0x60, 0x7C, 0x38]
OTHER = (list(range(0x39, 0x3E))        # the logo's letters
         + [0xD9, 0x1D, 0x1C, 0x0A, 0xDC, 0xBE, 0xBF, 0x3E,   # vars.h ICON_*
            0x37, 0x03, 0x04])          # the clock, the connection icon
BLANK = 0

TEXT_FIRST, TEXT_LAST = 0x20, 0x5F


def load_font():
    data = open(FONT, 'rb').read()
    if len(data) != 768:
        raise SystemExit('mkart: %s is not 96 glyphs' % FONT)
    return {code: tuple(data[(code - 0x20) * 8:(code - 0x20) * 8 + 8])
            for code in range(TEXT_FIRST, TEXT_LAST + 1)}


def bits(pixels, is_ink):
    """The 8 bitmap bytes: a pixel is ink where is_ink(its CGA colour)."""
    return tuple(sum(0x80 >> col for col, pix in enumerate(row) if is_ink(pix))
                 for row in pixels)


def convert(pixels, kind):
    """(bitmap, attribute) for one glyph, by its kind."""
    if kind == 'dice':
        return bits(pixels, lambda pix: pix in (CGA_BLACK, CGA_CYAN)), attr(ZX_BLACK, ZX_WHITE)
    if kind == 'rules':
        return bits(pixels, lambda pix: pix in (CGA_CYAN, CGA_WHITE)), attr(ZX_CYAN, ZX_BLUE)
    if kind == 'blank':
        return bits(pixels, lambda pix: False), attr(ZX_CYAN, ZX_BLUE)
    counts = collections.Counter(pix for row in pixels for pix in row if pix != CGA_BLUE)
    colours = [colour for colour, _count in counts.most_common() if colour != CGA_BLACK]
    ink = colours[0] if colours else CGA_BLACK
    return bits(pixels, lambda pix: pix != CGA_BLUE), attr(CGA_TO_ZX[ink], ZX_BLUE)


def kept(pixels, glyph_bits, attribute):
    """How many of the 64 pixels show their own colour."""
    ink, paper = attribute & 7, (attribute >> 3) & 7
    right = 0
    for row, line in zip(pixels, glyph_bits):
        for col, pix in enumerate(row):
            shown = ink if line & (0x80 >> col) else paper
            right += CGA_TO_ZX[pix] == shown
    return right


def frame_bytes():
    """The cursor frame as (column, row, line, mask), cells from the die's top
    left, its cyan squares only."""
    masks = collections.defaultdict(int)
    for (across, down), colour in cursor_frame().items():
        if colour != CGA_CYAN:
            continue
        masks[(across // 8, down // 8, down % 8)] |= 0x80 >> (across % 8)
    return sorted((col, row, line, mask) for (col, row, line), mask in masks.items())


def write_if_changed(path, text):
    try:
        if open(path).read() == text:
            return False
    except FileNotFoundError:
        pass
    with open(path, 'w') as out:
        out.write(text)
    return True


def table(ctype, name, values, per=16):
    lines = ['const %s %s[%d] = {' % (ctype, name, len(values))]
    for start in range(0, len(values), per):
        lines.append('    ' + ', '.join('0x%02X' % (val & 0xFF) for val in values[start:start + per]) + ',')
    lines.append('};')
    return '\n'.join(lines)


def preview(path, glyph_bits, sheet_glyph, sheet_attr, text_codes):
    from PIL import Image
    palette = PALETTE
    cells = [(sheet_glyph[glyph], sheet_attr[glyph]) for glyph in range(256)]
    cells += [(code, TEXT_ATTR) for code in text_codes] + [(code, ALT_ATTR) for code in text_codes]
    across = 32
    down = (len(cells) + across - 1) // across
    scale = 3
    img = Image.new('RGB', (across * 9 * scale, down * 9 * scale), (60, 60, 60))
    for index, (code, attribute) in enumerate(cells):
        ink, paper = palette[attribute & 7], palette[(attribute >> 3) & 7]
        left, top = (index % across) * 9, (index // across) * 9
        for row, line in enumerate(glyph_bits[code]):
            for col in range(8):
                colour = ink if line & (0x80 >> col) else paper
                for sub_y in range(scale):
                    for sub_x in range(scale):
                        img.putpixel(((left + col) * scale + sub_x, (top + row) * scale + sub_y), colour)
    img.save(path)


PALETTE = {0: (0, 0, 0), 1: (0, 0, 255), 5: (0, 255, 255), 7: (255, 255, 255)}


def dice_sheet(path, glyph_bits, sheet_glyph, sheet_attr, frame):
    """Every entry of graphics.c's diceChars[], drawn as the Spectrum shows it."""
    from PIL import Image
    text = open(GRAPHICS_C).read()
    body = re.search(r'diceChars\[\] = \{(.*?)\};', text, re.S).group(1)
    body = re.sub(r'/\*.*?\*/', '', body, flags=re.S)
    table = [int(val, 16) for val in re.findall(r'0x([0-9A-Fa-f]{2})', body)]
    faces = [table[start:start + 9] for start in range(0, len(table), 9)]
    # rows of the sheet: normal, kept, empty + roll + pushed, lit, lit kept
    rows = [faces[0:6], faces[6:12], faces[12:19], faces[19:25], faces[25:31]]
    scale = 3
    width = 7 * 32 + 8
    height = len(rows) * 32 + 8
    img = Image.new('RGB', (width * scale, height * scale), PALETTE[1])

    def plot(left, top, code, attribute, extra=None):
        ink, paper = PALETTE[attribute & 7], PALETTE[(attribute >> 3) & 7]
        for line in range(8):
            bits = glyph_bits[code][line] | (extra[line] if extra else 0)
            for col in range(8):
                colour = ink if bits & (0x80 >> col) else paper
                for sub_y in range(scale):
                    for sub_x in range(scale):
                        img.putpixel(((left + col) * scale + sub_x, (top + line) * scale + sub_y), colour)

    blank = sheet_glyph[BLANK]
    for row, row_faces in enumerate(rows):
        for index, face in enumerate(row_faces):
            left, top = 8 + index * 32, 8 + row * 32
            for cell, glyph in enumerate(face):
                plot(left + (cell % 3) * 8, top + (cell // 3) * 8, sheet_glyph[glyph], sheet_attr[glyph])
    # the cursor's frame round the first die: its cells around it, blank
    left, top = 8, 8
    around = collections.defaultdict(lambda: [0] * 8)
    for col, row, line, mask in frame:
        around[(col, row)][line] |= mask
    for (col, row), extra in around.items():
        if 0 <= col < 3 and 0 <= row < 3:
            continue
        plot(left + col * 8, top + row * 8, blank, sheet_attr[BLANK], extra)
    img.save(path)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--preview', metavar='PNG')
    parser.add_argument('--dice', metavar='PNG')
    parser.add_argument('--report', action='store_true', help='pixels kept, glyph by glyph')
    args = parser.parse_args()

    sheet = load_sheet()
    art = list(sheet)
    lit_dice(sheet, art)
    for glyph in (NOROLL, NOROLL_HI):
        if any(pix for row in sheet[glyph] for pix in row):
            raise SystemExit('mkart: glyph 0x%02X is no longer empty' % glyph)
    art[NOROLL] = atari_glyph(0x50)

    font = load_font()
    glyph_bits = dict(font)                     # code -> bitmap
    by_bits = {}
    for code in range(TEXT_FIRST, TEXT_LAST + 1):
        by_bits.setdefault(font[code], code)
    free = list(range(0x60, 0x100)) + list(range(0x00, 0x20))

    def code_for(bitmap):
        if bitmap not in by_bits:
            if not free:
                raise SystemExit('mkart: more than 192 art bitmaps')
            code = free.pop(0)
            by_bits[bitmap] = code
            glyph_bits[code] = bitmap
        return by_bits[bitmap]

    sheet_glyph = [0] * 256
    sheet_attr = [0] * 256
    report = []

    def add(glyph, kind):
        bitmap, attribute = convert(art[glyph], kind)
        sheet_glyph[glyph] = code_for(bitmap)
        sheet_attr[glyph] = attribute
        report.append((glyph, kind, kept(art[glyph], bitmap, attribute)))

    add(BLANK, 'blank')
    for glyph in DICE:
        add(glyph, 'dice')
    for glyph in RULES:
        add(glyph, 'rules')
    for glyph in OTHER:
        add(glyph, 'other')
    for glyph, die in LIT.items():
        sheet_glyph[glyph] = sheet_glyph[die]
        sheet_attr[glyph] = attr(ZX_BLACK, ZX_CYAN)
    drawn = set([BLANK] + DICE + RULES + OTHER + list(LIT))
    for glyph in range(256):
        if glyph not in drawn:
            sheet_glyph[glyph] = sheet_glyph[BLANK]
            sheet_attr[glyph] = sheet_attr[BLANK]

    # The logo's first cell away from the board: 0x38 without the box's border
    logo = [row[:] for row in sheet[0x38]]
    for row in logo:
        row[0:4] = [CGA_BLUE] * 4
    logo_bits, logo_attr = convert(logo, 'rules')
    logo_code = code_for(logo_bits)

    last = max(glyph_bits)
    flat = []
    for code in range(last + 1):
        flat.extend(glyph_bits.get(code, (0,) * 8))
    frame = frame_bytes()
    art_count = len([code for code in glyph_bits if code < TEXT_FIRST or code > TEXT_LAST])

    if args.report:
        total = sum(right for _glyph, _kind, right in report)
        for glyph, kind, right in report:
            if right < 64:
                print('  %02X %-5s %2d/64' % (glyph, kind, right))
        print('mkart: %.1f%% of the drawn art pixels keep their colour' % (100.0 * total / (64 * len(report))))

    source = ['/* GENERATED by support/zxspectrum/mkart.py from src/msdos/charset.c and',
              ' * support/zxspectrum/namco.fnt. Do not edit. */',
              '#ifdef BUILD_ZXSPECTRUM',
              '',
              '#include <stdint.h>',
              '#include "charset.h"',
              '',
              '/* The bitmaps, 8 bytes a code: 20h-5Fh the text, the rest the art */',
              table('uint8_t', 'glyphBits', flat),
              '',
              '/* MS-DOS glyph -> code, and the attribute it is drawn in */',
              table('uint8_t', 'sheetGlyph', sheet_glyph),
              '',
              table('uint8_t', 'sheetAttr', sheet_attr),
              '',
              '/* The dice cursor: column and row from the die\'s top left cell,',
              ' * bitmap line, the bits to OR in */',
              table('int8_t', 'cursorFrame', [val for entry in frame for val in entry], per=4),
              '',
              '#endif /* BUILD_ZXSPECTRUM */']
    header = ['/* GENERATED by support/zxspectrum/mkart.py. Do not edit. */',
              '#ifndef CHARSET_H',
              '#define CHARSET_H',
              '',
              '#include <stdint.h>',
              '',
              '#define TEXT_ATTR        0x%02X  /* white on blue */' % TEXT_ATTR,
              '#define ALT_ATTR         0x%02X  /* cyan on blue */' % ALT_ATTR,
              '#define GLYPH_LOGO_NOBAR 0x%02X  /* glyph 0x38 without the box\'s border */' % logo_code,
              '#define ATTR_LOGO_NOBAR  0x%02X' % logo_attr,
              '#define CURSOR_FRAME_BYTES %d' % len(frame),
              '',
              'extern const uint8_t glyphBits[%d];' % len(flat),
              'extern const uint8_t sheetGlyph[256];',
              'extern const uint8_t sheetAttr[256];',
              'extern const int8_t cursorFrame[%d];' % (4 * len(frame)),
              '',
              '#endif /* CHARSET_H */']
    changed = [name for name, path, text in (('charset.c', CHARSET_C, source), ('charset.h', CHARSET_H, header))
               if write_if_changed(path, '\n'.join(text) + '\n')]
    print('mkart: %d art bitmaps, codes to 0x%02X, %d bytes of bitmaps%s'
          % (art_count, last, len(flat), (' (wrote %s)' % ', '.join(changed)) if changed else ''))

    if args.preview:
        preview(args.preview, glyph_bits, sheet_glyph, sheet_attr, range(TEXT_FIRST, TEXT_LAST + 1))
        print('mkart: preview %s' % args.preview)
    if args.dice:
        dice_sheet(args.dice, glyph_bits, sheet_glyph, sheet_attr, frame)
        print('mkart: dice %s' % args.dice)


if __name__ == '__main__':
    main()

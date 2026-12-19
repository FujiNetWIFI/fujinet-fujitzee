#ifdef BUILD_ZXSPECTRUM

/*
  Graphics functionality - ZX Spectrum

  The Master System client's drawing (src/sms/graphics.c): the MS-DOS
  client's art on the Adam's 32x24 grid, the MS-DOS board shifted eight
  cells left. Here every cell is a glyph's 8 bitmap bytes and one attribute
  (one ink, one paper, BRIGHT), drawn by src/zxspectrum/screen.asm from a map
  of a glyph code and an attribute a cell; the map's copy backs
  saveScreenBuffer(). support/zxspectrum/mkart.py makes the glyphs from the
  MS-DOS sheet and the Namco font (src/zxspectrum/charset.c).

  The board ends on row 20, and the dice stand on rows 20-22 under the six
  player columns. They cover the board's bottom rule only where they stand,
  and any blue blank written to row 20 while the board is up becomes that
  rule again (in put()): clearing the dice or the roll button puts the rule
  back without anyone having to know.

  The two things the SMS does with its VDP:
    - the active player's column turns its blue paper black, as MS-DOS
      turns its blue background black: the attribute of every cell in it,
      rows 0-19 (put() and column());
    - the dice cursor, the MS-DOS checkerboard frame one pixel outside the
      die, is ORed into the bitmap of the cells around the die, and goes
      when they are drawn again. Anything drawn there while the cursor is up
      gets the frame back (blit()).
*/

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "../misc.h"
#include "charset.h"

// src/zxspectrum/screen.asm
extern uint8_t zx_map[768];
extern uint8_t zx_attr[768];
extern uint8_t zx_map_copy[768];   /* saveScreenBuffer()'s */
extern uint8_t zx_attr_copy[768];
extern uint16_t zx_blit_off, zx_blit_n;
extern void zx_blit(void);
extern void zx_cls(void);
extern void zx_vsync(void);

// src/zxspectrum/input.c and sound.c: every frame
extern void zxPollKeys(void);
extern uint8_t zxSoundFrame(void);

#define CELLS (WIDTH * HEIGHT)

/* The board's bottom rule, and the dice's top row */
#define EDGE_Y (HEIGHT - 4)

/* First interior cell of player p's score column */
#define HX(player) (SCORES_X + 6 + ((player) << 2))

#define xyoff(col, row) ((uint16_t)(row) * WIDTH + (col))

/* An attribute's paper */
#define PAPER_MASK 0x38
#define PAPER_BLUE 0x08

/* MS-DOS glyphs the drawing names */
#define G_BLANK 0x00
#define G_RULE 0x52        /* the thick rule, also the bottom one */
#define G_TEE_BOTTOM 0x58  /* a divider meeting the bottom rule */

unsigned char colorMode = 0;

/* While set, cells only go to the map; the caller blits them. */
static bool batch;

/* Set by drawBoard: row 20 is the board's bottom rule, and the logo's first
   cell carries the score-box border. */
static bool boardDrawn, savedBoardDrawn;

static int8_t highlightX = -1;
static int8_t savedHighlightX = -1;

static bool cursorActive, savedCursorActive;
static unsigned char cursorX, savedCursorX;

/* Atari-derived dice/roll-button layout: the MS-DOS client's table, whose
   glyph numbers sheetGlyph[] maps (the SMS client's, src/sms/graphics.c). */
static const unsigned char diceChars[] = {
    /* Normal (white) dice */
    0x41,0x40,0x42, 0x40,0x45,0x40, 0x43,0x40,0x44,
    0x41,0x40,0x47, 0x40,0x40,0x40, 0x48,0x40,0x44,
    0x41,0x40,0x47, 0x40,0x45,0x40, 0x48,0x40,0x44,
    0x46,0x40,0x47, 0x40,0x40,0x40, 0x48,0x40,0x49,
    0x46,0x40,0x47, 0x40,0x45,0x40, 0x48,0x40,0x49,
    0x46,0x40,0x47, 0x4A,0x40,0x4B, 0x48,0x40,0x49,

    /* Kept (selected/locked) dice */
    0x21,0x4C,0x22, 0x20,0x25,0x20, 0x23,0x4D,0x24,
    0x21,0x4C,0x27, 0x20,0x20,0x20, 0x28,0x4D,0x24,
    0x21,0x4C,0x27, 0x20,0x25,0x20, 0x28,0x4D,0x24,
    0x26,0x4C,0x27, 0x20,0x20,0x20, 0x28,0x4D,0x29,
    0x26,0x4C,0x27, 0x20,0x25,0x20, 0x28,0x4D,0x29,
    0x26,0x4C,0x27, 0x2A,0x20,0x2B, 0x28,0x4D,0x29,

    /* 13 - empty space (Roll button background) */
    0x00,0x00,0x00, 0x00,0x00,0x00, 0x00,0x00,0x00,

    /* 14 - "Roll" button: 1 roll left */
    0x41,0x40,0x42, 0x2C,0x2D,0x2E, 0x43,0x30,0x44,
    /* 15 - "Roll" button: 2 rolls left */
    0x41,0x40,0x42, 0x2C,0x2D,0x2E, 0x43,0x2F,0x44,
    /* 16 - "Roll" button: cannot roll. The Atari's X, which mkart.py puts
       in the MS-DOS sheet's empty 0xCF: MS-DOS's 0x50 is a board cross. */
    0x41,0x40,0x42, 0x2C,0x2D,0x2E, 0x43,0xCF,0x44,

    /* 17-19 - Roll button pushed (alt color) */
    0xC1,0xC0,0xC2, 0xAC,0xAD,0xAE, 0xC3,0xB0,0xC4,
    0xC1,0xC0,0xC2, 0xAC,0xAD,0xAE, 0xC3,0xAF,0xC4,
    0xC1,0xC0,0xC2, 0xAC,0xAD,0xAE, 0xC3,0xD0,0xC4,

    /* Highlighted dice (alt color) */
    0xC1,0xC0,0xC2, 0xC0,0xC5,0xC0, 0xC3,0xC0,0xC4,
    0xC1,0xC0,0xC7, 0xC0,0xC0,0xC0, 0xC8,0xC0,0xC4,
    0xC1,0xC0,0xC7, 0xC0,0xC5,0xC0, 0xC8,0xC0,0xC4,
    0xC6,0xC0,0xC7, 0xC0,0xC0,0xC0, 0xC8,0xC0,0xC9,
    0xC6,0xC0,0xC7, 0xC0,0xC5,0xC0, 0xC8,0xC0,0xC9,
    0xC6,0xC0,0xC7, 0xCA,0xC0,0xCB, 0xC8,0xC0,0xC9,

    /* Highlighted kept dice (alt color) */
    0xA1,0xCC,0xA2, 0xA0,0xA5,0xA0, 0xA3,0xCD,0xA4,
    0xA1,0xCC,0xA7, 0xA0,0xA0,0xA0, 0xA8,0xCD,0xA4,
    0xA1,0xCC,0xA7, 0xA0,0xA5,0xA0, 0xA8,0xCD,0xA4,
    0xA6,0xCC,0xA7, 0xA0,0xA0,0xA0, 0xA8,0xCD,0xA9,
    0xA6,0xCC,0xA7, 0xA0,0xA5,0xA0, 0xA8,0xCD,0xA9,
    0xA6,0xCC,0xA7, 0xAA,0xA0,0xAB, 0xA8,0xCD,0xA9
};

/* ---- The dice cursor ---- */

/* OR the frame into the bitmap of the cells around the die at cursorX */
static void drawFrame(void)
{
    static const int8_t *entry;
    static uint8_t count, col, row;
    static uint8_t *line;

    entry = cursorFrame;
    for (count = 0; count < CURSOR_FRAME_BYTES; count++, entry += 4)
    {
        col = cursorX + entry[0];
        row = EDGE_Y + entry[1];
        if (col >= WIDTH || row >= HEIGHT)
            continue;
        line = (uint8_t *)(0x4000 | ((uint16_t)(row & 0x18) << 8) | ((uint16_t)entry[2] << 8) |
                           ((row & 7) << 5) | col);
        *line |= (uint8_t)entry[3];
    }
}

/// @brief Draw a run of the map; the cursor's frame stays on top of it
static void blit(uint16_t off, uint16_t count)
{
    if (batch || off >= CELLS)
        return;
    if (count > CELLS - off)
        count = CELLS - off;
    if (count == 0)
        return;
    zx_blit_off = off;
    zx_blit_n = count;
    zx_blit();
    if (cursorActive && off + count > xyoff(0, EDGE_Y - 1))
        drawFrame();
}

/* ---- Row 20 and the active column ---- */

/*
  Row 20 of the board: the score-name box's corner in column 1, the rule, a tee
  under each player column divider (7, 11 .. 27) and the corner at 31.
*/
static uint8_t edgeGlyph(unsigned char col)
{
    if (col == 0)
        return G_BLANK;
    if (col == 1)
        return 0x57;
    if (col == WIDTH - 1)
        return 0x5A;
    if (col >= SCORES_X + 5 && ((col - (SCORES_X + 5)) & 3) == 0)
        return G_TEE_BOTTOM;
    return G_RULE;
}

/* The active column is cells HX-1 (its left divider, whose right half is
   inside the column) to HX+2, rows 0-19. MS-DOS also blackens the top half
   of the rule on row 20; a cell here has one paper, and a black cell there
   stands out beside the dice, so the column stops above it. */
static bool inColumn(unsigned char col)
{
    return highlightX >= 0 && col + 1 >= HX(highlightX) && col <= HX(highlightX) + 2;
}

/**
 * @brief put glyph code in attribute at column col, row row. Every cell goes
 * through here, so the bottom rule and the active column hold through any
 * redraw.
 */
static void put(unsigned char col, unsigned char row, uint8_t code, uint8_t attribute)
{
    static uint16_t off;
    static uint8_t edge;

    if (col >= WIDTH || row >= HEIGHT)
        return;

    if (row == EDGE_Y && boardDrawn && code == sheetGlyph[G_BLANK] &&
        (attribute & PAPER_MASK) == PAPER_BLUE)
    {
        edge = edgeGlyph(col);
        code = sheetGlyph[edge];
        attribute = sheetAttr[edge];
    }
    if (row < EDGE_Y && inColumn(col) && (attribute & PAPER_MASK) == PAPER_BLUE)
        attribute &= ~PAPER_MASK;

    off = xyoff(col, row);
    if (zx_map[off] == code && zx_attr[off] == attribute)
        return;
    zx_map[off] = code;
    zx_attr[off] = attribute;
    blit(off, 1);
}

/**
 * @brief plot MS-DOS glyph number glyph, as MS-DOS plot_glyph() with MASK_WHITE
 */
static void glyph(unsigned char col, unsigned char row, uint8_t number)
{
    put(col, row, sheetGlyph[number], sheetAttr[number]);
}

/* A run of cells is composed in the map and drawn in one go. */
static bool runBatch;

static void runBegin(void)
{
    runBatch = batch;
    batch = true;
}

static void runEnd(unsigned char col, unsigned char row, unsigned char count)
{
    batch = runBatch;
    if (col < WIDTH && row < HEIGHT)
        blit(xyoff(col, row), count);
}

static void column(int8_t player, bool turnOn)
{
    static unsigned char col, row;
    static uint16_t off;
    static uint8_t attribute;

    if (player < 0)
        return;

    for (row = 0; row < EDGE_Y; row++)
    {
        off = xyoff(HX(player) - 1, row);
        for (col = 0; col < 4; col++)
        {
            attribute = zx_attr[off + col];
            if (turnOn && (attribute & PAPER_MASK) == PAPER_BLUE)
                zx_attr[off + col] = attribute & ~PAPER_MASK;
            else if (!turnOn && (attribute & PAPER_MASK) == 0)
                zx_attr[off + col] = attribute | PAPER_BLUE;
        }
        blit(off, 4);
    }
}

void setHighlight(int8_t player, bool isThisPlayer, uint8_t flash)
{
    (void)isThisPlayer;
    (void)flash;

    if (highlightX != player)
    {
        column(highlightX, false);
        highlightX = player;
    }
    column(player, true);
}

/* ---- Dice cursor ---- */

void hideDiceCursor(unsigned char col)
{
    static unsigned char left, line;

    (void)col;
    if (!cursorActive)
        return;
    cursorActive = false;
    // The cells the frame was drawn on, from the map
    left = cursorX ? cursorX - 1 : 0;
    for (line = EDGE_Y - 1; line < HEIGHT; line++)
        blit(xyoff(left, line), cursorX + 4 - left);
}

void drawDiceCursor(unsigned char col)
{
    // The core asks for the roll button one cell left of where the Adam
    // layout puts it (ROLL_X).
    if (col == ROLL_X - 1)
        col++;
    hideDiceCursor(0);
    cursorX = col;
    cursorActive = true;
    drawFrame();
}

/* ---- Screen ---- */

uint8_t cycleNextColor()
{
    return 0;
}

void setColorMode()
{
}

// The next frame's interrupt (the ROM's, IM 1, which counts FRAMES at
// 5C78h): on a 48K with a sound on, the beeper plays up to it; the keyboard
// is read once a frame
void waitvsync()
{
    if (!zxSoundFrame())
        zx_vsync();
    zxPollKeys();
}

static void clearCells(uint16_t off, uint16_t count)
{
    memset(zx_map + off, sheetGlyph[G_BLANK], count);
    memset(zx_attr + off, sheetAttr[G_BLANK], count);
}

void initGraphics()
{
    zx_cls();
    clearCells(0, CELLS);
    blit(0, CELLS);
}

void resetGraphics()
{
}

void resetScreen(bool forBorderScreen)
{
    static unsigned char row;

    hideDiceCursor(0);
    highlightX = -1;
    boardDrawn = false;

    if (!forBorderScreen)
        clearCells(0, CELLS);
    else
    {
        // Moving between bordered screens: clear everything except the top
        // corner dice, as the Adam does. drawDie() never draws the bottom
        // pair, whose rows the status line runs through.
        for (row = 0; row < 3; row++)
            clearCells(xyoff(3, row), WIDTH - 6);
        clearCells(xyoff(0, 3), (HEIGHT - 3) * WIDTH);
    }
    blit(0, CELLS);
}

bool saveScreenBuffer()
{
    memcpy(zx_map_copy, zx_map, CELLS);
    memcpy(zx_attr_copy, zx_attr, CELLS);
    savedHighlightX = highlightX;
    savedBoardDrawn = boardDrawn;
    savedCursorActive = cursorActive;
    savedCursorX = cursorX;
    return true;
}

void restoreScreenBuffer()
{
    memcpy(zx_map, zx_map_copy, CELLS);
    memcpy(zx_attr, zx_attr_copy, CELLS);
    highlightX = savedHighlightX;
    boardDrawn = savedBoardDrawn;
    cursorActive = savedCursorActive;
    cursorX = savedCursorX;
    blit(0, CELLS);
}

/* Text: the Namco font, upper case only, at the character's own code */
static uint8_t textCode(unsigned char chr)
{
    if (chr >= 'a' && chr <= 'z')
        chr -= 32;
    if (chr < 0x20 || chr > 0x5F)
        chr = ' ';
    return chr;
}

/**
 * @brief Text, clipped at the right edge. No wrap: the shared code centres
 * some strings wider than 32 columns, which start at col = 255 - a wrap would
 * carry them onto the row below. White, as MS-DOS drawText.
 */
void drawText(unsigned char col, unsigned char row, char *text)
{
    static unsigned char chr, first;

    if (col >= WIDTH)
        col = 0;
    first = col;
    runBegin();
    while ((chr = (unsigned char)*text++) && col < WIDTH)
        put(col++, row, textCode(chr), TEXT_ATTR);
    runEnd(first, row, col - first);
}

/**
 * @brief As MS-DOS drawTextAlt: upper case is drawn white; lower case,
 * digits and punctuation cyan.
 */
void drawTextAlt(unsigned char col, unsigned char row, char *text)
{
    static unsigned char chr, first;

    if (col >= WIDTH)
        col = 0;
    first = col;
    runBegin();
    while ((chr = (unsigned char)*text++) && col < WIDTH)
        put(col++, row, textCode(chr), (chr >= 'A' && chr <= 'Z') ? TEXT_ATTR : ALT_ATTR);
    runEnd(first, row, col - first);
}

void drawChar(unsigned char col, unsigned char row, char chr, unsigned char alt)
{
    put(col, row, textCode((unsigned char)chr), alt ? ALT_ATTR : TEXT_ATTR);
}

void drawIcon(unsigned char col, unsigned char row, unsigned char icon)
{
    glyph(col, row, icon);
}

void drawBlank(unsigned char col, unsigned char row)
{
    glyph(col, row, G_BLANK);
}

void drawSpace(unsigned char col, unsigned char row, unsigned char width)
{
    static unsigned char first, count;

    first = col;
    count = width;
    runBegin();
    while (width--)
        glyph(col++, row, G_BLANK);
    runEnd(first, row, count);
}

void drawClock(unsigned char col, unsigned char row)
{
    glyph(col, row, 0x37);
}

void drawConnectionIcon(unsigned char col, unsigned char row)
{
    glyph(col, row, 0x03);
    glyph(col + 1, row, 0x04);
}

/**
 * @brief The six-cell "fujiTZEE" logo, 0x38-0x3D, starting one cell left of
 * col. Its first cell carries the score-name box's left border; away from the
 * board that border is left off, as MS-DOS erases it.
 */
void drawFujitzee(unsigned char col, unsigned char row)
{
    static unsigned char cell;

    runBegin();
    if (boardDrawn)
        glyph(col - 1, row, 0x38);
    else
        put(col - 1, row, GLYPH_LOGO_NOBAR, ATTR_LOGO_NOBAR);
    for (cell = 1; cell < 6; cell++)
        glyph(col - 1 + cell, row, 0x38 + cell);
    runEnd(col - 1, row, 6);
}

void drawLine(unsigned char col, unsigned char row, unsigned char width)
{
    static unsigned char first, count;

    first = col;
    count = width;
    runBegin();
    while (width--)
        glyph(col++, row, G_RULE);
    runEnd(first, row, count);
}

void drawBox(unsigned char col, unsigned char row, unsigned char width, unsigned char height)
{
    static unsigned char step;

    drawLine(col + 1, row, width);
    glyph(col, row, 0x51);
    glyph(col + width + 1, row, 0x55);

    for (step = 0; step < height; step++)
    {
        glyph(col, row + 1 + step, 0x7C);
        glyph(col + width + 1, row + 1 + step, 0x7C);
    }

    drawLine(col + 1, row + height + 1, width);
    glyph(col, row + height + 1, 0x57);
    glyph(col + width + 1, row + height + 1, 0x5A);
}

void drawDie(unsigned char col, unsigned char row, unsigned char face, bool isSelected, bool isHighlighted)
{
    static const unsigned char *src;
    static unsigned char line, cell;

    // Invalid index, or the bottom border-screen corners the Adam and CoCo
    // also skip: the status line at HEIGHT-1 runs under those columns.
    if (!face || face > 16 || row == HEIGHT - 3)
        return;

    src = diceChars + (face - 1) * 9;
    if (isSelected)
        src += 54;
    if (isHighlighted)
        src += (face < 14) ? 171 : 27;

    for (line = 0; line < 3; line++)
    {
        runBegin();
        for (cell = 0; cell < 3; cell++)
            glyph(col + cell, row + line, *src++);
        runEnd(col, row + line, 3);
    }
}

/*
  The MS-DOS drawBoard, shifted left SHIFT_X (10-SCORES_X) cells: the score-name
  box's left edge moves from column 9 to column 1, and the right-hand edge
  from column 39 to the last column of the 32. Its bottom rule is row 20, which the dice
  share (edgeGlyph()).
*/
#define SHIFT_X (10 - SCORES_X)

void drawBoard()
{
    static unsigned char col, row;

    batch = true;
    boardDrawn = true;

    /* Thin horizontal rules (0x54). */
    for (col = 9 - SHIFT_X; col < 40 - SHIFT_X; col++)
        glyph(col, 9, 0x54);
    for (col = 10 - SHIFT_X; col < 40 - SHIFT_X; col++)
        glyph(col, 12, 0x54);

    /* Thick horizontal rules (0x52). */
    for (col = 16 - SHIFT_X; col < 40 - SHIFT_X; col++)
        glyph(col, 0, G_RULE);
    for (col = 10 - SHIFT_X; col < 40 - SHIFT_X; col++)
        glyph(col, 2, G_RULE);

    /* Score-name box. */
    drawBox(9 - SHIFT_X, 2, 5, 17);

    /* Player column dividers; row 0 uses the upper tee. */
    for (row = 0; row < EDGE_Y; row++)
        for (col = 15 - SHIFT_X; col <= 39 - SHIFT_X; col += 4)
            glyph(col, row, row == 0 ? 0x5B : 0x7C);

    /* Crosses and tees where the rules meet the dividers. */
    glyph(9 - SHIFT_X, 9, 0x53);
    glyph(9 - SHIFT_X, 12, 0x53);
    for (col = 15 - SHIFT_X; col <= 39 - SHIFT_X; col += 4)
    {
        glyph(col, 2, 0x50);
        glyph(col, 9, 0x4F);
        glyph(col, 12, 0x4F);
    }

    /* Corners and right-hand tees. */
    glyph(15 - SHIFT_X, 0, 0x51);
    glyph(39 - SHIFT_X, 0, 0x55);
    glyph(39 - SHIFT_X, 2, 0x60);
    glyph(39 - SHIFT_X, 9, 0x5F);
    glyph(39 - SHIFT_X, 12, 0x5F);

    /* The bottom rule, row 20. */
    for (col = 0; col < WIDTH; col++)
        glyph(col, EDGE_Y, edgeGlyph(col));

    /* Score-row labels. */
    for (row = 0; row < 14; row++)
        drawTextAlt(SCORES_X, scoreY[row], scores[row]);

    drawFujitzee(SCORES_X, scoreY[14]);

    batch = false;
    blit(0, CELLS);
}

void clearBelowBoard()
{
    static unsigned char row;

    hideDiceCursor(0);
    batch = true;
    for (row = EDGE_Y; row < HEIGHT; row++)
        drawSpace(0, row, WIDTH);
    batch = false;
    blit(xyoff(0, EDGE_Y), (HEIGHT - EDGE_Y) * WIDTH);
}

#endif /* BUILD_ZXSPECTRUM */

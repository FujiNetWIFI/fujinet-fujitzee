#ifdef BUILD_OSIC1P

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <conio.h>
#include "vid.h"
#include "../platform-specific/graphics.h"
#include "../misc.h"

/*
  Fujitzee drawn with the character ROM: the board is text and rules, a die
  is pips on the 630's white tile (without one, the pips alone). Text is upper
  case; as on MS-DOS, drawTextAlt's lower case, digits and punctuation are the
  other color, cyan.

  24x24: the score names in columns 0-4, six score fields of three (6-23),
  the initials on row 1, the dice and the roll button on rows 20-22, each die
  three by three with a pip a cell.

  48x12: the same screen folded (src/osic1p/vid.c): rows 0-11 on the left
  half, the upper scores; rows 12-23 on the right, the lower scores and the
  dice. Row 12, the top of the right half, repeats row 1's initials. A cell is
  three times as tall as it is wide, so a die is a row of three cells, each one
  column of its pips as bars ('-' one, '=' two); a kept die sits a row up and
  the dice cursor is an arrow under the die.
*/

extern uint16_t port_ticks(void);

#define EDGE_Y 20 // the dice's first row, under the board

// Colors
#define K_TEXT C_PLAIN
#define K_ALT C_CYAN
#define K_CURSOR C_YELLOW
#define K_ACTIVE C_WHITE                 // the player to move's column
#define K_FLASH C_YELLOW                 // and when it's this player's turn
#define K_DIE C_INVERT                   // black pips on white
#define K_KEPT C_WHITE                   // white pips on grey
#define K_HILITE (C_CYAN | C_INVERT)     // a Fujitzee, the roll button pushed
#define K_ROLL (C_GREEN | C_INVERT)
#define K_FUJI C_RED

// Glyphs
#define G_BLANK 0x20
#define G_PIP 0xE8         // a diamond
#define G_PIP_KEPT 0x6F    // o: without a 630, a kept die's pips are rings
#define G_PIP_HILITE 0xE2  // a big ring
#define G_BAR1 0x2D        // - one pip (48x12)
#define G_BAR2 0x3D        // = two
#define G_NO_ROLL 0xBC     // X
#define G_CLOCK 0xE2
#define G_NO_LINK 0x21     // !
#define G_UP 0x10          // an arrow up: the dice cursor (48x12)
#define G_FUJI_L 0xB0      // a mountain, for the Fujitzee row
#define G_FUJI_R 0xB2

unsigned char colorMode;

static int8_t highlightX = -1, savedHighlightX = -1;
static uint8_t highlightColor = K_ACTIVE, savedHighlightColor = K_ACTIVE;
static bool boardDrawn, savedBoardDrawn;
static uint8_t cursorX = 255, savedCursorX = 255; // 255: no dice cursor

// Every cell goes through here: the player to move's column keeps its color
// through a redraw, and (48x12) row 1's fields show at the right half's top
static void put(uint8_t col, uint8_t row, uint8_t code, uint8_t color)
{
    static uint8_t left;

    if (highlightX >= 0 && color == K_TEXT && row && row < EDGE_Y)
    {
        left = SCORE_COL_X(highlightX);
        if (col >= left && col < left + 3)
            color = highlightColor;
    }
    vid_put(col, row, code, color);
#if OSI_LAYOUT == 48
    if (row == 1 && boardDrawn && col >= SCORE_COL_X(0))
        vid_put(col, 12, code, color);
#endif
}

static void fill(uint8_t col, uint8_t row, uint8_t width, uint8_t code, uint8_t color)
{
    if (highlightX >= 0 || (row == 1 && boardDrawn))
        while (width--)
            put(col++, row, code, color);
    else
        vid_fill(col, row, width, code, color);
}

static uint8_t textCell(uint8_t chr)
{
    if (chr >= 'a' && chr <= 'z')
        chr -= 'a' - 'A';
    return vid_cell(chr);
}

/* ---- The column of the player to move ---- */

static void column(int8_t player, bool turnOn)
{
    static uint8_t col, row, left, color;

    if (player < 0 || player > 5 || !vid_color_on)
        return;
    left = SCORE_COL_X(player);
    for (row = 1; row < EDGE_Y; row++)
        for (col = left; col < left + 3; col++)
        {
            color = vid_color(col, row);
            if (turnOn && color == K_TEXT)
                vid_put(col, row, vid_get(col, row), highlightColor);
            else if (!turnOn && (color == K_ACTIVE || color == K_FLASH))
                vid_put(col, row, vid_get(col, row), K_TEXT);
        }
}

void setHighlight(int8_t player, bool isThisPlayer, uint8_t flash)
{
    (void)isThisPlayer;

    column(highlightX, false);
    highlightX = player;
    highlightColor = flash ? K_FLASH : K_ACTIVE;
    column(player, true);
}

/* ---- Screen ---- */

uint8_t cycleNextColor()
{
    return 0;
}

// The color is CONFIG's: the card's saved setting, when there is a 630
void setColorMode()
{
}

void initGraphics()
{
    vid_init();
    vid_set_color(vid_color_ok);
    colorMode = vid_color_on;
}

void resetGraphics()
{
    vid_exit();
}

// The border is a die in each top corner: a pip on a tile (the bottom row is
// the status line's)
static void corners(void)
{
    vid_put(0, 0, G_PIP, K_DIE);
    vid_put(WIDTH - 1, 0, G_PIP, K_DIE);
}

void resetScreen(bool forBorderScreen)
{
    static uint8_t row;

    cursorX = 255;
    highlightX = -1;
    boardDrawn = false;
    for (row = 0; row < HEIGHT; row++)
        vid_fill(0, row, WIDTH, G_BLANK, K_TEXT);
    if (forBorderScreen)
        corners();
}

bool saveScreenBuffer()
{
    vid_save();
    savedHighlightX = highlightX;
    savedHighlightColor = highlightColor;
    savedBoardDrawn = boardDrawn;
    savedCursorX = cursorX;
    return true;
}

void restoreScreenBuffer()
{
    vid_restore();
    highlightX = savedHighlightX;
    highlightColor = savedHighlightColor;
    boardDrawn = savedBoardDrawn;
    cursorX = savedCursorX;
}

/* ---- Text and icons ---- */

void drawText(unsigned char col, unsigned char row, char *text)
{
    static uint8_t chr;

    while ((chr = (uint8_t)*text++) && col < WIDTH)
        put(col++, row, textCell(chr), K_TEXT);
}

// As MS-DOS: upper case in the text color, the rest (lower case, digits,
// punctuation) in the other. Not a space: on the 630 that is a tile, and
// the core draws blank scores this way.
void drawTextAlt(unsigned char col, unsigned char row, char *text)
{
    static uint8_t chr;

    while ((chr = (uint8_t)*text++) && col < WIDTH)
        put(col++, row, textCell(chr), ((chr >= 'A' && chr <= 'Z') || chr == ' ') ? K_TEXT : K_ALT);
}

void drawChar(unsigned char col, unsigned char row, char chr, unsigned char alt)
{
    put(col, row, textCell((uint8_t)chr), alt ? K_ALT : K_TEXT);
}

// The arrows and the block are the cursors
void drawIcon(unsigned char col, unsigned char row, unsigned char icon)
{
    put(col, row, icon, (icon == ICON_CURSOR || icon == ICON_CURSOR_BLIP || icon == ICON_CURSOR_ALT) ? K_CURSOR : K_TEXT);
}

void drawBlank(unsigned char col, unsigned char row)
{
    put(col, row, G_BLANK, K_TEXT);
}

void drawSpace(unsigned char col, unsigned char row, unsigned char width)
{
    if (col >= WIDTH)
        return;
    if (width > WIDTH - col)
        width = WIDTH - col;
    fill(col, row, width, G_BLANK, K_TEXT);
}

void drawLine(unsigned char col, unsigned char row, unsigned char width)
{
    if (col >= WIDTH)
        return;
    if (width > WIDTH - col)
        width = WIDTH - col;
    fill(col, row, width, G_RULE, K_TEXT);
}

void drawBox(unsigned char col, unsigned char row, unsigned char width, unsigned char height)
{
    static uint8_t line;

    put(col, row, G_TL, K_TEXT);
    fill(col + 1, row, width, G_TOP, K_TEXT);
    put(col + width + 1, row, G_TR, K_TEXT);
    for (line = 1; line <= height; line++)
    {
        put(col, row + line, G_LEFT, K_TEXT);
        put(col + width + 1, row + line, G_RIGHT, K_TEXT);
    }
    put(col, row + height + 1, G_BL, K_TEXT);
    fill(col + 1, row + height + 1, width, G_BOTTOM, K_TEXT);
    put(col + width + 1, row + height + 1, G_BR, K_TEXT);
}

void drawBorder()
{
}

void drawClock(unsigned char col, unsigned char row)
{
    put(col, row, G_CLOCK, K_CURSOR);
}

void drawConnectionIcon(unsigned char col, unsigned char row)
{
    put(col, row, G_NO_LINK, C_RED);
}

// The Fujitzee row's name: a mountain and TZEE
void drawFujitzee(unsigned char col, unsigned char row)
{
    put(col, row, G_FUJI_L, K_FUJI);
    put(col + 1, row, G_FUJI_R, K_FUJI);
    drawTextAlt(col + 2, row, "tzee");
}

/* ---- Dice ---- */

#if OSI_LAYOUT != 48
// The pips of each face, a bit a cell of the three by three, row by row
static const uint16_t pips[6] = {
    0x010, // . . . / . o . / . . .
    0x044, // . . o / . . . / o . .
    0x054, // . . o / . o . / o . .
    0x145, // o . o / . . . / o . o
    0x155, // o . o / . o . / o . o
    0x16D, // o . o / o . o / o . o
};

#else
// The pip columns of each face (48x12): left, middle, right
static const uint8_t bars[6][3] = {
    {G_BLANK, G_BAR1, G_BLANK},
    {G_BAR1, G_BLANK, G_BAR1},
    {G_BAR1, G_BAR1, G_BAR1},
    {G_BAR2, G_BLANK, G_BAR2},
    {G_BAR2, G_BAR1, G_BAR2},
    {G_BAR2, G_BAR2, G_BAR2},
};
#endif

// The roll button: ROLL, and the rolls left below it: - one, = two, X none
static const uint8_t rollsLeft[3] = {G_BAR1, G_BAR2, G_NO_ROLL};

static void rollButton(uint8_t col, uint8_t row, uint8_t face, bool pushed)
{
    static uint8_t color;

    color = pushed ? K_HILITE : K_ROLL;
    put(col, row, 'R', color);
    put(col + 1, row, 'O', color);
    put(col + 2, row, G_BLANK, color);
    put(col, row + 1, 'L', color);
    put(col + 1, row + 1, 'L', color);
#if OSI_LAYOUT == 48
    // Two rows: the rolls left beside the second L, the arrow's row free
    put(col + 2, row + 1, rollsLeft[face - 14], color);
#else
    put(col + 2, row + 1, G_BLANK, color);
    put(col, row + 2, G_BLANK, color);
    put(col + 1, row + 2, rollsLeft[face - 14], color);
    put(col + 2, row + 2, G_BLANK, color);
#endif
}

void drawDie(unsigned char col, unsigned char row, unsigned char face, bool isSelected, bool isHighlighted)
{
    static uint8_t color, cell, glyph, line;
    static uint16_t bits;

    if (!face || face > 16)
        return;

    // The border's dice: the top corners, a pip each (corners())
    if (row != HEIGHT - 4)
    {
        if (!row)
            vid_put(col ? WIDTH - 1 : 0, 0, G_PIP, K_DIE);
        return;
    }

    if (face == 13)
    {
        // No roll button
        for (line = 0; line < 3; line++)
            fill(col, row + line, 3, G_BLANK, K_TEXT);
        return;
    }
    if (face > 13)
    {
        rollButton(col, row, face, isHighlighted);
        return;
    }

    color = isHighlighted ? K_HILITE : isSelected ? K_KEPT : K_DIE;
#if OSI_LAYOUT == 48
    // A row of three: a kept die a row up
    fill(col, isSelected ? row + 1 : row, 3, G_BLANK, K_TEXT);
    if (!isSelected)
        row++;
    for (cell = 0; cell < 3; cell++)
    {
        glyph = bars[face - 1][cell];
        // Without a 630, a lit die (a Fujitzee) shows its bars as dots
        if (isHighlighted && !vid_color_on && glyph != G_BLANK)
            glyph = glyph == G_BAR2 ? ':' : '.';
        put(col + cell, row, glyph, color);
    }
    (void)bits;
    (void)line;
#else
    glyph = vid_color_on ? G_PIP : isHighlighted ? G_PIP_HILITE : isSelected ? G_PIP_KEPT : G_PIP;
    bits = pips[face - 1];
    for (line = 0; line < 3; line++)
        for (cell = 0; cell < 3; cell++)
        {
            put(col + cell, row + line, (bits & 0x100) ? glyph : G_BLANK, color);
            bits <<= 1;
        }
#endif
}

/* ---- The dice cursor ---- */

void hideDiceCursor(unsigned char col)
{
    (void)col;
    if (cursorX == 255)
        return;
#if OSI_LAYOUT == 48
    put(cursorX + 1, EDGE_Y + 2, G_BLANK, K_TEXT);
#else
    for (col = 0; col < 3; col++)
    {
        if (cursorX)
            put(cursorX - 1, EDGE_Y + col, G_BLANK, K_TEXT);
        put(cursorX + 3, EDGE_Y + col, G_BLANK, K_TEXT);
    }
#endif
    cursorX = 255;
}

// 48x12: an arrow under the die. 24x24: bars down both sides (the roll
// button, at the left edge, has the right one only)
void drawDiceCursor(unsigned char col)
{
    // The roll button's position is asked for one column left of it
    if (col == (uint8_t)(ROLL_X - 1))
        col = ROLL_X;
    hideDiceCursor(0);
    cursorX = col;
#if OSI_LAYOUT == 48
    put(col + 1, EDGE_Y + 2, G_UP, K_CURSOR);
#else
    for (col = 0; col < 3; col++)
    {
        if (cursorX)
            put(cursorX - 1, EDGE_Y + col, G_RIGHT, K_CURSOR);
        put(cursorX + 3, EDGE_Y + col, G_LEFT, K_CURSOR);
    }
#endif
}

/* ---- The board ---- */

void drawBoard()
{
    static uint8_t row;

    boardDrawn = true;
    fill(0, 2, WIDTH, G_RULE, K_TEXT);
    fill(0, 9, WIDTH, G_RULE, K_TEXT);
#if OSI_LAYOUT != 48
    // (48x12: the right half's top is the initials again)
    fill(0, 12, WIDTH, G_RULE, K_TEXT);
#endif
    // (Row 20, under the board, is the dice's: no rule, which would show
    // between them)

    for (row = 0; row < 14; row++)
        drawTextAlt(SCORES_X, scoreY[row], scores[row]);
    drawFujitzee(SCORES_X, scoreY[14]);
}

// Below the board, and the top row's turn text and countdown
void clearBelowBoard()
{
    static uint8_t row;

    hideDiceCursor(0);
    fill(0, TURN_Y, WIDTH, G_BLANK, K_TEXT);
    for (row = EDGE_Y; row < HEIGHT; row++)
        fill(0, row, WIDTH, G_BLANK, K_TEXT);
}

// The C1P has no vertical sync: frames are 1000/60 ms of the card's clock.
// Its keyboard is a matrix nothing scans but the program, so the wait for
// the frame looks the whole time: a tap is seen however short, and cc65's
// kbhit() keeps the key it finds for the next cgetc() (and repeats a held one
// as the ROM does).
void waitvsync()
{
    static uint16_t last;
    static uint8_t phase, len;

    len = phase == 2 ? 16 : 17;
    do
        kbhit();
    while ((uint16_t)(port_ticks() - last) < len);
    last = port_ticks();
    phase = phase == 2 ? 0 : phase + 1;
}

#endif /* BUILD_OSIC1P */

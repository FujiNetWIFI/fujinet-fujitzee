#ifdef __TRS80M4__

/*
  Graphics - TRS-80 Model 4/4P (80x24)

  src/model2/graphics.c in the 4's 2x3 block graphics (console.h). The 4 has
  no line characters, and turning its reverse video on would give up the
  blocks, so:

  - Lines are blocks: a line through a cell always fills its middle left
    block, and adds the top left block going up, the bottom left going down
    and the middle right going right. Lines meeting in a cell join.
  - Free dice are solid with the pips cut out; kept dice are dark with pips
    and a bar down each side. The roll button is a solid frame round ROLL!.
  - What the Model II shows in reverse video is "inverted" here (inv()):
    spaces become solid and blocks swap, while text stays as it is. So the
    active player's tab is a bar with the initials cut out of it, and the
    your-turn flash fills the blank cells of the column.
  - The scores that are yours to choose, and the newest score of the player
    who just moved, are in reverse on the Model II. Digits can't be, so they
    get a < beside them (the marker, see markCell()).
  - Text is in capitals, the alternate style too (as on the Model II, less
    its reverse video), so mixed-case server and table names read evenly.

  The board and dice are the Model II's; drawing goes into console.c's back
  buffer and goes to the screen at waitvsync(), when input is read, and
  before every FujiNet call.
*/

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "console.h"
#include "../platform-specific/graphics.h"

// Line directions, for line()
#define LN_U 1
#define LN_D 2
#define LN_L 4
#define LN_R 8

// The block code for a piece of line
#define LG(bits) (BLK | BLK_ML | (((bits) & LN_U) ? BLK_TL : 0) | \
                  (((bits) & LN_D) ? BLK_BL : 0) | (((bits) & LN_R) ? BLK_MR : 0))

// The board: the score name box's left border, the player column dividers
// (the first is the name box's right border), and the rules
#define NAMES_LEFT   11
#define DIV_FIRST    23
#define DIV_STEP     9
#define DIV_LAST     77
#define COL_W        8  // a player column's inside
#define RULE_TOP     0
#define RULE_HEAD    2
#define RULE_UPPER   9
#define RULE_LOWER   12
#define RULE_BOTTOM  20
#define INITIAL_ROW  1

// Where in a player column (0-7 inside it) a score ends; its marker goes
// in the cell after
#define SCORE_END    4

#define DIE_W 7
#define DIE_H 3

// The bordered screens: a die in each corner, the frame between them
#define CORNER_RIGHT (WIDTH - DIE_W)
#define CORNER_BOTTOM (HEIGHT - 1 - DIE_H)

#define DICE_Y (HEIGHT - DIE_H)

// A pip in a free die: the middle band cut out of a solid cell. In a kept
// die: the middle band alone.
#define PIP_HOLE (BLK | BLK_TL | BLK_TR | BLK_BL | BLK_BR)
#define PIP_DOT  (BLK | BLK_ML | BLK_MR)

// The kept die's sides, each in the outer half of its cell, clear of the pips
#define SIDE_L G_VLINE
#define SIDE_R G_VLINE_R

// A < pointing at a score you can choose: text, whose glyph leaves the top
// and bottom of its cell blank, so a column of them stays apart
#define MARK '<'

// An hourglass, beside the move clock
#define CLOCK (BLK | BLK_TL | BLK_TR | BLK_BL | BLK_BR)

unsigned char colorMode = 0;

// The score names, in scoreY[] order (the FUJITZEE row is drawFujitzee's)
static const char *const scoreName[14] = {
    "ONES", "TWOS", "THREES", "FOURS", "FIVES", "SIXES", "TOTAL", "BONUS",
    "SET OF 3", "SET OF 4", "FULL HOUSE", "SHORT RUN", "LONG RUN", "COUNT"};

// Pips on a 3x3 grid, bit r*3+c, shown in columns 1, 3 and 5
static const uint16_t pipMask[6] = {
    0x010, // 1: center
    0x044, // 2: top right, bottom left
    0x054, // 3
    0x145, // 4: the corners
    0x155, // 5
    0x16D, // 6: two columns of three
};

// The active player's column (-1 none), whether its scores are flashed, and
// whether the board is up at all
static int8_t tab = -1;
static bool flashed, boardShown;

// The dice cursor
static bool cursorShown;
static uint8_t cursorX;

// What saveScreenBuffer() keeps beside the screen
static int8_t savedTab;
static bool savedBoardShown, savedCursorShown;
static uint8_t savedCursorX;

/*
 * Cells
 */

static bool isBlock(uint8_t c)
{
    return (c & 0xC0) == BLK;
}

/// @brief What the Model II would show in reverse: a space solid, blocks
/// swapped, text as it is. inv(inv(c)) is c.
static uint8_t inv(uint8_t c)
{
    if (c == ' ')
        return G_FULL;
    if (!isBlock(c))
        return c;
    c ^= 0x3F;
    return c == BLK ? ' ' : c;
}

static uint8_t tabLeft(int8_t p)
{
    return DIV_FIRST + 1 + DIV_STEP * (uint8_t)p;
}

static bool inTab(uint8_t x, uint8_t y)
{
    static uint8_t l;

    if (y != INITIAL_ROW || tab < 0 || !boardShown)
        return false;
    l = tabLeft(tab);
    return x >= l && x < l + COL_W;
}

/// @brief Set a cell, inverted if it is in the active player's tab
static void cell(uint8_t x, uint8_t y, uint8_t code)
{
    put(x, y, inTab(x, y) ? inv(code) : code);
}

/// @brief Is y a row of the board that holds scores?
static bool scoreRow(uint8_t y)
{
    return boardShown && y > RULE_HEAD && y < RULE_BOTTOM && y != RULE_UPPER && y != RULE_LOWER;
}

/// @brief Where x is inside its player column (0-7), or 0xFF off them
static uint8_t colPos(uint8_t x)
{
    static uint8_t p;

    if (x <= DIV_FIRST || x >= DIV_LAST)
        return 0xFF;
    p = x - DIV_FIRST - 1;
    while (p >= DIV_STEP)
        p -= DIV_STEP;
    return p < COL_W ? p : 0xFF;
}

/// @brief Set or clear the score marker for text in cells x0-x1 of row y. A
/// marker goes up beside alternate digits that end where a score does, and
/// comes down when anything else is drawn over that score's last cell.
static void markCell(uint8_t x0, uint8_t x1, uint8_t y, bool on)
{
    static uint8_t x, c;

    if (!scoreRow(y))
        return;
    for (x = x0; x <= x1; x++)
    {
        if (colPos(x) != SCORE_END)
            continue;
        c = peek(x + 1, y);
        if (on && x == x1)
            put(x + 1, y, MARK);
        else if (c == MARK)
            put(x + 1, y, ' ');
    }
}

/// @brief Can a cell be joined by a line drawn through it?
static bool isLine(uint8_t c)
{
    return isBlock(c) && (c & BLK_ML) && !(c & (BLK_TR | BLK_BR));
}

/// @brief Draw a piece of line, joining any line already in the cell
static void line(uint8_t x, uint8_t y, uint8_t bits)
{
    static uint8_t c;

    c = peek(x, y);
    if (isLine(c))
    {
        if (c & BLK_TL)
            bits |= LN_U;
        if (c & BLK_BL)
            bits |= LN_D;
        if (c & BLK_MR)
            bits |= LN_R;
    }
    put(x, y, LG(bits));
}

/*
  Lines are drawn as a set of straight segments at once, a row at a time:
  every segment through a cell adds its directions, so corners and junctions
  come out whole. Only what was on screen before -- the frame under a box --
  is joined cell by cell.
*/
#define SEG_MAX 8

typedef struct
{
    uint8_t from, to, at; // across: x from-to on row at; down: y from-to in column at
} Seg;

static Seg acrossSeg[SEG_MAX], downSeg[SEG_MAX];
static uint8_t acrossCount, downCount;
static uint8_t rowBits[WIDTH];
static uint8_t segLeft = WIDTH - 1, segRight; // the columns the segments span

static void segSpan(uint8_t x0, uint8_t x1)
{
    if (x0 < segLeft)
        segLeft = x0;
    if (x1 > segRight)
        segRight = x1;
}

static void across(uint8_t x0, uint8_t x1, uint8_t y)
{
    if (x1 >= WIDTH)
        x1 = WIDTH - 1;
    acrossSeg[acrossCount].from = x0;
    acrossSeg[acrossCount].to = x1;
    acrossSeg[acrossCount].at = y;
    acrossCount++;
    segSpan(x0, x1);
}

static void down(uint8_t x, uint8_t y0, uint8_t y1)
{
    if (x >= WIDTH)
        return;
    downSeg[downCount].from = y0;
    downSeg[downCount].to = y1;
    downSeg[downCount].at = x;
    downCount++;
    segSpan(x, x);
}

/// @brief Draw the segments given since the last call, rows y0-y1
static void drawSegs(uint8_t y0, uint8_t y1)
{
    static uint8_t x, y, i, n;
    static Seg *g;

    n = segRight - segLeft + 1;
    for (y = y0; y <= y1; y++)
    {
        memset(rowBits + segLeft, 0, n);
        for (i = 0; i < acrossCount; i++)
        {
            g = &acrossSeg[i];
            if (g->at != y)
                continue;
            for (x = g->from; x <= g->to; x++)
            {
                if (x > g->from)
                    rowBits[x] |= LN_L;
                if (x < g->to)
                    rowBits[x] |= LN_R;
            }
        }
        for (i = 0; i < downCount; i++)
        {
            g = &downSeg[i];
            if (y < g->from || y > g->to)
                continue;
            if (y > g->from)
                rowBits[g->at] |= LN_U;
            if (y < g->to)
                rowBits[g->at] |= LN_D;
        }
        for (x = segLeft; x <= segRight; x++)
            if (rowBits[x])
                line(x, y, rowBits[x]);
    }
    acrossCount = downCount = 0;
    segLeft = WIDTH - 1;
    segRight = 0;
}

/*
 * Text
 */

/// @brief The video code for a character of plain text: capitals, and a
/// space for anything that isn't printable ASCII
static uint8_t textCode(uint8_t c)
{
    if (c >= 'a' && c <= 'z')
        return c - 32;
    if (c < 0x20 || c > 0x7E)
        return ' ';
    return c;
}

void drawText(unsigned char x, unsigned char y, char *s)
{
    static uint8_t c, x0;

    x0 = x;
    while ((c = (uint8_t)*s++) && x < WIDTH)
        cell(x++, y, textCode(c));
    if (x > x0)
        markCell(x0, x - 1, y, false);
}

void drawTextAlt(unsigned char x, unsigned char y, char *s)
{
    static uint8_t c, x0;
    static bool digits, other;

    // A valid score of 0 is drawn as spaces, and the shared code clears only
    // the valid scores above 0, so only digits (and spaces) get a marker
    x0 = x;
    digits = other = false;
    while ((c = (uint8_t)*s++) && x < WIDTH)
    {
        if (c >= '0' && c <= '9')
            digits = true;
        else if (c != ' ')
            other = true;
        cell(x++, y, textCode(c));
    }
    if (x > x0)
        markCell(x0, x - 1, y, digits && !other);
}

void drawChar(unsigned char x, unsigned char y, char c, unsigned char alt)
{
    // The alternate style is reverse video on the Model II; a lone letter
    // can't be shown that way here, so it is plain
    (void)alt;
    cell(x, y, textCode((uint8_t)c));
    markCell(x, x, y, false);
}

void drawIcon(unsigned char x, unsigned char y, unsigned char icon)
{
    cell(x, y, icon);
}

void drawBlank(unsigned char x, unsigned char y)
{
    cell(x, y, ' ');
    markCell(x, x, y, false);
}

void drawSpace(unsigned char x, unsigned char y, unsigned char w)
{
    static uint8_t x0;

    if (!w)
        return;
    x0 = x;
    while (w--)
        cell(x++, y, ' ');
    markCell(x0, x - 1, y, false);
}

void drawLine(unsigned char x, unsigned char y, unsigned char w)
{
    while (w--)
        line(x++, y, LN_L | LN_R);
}

void drawBox(unsigned char x, unsigned char y, unsigned char w, unsigned char h)
{
    static uint8_t r;

    // The in-game help clears the columns it covers but not the board's top
    // and bottom rules: make those plain there, rather than junctions
    // leading nowhere. (Hiding the help restores the whole screen.)
    if (boardShown && x == HELP_X - 1 && y == 1)
    {
        fill(HELP_CLEAR_X, RULE_TOP, HELP_CLEAR_W, LG(LN_L | LN_R));
        fill(HELP_CLEAR_X, RULE_BOTTOM, HELP_CLEAR_W, LG(LN_L | LN_R));
        put(HELP_CLEAR_X - 1, RULE_HEAD, LG(LN_U | LN_D | LN_L));
        put(HELP_CLEAR_X - 1, RULE_UPPER, LG(LN_U | LN_D | LN_L));
        put(HELP_CLEAR_X - 1, RULE_LOWER, LG(LN_U | LN_D | LN_L));
        put(DIV_LAST, RULE_HEAD, LG(LN_U | LN_D));
        put(DIV_LAST, RULE_UPPER, LG(LN_U | LN_D));
        put(DIV_LAST, RULE_LOWER, LG(LN_U | LN_D));
    }

    across(x, x + w + 1, y);
    across(x, x + w + 1, y + h + 1);
    down(x, y, y + h + 1);
    down(x + w + 1, y, y + h + 1);
    drawSegs(y, y + h + 1);
    for (r = 1; r <= h; r++)
        fill(x + 1, y + r, w, ' ');
}

void drawClock(unsigned char x, unsigned char y)
{
    cell(x, y, CLOCK);
}

void drawConnectionIcon(unsigned char x, unsigned char y)
{
    cell(x, y, G_FULL);
    cell(x + 1, y, '?');
}

void drawFujitzee(unsigned char x, unsigned char y)
{
    // On the board, the last score name; anywhere else (the help screen) it
    // stands in front of " - 5 OF A KIND" drawn at x, so it ends before it
    if (x != SCORES_X)
        x -= 3;
    drawTextAlt(x, y, "fujiTZEE");
}

/*
 * Dice
 */

/// @brief A 7x3 die (1-6), roll button (14-15 for 1-2 rolls left, 16 when
/// all the dice are kept) or blank (13)
static void dieAt(uint8_t x, uint8_t y, uint8_t s, bool isSelected, bool isHighlighted)
{
    static uint8_t r, c, code, rowPips, bit;
    static uint16_t mask;

    if (s <= 6)
        mask = pipMask[s - 1];

    for (r = 0; r < DIE_H; r++)
    {
        // This row's three pip places, in bits 1, 3 and 5 for columns 1, 3, 5
        rowPips = (uint8_t)((mask & 7) << 1);
        rowPips = (rowPips & 2) | ((rowPips & 4) << 1) | ((rowPips & 8) << 2);
        mask >>= 3;
        bit = 1;
        for (c = 0; c < DIE_W; c++, bit <<= 1)
        {
            if (s <= 6)
            {
                // Free dice are solid; kept ones dark between two bars
                if (!isSelected)
                    code = (rowPips & bit) ? PIP_HOLE : G_FULL;
                else if (rowPips & bit)
                    code = PIP_DOT;
                else if (c == 0)
                    code = SIDE_L;
                else if (c == DIE_W - 1)
                    code = SIDE_R;
                else
                    code = ' ';
            }
            else if (s == 13)
                code = ' ';
            else if (s == 16)
            {
                // Nothing left to roll: ROLL! between thin rules
                if (r == 1)
                    code = (uint8_t)" ROLL! "[c];
                else
                    code = LG(LN_L | LN_R);
            }
            else if (r == 1)
            {
                // A solid frame round ROLL!
                if (c == 0 || c == DIE_W - 1)
                    code = G_FULL;
                else
                    code = (uint8_t)" ROLL! "[c];
            }
            else if (r == 2 && ((s == 14 && c == 3) || (s == 15 && (c == 2 || c == 4))))
                code = PIP_HOLE; // one for each roll left
            else
                code = G_FULL;

            if (isHighlighted)
                code = inv(code);
            cell(x + c, y + r, code);
        }
    }
}

/// @brief The frame between the bordered screens' corner dice
static void drawFrameLines(void)
{
    across(DIE_W, CORNER_RIGHT - 1, 0);
    across(DIE_W, CORNER_RIGHT - 1, CORNER_BOTTOM + DIE_H - 1);
    down(0, DIE_H, CORNER_BOTTOM - 1);
    down(WIDTH - 1, DIE_H, CORNER_BOTTOM - 1);
    drawSegs(0, CORNER_BOTTOM + DIE_H - 1);
}

/// @brief The bordered screens' corner dice and the frame between them
static void drawFrame(void)
{
    dieAt(0, 0, 1, 0, 0);
    dieAt(CORNER_RIGHT, 0, 2, 0, 0);
    dieAt(0, CORNER_BOTTOM, 3, 0, 0);
    dieAt(CORNER_RIGHT, CORNER_BOTTOM, 4, 0, 0);
    drawFrameLines();
}

void drawBorder()
{
    drawFrame();
}

void drawDie(unsigned char x, unsigned char y, unsigned char s, bool isSelected, bool isHighlighted)
{
    // The shared code's flash loop passes the string terminator after the
    // fifth die
    if (!s || s > 16)
        return;

    // The bordered screens' 3x3 corner dice (at WIDTH-3 and HEIGHT-3) are
    // 7x3 here, the bottom ones above the status line, with a frame between
    // them (drawn with the first, the top left one)
    if ((x == 0 || x == WIDTH - 3) && (y == 0 || y == HEIGHT - 3))
    {
        dieAt(x ? CORNER_RIGHT : 0, y ? CORNER_BOTTOM : 0, s, 0, 0);
        if (!x && !y)
            drawFrameLines();
        return;
    }

    if (y == HEIGHT - 4)
        y = DICE_Y;
    dieAt(x, y, s, isSelected, isHighlighted);
}

static void cursorCells(uint8_t x, uint8_t top, uint8_t mid, uint8_t bottom)
{
    static uint8_t y;

    y = DICE_Y;
    put(x - 1, y, top);
    put(x - 1, y + 1, mid);
    put(x - 1, y + 2, bottom);
}

void drawDiceCursor(unsigned char x)
{
    hideDiceCursor(x);

    // [ ] in the gap columns either side of the die, each in the half of its
    // cell away from the die
    cursorCells(x, G_VLINE | BLK_TR, G_VLINE, G_VLINE | BLK_BR);
    cursorCells(x + DIE_W + 1, G_VLINE_R | BLK_TL, G_VLINE_R, G_VLINE_R | BLK_BL);
    cursorX = x;
    cursorShown = true;
}

void hideDiceCursor(unsigned char x)
{
    // Where it was drawn, whatever the shared code asks
    (void)x;
    if (!cursorShown)
        return;
    cursorCells(cursorX, ' ', ' ', ' ');
    cursorCells(cursorX + DIE_W + 1, ' ', ' ', ' ');
    cursorShown = false;
}

/*
 * Board
 */

/// @brief Turn the active player's tab on or off (either way, inv())
static void paintTab(int8_t p)
{
    static uint8_t x, l;

    l = tabLeft(p);
    for (x = l; x < l + COL_W; x++)
        put(x, INITIAL_ROW, inv(peek(x, INITIAL_ROW)));
}

/// @brief Invert (or put back) a player's score column
static void flashColumn(int8_t p)
{
    static uint8_t x, y, l;

    l = tabLeft(p);
    for (y = RULE_HEAD + 1; y < RULE_BOTTOM; y++)
    {
        if (y == RULE_UPPER || y == RULE_LOWER)
            continue;
        for (x = l; x < l + COL_W; x++)
            put(x, y, inv(peek(x, y)));
    }
}

void drawBoard()
{
    static uint8_t x, i;

    // The rules across, the name box and dividers down through them, and a
    // rule under the round, over the players
    across(DIV_FIRST, DIV_LAST, RULE_TOP);
    across(NAMES_LEFT, DIV_LAST, RULE_HEAD);
    across(NAMES_LEFT, DIV_LAST, RULE_UPPER);
    across(NAMES_LEFT, DIV_LAST, RULE_LOWER);
    across(NAMES_LEFT, DIV_LAST, RULE_BOTTOM);
    across(0, 9, 5);
    down(NAMES_LEFT, RULE_HEAD, RULE_BOTTOM);
    for (x = DIV_FIRST; x <= DIV_LAST; x += DIV_STEP)
        down(x, RULE_TOP, RULE_BOTTOM);
    drawSegs(RULE_TOP, RULE_BOTTOM);

    for (i = 0; i < 14; i++)
        drawText(SCORES_X, scoreY[i], (char *)scoreName[i]);
    drawFujitzee(SCORES_X, scoreY[14]);

    boardShown = true;
    if (tab >= 0)
        paintTab(tab);
}

void setHighlight(int8_t player, bool isThisPlayer, uint8_t flash)
{
    (void)isThisPlayer;

    if (flashed)
    {
        flashColumn(tab);
        flashed = false;
    }

    // Six columns on the board
    if (player > 5)
        player = -1;

    if (player != tab)
    {
        if (tab >= 0 && boardShown)
            paintTab(tab);
        tab = player;
        if (tab >= 0 && boardShown)
            paintTab(tab);
    }

    // Your turn: the whole column, for a moment
    if (flash == 2 && tab >= 0 && boardShown)
    {
        flashColumn(tab);
        flashed = true;
    }
}

void clearBelowBoard()
{
    blankRows(DICE_Y, DIE_H);
    cursorShown = false;
}

/*
 * Screen
 */

void resetScreen(bool forBorderScreen)
{
    blankRows(0, HEIGHT);
    tab = -1;
    flashed = boardShown = cursorShown = false;

    if (forBorderScreen)
        drawFrame();
}

bool saveScreenBuffer()
{
    // The tab is in the screen; a flash is always over by the time the
    // shared code saves it
    termSave();
    savedTab = tab;
    savedBoardShown = boardShown;
    savedCursorShown = cursorShown;
    savedCursorX = cursorX;
    return true;
}

void restoreScreenBuffer()
{
    termRestore();
    tab = savedTab;
    boardShown = savedBoardShown;
    cursorShown = savedCursorShown;
    cursorX = savedCursorX;
    flashed = false;
}

void initGraphics()
{
    termInit();
    resetScreen(false);
}

void resetGraphics()
{
    termExit();
}

uint8_t cycleNextColor()
{
    return 0;
}

void setColorMode()
{
}

#endif /* __TRS80M4__ */

#ifdef BUILD_OSIC1P

#include <string.h>
#include <conio.h>
#include "vid.h"

#define VRAM     ((volatile uint8_t *)0xD000)
#define COLORRAM ((volatile uint8_t *)0xD400)
#define VCTRL    (*(volatile uint8_t *)0xD800)

// The layout bit and 630 color bit of $D800, which can't be read back
#define VCTRL_48  0x01
#define VCTRL_CLR 0x02

// The program draws a 24x24 screen. 48x12 shows it folded: rows 0-11 on the
// left half, rows 12-23 on the right, so a row is 24 cells in a row either way
#if OSI_LAYOUT == 48
#define FIRST  0x8B // the first visible cell of video RAM
#define STRIDE 64   // and the distance between rows
#define FOLD   12   // the first row on the right half
#define LAYOUT_BITS VCTRL_48
#else
#define FIRST  0x85
#define STRIDE 32
#define FOLD   HEIGHT
#define LAYOUT_BITS 0
#endif

#define CELLS ((unsigned)WIDTH * HEIGHT)

// The card's CONTROL register and the answer to its INFO command, which the
// card's CONFIG reads too: 'C' '1', then four settings, the last the
// screen preferences. The pipe's reads are the lib's.
#define PIPE_CONTROL (*(volatile uint8_t *)0xC201)
#define CTL_FLUSH    0x08
#define CTL_INFO     0x60
#define INFO_LEN     6
#define INFO_WAIT_MS 300
#define PREF_COLOR   0x02

extern int port_getc_timeout(uint16_t timeout);

bool vid_board, vid_color_on, vid_color_ok;

// Drawing goes straight to video RAM (and color RAM): it is read back from
// there too, so there is no copy of the screen but the one put aside
static uint8_t vsave[CELLS]; // a screen put aside (the menu over the board)
static uint8_t csave[CELLS];
static uint16_t row_cell[HEIGHT]; // where a row starts in video RAM
static uint16_t row_save[HEIGHT]; // and in the save buffers (cc65 multiplies in a call)
static bool card_wants_color;

// Color RAM keeps only 4 bits on a 630 board; nothing else is there
static bool probe_630(void)
{
  static uint8_t old, low, high;

  old = COLORRAM[0];
  COLORRAM[0] = 0x05;
  low = COLORRAM[0] & 0x0F;
  COLORRAM[0] = 0x0A;
  high = COLORRAM[0] & 0x0F;
  COLORRAM[0] = old;
  return low == 0x05 && high == 0x0A;
}

// What the card's CONFIG saved for color; true when no card answers
static bool card_color_pref(void)
{
  static uint8_t info[INFO_LEN], idx;
  static int got;

  PIPE_CONTROL = CTL_FLUSH;
  PIPE_CONTROL = CTL_INFO;
  for (idx = 0; idx < INFO_LEN; idx++)
  {
    got = port_getc_timeout(INFO_WAIT_MS);
    if (got < 0)
      return true;
    info[idx] = (uint8_t)got;
  }
  if (info[0] != 'C' || info[1] != '1')
    return true;
  return (info[5] & PREF_COLOR) != 0;
}

void vid_init(void)
{
  static uint8_t row;

  for (row = 0; row < HEIGHT; row++)
  {
    if (row < FOLD)
      row_cell[row] = FIRST + (uint16_t)row * STRIDE;
    else
      row_cell[row] = FIRST + (uint16_t)(row - FOLD) * STRIDE + WIDTH;
    row_save[row] = (uint16_t)row * WIDTH;
  }

  vid_board = probe_630();
  card_wants_color = vid_board && card_color_pref();
  vid_color_ok = card_wants_color;
  vid_color_on = false;
  VCTRL = LAYOUT_BITS;
  memset((void *)VRAM, ' ', 0x400);
}

void vid_exit(void)
{
  VCTRL = 0;
}

void vid_set_color(bool enable)
{
  enable = enable && card_wants_color;
  if (enable == vid_color_on)
    return;
  vid_color_on = enable;
  if (enable)
    memset((void *)COLORRAM, C_PLAIN, 0x400);
  VCTRL = LAYOUT_BITS | (enable ? VCTRL_CLR : 0);
}

void vid_save(void)
{
  static uint8_t row;

  for (row = 0; row < HEIGHT; row++)
  {
    memcpy(vsave + row_save[row], (void *)(VRAM + row_cell[row]), WIDTH);
    if (vid_color_on)
      memcpy(csave + row_save[row], (void *)(COLORRAM + row_cell[row]), WIDTH);
  }
}

void vid_restore(void)
{
  static uint8_t row;

  for (row = 0; row < HEIGHT; row++)
  {
    memcpy((void *)(VRAM + row_cell[row]), vsave + row_save[row], WIDTH);
    if (vid_color_on)
      memcpy((void *)(COLORRAM + row_cell[row]), csave + row_save[row], WIDTH);
  }
}

void vid_put(uint8_t col, uint8_t row, uint8_t code, uint8_t color)
{
  static uint16_t cell;
  static uint8_t since_scan;

  // A board redrawn cell by cell takes longer than a quick tap of a key, and
  // only the program sees the keyboard: look every so many cells (cc65's
  // kbhit() keeps the key for the next cgetc())
  if (++since_scan == 16)
  {
    since_scan = 0;
    kbhit();
  }
  if (col >= WIDTH || row >= HEIGHT)
    return;
  cell = row_cell[row] + col;
  VRAM[cell] = code;
  if (vid_color_on)
    COLORRAM[cell] = color;
}

// A run of one glyph is a memset
void vid_fill(uint8_t col, uint8_t row, uint8_t width, uint8_t code, uint8_t color)
{
  static uint16_t cell;

  kbhit();
  if (col >= WIDTH || row >= HEIGHT)
    return;
  if (width > WIDTH - col)
    width = WIDTH - col;
  cell = row_cell[row] + col;
  memset((void *)(VRAM + cell), code, width);
  if (vid_color_on)
    memset((void *)(COLORRAM + cell), color, width);
}

// The character set has a few ASCII codes it draws as something else
uint8_t vid_cell(uint8_t code)
{
  switch (code)
  {
  case '{':
    return '(';
  case '}':
    return ')';
  case '~':
    return '-';
  case '`':
    return '\'';
  case '|':
    return '!';
  }
  if (code < 0x20)
    return ' ';
  return code > 0x7E ? '?' : code;
}

uint8_t vid_get(uint8_t col, uint8_t row)
{
  if (col >= WIDTH || row >= HEIGHT)
    return ' ';
  return VRAM[row_cell[row] + col];
}

// Color RAM keeps the low nibble
uint8_t vid_color(uint8_t col, uint8_t row)
{
  if (col >= WIDTH || row >= HEIGHT || !vid_color_on)
    return C_PLAIN;
  return COLORRAM[row_cell[row] + col] & 0x0F;
}

#endif /* BUILD_OSIC1P */

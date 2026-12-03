#ifdef __TRS80M4__

#ifndef KEYMAP_H
#define KEYMAP_H

/*
  TRS-80 Model 4/4P under LS-DOS 6.3: 80x24, drawn in the 4's 2x3 block
  graphics (src/model4/console.h). Its character set has no line characters
  and its reverse video would turn the block graphics off, so lines, dice and
  highlights are made of blocks (src/model4/graphics.c).

  The board is the Model II's (src/model2/vars.h), which is the H89's with
  one row fewer: the score names in a box at columns 11-23, six player
  columns eight wide between dividers at 23, 32, ... 77, and 7x3 dice in
  rows 21-23 below the board's bottom rule, beside the status text.

  Every macro is parenthesized and free of comparisons: sccz80 drops the 0/1
  of a > that feeds arithmetic.
*/

#define WIDTH 80
#define HEIGHT 24

#define ROLL_SOUND_MOD 4
#define ROLL_FRAMES 5
#define BOTTOM_HEIGHT 3
#define SCORES_X 12
#define GAMEOVER_PROMPT_Y (HEIGHT-2)
#define ROLL_X 24
#define TIMER_X 13
#define TIMER_NUM_OFFSET_X 0
#define TIMER_NUM_OFFSET_Y 0

// Board layout hooks (src/gamelogic.c)
#define SCORE_COL_X(i)   (26+9*(i))
#define INITIAL_X(i)     (SCORE_COL_X((i)-1)+1)
#define DIE_X(i)         (33+9*(i))
#define DICE_CURSOR_X(p) (24+9*(p))
#define KEPT_DIE_X(p)    DICE_CURSOR_X(p)

#define HELP_X           46
#define HELP_CLEAR_X     33
#define HELP_CLEAR_W     44

#define HELP_LEFT        ((WIDTH-40)/2)

// The table list keeps the shared styles: the selected table in capitals
// (drawText), the others as the server spells them (drawTextAlt)

#define QUERY_SUFFIX ""

#define ESCAPE "BREAK"
#define ESC "BREAK"
#define TRIGGER_TEXT "SPACE"
// The in-game menu's box holds 17 characters: "BREAK: keep playing" won't fit
#define MENU_ESC_TEXT "BREAK: play on"

// Icons: video codes (src/model4/console.h). 80h-BFh are the 2x3 block
// graphics, 80h plus a bit per block: 01 top left, 02 top right, 04 and 08
// the middle, 10 and 20 the bottom.
#define ICON_TEXT_CURSOR  0xBF // solid block
#define ICON_MARK         '>'
#define ICON_MARK_ALT     ' '  // (blinks)
#define ICON_PLAYER       '*'
#define ICON_SPEC         '#'
#define ICON_CURSOR       '>'
#define ICON_CURSOR_ALT   0x99 // a block >: top left, middle right, bottom left
#define ICON_CURSOR_BLIP  ' '  // (blinks)

// LS-DOS @KBD codes. Left is also backspace (08h), right also tab (09h).
// F1 and F2 are spare up and down keys; SHIFT+Up (1Bh) is ESC, BREAK is
// KEY_ESCAPE_ALT. The left and right _2 codes are unreachable placeholders.
#define KEY_LEFT_ARROW      0x08
#define KEY_LEFT_ARROW_2    0xF1
#define KEY_LEFT_ARROW_3    0x2C // ,

#define KEY_RIGHT_ARROW     0x09
#define KEY_RIGHT_ARROW_2   0xF2
#define KEY_RIGHT_ARROW_3   0x2E // .

#define KEY_UP_ARROW        0x0B
#define KEY_UP_ARROW_2      0x81 // F1
#define KEY_UP_ARROW_3      0x2D // -

#define KEY_DOWN_ARROW      0x0A
#define KEY_DOWN_ARROW_2    0x82 // F2
#define KEY_DOWN_ARROW_3    0x3D // =

#define KEY_RETURN       0x0D
#define KEY_ESCAPE       0x1B // SHIFT+Up
#define KEY_ESCAPE_ALT   0x80 // BREAK
#define KEY_SPACEBAR     0x20
#define KEY_BACKSPACE    0x08

#define JOY_UP(v)    ((v) & 0)
#define JOY_DOWN(v)  ((v) & 0)
#define JOY_LEFT(v)  ((v) & 0)
#define JOY_RIGHT(v) ((v) & 0)
#define JOY_BTN_1(v) ((v) & 0)
#define JOY_BTN_2(v) ((v) & 0)

#endif /* KEYMAP_H */

#endif /* __TRS80M4__ */

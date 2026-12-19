#ifdef BUILD_ZXSPECTRUM

#ifndef KEYMAP_H
#define KEYMAP_H

// Screen dimensions and layout for platform. The Spectrum's 32x24 cells, the
// Adam's grid, so the layout constants are the Adam's and the Master
// System's: the board ends on row 20 and the dice sit on rows 20-22 under the
// six player columns. The art is the MS-DOS client's, on the MS-DOS board
// shifted eight cells left, as the SMS draws it (src/zxspectrum/graphics.c).
#define WIDTH 32
#define HEIGHT 24

#define ROLL_SOUND_MOD 1 // How often to play roll sound
#define ROLL_FRAMES 11   // How many roll frames to play
#define BOTTOM_HEIGHT 3  // How high the bottom panel is
#define SCORES_X 2       // X start of scoreboard
#define GAMEOVER_PROMPT_Y HEIGHT-2
// The Adam's WIDTH-24: the roll button lands under the first player column,
// with the dice (WIDTH-20+4*i) under the other five.
#define ROLL_X WIDTH-24
#define TIMER_X 5
#define TIMER_NUM_OFFSET_X 2
#define TIMER_NUM_OFFSET_Y 1

#define QUERY_SUFFIX "" // Z80 is little endian - no &be=1 needed

// Icons - MS-DOS charset glyph numbers, as on the SMS; graphics.c maps them
// through sheetGlyph[] (src/zxspectrum/charset.c, made by
// support/zxspectrum/mkart.py)
#define ICON_TEXT_CURSOR  0xD9
#define ICON_MARK         0x1D
#define ICON_MARK_ALT     0x1C
#define ICON_PLAYER       0x0A
#define ICON_SPEC         0xDC
#define ICON_CURSOR       0xBE
#define ICON_CURSOR_ALT   0xBF
#define ICON_CURSOR_BLIP  0x3E

/**
 * Key codes from src/zxspectrum/input.c: letters and digits as themselves,
 * CAPS SHIFT with 5-8 the Spectrum's own arrow codes, with 0 DELETE, with 1
 * EDIT and with SPACE BREAK. The digits 5-8 alone move too (the cursor
 * joystick's keys), and SYMBOL SHIFT's , . - = as on the Adam; the name
 * screen still types the digits, as it checks only KEY_LEFT_ARROW.
 */

#define KEY_LEFT_ARROW      0x08 // CAPS SHIFT 5
#define KEY_LEFT_ARROW_2    '5'
#define KEY_LEFT_ARROW_3    ','

#define KEY_RIGHT_ARROW     0x09 // CAPS SHIFT 8
#define KEY_RIGHT_ARROW_2   '8'
#define KEY_RIGHT_ARROW_3   '.'

#define KEY_UP_ARROW        0x0B // CAPS SHIFT 7
#define KEY_UP_ARROW_2      '7'
#define KEY_UP_ARROW_3      '-'

#define KEY_DOWN_ARROW      0x0A // CAPS SHIFT 6
#define KEY_DOWN_ARROW_2    '6'
#define KEY_DOWN_ARROW_3    '='

#define KEY_RETURN       0x0D

#define KEY_ESCAPE       0x1B // BREAK: CAPS SHIFT SPACE
#define KEY_ESCAPE_ALT   0x07 // EDIT: CAPS SHIFT 1

#define KEY_SPACEBAR     0x20
#define KEY_BACKSPACE    0x0C // DELETE: CAPS SHIFT 0

#define ESCAPE "BREAK"
#define ESC "BREAK"
// "BREAK: keep playing" is a cell wider than the menu's box; the 5200's way
#define MENU_ESC_TEXT "BREAK:keep playing"
#define TRIGGER_TEXT "ENTER/FIRE"

/* readJoystick(): the Kempston's own bits, 000FUDLR */
#define JOY_UP(value) ((value) & 8)
#define JOY_DOWN(value) ((value) & 4)
#define JOY_LEFT(value) ((value) & 2)
#define JOY_RIGHT(value) ((value) & 1)
#define JOY_BTN_1(value) ((value) & 16)
#define JOY_BTN_2(value) ((value) & 32) /* none on a Kempston */

#endif /* KEYMAP_H */

#endif /* BUILD_ZXSPECTRUM */

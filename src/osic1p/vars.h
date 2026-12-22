#ifdef BUILD_OSIC1P

#ifndef KEYMAP_H
#define KEYMAP_H

// The Ohio Scientific Challenger 1P (and Superboard II) with the FujiNet card.
// One source, two programs: OSI_LAYOUT picks the screen the 600 board is set
// to, and both draw the same 24x24 screen:
//
//   24  the stock 24x24 screen (32-byte rows). Also what the Briel Superboard
//       III's 32x28 screen runs.
//   48  the C1P Series 2's 64x16 screen, of which 48x12 shows: the 24x24
//       screen folded in two, rows 0-11 on the left half and rows 12-23 on
//       the right (src/osic1p/vid.c). The screens keep their breaks at row 12:
//       the board's upper scores on the left, the lower ones and the dice on
//       the right. A cell there is three times as tall as it is wide, so a die
//       is one row of three cells (src/osic1p/graphics.c).
//
// The character set is a ROM of 256 glyphs, nothing to redefine: it has lower
// case, line pieces, a diamond for the pips. A 630 color board, when there is
// one, colors each cell, and has inverse video: the dice are white tiles.
#ifndef OSI_LAYOUT
#define OSI_LAYOUT 24
#endif

#define WIDTH 24
#define HEIGHT 24

#define ROLL_SOUND_MOD 1 // How often to play roll sound
#define ROLL_FRAMES 11   // How many roll frames to play
#define BOTTOM_HEIGHT 3  // How high the bottom panel is
#define SCORES_X 0       // X start of scoreboard
#define GAMEOVER_PROMPT_Y HEIGHT-2 // wraps onto the last row
#define QUERY_SUFFIX ""  // 6502 is little endian - no &be=1 needed

// The board: score names in columns 0-4, then six score fields three wide,
// touching (6, 9 .. 21), each player's initial over the middle of theirs and
// the turn mark over its left cell. The roll button and the five dice are the
// default's at this width: columns 0, 4 .. 20, rows 20-22.
#define SCORE_COL_X(player) (6+(player)*3)
#define INITIAL_X(player)   (4+(player)*3)
#define ROLL_X           (WIDTH-24)
// "1/13" left of the first field
#define ROUND_X 2
// One line on the top row: "your turn", "waiting on NAME", and the countdown
// at its right end
#define TURN_ONE_LINE
#define TURN_X 0
#define TURN_Y 0
#define TIMER_X 21
#define TIMER_Y 0
#define TIMER_NUM_OFFSET_X 3
#define TIMER_NUM_OFFSET_Y 0
// The final totals touch at three digits: every other one goes a row up, onto
// the rule between the board and the dice (gone with the dice)
#define SCORE_ROW(player,row) (scoreY[row] - ((row) == 15 && ((player) & 1)))
// The game over's "press RETURN to continue" goes on the top row; the winner
// takes the bottom two
#define GAMEOVER_STATUS_Y 0
// The in-game help covers the other players' columns, 14 wide
#define HELP_CLEAR_X 9
#define HELP_CLEAR_W 15

// 24 columns: narrower texts, and long ones wrap onto the next row
#define NARROW_SCREEN
#define HELP_NARROW
#define WRAP_WIDE_TEXT
#define TABLE_W 22
#define LOBBY_MARK_X 0
#define TABLE_REFRESH_TEXT " refreshing game list.. "
#define LOBBY_STATUS_TEXT "Refresh Help Plyrs Quit"
#define NAME_BOX_ROW 9
#define MENU_Y 2

#define ESCAPE "ESC"
#define ESC "ESC"
#define TRIGGER_TEXT "RETURN"

// Glyphs of the character ROM
#define ICON_TEXT_CURSOR  0xA1 // a solid cell
#define ICON_MARK         0x12 // an arrow
#define ICON_MARK_ALT     0x3E // >
#define ICON_PLAYER       0xF0 // a little man
#define ICON_SPEC         0xF0
#define ICON_CURSOR       0x12
#define ICON_CURSOR_ALT   0xA1
#define ICON_CURSOR_BLIP  0x3E

// The keyboard has no arrows: , and . go sideways, U and D up and down (- and
// = also). The unused codes are placeholders -- readCommonInput() switches on
// all twelve. The name prompt takes , as RUB OUT, as it does the left arrow.
#define KEY_LEFT_ARROW      ','
#define KEY_LEFT_ARROW_2    '<'
#define KEY_LEFT_ARROW_3    0xF1

#define KEY_RIGHT_ARROW     '.'
#define KEY_RIGHT_ARROW_2   '>'
#define KEY_RIGHT_ARROW_3   0xF2

#define KEY_UP_ARROW        'U'
#define KEY_UP_ARROW_2      'u'
#define KEY_UP_ARROW_3      '-'

#define KEY_DOWN_ARROW      'D'
#define KEY_DOWN_ARROW_2    'd'
#define KEY_DOWN_ARROW_3    '='

#define KEY_RETURN       0x0D
#define KEY_ESCAPE       0x1B
#define KEY_ESCAPE_ALT   0x03 // CTRL-C
#define KEY_SPACEBAR     0x20
#define KEY_BACKSPACE    0x5F // RUB OUT

// Keyboard only: readJoystick() always returns 0. cc65's <joystick.h> has no
// masks for the C1P: its macros are replaced, after it (whichever comes first)
#include <joystick.h>
#undef JOY_UP
#undef JOY_DOWN
#undef JOY_LEFT
#undef JOY_RIGHT
#undef JOY_BTN_1
#undef JOY_BTN_2
#define JOY_UP(joy) ((joy) & 1)
#define JOY_DOWN(joy) ((joy) & 2)
#define JOY_LEFT(joy) ((joy) & 4)
#define JOY_RIGHT(joy) ((joy) & 8)
#define JOY_BTN_1(joy) ((joy) & 0)
#define JOY_BTN_2(joy) ((joy) & 0)

#endif /* KEYMAP_H */

#endif /* BUILD_OSIC1P */

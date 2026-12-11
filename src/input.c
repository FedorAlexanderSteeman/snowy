/*
 * input.c - read the CoCo keyboard matrix directly, without Basic.
 *
 * The keyboard is a grid of 8 columns by 7 rows. To test a key: pull ONE column low by writing to
 * $FF02, then read the rows from $FF00. A pressed key connects its column to its row, so that
 * row bit reads as 0 (0 = pressed).
 *
 * CoCo matrix (row = bit of $FF00, column = bit of $FF02):
 *      row PA3:  X  Y  Z  Up Down Left Right Space   <- columns PB0..PB7
 * So Up is column 3, Left is column 5 and Right is column 6, all on row 3.
 * (The Dragon wires these keys to a different row; the CoCo layout is used here.)
 */
#include "input.h"

#define PIA0_DATA_A (*(unsigned char *)0xFF00)   /* rows in */
#define PIA0_DATA_B (*(unsigned char *)0xFF02)   /* columns out */

#define ROW3_MASK   0x08          /* bit 3 of $FF00 */
#define COL3_LOW    0xF7          /* %11110111: only column 3 pulled low */
#define COL5_LOW    0xDF          /* %11011111: only column 5 pulled low */
#define COL6_LOW    0xBF          /* %10111111: only column 6 pulled low */
#define NO_COLUMN   0xFF

Input input;

/* Is the key on row 3 in the column selected by 'column_low' held down? */
static unsigned char key_down(unsigned char column_low)
{
    unsigned char pressed;

    PIA0_DATA_B = column_low;                     /* select the column */
    pressed = (PIA0_DATA_A & ROW3_MASK) == 0;     /* row bit low = key down */
    PIA0_DATA_B = NO_COLUMN;                      /* deselect again */
    return pressed;
}

void input_update(void)
{
    input.left  = key_down(COL5_LOW);
    input.right = key_down(COL6_LOW);
    input.up    = key_down(COL3_LOW);
}

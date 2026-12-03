/*
 * input.c - read the CoCo keyboard matrix directly, without Basic.
 *
 * To test a key: pull ONE column low by writing to $FF02, then read the rows from $FF00.
 * A pressed key pulls its row bit low (0 = pressed).
 *
 * CoCo matrix (row = bit of $FF00, column = bit of $FF02):
 *      row PA3:  X  Y  Z  Up Down Left Right Space   <- columns PB0..PB7
 * So Left is column 5, Right is column 6, both on row 3.
 * (The Dragon wires these keys to a different row; the CoCo layout is used here.)
 */
#include "input.h"

#define PIA0_DATA_A (*(unsigned char *)0xFF00)   /* rows in */
#define PIA0_DATA_B (*(unsigned char *)0xFF02)   /* columns out */

#define ROW3_MASK   0x08          /* bit 3 of $FF00 */
#define COL5_LOW    0xDF          /* %11011111: only column 5 pulled low */
#define COL6_LOW    0xBF          /* %10111111: only column 6 pulled low */
#define NO_COLUMN   0xFF

unsigned char input_left(void)
{
    unsigned char pressed;
    PIA0_DATA_B = COL5_LOW;
    pressed = (PIA0_DATA_A & ROW3_MASK) == 0;
    PIA0_DATA_B = NO_COLUMN;
    return pressed;
}

unsigned char input_right(void)
{
    unsigned char pressed;
    PIA0_DATA_B = COL6_LOW;
    pressed = (PIA0_DATA_A & ROW3_MASK) == 0;
    PIA0_DATA_B = NO_COLUMN;
    return pressed;
}

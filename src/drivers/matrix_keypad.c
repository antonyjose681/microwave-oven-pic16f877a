/**
 * @file    matrix_keypad.c
 * @brief   4x3 Matrix Keypad driver with deterministic settling & software debounce.
 *
 * Key hardware fixes over legacy driver:
 *   - Replaces empty busy-wait loops (optimized away under -O2) with __delay_us(50).
 *   - Always restores all row outputs HIGH after scanning to prevent phantom lows.
 *   - Adds 20 ms software debounce in STATE mode to eliminate mechanical double-triggers.
 */

#include <xc.h>
#include "matrix_keypad.h"

static unsigned char keypad_once = 1U;

static void rows_all_high(void)
{
    ROW1 = HI;
    ROW2 = HI;
    ROW3 = HI;
    ROW4 = HI;
}

void init_matrix_keypad(void)
{
    /* Columns RB0..RB2 as inputs */
    MATRIX_KEYPAD_COLUMN_PORT_DDR |= 0x07U;

    /* Rows RD0..RD3 as outputs (preserve RD4..RD7 CLCD direction) */
    MATRIX_KEYPAD_ROW_PORT_DDR &= 0xF0U;

    /* Enable PORTB internal pull-ups (shared with RB3 door sensor) */
    nRBPU = 0U;

    /* Drive all rows HIGH initially */
    rows_all_high();
    keypad_once = 1U;
}

void matrix_keypad_reset(void)
{
    keypad_once = 1U;
}

static unsigned char scan_keypad(void)
{
    unsigned char key = ALL_RELEASED;

    /* Scan Row 1: 1, 2, 3 */
    ROW1 = LOW;
    ROW2 = HI;
    ROW3 = HI;
    ROW4 = HI;
    __delay_us(50);

    if (COL1 == LOW)
    {
        key = 1U;
    }
    else if (COL2 == LOW)
    {
        key = 2U;
    }
    else if (COL3 == LOW)
    {
        key = 3U;
    }

    /* Scan Row 2: 4, 5, 6 */
    if (key == ALL_RELEASED)
    {
        ROW1 = HI;
        ROW2 = LOW;
        ROW3 = HI;
        ROW4 = HI;
        __delay_us(50);

        if (COL1 == LOW)
        {
            key = 4U;
        }
        else if (COL2 == LOW)
        {
            key = 5U;
        }
        else if (COL3 == LOW)
        {
            key = 6U;
        }
    }

    /* Scan Row 3: 7, 8, 9 */
    if (key == ALL_RELEASED)
    {
        ROW1 = HI;
        ROW2 = HI;
        ROW3 = LOW;
        ROW4 = HI;
        __delay_us(50);

        if (COL1 == LOW)
        {
            key = 7U;
        }
        else if (COL2 == LOW)
        {
            key = 8U;
        }
        else if (COL3 == LOW)
        {
            key = 9U;
        }
    }

    /* Scan Row 4: '*', 0, '#' */
    if (key == ALL_RELEASED)
    {
        ROW1 = HI;
        ROW2 = HI;
        ROW3 = HI;
        ROW4 = LOW;
        __delay_us(50);

        if (COL1 == LOW)
        {
            key = (unsigned char)'*';
        }
        else if (COL2 == LOW)
        {
            key = 0U;
        }
        else if (COL3 == LOW)
        {
            key = (unsigned char)'#';
        }
    }

    /* Restore all rows HIGH before returning */
    rows_all_high();
    return key;
}

unsigned char read_matrix_keypad(unsigned char mode)
{
    unsigned char key = scan_keypad();

    if (mode == LEVEL)
    {
        return key;
    }

    /* STATE mode: edge-detected press with 20 ms software debounce */
    if ((key != ALL_RELEASED) && (keypad_once != 0U))
    {
        __delay_ms(KEYPAD_DEBOUNCE_MS);
        if (scan_keypad() == key)
        {
            keypad_once = 0U;
            return key;
        }
    }
    else if (key == ALL_RELEASED)
    {
        keypad_once = 1U;
    }

    return ALL_RELEASED;
}

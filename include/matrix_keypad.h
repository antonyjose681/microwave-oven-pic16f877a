/**
 * @file    matrix_keypad.h
 * @brief   4x3 Matrix Keypad driver with software debounce for PIC16F877A.
 *
 * Hardware mapping (PICGenios):
 *   - Columns (Inputs, active-low with PORTB pull-ups) : RB0 (COL1), RB1 (COL2), RB2 (COL3)
 *   - Rows    (Outputs, active-low scan)               : RD3 (ROW1), RD2 (ROW2), RD1 (ROW3), RD0 (ROW4)
 */

#ifndef MATRIX_KEYPAD_H
#define MATRIX_KEYPAD_H

#include "config.h"

/* Data Direction Registers */
#define MATRIX_KEYPAD_COLUMN_PORT_DDR   TRISB
#define MATRIX_KEYPAD_ROW_PORT_DDR      TRISD

/* Row Pins (Outputs) */
#define ROW1                            RD3
#define ROW2                            RD2
#define ROW3                            RD1
#define ROW4                            RD0

/* Column Pins (Inputs) */
#define COL1                            RB0
#define COL2                            RB1
#define COL3                            RB2

/* Detection Modes */
#define LEVEL                           0U  /* Continuous key-held detection */
#define STATE                           1U  /* Edge-triggered single press with debounce */

/* Sentinel Value */
#define ALL_RELEASED                    0xFFU

/* Function Prototypes */
void init_matrix_keypad(void);
unsigned char read_matrix_keypad(unsigned char mode);
void matrix_keypad_reset(void);

#endif /* MATRIX_KEYPAD_H */

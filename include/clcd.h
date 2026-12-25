/**
 * @file    clcd.h
 * @brief   16x4 HD44780 Character LCD driver (4-bit mode) for PIC16F877A.
 *
 * Hardware mapping (PICGenios):
 *   - Data lines : RD4..RD7 (PORTD upper nibble; RD0..RD3 preserved for keypad)
 *   - RS         : RE2
 *   - EN         : RE1
 *   - RW         : Tied LOW (write-only)
 */

#ifndef CLCD_H
#define CLCD_H

#include "config.h"

/* CLCD Data and Control Port Definitions */
#define CLCD_DATA_PORT_DDR          TRISD
#define CLCD_RS_DDR                 TRISE2
#define CLCD_EN_DDR                 TRISE1

#define CLCD_DATA_PORT              PORTD
#define CLCD_RS                     RE2
#define CLCD_EN                     RE1

/* CLCD Register Select Modes */
#define INST_MODE                   0U
#define DATA_MODE                   1U

/* 16x4 HD44780 LCD DDRAM Line Addresses */
#define LINE1(x)                    ((unsigned char)(0x80U + (x)))
#define LINE2(x)                    ((unsigned char)(0xC0U + (x)))
#define LINE3(x)                    ((unsigned char)(0x90U + (x)))
#define LINE4(x)                    ((unsigned char)(0xD0U + (x)))

/* HD44780 Command Definitions */
#define CLCD_INIT_8BIT_NIBBLE       0x30U
#define CLCD_INIT_4BIT_NIBBLE       0x20U
#define TWO_LINES_5x8_4_BIT_MODE    0x28U
#define CLEAR_DISP_SCREEN           0x01U
#define RETURN_HOME                 0x02U
#define ENTRY_MODE_INC_NO_SHIFT     0x06U
#define DISP_ON_AND_CURSOR_OFF      0x0CU
#define BAR                         ((char)0xFF)

/* Function Prototypes */
void init_clcd(void);
void clcd_write(unsigned char byte, unsigned char mode);
void clcd_putch(char data, unsigned char addr);
void clcd_print(const char *str, unsigned char addr);
void clcd_clear(void);

#endif /* CLCD_H */

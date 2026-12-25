/**
 * @file    clcd.c
 * @brief   16x4 HD44780 Character LCD driver (4-bit mode) for PIC16F877A.
 *
 * Key hardware fixes over legacy driver:
 *   - Preserves PORTD lower nibble (RD0..RD3) used by the matrix keypad rows.
 *   - Follows strict HD44780 4-bit initialization sequence (single-nibble startup).
 *   - Uses datasheet-accurate execution delays (~50 us normal, 2 ms clear/home)
 *     instead of 4.1 ms per character, eliminating display flicker and sluggish keys.
 */

#include <xc.h>
#include "clcd.h"

/* Send a single upper nibble (bits 7..4) to the LCD without disturbing RD0..RD3 */
static void clcd_send_nibble(unsigned char upper_nibble)
{
    CLCD_DATA_PORT = (unsigned char)((CLCD_DATA_PORT & 0x0FU) | (upper_nibble & 0xF0U));
    CLCD_EN = HI;
    __delay_us(5);
    CLCD_EN = LOW;
    __delay_us(5);
}

void clcd_write(unsigned char byte, unsigned char mode)
{
    CLCD_RS = (mode != INST_MODE) ? 1U : 0U;

    /* High nibble first, then low nibble shifted into RD4..RD7 */
    clcd_send_nibble(byte & 0xF0U);
    clcd_send_nibble((unsigned char)((byte & 0x0FU) << 4));

    /* Clear Display (0x01) and Return Home (0x02) require > 1.52 ms */
    if ((mode == INST_MODE) && ((byte == CLEAR_DISP_SCREEN) || (byte == RETURN_HOME)))
    {
        __delay_ms(2);
    }
    else
    {
        __delay_us(50);
    }
}

static void init_display_controller(void)
{
    /* Wait > 15 ms after VCC rises to 4.5 V */
    __delay_ms(30);

    CLCD_RS = INST_MODE;
    CLCD_EN = LOW;

    /* HD44780 4-bit initialization sequence (single-nibble writes) */
    clcd_send_nibble(CLCD_INIT_8BIT_NIBBLE);
    __delay_ms(5);

    clcd_send_nibble(CLCD_INIT_8BIT_NIBBLE);
    __delay_us(150);

    clcd_send_nibble(CLCD_INIT_8BIT_NIBBLE);
    __delay_us(150);

    /* Switch interface to 4-bit mode */
    clcd_send_nibble(CLCD_INIT_4BIT_NIBBLE);
    __delay_us(150);

    /* Now operating in 4-bit mode: configure function set, display, clear, entry */
    clcd_write(TWO_LINES_5x8_4_BIT_MODE, INST_MODE);
    clcd_write(DISP_ON_AND_CURSOR_OFF, INST_MODE);
    clcd_write(CLEAR_DISP_SCREEN, INST_MODE);
    clcd_write(ENTRY_MODE_INC_NO_SHIFT, INST_MODE);
}

void init_clcd(void)
{
    /* Configure ONLY RD4..RD7 as outputs; preserve RD0..RD3 (keypad rows) */
    CLCD_DATA_PORT_DDR &= 0x0FU;

    /* Configure RS (RE2) and EN (RE1) as outputs */
    CLCD_RS_DDR = 0U;
    CLCD_EN_DDR = 0U;

    init_display_controller();
}

void clcd_putch(char data, unsigned char addr)
{
    clcd_write(addr, INST_MODE);
    clcd_write((unsigned char)data, DATA_MODE);
}

void clcd_print(const char *str, unsigned char addr)
{
    if (str == 0)
    {
        return;
    }

    clcd_write(addr, INST_MODE);
    while (*str != '\0')
    {
        clcd_write((unsigned char)(*str), DATA_MODE);
        str++;
    }
}

void clcd_clear(void)
{
    clcd_write(CLEAR_DISP_SCREEN, INST_MODE);
}

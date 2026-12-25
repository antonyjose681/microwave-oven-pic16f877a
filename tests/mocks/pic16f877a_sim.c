/**
 * @file    pic16f877a_sim.c
 * @brief   Virtual PIC16F877A + PICGenios (16x4 HD44780 CLCD, 4x3 Keypad, Door, Timer2).
 *
 * Captures bit-level GPIO transitions driven by the real firmware drivers:
 *   - Decodes 4-bit HD44780 nibbles on PORTD[7:4] + RE2(RS) + RE1(EN)
 *   - Verifies ADCON1 configures PORTE as digital I/O before CLCD writes
 *   - Detects PORTD[3:0] keypad-row clobbering during CLCD writes
 *   - Responds to active-low row scanning on RD3..RD0 by driving RB0..RB2
 *   - Drives RB3 door interlock sensor and Timer2 ISR ticks
 */

#include <stdio.h>
#include <string.h>
#include <xc.h>
#include "main.h"
#include "pic16f877a_sim.h"

/* Virtual PIC16F877A SFR storage */
pic_sfr_t sim_PORTB;
pic_sfr_t sim_TRISB;
pic_sfr_t sim_PORTC;
pic_sfr_t sim_TRISC;
pic_sfr_t sim_PORTD;
pic_sfr_t sim_TRISD;
pic_sfr_t sim_PORTE;
pic_sfr_t sim_TRISE;
pic_sfr_t sim_OPTION_REG;
pic_sfr_t sim_T2CON;
pic_sfr_t sim_PIR1;
pic_sfr_t sim_PIE1;
pic_sfr_t sim_INTCON;

unsigned char ADCON1;
unsigned char CMCON;
unsigned char PR2;
unsigned char TMR2;

/* Virtual 16x4 HD44780 LCD state */
static char lcd_ddram[4][17];
static int lcd_row = 0;
static int lcd_col = 0;
static unsigned char lcd_prev_en = 0U;
static unsigned char lcd_latched_nibble = 0U;
static unsigned char lcd_latched_rs = 0U;
static unsigned char lcd_4bit_mode = 0U;
static unsigned char lcd_expect_low_nibble = 0U;
static unsigned char lcd_high_nibble = 0U;
static unsigned char lcd_track_portd_clobber = 0U;

/* Virtual input states */
static unsigned char active_key = ALL_RELEASED;
static unsigned char door_is_open = 0U;

/* Hardware diagnostic metrics */
static unsigned long analog_porte_faults = 0UL;
static unsigned long portd_clobber_faults = 0UL;
static unsigned long buzzer_on_ms = 0UL;
static unsigned long lcd_write_count = 0UL;

static void lcd_clear_buffer(void)
{
    int r;
    for (r = 0; r < 4; r++)
    {
        memset(lcd_ddram[r], ' ', 16);
        lcd_ddram[r][16] = '\0';
    }
    lcd_row = 0;
    lcd_col = 0;
}

static unsigned char is_porte_digital(void)
{
    /* On PIC16F877A, ADCON1 PCFG3:0 = 0x06 or 0x07 (or 0x02, 0x04, 0x05, 0x0E, 0x0F)
     * configures PORTE (RE0..RE2 / AN5..AN7) as digital I/O. Default 0x00 is ANALOG! */
    unsigned char pcfg = (unsigned char)(ADCON1 & 0x0FU);
    return (pcfg == 0x06U || pcfg == 0x07U || pcfg == 0x02U ||
            pcfg == 0x04U || pcfg == 0x05U || pcfg == 0x0EU || pcfg == 0x0FU) ? 1U : 0U;
}

static void lcd_exec_byte(unsigned char byte, unsigned char rs)
{
    lcd_write_count++;

    if (rs == 0U)
    {
        /* Instruction mode */
        if (byte == 0x01U)
        {
            lcd_clear_buffer();
        }
        else if (byte == 0x02U)
        {
            lcd_row = 0;
            lcd_col = 0;
        }
        else if ((byte & 0x80U) != 0U)
        {
            unsigned char addr = (unsigned char)(byte & 0x7FU);
            if (addr < 0x10U)
            {
                lcd_row = 0;
                lcd_col = (int)addr;
            }
            else if ((addr >= 0x40U) && (addr < 0x50U))
            {
                lcd_row = 1;
                lcd_col = (int)(addr - 0x40U);
            }
            else if ((addr >= 0x10U) && (addr < 0x20U))
            {
                lcd_row = 2;
                lcd_col = (int)(addr - 0x10U);
            }
            else if ((addr >= 0x50U) && (addr < 0x60U))
            {
                lcd_row = 3;
                lcd_col = (int)(addr - 0x50U);
            }
        }
    }
    else
    {
        /* Data mode */
        if ((lcd_row >= 0) && (lcd_row < 4) && (lcd_col >= 0) && (lcd_col < 16))
        {
            lcd_ddram[lcd_row][lcd_col] = (char)byte;
            lcd_col++;
        }
    }
}

static void update_virtual_lcd(void)
{
    unsigned char cur_en = (unsigned char)RE1;
    unsigned char cur_rs = (unsigned char)RE2;
    unsigned char cur_low = (unsigned char)(PORTD & 0x0FU);

    /* Enable PORTD[3:0] clobber tracking once keypad rows are configured as outputs */
    if ((TRISD & 0x0FU) == 0x00U && (cur_low == 0x0FU))
    {
        lcd_track_portd_clobber = 1U;
    }

    if ((lcd_prev_en == 0U) && (cur_en == 1U))
    {
        /* Rising edge of EN: check PORTE digital config and latch nibble */
        if (!is_porte_digital())
        {
            analog_porte_faults++;
            /* Emulate real PIC16F877A RMW corruption: analog PORTE reads RS as 0 */
            cur_rs = 0U;
            RE2 = 0U;
        }

        /* When keypad is idle, all 4 row pins (RD0..RD3) must stay HIGH (0x0F)
         * during CLCD writes; an unmasked PORTD write wipes them to 0x00. */
        if (lcd_track_portd_clobber && (cur_low != 0x0FU))
        {
            portd_clobber_faults++;
        }

        lcd_latched_nibble = (unsigned char)(PORTD & 0xF0U);
        lcd_latched_rs = cur_rs;
    }
    else if ((lcd_prev_en == 1U) && (cur_en == 0U))
    {
        /* Falling edge of EN: clock latched nibble into HD44780 */
        if (lcd_4bit_mode == 0U)
        {
            if ((lcd_latched_rs == 0U) && (lcd_latched_nibble == 0x20U))
            {
                lcd_4bit_mode = 1U;
                lcd_expect_low_nibble = 0U;
            }
        }
        else
        {
            if (lcd_expect_low_nibble == 0U)
            {
                lcd_high_nibble = lcd_latched_nibble;
                lcd_expect_low_nibble = 1U;
            }
            else
            {
                unsigned char full_byte = (unsigned char)(lcd_high_nibble | (lcd_latched_nibble >> 4));
                lcd_expect_low_nibble = 0U;
                lcd_exec_byte(full_byte, lcd_latched_rs);
            }
        }
    }

    lcd_prev_en = cur_en;
}

static void update_virtual_inputs(void)
{
    /* Default PORTB inputs HIGH when pull-ups are enabled (nRBPU == 0) */
    unsigned char col_idle = (nRBPU == 0U) ? 1U : 0U;
    RB0 = col_idle;
    RB1 = col_idle;
    RB2 = col_idle;
    RB3 = door_is_open ? LOW : HI;

    if (active_key == ALL_RELEASED)
    {
        return;
    }

    /* Drive matching column LOW only when the corresponding row pin is driven LOW */
    if (RD3 == LOW)
    {
        if (active_key == 1U) RB0 = LOW;
        if (active_key == 2U) RB1 = LOW;
        if (active_key == 3U) RB2 = LOW;
    }
    if (RD2 == LOW)
    {
        if (active_key == 4U) RB0 = LOW;
        if (active_key == 5U) RB1 = LOW;
        if (active_key == 6U) RB2 = LOW;
    }
    if (RD1 == LOW)
    {
        if (active_key == 7U) RB0 = LOW;
        if (active_key == 8U) RB1 = LOW;
        if (active_key == 9U) RB2 = LOW;
    }
    if (RD0 == LOW)
    {
        if (active_key == (unsigned char)'*') RB0 = LOW;
        if (active_key == 0U) RB1 = LOW;
        if (active_key == (unsigned char)'#') RB2 = LOW;
    }
}

void pic_sim_delay_us(unsigned long us)
{
    (void)us;
    update_virtual_lcd();
    update_virtual_inputs();
}

void pic_sim_delay_ms(unsigned long ms)
{
    update_virtual_lcd();
    update_virtual_inputs();
    if (BUZZER == ON)
    {
        buzzer_on_ms += ms;
    }
}

void pic_sim_reset(void)
{
    /* PIC16F877A Power-On Reset defaults */
    PORTB = 0x0FU;
    TRISB = 0xFFU;
    PORTC = 0x00U;
    TRISC = 0xFFU;
    PORTD = 0x00U;
    TRISD = 0xFFU;
    PORTE = 0x00U;
    TRISE = 0x07U;
    OPTION_REG = 0xFFU; /* nRBPU = 1 (pull-ups disabled on POR) */
    ADCON1 = 0x00U;     /* All PORTA/PORTE analog on POR */
    CMCON = 0x00U;
    T2CON = 0x00U;
    PR2 = 0xFFU;
    TMR2 = 0x00U;
    PIR1 = 0x00U;
    PIE1 = 0x00U;
    INTCON = 0x00U;

    lcd_clear_buffer();
    lcd_prev_en = 0U;
    lcd_latched_nibble = 0U;
    lcd_latched_rs = 0U;
    lcd_4bit_mode = 0U;
    lcd_expect_low_nibble = 0U;
    lcd_high_nibble = 0U;
    lcd_track_portd_clobber = 0U;

    active_key = ALL_RELEASED;
    door_is_open = 0U;

    analog_porte_faults = 0UL;
    portd_clobber_faults = 0UL;
    buzzer_on_ms = 0UL;
    lcd_write_count = 0UL;

    matrix_keypad_reset();
}

void pic_sim_set_key(unsigned char key)
{
    active_key = key;
    update_virtual_inputs();
}

void pic_sim_set_door_open(unsigned char is_open)
{
    door_is_open = (is_open != 0U) ? 1U : 0U;
    update_virtual_inputs();
}

void pic_sim_fire_timer2_ticks(unsigned int ticks)
{
    unsigned int i;
    for (i = 0U; i < ticks; i++)
    {
        if ((TMR2ON == 1U) && (TMR2IE == 1U) && (PEIE == 1U) && (GIE == 1U))
        {
            TMR2IF = 1U;
            timer2_isr();
        }
    }
}

void pic_sim_advance_seconds(unsigned int seconds)
{
    unsigned int s;
    for (s = 0U; s < seconds; s++)
    {
        pic_sim_fire_timer2_ticks(TIMER2_TICKS_PER_SEC);
    }
}

const char *pic_sim_lcd_line(int row)
{
    if ((row < 0) || (row >= 4))
    {
        return "";
    }
    return lcd_ddram[row];
}

void pic_sim_lcd_print_frame(void)
{
    int r, c;
    printf("+----------------+\n");
    for (r = 0; r < 4; r++)
    {
        printf("|");
        for (c = 0; c < 16; c++)
        {
            unsigned char ch = (unsigned char)lcd_ddram[r][c];
            if (ch == 0xFFU)
            {
                putchar('#');
            }
            else if ((ch >= 32U) && (ch <= 126U))
            {
                putchar((int)ch);
            }
            else
            {
                putchar('?');
            }
        }
        printf("|\n");
    }
    printf("+----------------+\n");
}

unsigned long pic_sim_get_analog_porte_faults(void)
{
    return analog_porte_faults;
}

unsigned long pic_sim_get_portd_clobber_faults(void)
{
    return portd_clobber_faults;
}

unsigned long pic_sim_get_buzzer_on_ms(void)
{
    return buzzer_on_ms;
}

unsigned long pic_sim_get_lcd_write_count(void)
{
    return lcd_write_count;
}

unsigned char pic_sim_is_lcd_4bit_ready(void)
{
    return lcd_4bit_mode;
}

void pic_sim_reset_buzzer_ms(void)
{
    buzzer_on_ms = 0UL;
}

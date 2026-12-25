/**
 * @file    timers.c
 * @brief   Timer2 1-second timebase driver for PIC16F877A (20 MHz crystal).
 *
 * Timing proof:
 *   Fosc = 20 MHz  =>  Fcy = Fosc / 4 = 5 MHz (Tcy = 0.2 us)
 *   Prescaler = 1:16 (T2CKPS1 = 1, T2CKPS0 = 1) => 3.2 us/tick
 *   Postscaler = 1:1 (TOUTPS3:0 = 0)
 *   PR2 = 249 (Timer2 counts 0..249 inclusive = 250 ticks)
 *   Overflow period = 250 * 3.2 us = 800 us = 0.8 ms exact
 *   1250 interrupts * 0.8 ms = 1.0000 s exact (0.00% systematic drift)
 */

#include <xc.h>
#include "config.h"
#include "timers.h"

void init_timer2(void)
{
    /* Turn Timer2 OFF and clear postscaler bits (1:1) */
    T2CON = 0x00U;

    /* Set Timer2 prescaler to 1:16 */
    T2CKPS0 = 1U;
    T2CKPS1 = 1U;

    /* Load period register for exact 800 us overflow (PR2 + 1 = 250 ticks) */
    PR2 = TIMER2_PR2_VAL;
    TMR2 = 0U;

    /* Clear pending flag and enable Timer2 interrupt */
    TMR2IF = 0U;
    TMR2IE = 1U;

    /* Keep Timer2 OFF until cooking or pre-heating starts */
    TMR2ON = OFF;
    timer2_reset_ticks();
}

void timer2_start(void)
{
    TMR2ON = OFF;
    TMR2 = 0U;
    TMR2IF = 0U;
    timer2_reset_ticks();
    TMR2ON = ON;
}

void timer2_pause(void)
{
    TMR2ON = OFF;
}

void timer2_resume(void)
{
    TMR2ON = ON;
}

void timer2_stop(void)
{
    TMR2ON = OFF;
    TMR2 = 0U;
    TMR2IF = 0U;
    timer2_reset_ticks();
}

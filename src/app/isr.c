/**
 * @file    isr.c
 * @brief   PIC16F877A Timer2 Interrupt Service Routine (1-second countdown).
 */

#include "main.h"

static volatile unsigned int tmr2_tick_count = 0U;

void timer2_reset_ticks(void)
{
    unsigned char saved_ie = TMR2IE;
    TMR2IE = 0U;
    tmr2_tick_count = 0U;
    TMR2IE = saved_ie;
}

#ifdef HOST_SIMULATION
void timer2_isr(void)
#else
void __interrupt() isr(void)
#endif
{
    if (TMR2IF == 1U)
    {
        tmr2_tick_count++;
        if (tmr2_tick_count >= TIMER2_TICKS_PER_SEC)
        {
            tmr2_tick_count = 0U;

            if (sec > 0U)
            {
                sec--;
            }
            else if (min > 0U)
            {
                min--;
                sec = MAX_COOK_SECONDS;
            }
        }

        TMR2IF = 0U;
    }
}

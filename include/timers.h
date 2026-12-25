/**
 * @file    timers.h
 * @brief   Timer2 1-second timebase configuration and control for PIC16F877A.
 */

#ifndef TIMERS_H
#define TIMERS_H

/* Initialize Timer2 (1:16 prescaler, PR2 = 249 -> exact 800 us overflow) */
void init_timer2(void);

/* Start Timer2 from a clean sub-second boundary */
void timer2_start(void);

/* Pause Timer2 without discarding remaining seconds */
void timer2_pause(void);

/* Resume Timer2 from paused state */
void timer2_resume(void);

/* Stop Timer2 and clear sub-second accumulator */
void timer2_stop(void);

/* Reset the ISR sub-second tick accumulator */
void timer2_reset_ticks(void);

/* Timer2 ISR handler (exposed for host unit-test simulation) */
#ifdef HOST_SIMULATION
void timer2_isr(void);
#endif

#endif /* TIMERS_H */

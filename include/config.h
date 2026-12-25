/**
 * @file    config.h
 * @brief   System-wide hardware constants, timing parameters, and oven limits.
 * @target  Microchip PIC16F877A (20 MHz HS Crystal, XC8 Compiler)
 * @board   PICGenios / PICSimLab (16x4 CLCD, 4x3 Matrix Keypad, Fan, Buzzer, Door)
 */

#ifndef CONFIG_H
#define CONFIG_H

/* System Oscillator Frequency (20 MHz HS Crystal) */
#ifndef _XTAL_FREQ
#define _XTAL_FREQ                  20000000UL
#endif

/* Generic Logic & Peripheral States */
#ifndef HI
#define HI                          1U
#endif
#ifndef LOW
#define LOW                         0U
#endif
#ifndef ON
#define ON                          1U
#endif
#ifndef OFF
#define OFF                         0U
#endif

/* Timer2 Timing Configuration (Fcy = Fosc / 4 = 5 MHz)
 * Prescaler 1:16 -> 3.2 us per tick
 * PR2 = 249 (counts 0..249 = 250 ticks) -> 250 * 3.2 us = 800 us = 0.8 ms exact
 * 1250 overflows * 0.8 ms = 1.0000 s exact
 */
#define TIMER2_PR2_VAL              249U
#define TIMER2_TICKS_PER_SEC        1250U

/* Microwave Oven Operational Limits */
#define QUICK_START_SEC             30U     /* Quick Start & +30s increment */
#define MAX_COOK_MINUTES            99U     /* Maximum displayable minutes (99:59) */
#define MAX_COOK_SECONDS            59U     /* Seconds upper bound after normalization */
#define MIN_CONV_TEMP_C             1U      /* Minimum valid convection temperature (C) */
#define MAX_CONV_TEMP_C             180U    /* Maximum valid convection temperature (C) */
#define PREHEAT_TIME_SEC            60U     /* Convection pre-heating duration (seconds) */

/* UI Timing Constants (milliseconds / loop ticks) */
#define POWER_ON_BAR_DELAY_MS       100U
#define POWER_ON_HOLD_MS            2000U
#define MODE_BANNER_DELAY_MS        2000U
#define TIME_UP_BUZZER_MS           3000U
#define ERROR_BANNER_DELAY_MS       1500U
#define KEYPAD_DEBOUNCE_MS          20U
#define BLINK_TOGGLE_TICKS          25U

#endif /* CONFIG_H */

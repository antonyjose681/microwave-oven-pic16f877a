/**
 * @file    main.h
 * @brief   Microwave Oven Controller FSM definitions, pin mappings, and prototypes.
 * @target  Microchip PIC16F877A (20 MHz, XC8)
 */

#ifndef MAIN_H
#define MAIN_H

#include <xc.h>
#include "config.h"
#include "clcd.h"
#include "matrix_keypad.h"
#include "timers.h"

/* Operation States (Finite State Machine) */
typedef enum {
    STATE_POWER_ON = 0x01,
    STATE_MENU,
    STATE_MICRO_SET_TIME,
    STATE_GRILL_SET_TIME,
    STATE_CONV_SET_TEMP,
    STATE_CONV_PREHEAT,
    STATE_CONV_SET_TIME,
    STATE_COOKING,
    STATE_PAUSE,
    STATE_STOP,
    STATE_DOOR_OPEN
} oven_state_t;

/* Cooking Mode Identifiers (for status display) */
typedef enum {
    COOK_MODE_NONE = 0,
    COOK_MODE_MICRO,
    COOK_MODE_GRILL,
    COOK_MODE_CONVECTION,
    COOK_MODE_QUICK_START
} cook_mode_t;

/* Screen Reset Flags */
#define RESET_NOTHING               0x0FU
#define MODE_RESET                  0x10U
#define SCREEN_REDRAW               0x11U

/* Peripheral Control Pins (PICGenios PIC16F877A) */
#define FAN                         RC2
#define FAN_DDR                     TRISC2
#define BUZZER                      RC1
#define BUZZER_DDR                  TRISC1
#define DOOR                        RB3
#define DOOR_DDR                    TRISB3

/* Door Sensor Active-Low Logic (RB3 pulled HIGH internally; LOW when door opens) */
#define DOOR_OPEN                   LOW
#define DOOR_CLOSED                 HI

/* Shared ISR-Modified Countdown Counters */
extern volatile unsigned char sec;
extern volatile unsigned char min;

/* Shared Oven State Variables */
extern oven_state_t operation_state;
extern oven_state_t door_return_state;
extern cook_mode_t active_cook_mode;
extern unsigned int convection_temp_c;
extern unsigned char screen_reset_flag;

/* Atomic Countdown Helpers */
void set_countdown_time(unsigned char minutes, unsigned char seconds);
void add_cooking_seconds(unsigned char delta_sec);
void read_countdown_time(unsigned char *out_min, unsigned char *out_sec);

/* Core Application Lifecycle */
void oven_init(void);
void oven_step(void);

/* Screen & Mode Handlers (src/app/oven_screens.c) */
void clear_screen(void);
void power_on_screen(void);
void menu_display_screen(unsigned char reset_flag);
void set_time_screen(unsigned char key, unsigned char reset_flag, cook_mode_t mode);
void set_temp_screen(unsigned char key, unsigned char reset_flag);
void preheat_screen(unsigned char key, unsigned char reset_flag);
void cooking_display_screen(unsigned char reset_flag);
void pause_display_screen(unsigned char reset_flag);
void door_open_screen(unsigned char reset_flag);
void trigger_door_open(oven_state_t resume_state);

#endif /* MAIN_H */

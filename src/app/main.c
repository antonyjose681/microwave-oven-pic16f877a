/**
 * @file    main.c
 * @brief   PIC16F877A Microwave Oven Controller entry point and FSM dispatcher.
 * @target  Microchip PIC16F877A (20 MHz HS Crystal, XC8 Compiler)
 */

#include "main.h"

#ifndef HOST_SIMULATION
/* PIC16F877A Configuration Bits
 * - FOSC = HS   : 20 MHz High-Speed crystal oscillator
 * - WDTE = OFF  : Watchdog Timer disabled
 * - PWRTE = ON  : Power-up Timer enabled for stable startup
 * - BOREN = ON  : Brown-out Reset enabled
 * - LVP = OFF   : Low-Voltage Programming disabled (frees RB3 for DOOR sensor!)
 * - CPD/WRT/CP  : Code/data write protection disabled
 */
#pragma config FOSC = HS
#pragma config WDTE = OFF
#pragma config PWRTE = ON
#pragma config BOREN = ON
#pragma config LVP = OFF
#pragma config CPD = OFF
#pragma config WRT = OFF
#pragma config CP = OFF
#endif

/* Shared ISR-modified countdown variables */
volatile unsigned char sec = 0U;
volatile unsigned char min = 0U;

/* Application FSM state variables */
oven_state_t operation_state = STATE_POWER_ON;
oven_state_t door_return_state = STATE_MENU;
cook_mode_t active_cook_mode = COOK_MODE_NONE;
unsigned int convection_temp_c = 0U;
unsigned char screen_reset_flag = MODE_RESET;

void set_countdown_time(unsigned char minutes, unsigned char seconds)
{
    unsigned char saved_ie = TMR2IE;
    TMR2IE = 0U;
    min = minutes;
    sec = seconds;
    TMR2IE = saved_ie;
}

void read_countdown_time(unsigned char *out_min, unsigned char *out_sec)
{
    unsigned char saved_ie = TMR2IE;
    TMR2IE = 0U;
    *out_min = min;
    *out_sec = sec;
    TMR2IE = saved_ie;
}

void add_cooking_seconds(unsigned char delta_sec)
{
    unsigned char saved_ie = TMR2IE;
    unsigned int total_sec;

    TMR2IE = 0U;
    total_sec = (unsigned int)sec + (unsigned int)delta_sec;
    while (total_sec >= 60U)
    {
        if (min < MAX_COOK_MINUTES)
        {
            min++;
            total_sec -= 60U;
        }
        else
        {
            total_sec = MAX_COOK_SECONDS;
            break;
        }
    }
    sec = (unsigned char)total_sec;
    TMR2IE = saved_ie;
}

static void init_config(void)
{
    /* Configure all PORTA/PORTE pins as Digital I/O (critical so RE1/RE2 CLCD
     * pins are not left in analog mode, which corrupts RMW bit operations!) */
    ADCON1 = 0x06U;
    CMCON = 0x07U;

    /* Fan (RC2) output, initially OFF */
    FAN_DDR = 0U;
    FAN = OFF;

    /* Buzzer (RC1) output, initially OFF */
    BUZZER_DDR = 0U;
    BUZZER = OFF;

    /* Door sensor (RB3) input (active-low with PORTB internal pull-ups) */
    DOOR_DDR = 1U;

    /* Initialize CLCD, Matrix Keypad, and Timer2 */
    init_clcd();
    init_matrix_keypad();
    init_timer2();

    /* Enable peripheral and global interrupts */
    PEIE = 1U;
    GIE = 1U;
}

void oven_init(void)
{
    init_config();
    set_countdown_time(0U, 0U);
    operation_state = STATE_POWER_ON;
    door_return_state = STATE_MENU;
    active_cook_mode = COOK_MODE_NONE;
    convection_temp_c = 0U;
    screen_reset_flag = MODE_RESET;
}

void oven_step(void)
{
    unsigned char key;
    unsigned char current_reset = screen_reset_flag;
    screen_reset_flag = RESET_NOTHING;

    key = read_matrix_keypad(STATE);

    /* Top-level event transitions */
    if (operation_state == STATE_MENU)
    {
        if (key == 1U)
        {
            active_cook_mode = COOK_MODE_MICRO;
            clear_screen();
            clcd_print(" POWER = 900W   ", LINE2(0));
            __delay_ms(MODE_BANNER_DELAY_MS);
            clear_screen();
            operation_state = STATE_MICRO_SET_TIME;
            current_reset = MODE_RESET;
        }
        else if (key == 2U)
        {
            active_cook_mode = COOK_MODE_GRILL;
            clear_screen();
            operation_state = STATE_GRILL_SET_TIME;
            current_reset = MODE_RESET;
        }
        else if (key == 3U)
        {
            active_cook_mode = COOK_MODE_CONVECTION;
            convection_temp_c = 0U;
            clear_screen();
            operation_state = STATE_CONV_SET_TEMP;
            current_reset = MODE_RESET;
        }
        else if (key == 4U)
        {
            if (DOOR == DOOR_OPEN)
            {
                trigger_door_open(STATE_MENU);
                current_reset = screen_reset_flag;
                screen_reset_flag = RESET_NOTHING;
            }
            else
            {
                active_cook_mode = COOK_MODE_QUICK_START;
                set_countdown_time(0U, QUICK_START_SEC);
                clear_screen();
                FAN = ON;
                timer2_start();
                operation_state = STATE_COOKING;
                current_reset = MODE_RESET;
            }
        }
    }
    else if (operation_state == STATE_COOKING)
    {
        /* Safety check: halt immediately if door opens during cooking */
        if (DOOR == DOOR_OPEN)
        {
            trigger_door_open(STATE_PAUSE);
            current_reset = screen_reset_flag;
            screen_reset_flag = RESET_NOTHING;
        }
        else if (key == 4U)
        {
            /* Quick +30 seconds extension */
            add_cooking_seconds(QUICK_START_SEC);
        }
        else if (key == 5U)
        {
            /* Pause cooking */
            FAN = OFF;
            timer2_pause();
            clear_screen();
            operation_state = STATE_PAUSE;
            current_reset = MODE_RESET;
        }
        else if (key == 6U)
        {
            /* Stop cooking */
            operation_state = STATE_STOP;
            current_reset = MODE_RESET;
        }
    }
    else if (operation_state == STATE_PAUSE)
    {
        if (key == 4U)
        {
            /* Resume cooking if door is safely closed */
            if (DOOR == DOOR_OPEN)
            {
                trigger_door_open(STATE_PAUSE);
                current_reset = screen_reset_flag;
                screen_reset_flag = RESET_NOTHING;
            }
            else
            {
                clear_screen();
                FAN = ON;
                timer2_resume();
                operation_state = STATE_COOKING;
                current_reset = MODE_RESET;
            }
        }
        else if (key == 6U)
        {
            /* Stop directly from Pause state */
            operation_state = STATE_STOP;
            current_reset = MODE_RESET;
        }
    }

    /* Execute active state handler */
    switch (operation_state)
    {
        case STATE_POWER_ON:
            power_on_screen();
            clear_screen();
            operation_state = STATE_MENU;
            screen_reset_flag = MODE_RESET;
            break;

        case STATE_MENU:
            menu_display_screen(current_reset);
            break;

        case STATE_MICRO_SET_TIME:
            set_time_screen(key, current_reset, COOK_MODE_MICRO);
            break;

        case STATE_GRILL_SET_TIME:
            set_time_screen(key, current_reset, COOK_MODE_GRILL);
            break;

        case STATE_CONV_SET_TEMP:
            set_temp_screen(key, current_reset);
            break;

        case STATE_CONV_PREHEAT:
            preheat_screen(key, current_reset);
            break;

        case STATE_CONV_SET_TIME:
            set_time_screen(key, current_reset, COOK_MODE_CONVECTION);
            break;

        case STATE_COOKING:
            cooking_display_screen(current_reset);
            break;

        case STATE_PAUSE:
            pause_display_screen(current_reset);
            break;

        case STATE_DOOR_OPEN:
            door_open_screen(current_reset);
            break;

        case STATE_STOP:
            FAN = OFF;
            BUZZER = OFF;
            timer2_stop();
            set_countdown_time(0U, 0U);
            clear_screen();
            active_cook_mode = COOK_MODE_NONE;
            operation_state = STATE_MENU;
            screen_reset_flag = MODE_RESET;
            break;

        default:
            operation_state = STATE_STOP;
            screen_reset_flag = MODE_RESET;
            break;
    }
}

#ifndef HOST_SIMULATION
void main(void)
{
    oven_init();
    while (1)
    {
        oven_step();
    }
}
#endif

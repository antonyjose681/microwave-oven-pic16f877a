/**
 * @file    oven_screens.c
 * @brief   Microwave Oven UI screens, parameter entry, pre-heating, and safety alerts.
 *
 * All screens draw static text ONCE on entry/redraw and update only changed dynamic
 * fields to eliminate 16x4 CLCD flicker and keep matrix keypad scanning responsive.
 */

#include "main.h"

/* Print a 2-digit unsigned number (00..99) at the given CLCD address */
static void print_two_digits(unsigned char val, unsigned char addr)
{
    if (val > 99U)
    {
        val = 99U;
    }
    clcd_putch((char)((val / 10U) + '0'), addr);
    clcd_putch((char)((val % 10U) + '0'), (unsigned char)(addr + 1U));
}

/* Print a 3-digit unsigned number (000..999) at the given CLCD address */
static void print_three_digits(unsigned int val, unsigned char addr)
{
    if (val > 999U)
    {
        val = 999U;
    }
    clcd_putch((char)((val / 100U) + '0'), addr);
    clcd_putch((char)(((val / 10U) % 10U) + '0'), (unsigned char)(addr + 1U));
    clcd_putch((char)((val % 10U) + '0'), (unsigned char)(addr + 2U));
}

/* Print active cooking mode label on Line 3 during time entry */
static void print_mode_line(cook_mode_t mode)
{
    switch (mode)
    {
        case COOK_MODE_MICRO:
            clcd_print("Mode: Micro 900W", LINE3(0));
            break;
        case COOK_MODE_GRILL:
            clcd_print("Mode: Grill     ", LINE3(0));
            break;
        case COOK_MODE_CONVECTION:
            clcd_print("Mode: Conv    oC", LINE3(0));
            print_three_digits(convection_temp_c, LINE3(11));
            break;
        default:
            clcd_print("                ", LINE3(0));
            break;
    }
}

void clear_screen(void)
{
    clcd_clear();
}

void power_on_screen(void)
{
    unsigned char i;

    for (i = 0U; i < 16U; i++)
    {
        clcd_putch(BAR, LINE1(i));
        __delay_ms(POWER_ON_BAR_DELAY_MS);
    }

    clcd_print("  Powering ON   ", LINE2(0));
    clcd_print(" Microwave Oven ", LINE3(0));

    for (i = 0U; i < 16U; i++)
    {
        clcd_putch(BAR, LINE4(i));
        __delay_ms(POWER_ON_BAR_DELAY_MS);
    }

    __delay_ms(POWER_ON_HOLD_MS);
}

void menu_display_screen(unsigned char reset_flag)
{
    if ((reset_flag == MODE_RESET) || (reset_flag == SCREEN_REDRAW))
    {
        clcd_print("1. Micro        ", LINE1(0));
        clcd_print("2. Grill        ", LINE2(0));
        clcd_print("3. Convection   ", LINE3(0));
        clcd_print("4. Start        ", LINE4(0));
    }
}

void trigger_door_open(oven_state_t resume_state)
{
    FAN = OFF;
    timer2_pause();
    BUZZER = ON;
    clear_screen();
    door_return_state = resume_state;
    operation_state = STATE_DOOR_OPEN;
    screen_reset_flag = MODE_RESET;
}

void door_open_screen(unsigned char reset_flag)
{
    /* Guarantee safe actuator state while door is open */
    FAN = OFF;
    timer2_pause();
    BUZZER = ON;

    if ((reset_flag == MODE_RESET) || (reset_flag == SCREEN_REDRAW))
    {
        clcd_print("  DOOR OPEN!!   ", LINE1(0));
        clcd_print(" Close the Door ", LINE2(0));
        clcd_print(" Cooking Halted ", LINE3(0));
        clcd_print("                ", LINE4(0));
    }

    if (DOOR == DOOR_CLOSED)
    {
        BUZZER = OFF;
        clear_screen();
        if (door_return_state == STATE_CONV_PREHEAT)
        {
            timer2_resume();
        }
        operation_state = door_return_state;
        screen_reset_flag = SCREEN_REDRAW;
    }
}

static void render_set_time_digits(unsigned char cur_min, unsigned char cur_sec,
                                   unsigned char blink, unsigned char blink_pos)
{
    if ((blink != 0U) && (blink_pos == 1U))
    {
        clcd_print("  ", LINE2(6));
    }
    else
    {
        print_two_digits(cur_min, LINE2(6));
    }

    clcd_putch(':', LINE2(8));

    if ((blink != 0U) && (blink_pos == 0U))
    {
        clcd_print("  ", LINE2(9));
    }
    else
    {
        print_two_digits(cur_sec, LINE2(9));
    }
}

void set_time_screen(unsigned char key, unsigned char reset_flag, cook_mode_t mode)
{
    static unsigned char key_count = 0U;
    static unsigned char blink_pos = 0U;
    static unsigned char blink = 0U;
    static unsigned char wait = 0U;
    static unsigned char entry_min = 0U;
    static unsigned char entry_sec = 0U;
    unsigned char dirty = 0U;

    if (reset_flag == MODE_RESET)
    {
        key_count = 0U;
        entry_sec = 0U;
        entry_min = 0U;
        blink_pos = 0U;
        wait = 0U;
        blink = 0U;
        key = ALL_RELEASED;

        clcd_print("SET TIME (MM:SS)", LINE1(0));
        clcd_print("TIME-           ", LINE2(0));
        print_mode_line(mode);
        clcd_print("*:CLEAR  #:ENTER", LINE4(0));
        render_set_time_digits(entry_min, entry_sec, 0U, blink_pos);
        return;
    }

    if (reset_flag == SCREEN_REDRAW)
    {
        wait = 0U;
        blink = 0U;
        clcd_print("SET TIME (MM:SS)", LINE1(0));
        clcd_print("TIME-           ", LINE2(0));
        print_mode_line(mode);
        clcd_print("*:CLEAR  #:ENTER", LINE4(0));
        render_set_time_digits(entry_min, entry_sec, 0U, blink_pos);
        return;
    }

    /* Numeric key entry: first 2 digits -> SS, next 2 digits -> MM */
    if ((key != (unsigned char)'*') && (key != (unsigned char)'#') && (key != ALL_RELEASED))
    {
        if (key_count < 2U)
        {
            entry_sec = (unsigned char)((entry_sec * 10U) + key);
            key_count++;
            blink_pos = 0U;
            dirty = 1U;
        }
        else if (key_count < 4U)
        {
            entry_min = (unsigned char)((entry_min * 10U) + key);
            key_count++;
            blink_pos = 1U;
            dirty = 1U;
        }
    }
    else if (key == (unsigned char)'*')
    {
        if ((blink_pos == 1U) && (key_count > 2U))
        {
            /* Clear minutes field first */
            entry_min = 0U;
            key_count = 2U;
            dirty = 1U;
        }
        else if (key_count > 0U)
        {
            /* Clear seconds field */
            entry_sec = 0U;
            entry_min = 0U;
            key_count = 0U;
            blink_pos = 0U;
            dirty = 1U;
        }
        else
        {
            /* Already empty: cancel back to main menu */
            clear_screen();
            active_cook_mode = COOK_MODE_NONE;
            operation_state = STATE_MENU;
            screen_reset_flag = MODE_RESET;
            return;
        }
    }
    else if (key == (unsigned char)'#')
    {
        if ((entry_min == 0U) && (entry_sec == 0U))
        {
            /* Reject zero-duration cooking to prevent instant TIME UP buzzer */
            clcd_print("Enter Time > 0! ", LINE3(0));
            __delay_ms(ERROR_BANNER_DELAY_MS);
            print_mode_line(mode);
            return;
        }

        /* Normalize seconds >= 60 into minutes (e.g. 00:90 -> 01:30) */
        while (entry_sec > MAX_COOK_SECONDS)
        {
            if (entry_min < MAX_COOK_MINUTES)
            {
                entry_min++;
                entry_sec = (unsigned char)(entry_sec - 60U);
            }
            else
            {
                entry_sec = MAX_COOK_SECONDS;
                break;
            }
        }

        /* Enforce door interlock before energizing fan/magnetron */
        if (DOOR == DOOR_OPEN)
        {
            trigger_door_open(operation_state);
            return;
        }

        set_countdown_time(entry_min, entry_sec);
        clear_screen();
        FAN = ON;
        timer2_start();
        operation_state = STATE_COOKING;
        screen_reset_flag = MODE_RESET;
        return;
    }

    if (dirty != 0U)
    {
        blink = 0U;
        wait = 0U;
        render_set_time_digits(entry_min, entry_sec, 0U, blink_pos);
    }
    else
    {
        wait++;
        if (wait >= BLINK_TOGGLE_TICKS)
        {
            wait = 0U;
            blink = (blink == 0U) ? 1U : 0U;
            render_set_time_digits(entry_min, entry_sec, blink, blink_pos);
        }
    }
}

static void render_set_temp_digits(unsigned int temp, unsigned char blink)
{
    if (blink != 0U)
    {
        clcd_print("   ", LINE2(8));
    }
    else
    {
        print_three_digits(temp, LINE2(8));
    }
}

void set_temp_screen(unsigned char key, unsigned char reset_flag)
{
    static unsigned char key_count = 0U;
    static unsigned char blink = 0U;
    static unsigned char wait = 0U;
    static unsigned int temp = 0U;
    unsigned char dirty = 0U;

    if (reset_flag == MODE_RESET)
    {
        key_count = 0U;
        wait = 0U;
        blink = 0U;
        temp = 0U;
        key = ALL_RELEASED;

        clcd_print(" SET TEMP(oC)   ", LINE1(0));
        clcd_print(" TEMP =    oC   ", LINE2(0));
        clcd_print(" Range: 1-180oC ", LINE3(0));
        clcd_print("*:CLEAR  #:ENTER", LINE4(0));
        render_set_temp_digits(temp, 0U);
        return;
    }

    if (reset_flag == SCREEN_REDRAW)
    {
        wait = 0U;
        blink = 0U;
        clcd_print(" SET TEMP(oC)   ", LINE1(0));
        clcd_print(" TEMP =    oC   ", LINE2(0));
        clcd_print(" Range: 1-180oC ", LINE3(0));
        clcd_print("*:CLEAR  #:ENTER", LINE4(0));
        render_set_temp_digits(temp, 0U);
        return;
    }

    if ((key != (unsigned char)'*') && (key != (unsigned char)'#') && (key != ALL_RELEASED))
    {
        if (key_count < 3U)
        {
            temp = (temp * 10U) + (unsigned int)key;
            key_count++;
            dirty = 1U;
        }
    }
    else if (key == (unsigned char)'*')
    {
        if (key_count > 0U)
        {
            temp = 0U;
            key_count = 0U;
            dirty = 1U;
        }
        else
        {
            /* Already empty: return to main menu */
            clear_screen();
            active_cook_mode = COOK_MODE_NONE;
            operation_state = STATE_MENU;
            screen_reset_flag = MODE_RESET;
            return;
        }
    }
    else if (key == (unsigned char)'#')
    {
        if ((temp < MIN_CONV_TEMP_C) || (temp > MAX_CONV_TEMP_C))
        {
            /* Reject 0 C or temperatures > 180 C (prevents uint8 overflow & unsafe setpoint) */
            clear_screen();
            clcd_print(" Invalid Temp!  ", LINE2(0));
            clcd_print(" Range: 1-180oC ", LINE3(0));
            BUZZER = ON;
            __delay_ms(ERROR_BANNER_DELAY_MS);
            BUZZER = OFF;
            clear_screen();
            screen_reset_flag = MODE_RESET;
            return;
        }

        if (DOOR == DOOR_OPEN)
        {
            trigger_door_open(STATE_CONV_SET_TEMP);
            return;
        }

        convection_temp_c = temp;
        set_countdown_time(0U, PREHEAT_TIME_SEC);
        clear_screen();
        timer2_start();
        operation_state = STATE_CONV_PREHEAT;
        screen_reset_flag = MODE_RESET;
        return;
    }

    if (dirty != 0U)
    {
        blink = 0U;
        wait = 0U;
        render_set_temp_digits(temp, 0U);
    }
    else
    {
        wait++;
        if (wait >= BLINK_TOGGLE_TICKS)
        {
            wait = 0U;
            blink = (blink == 0U) ? 1U : 0U;
            render_set_temp_digits(temp, blink);
        }
    }
}

void preheat_screen(unsigned char key, unsigned char reset_flag)
{
    static unsigned char last_sec = 0xFFU;
    unsigned char cur_min = 0U;
    unsigned char cur_sec = 0U;

    /* Enforce door safety during pre-heating */
    if (DOOR == DOOR_OPEN)
    {
        trigger_door_open(STATE_CONV_PREHEAT);
        return;
    }

    /* Allow user to cancel pre-heating with 6 or '*' */
    if ((key == 6U) || (key == (unsigned char)'*'))
    {
        operation_state = STATE_STOP;
        screen_reset_flag = MODE_RESET;
        return;
    }

    read_countdown_time(&cur_min, &cur_sec);

    if ((reset_flag == MODE_RESET) || (reset_flag == SCREEN_REDRAW))
    {
        clcd_print("  Pre-Heating   ", LINE1(0));
        clcd_print(" Temp =    oC   ", LINE2(0));
        print_three_digits(convection_temp_c, LINE2(8));
        clcd_print("Time Rem.=    s ", LINE3(0));
        clcd_print("6. Cancel       ", LINE4(0));
        last_sec = 0xFFU;
    }

    if (cur_sec != last_sec)
    {
        print_three_digits((unsigned int)cur_sec, LINE3(11));
        last_sec = cur_sec;
    }

    if ((cur_min == 0U) && (cur_sec == 0U))
    {
        timer2_stop();
        clear_screen();
        operation_state = STATE_CONV_SET_TIME;
        screen_reset_flag = MODE_RESET;
    }
}

void cooking_display_screen(unsigned char reset_flag)
{
    static unsigned char last_min = 0xFFU;
    static unsigned char last_sec = 0xFFU;
    unsigned char cur_min = 0U;
    unsigned char cur_sec = 0U;

    read_countdown_time(&cur_min, &cur_sec);

    if ((reset_flag == MODE_RESET) || (reset_flag == SCREEN_REDRAW))
    {
        clcd_print(" TIME =   :     ", LINE1(0));
        clcd_print("4. Start/+30s   ", LINE2(0));
        clcd_print("5. Pause        ", LINE3(0));
        clcd_print("6. Stop         ", LINE4(0));
        last_min = 0xFFU;
        last_sec = 0xFFU;
    }

    if ((cur_min != last_min) || (cur_sec != last_sec))
    {
        print_two_digits(cur_min, LINE1(8));
        clcd_putch(':', LINE1(10));
        print_two_digits(cur_sec, LINE1(11));
        last_min = cur_min;
        last_sec = cur_sec;
    }

    if ((cur_min == 0U) && (cur_sec == 0U))
    {
        FAN = OFF;
        timer2_stop();
        clear_screen();
        clcd_print("   TIME UP!!!   ", LINE2(0));
        clcd_print(" Enjoy Your Meal", LINE3(0));
        BUZZER = ON;
        __delay_ms(TIME_UP_BUZZER_MS);
        BUZZER = OFF;
        clear_screen();
        active_cook_mode = COOK_MODE_NONE;
        operation_state = STATE_MENU;
        screen_reset_flag = MODE_RESET;
    }
}

void pause_display_screen(unsigned char reset_flag)
{
    unsigned char cur_min = 0U;
    unsigned char cur_sec = 0U;

    FAN = OFF;
    timer2_pause();

    if ((reset_flag == MODE_RESET) || (reset_flag == SCREEN_REDRAW))
    {
        read_countdown_time(&cur_min, &cur_sec);
        clcd_print(" PAUSED   :     ", LINE1(0));
        print_two_digits(cur_min, LINE1(8));
        clcd_putch(':', LINE1(10));
        print_two_digits(cur_sec, LINE1(11));
        clcd_print("4. Resume       ", LINE2(0));
        clcd_print("5. Paused       ", LINE3(0));
        clcd_print("6. Stop         ", LINE4(0));
    }
}

/**
 * @file    test_microwave.c
 * @brief   Automated PIC16F877A hardware-register & FSM verification suite.
 *
 * Compiles and exercises the unmodified C firmware drivers and state machine
 * against the virtual PIC16F877A + PICGenios board simulator.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xc.h>
#include "main.h"
#include "pic16f877a_sim.h"

static int tests_run = 0;
static int tests_failed = 0;

#define ASSERT_TRUE(cond, msg) do {                                         \
    if (!(cond)) {                                                          \
        fprintf(stderr, "  [FAIL] %s:%d: %s\n", __FILE__, __LINE__, (msg)); \
        tests_failed++;                                                     \
        return;                                                             \
    }                                                                       \
} while (0)

#define ASSERT_EQ(actual, expected, msg) do {                               \
    long _a = (long)(actual);                                               \
    long _e = (long)(expected);                                             \
    if (_a != _e) {                                                         \
        fprintf(stderr, "  [FAIL] %s:%d: %s (got %ld, expected %ld)\n",     \
                __FILE__, __LINE__, (msg), _a, _e);                         \
        tests_failed++;                                                     \
        return;                                                             \
    }                                                                       \
} while (0)

#define ASSERT_STR_CONTAINS(haystack, needle, msg) do {                     \
    if (strstr((haystack), (needle)) == NULL) {                             \
        fprintf(stderr, "  [FAIL] %s:%d: %s (line=\"%s\", missing=\"%s\")\n",\
                __FILE__, __LINE__, (msg), (haystack), (needle));           \
        tests_failed++;                                                     \
        return;                                                             \
    }                                                                       \
} while (0)

/* Helper: simulate pressing and releasing a keypad key across oven_step() calls */
static void press_key(unsigned char key)
{
    pic_sim_set_key(key);
    oven_step();
    pic_sim_set_key(ALL_RELEASED);
    oven_step();
}

/* Helper: boot oven from power-on straight to STATE_MENU */
static void boot_to_menu(void)
{
    pic_sim_reset();
    oven_init();
    oven_step(); /* Power-on screen -> transitions to STATE_MENU */
    oven_step(); /* Render menu */
}

static void test_hardware_register_init(void)
{
    pic_sim_reset();
    oven_init();

    ASSERT_EQ(ADCON1, 0x06U, "ADCON1 must configure PORTE as digital I/O");
    ASSERT_EQ(CMCON, 0x07U, "CMCON must disable analog comparators");
    ASSERT_EQ(TRISC1, 0U, "BUZZER pin RC1 must be output");
    ASSERT_EQ(TRISC2, 0U, "FAN pin RC2 must be output");
    ASSERT_EQ(TRISB3, 1U, "DOOR pin RB3 must be input");
    ASSERT_EQ(TRISB & 0x07U, 0x07U, "Keypad columns RB0..RB2 must be inputs");
    ASSERT_EQ(TRISD, 0x00U, "PORTD (CLCD RD4..RD7 + keypad rows RD0..RD3) must be outputs");
    ASSERT_EQ(TRISE1, 0U, "CLCD EN (RE1) must be output");
    ASSERT_EQ(TRISE2, 0U, "CLCD RS (RE2) must be output");
    ASSERT_EQ(nRBPU, 0U, "PORTB internal pull-ups must be enabled");
    ASSERT_EQ(FAN, OFF, "FAN must be OFF on init");
    ASSERT_EQ(BUZZER, OFF, "BUZZER must be OFF on init");
    ASSERT_EQ(PR2, 249U, "PR2 must be 249 for exact 800 us Timer2 period");
    ASSERT_EQ(T2CKPS0, 1U, "Timer2 prescaler bit 0 must be 1 (1:16)");
    ASSERT_EQ(T2CKPS1, 1U, "Timer2 prescaler bit 1 must be 1 (1:16)");
    ASSERT_EQ(TMR2IE, 1U, "Timer2 interrupt must be enabled");
    ASSERT_EQ(TMR2ON, OFF, "Timer2 must start OFF");
    ASSERT_EQ(PEIE, 1U, "PEIE must be enabled");
    ASSERT_EQ(GIE, 1U, "GIE must be enabled");
    ASSERT_EQ(pic_sim_is_lcd_4bit_ready(), 1U, "HD44780 must complete 4-bit initialization");
    ASSERT_EQ(pic_sim_get_analog_porte_faults(), 0UL, "Zero PORTE analog RMW faults");
    ASSERT_EQ(pic_sim_get_portd_clobber_faults(), 0UL, "Zero PORTD lower-nibble clobber faults");
}

static void test_power_on_to_menu(void)
{
    boot_to_menu();

    ASSERT_EQ(operation_state, STATE_MENU, "Must transition from POWER_ON to MENU");
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(0), "1. Micro", "Menu line 1");
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(1), "2. Grill", "Menu line 2");
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(2), "3. Convection", "Menu line 3");
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(3), "4. Start", "Menu line 4");
}

static void test_timer2_exact_countdown(void)
{
    boot_to_menu();
    set_countdown_time(1U, 1U);
    timer2_start();

    /* 1249 ticks must NOT decrement yet */
    pic_sim_fire_timer2_ticks(TIMER2_TICKS_PER_SEC - 1U);
    ASSERT_EQ(min, 1U, "min unchanged before 1250th tick");
    ASSERT_EQ(sec, 1U, "sec unchanged before 1250th tick");

    /* 1250th tick decrements 01:01 -> 01:00 */
    pic_sim_fire_timer2_ticks(1U);
    ASSERT_EQ(min, 1U, "min still 1 after 1st second");
    ASSERT_EQ(sec, 0U, "sec decremented to 0 after 1st second");

    /* Next second borrows minute: 01:00 -> 00:59 */
    pic_sim_advance_seconds(1U);
    ASSERT_EQ(min, 0U, "min borrowed to 0");
    ASSERT_EQ(sec, 59U, "sec wrapped to 59");

    /* Verify stopping and restarting resets sub-second tick accumulator */
    pic_sim_fire_timer2_ticks(1000U);
    timer2_stop();
    set_countdown_time(0U, 10U);
    timer2_start();
    pic_sim_fire_timer2_ticks(1000U);
    ASSERT_EQ(sec, 10U, "Sub-second tick counter must reset on timer2_start");
    pic_sim_fire_timer2_ticks(250U);
    ASSERT_EQ(sec, 9U, "Full 1250 ticks required for first second after restart");
}

static void test_quick_start_plus30s_and_cap(void)
{
    int i;
    boot_to_menu();

    /* Key 4: Quick Start 00:30 */
    press_key(4U);
    ASSERT_EQ(operation_state, STATE_COOKING, "Quick start enters STATE_COOKING");
    ASSERT_EQ(FAN, ON, "FAN turns ON in Quick Start");
    ASSERT_EQ(TMR2ON, ON, "Timer2 turns ON in Quick Start");
    ASSERT_EQ(min, 0U, "Initial quick-start minutes = 0");
    ASSERT_EQ(sec, 30U, "Initial quick-start seconds = 30");
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(0), "TIME = 00:30", "LCD displays 00:30");

    /* Advance 5s -> 00:25, press 4 (+30s) -> 00:55, press 4 (+30s) -> 01:25 */
    pic_sim_advance_seconds(5U);
    oven_step();
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(0), "TIME = 00:25", "LCD updated to 00:25");

    press_key(4U);
    ASSERT_EQ(min, 0U, "00:25 + 30s -> 0 min");
    ASSERT_EQ(sec, 55U, "00:25 + 30s -> 55 sec");

    press_key(4U);
    ASSERT_EQ(min, 1U, "00:55 + 30s -> 1 min");
    ASSERT_EQ(sec, 25U, "00:55 + 30s -> 25 sec");
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(0), "TIME = 01:25", "LCD displays 01:25");

    /* Repeated +30s must cap cleanly at 99:59 (no 100-minute ASCII ':' overflow) */
    for (i = 0; i < 210; i++)
    {
        add_cooking_seconds(30U);
    }
    oven_step();
    ASSERT_EQ(min, 99U, "Minutes capped at 99");
    ASSERT_EQ(sec, 59U, "Seconds capped at 59");
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(0), "TIME = 99:59", "LCD displays capped 99:59");
}

static void test_pause_resume_and_stop_from_pause(void)
{
    boot_to_menu();
    press_key(4U); /* Start 00:30 */
    pic_sim_advance_seconds(10U);
    oven_step();
    ASSERT_EQ(sec, 20U, "Countdown at 00:20");

    /* Pause (Key 5) */
    press_key(5U);
    ASSERT_EQ(operation_state, STATE_PAUSE, "Enters STATE_PAUSE");
    ASSERT_EQ(FAN, OFF, "FAN turns OFF when paused");
    ASSERT_EQ(TMR2ON, OFF, "Timer2 pauses");
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(0), "PAUSED 00:20", "Paused LCD shows frozen time");

    /* Time must NOT count down while paused */
    pic_sim_advance_seconds(15U);
    oven_step();
    ASSERT_EQ(sec, 20U, "Countdown remains frozen while paused");

    /* Resume (Key 4) */
    press_key(4U);
    ASSERT_EQ(operation_state, STATE_COOKING, "Resumes STATE_COOKING");
    ASSERT_EQ(FAN, ON, "FAN turns back ON on resume");
    ASSERT_EQ(TMR2ON, ON, "Timer2 resumes");

    /* Pause again, then Stop directly from PAUSE (Key 6 — regression fix!) */
    press_key(5U);
    ASSERT_EQ(operation_state, STATE_PAUSE, "Re-enters STATE_PAUSE");
    press_key(6U);
    oven_step(); /* Render menu */
    ASSERT_EQ(operation_state, STATE_MENU, "Key 6 in PAUSE must stop and return to MENU");
    ASSERT_EQ(FAN, OFF, "FAN OFF after stop");
    ASSERT_EQ(TMR2ON, OFF, "Timer2 OFF after stop");
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(0), "1. Micro", "Menu restored after stop from pause");
}

static void test_micro_mode_validation_normalization_and_time_up(void)
{
    boot_to_menu();
    pic_sim_reset_buzzer_ms();

    /* Select 1. Micro */
    press_key(1U);
    ASSERT_EQ(operation_state, STATE_MICRO_SET_TIME, "Enters Micro SET TIME");
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(0), "SET TIME (MM:SS)", "SET TIME header");
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(2), "Mode: Micro 900W", "Micro mode banner");

    /* Pressing '#' at 00:00 must be rejected (must NOT trigger TIME UP buzzer!) */
    press_key('#');
    ASSERT_EQ(operation_state, STATE_MICRO_SET_TIME, "Zero time rejected; remains in SET TIME");
    ASSERT_EQ(FAN, OFF, "FAN stays OFF on zero time");
    ASSERT_EQ(pic_sim_get_buzzer_on_ms(), 0UL, "Buzzer does not fire on zero-time reject");

    /* Type 90 seconds -> normalized to 01:30 when '#' pressed */
    press_key(9U);
    press_key(0U);
    press_key('#');
    ASSERT_EQ(operation_state, STATE_COOKING, "Starts cooking after valid time");
    ASSERT_EQ(min, 1U, "90 seconds normalized to 1 min");
    ASSERT_EQ(sec, 30U, "90 seconds normalized to 30 sec");
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(0), "TIME = 01:30", "Normalized time rendered");

    /* Run countdown all the way to 00:00 -> TIME UP buzzer -> MENU */
    pic_sim_advance_seconds(90U);
    oven_step();
    ASSERT_EQ(operation_state, STATE_MENU, "Returns to MENU after TIME UP");
    ASSERT_EQ(FAN, OFF, "FAN turns OFF on TIME UP");
    ASSERT_EQ(BUZZER, OFF, "BUZZER turns OFF after alert duration");
    ASSERT_EQ(TMR2ON, OFF, "Timer2 turns OFF on TIME UP");
    ASSERT_EQ(pic_sim_get_buzzer_on_ms(), (unsigned long)TIME_UP_BUZZER_MS,
              "Buzzer sounded for full TIME_UP_BUZZER_MS");
}

static void test_set_time_clear_and_cancel_to_menu(void)
{
    boot_to_menu();

    /* Select 2. Grill */
    press_key(2U);
    ASSERT_EQ(operation_state, STATE_GRILL_SET_TIME, "Enters Grill SET TIME");

    /* Enter 30s then 1m -> 01:30 */
    press_key(3U);
    press_key(0U);
    press_key(1U);
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(1), "TIME- 01:30", "Entered 01:30");

    /* First '*' clears minutes only -> 00:30 */
    press_key('*');
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(1), "TIME- 00:30", "First * clears minutes");

    /* Re-enter 2 for minutes -> 02:30 */
    press_key(2U);
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(1), "TIME- 02:30", "Re-entered minutes = 02");

    /* Clear minutes, clear seconds, then '*' again cancels to MENU */
    press_key('*');
    press_key('*');
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(1), "TIME- 00:00", "Cleared to 00:00");
    press_key('*');
    oven_step();
    ASSERT_EQ(operation_state, STATE_MENU, "Third * on 00:00 cancels back to MENU");
}

static void test_convection_temp_validation_and_second_run(void)
{
    boot_to_menu();

    /* Select 3. Convection */
    press_key(3U);
    ASSERT_EQ(operation_state, STATE_CONV_SET_TEMP, "Enters Convection SET TEMP");

    /* Test > 255 overflow regression: typing 300 C must NOT wrap to 44 C */
    pic_sim_reset_buzzer_ms();
    press_key(3U);
    press_key(0U);
    press_key(0U);
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(1), "TEMP = 300", "300 C shown without uint8 wrap");
    press_key('#');
    oven_step();
    ASSERT_EQ(operation_state, STATE_CONV_SET_TEMP, "300 C rejected; stays in SET TEMP");
    ASSERT_TRUE(pic_sim_get_buzzer_on_ms() > 0UL, "Error beep sounded on invalid temp");

    /* Test 0 C rejection */
    press_key('#');
    oven_step();
    ASSERT_EQ(operation_state, STATE_CONV_SET_TEMP, "0 C rejected; stays in SET TEMP");

    /* Valid 180 C -> Pre-Heating (non-blocking) */
    press_key(1U);
    press_key(8U);
    press_key(0U);
    press_key('#');
    ASSERT_EQ(operation_state, STATE_CONV_PREHEAT, "180 C accepted -> Pre-Heating");
    ASSERT_EQ(TMR2ON, ON, "Timer2 ON during Pre-Heating");
    ASSERT_EQ(sec, PREHEAT_TIME_SEC, "Pre-Heating initialized to PREHEAT_TIME_SEC");
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(0), "Pre-Heating", "Pre-Heating title");
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(1), "Temp = 180oC", "Displays target 180 C");

    /* Complete Pre-Heating countdown -> SET TIME */
    pic_sim_advance_seconds(PREHEAT_TIME_SEC);
    oven_step(); /* Transitions to STATE_CONV_SET_TIME */
    oven_step(); /* Renders STATE_CONV_SET_TIME */
    ASSERT_EQ(operation_state, STATE_CONV_SET_TIME, "Transitions to Convection SET TIME");
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(2), "Mode: Conv 180oC", "Shows active Conv 180oC");

    /* Enter 10 seconds and cook to completion */
    press_key(1U);
    press_key(0U);
    press_key('#');
    ASSERT_EQ(operation_state, STATE_COOKING, "Convection cooking started");
    pic_sim_advance_seconds(10U);
    oven_step();
    ASSERT_EQ(operation_state, STATE_MENU, "Returned to MENU after convection cook");

    /* CRITICAL REGRESSION CHECK: Second Convection cycle must enter SET TEMP again! */
    press_key(3U);
    ASSERT_EQ(operation_state, STATE_CONV_SET_TEMP,
              "Second Convection run must prompt SET TEMP (not skip to SET TIME)");

    /* Start preheat at 150 C and cancel mid-preheat with key 6 */
    press_key(1U);
    press_key(5U);
    press_key(0U);
    press_key('#');
    ASSERT_EQ(operation_state, STATE_CONV_PREHEAT, "Pre-Heating started on 2nd run");
    press_key(6U);
    oven_step();
    ASSERT_EQ(operation_state, STATE_MENU, "Key 6 cancels Pre-Heating cleanly to MENU");
    ASSERT_EQ(TMR2ON, OFF, "Timer2 stopped after preheat cancel");
}

static void test_door_safety_interlock(void)
{
    boot_to_menu();

    /* 1. Attempting Quick Start while door is open must be blocked */
    pic_sim_set_door_open(1U);
    press_key(4U);
    ASSERT_EQ(operation_state, STATE_DOOR_OPEN, "Quick start blocked when door open");
    ASSERT_EQ(FAN, OFF, "FAN must stay OFF when door is open");
    ASSERT_EQ(TMR2ON, OFF, "Timer2 must stay OFF when door is open");
    ASSERT_EQ(BUZZER, ON, "BUZZER alert ON when door is open");
    ASSERT_STR_CONTAINS(pic_sim_lcd_line(0), "DOOR OPEN!!", "DOOR OPEN alert displayed");

    /* Closing door returns safely to MENU */
    pic_sim_set_door_open(0U);
    oven_step();
    oven_step();
    ASSERT_EQ(operation_state, STATE_MENU, "Returns to MENU after closing door");
    ASSERT_EQ(BUZZER, OFF, "BUZZER turns OFF when door closes");

    /* 2. Opening door mid-cooking halts immediately and transitions to PAUSE on close */
    press_key(4U); /* Start 00:30 */
    pic_sim_advance_seconds(8U);
    oven_step();
    ASSERT_EQ(sec, 22U, "Cooking at 00:22");

    pic_sim_set_door_open(1U);
    oven_step();
    ASSERT_EQ(operation_state, STATE_DOOR_OPEN, "Door open during cooking triggers safety halt");
    ASSERT_EQ(FAN, OFF, "FAN immediately cut OFF on door open");
    ASSERT_EQ(TMR2ON, OFF, "Timer2 immediately paused on door open");
    ASSERT_EQ(BUZZER, ON, "BUZZER ON during door-open hazard");

    /* Countdown must stay frozen while door is open */
    pic_sim_advance_seconds(10U);
    oven_step();
    ASSERT_EQ(sec, 22U, "Time frozen while door is open");

    /* Closing door enters PAUSE (safe: does NOT auto-energize magnetron) */
    pic_sim_set_door_open(0U);
    oven_step();
    oven_step();
    ASSERT_EQ(operation_state, STATE_PAUSE, "Closing door enters safe PAUSE state");
    ASSERT_EQ(FAN, OFF, "FAN remains OFF until user presses Resume");
    ASSERT_EQ(BUZZER, OFF, "BUZZER OFF after door closes");

    /* Pressing 4 resumes safely */
    press_key(4U);
    ASSERT_EQ(operation_state, STATE_COOKING, "User Resume after door close works");
    ASSERT_EQ(FAN, ON, "FAN ON after Resume");
    press_key(6U); /* Stop to menu */
    oven_step();

    /* 3. Opening door during Convection Pre-Heating pauses and resumes cleanly */
    press_key(3U);
    press_key(1U);
    press_key(2U);
    press_key(0U);
    press_key('#');
    ASSERT_EQ(operation_state, STATE_CONV_PREHEAT, "In Convection Pre-Heat");
    pic_sim_advance_seconds(10U);
    oven_step();
    ASSERT_EQ(sec, PREHEAT_TIME_SEC - 10U, "Pre-Heat counted down 10s");

    pic_sim_set_door_open(1U);
    oven_step();
    oven_step();
    ASSERT_EQ(operation_state, STATE_DOOR_OPEN, "Door open halts Pre-Heating");
    ASSERT_EQ(TMR2ON, OFF, "Timer2 paused during Pre-Heat door open");
    pic_sim_advance_seconds(5U);
    ASSERT_EQ(sec, PREHEAT_TIME_SEC - 10U, "Pre-Heat time frozen while door open");

    pic_sim_set_door_open(0U);
    oven_step();
    oven_step();
    ASSERT_EQ(operation_state, STATE_CONV_PREHEAT, "Pre-Heat resumes after door closes");
    ASSERT_EQ(TMR2ON, ON, "Timer2 resumes after Pre-Heat door closes");

    /* 4. Final silicon-hygiene checks across entire test session */
    ASSERT_EQ(pic_sim_get_analog_porte_faults(), 0UL, "Zero analog PORTE faults");
    ASSERT_EQ(pic_sim_get_portd_clobber_faults(), 0UL, "Zero PORTD row-clobber faults");
    ASSERT_EQ(PORTD & 0x0FU, 0x0FU, "All matrix keypad rows restored HIGH at idle");
}

#define RUN_TEST(fn) do {                                   \
    int _before = tests_failed;                             \
    tests_run++;                                            \
    printf("[RUN ] %s\n", #fn);                             \
    fn();                                                   \
    if (tests_failed == _before) {                          \
        printf("[PASS] %s\n", #fn);                         \
    }                                                       \
} while (0)

int main(void)
{
    printf("=== PIC16F877A Microwave Oven Firmware Verification Suite ===\n\n");

    RUN_TEST(test_hardware_register_init);
    RUN_TEST(test_power_on_to_menu);
    RUN_TEST(test_timer2_exact_countdown);
    RUN_TEST(test_quick_start_plus30s_and_cap);
    RUN_TEST(test_pause_resume_and_stop_from_pause);
    RUN_TEST(test_micro_mode_validation_normalization_and_time_up);
    RUN_TEST(test_set_time_clear_and_cancel_to_menu);
    RUN_TEST(test_convection_temp_validation_and_second_run);
    RUN_TEST(test_door_safety_interlock);

    printf("\n=== Summary: %d tests run, %d assertion failures ===\n",
           tests_run, tests_failed);

    return (tests_failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

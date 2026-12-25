/**
 * @file    interactive_sim.c
 * @brief   Interactive CLI simulator running the real PIC16F877A Microwave Oven C firmware.
 *
 * Build & run:
 *   make sim && ./build/host/oven_sim
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <xc.h>
#include "main.h"
#include "pic16f877a_sim.h"

static unsigned char sim_door_open = 0U;

static void render_console_ui(void)
{
    printf("\n");
    pic_sim_lcd_print_frame();
    printf("Status: [FAN: %-3s] [BUZZER: %-3s] [TMR2: %-3s] [DOOR: %-6s]\n",
           (FAN == ON) ? "ON" : "OFF",
           (BUZZER == ON) ? "ON" : "OFF",
           (TMR2ON == ON) ? "RUN" : "OFF",
           sim_door_open ? "OPEN" : "CLOSED");
}

static void press_and_step(unsigned char key)
{
    pic_sim_set_key(key);
    oven_step();
    pic_sim_set_key(ALL_RELEASED);
    oven_step();
}

int main(void)
{
    char buf[64];

    pic_sim_reset();
    oven_init();
    oven_step(); /* Power-on screen */
    oven_step(); /* Main menu */

    printf("============================================================\n");
    printf("  PIC16F877A Microwave Oven — Interactive Firmware Simulator\n");
    printf("============================================================\n");
    printf("Commands:\n");
    printf("  0-9, *, #  : Press 4x3 Matrix Keypad key\n");
    printf("  t [N]      : Advance simulated Timer2 by 1 (or N) seconds\n");
    printf("  d          : Toggle Door Sensor (RB3 OPEN / CLOSED)\n");
    printf("  q          : Quit simulator\n");

    render_console_ui();

    for (;;)
    {
        printf("\noven> ");
        if (fgets(buf, sizeof(buf), stdin) == NULL)
        {
            break;
        }

        if ((buf[0] == 'q') || (buf[0] == 'Q'))
        {
            break;
        }
        else if ((buf[0] >= '0') && (buf[0] <= '9'))
        {
            press_and_step((unsigned char)(buf[0] - '0'));
        }
        else if (buf[0] == '*')
        {
            press_and_step((unsigned char)'*');
        }
        else if (buf[0] == '#')
        {
            press_and_step((unsigned char)'#');
        }
        else if ((buf[0] == 'd') || (buf[0] == 'D'))
        {
            sim_door_open = sim_door_open ? 0U : 1U;
            pic_sim_set_door_open(sim_door_open);
            oven_step();
            oven_step();
        }
        else if ((buf[0] == 't') || (buf[0] == 'T'))
        {
            int secs = 1;
            if (sscanf(buf + 1, "%d", &secs) == 1 && secs > 0)
            {
                /* valid */
            }
            else
            {
                secs = 1;
            }
            pic_sim_advance_seconds((unsigned int)secs);
            oven_step();
            oven_step();
        }
        else if ((buf[0] == '\n') || (buf[0] == '\r'))
        {
            oven_step();
        }
        else
        {
            printf("Unknown command. Use 0-9, *, #, t [N], d, or q.\n");
            continue;
        }

        render_console_ui();
    }

    printf("Simulator exited.\n");
    return EXIT_SUCCESS;
}

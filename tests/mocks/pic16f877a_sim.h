/**
 * @file    pic16f877a_sim.h
 * @brief   Control and inspection API for the virtual PIC16F877A + PICGenios board.
 */

#ifndef PIC16F877A_SIM_H
#define PIC16F877A_SIM_H

/* Reset all PIC16F877A SFRs and virtual peripherals to power-on defaults */
void pic_sim_reset(void);

/* Virtual input controls */
void pic_sim_set_key(unsigned char key);
void pic_sim_set_door_open(unsigned char is_open);

/* Advance simulated Timer2 by N ISR ticks or N whole seconds */
void pic_sim_fire_timer2_ticks(unsigned int ticks);
void pic_sim_advance_seconds(unsigned int seconds);

/* Virtual 16x4 HD44780 LCD inspection */
const char *pic_sim_lcd_line(int row);
void pic_sim_lcd_print_frame(void);

/* Hardware diagnostic counters (verify zero real-silicon faults) */
unsigned long pic_sim_get_analog_porte_faults(void);
unsigned long pic_sim_get_portd_clobber_faults(void);
unsigned long pic_sim_get_buzzer_on_ms(void);
unsigned long pic_sim_get_lcd_write_count(void);
unsigned char pic_sim_is_lcd_4bit_ready(void);
void pic_sim_reset_buzzer_ms(void);

#endif /* PIC16F877A_SIM_H */

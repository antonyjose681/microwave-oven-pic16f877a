/**
 * @file    xc.h
 * @brief   Host-simulation mock of Microchip XC8 <xc.h> for PIC16F877A.
 *
 * Maps PIC16F877A Special Function Registers (SFRs) and bitfields onto
 * addressable memory backed by pic16f877a_sim.c so unmodified firmware
 * drivers (clcd.c, matrix_keypad.c, timers.c) run natively on x86/ARM.
 */

#ifndef MOCK_XC_H
#define MOCK_XC_H

typedef union {
    unsigned char byte;
    struct {
        unsigned char b0 : 1;
        unsigned char b1 : 1;
        unsigned char b2 : 1;
        unsigned char b3 : 1;
        unsigned char b4 : 1;
        unsigned char b5 : 1;
        unsigned char b6 : 1;
        unsigned char b7 : 1;
    } bits;
} pic_sfr_t;

/* Virtual PIC16F877A Special Function Registers */
extern pic_sfr_t sim_PORTB;
extern pic_sfr_t sim_TRISB;
extern pic_sfr_t sim_PORTC;
extern pic_sfr_t sim_TRISC;
extern pic_sfr_t sim_PORTD;
extern pic_sfr_t sim_TRISD;
extern pic_sfr_t sim_PORTE;
extern pic_sfr_t sim_TRISE;
extern pic_sfr_t sim_OPTION_REG;
extern pic_sfr_t sim_T2CON;
extern pic_sfr_t sim_PIR1;
extern pic_sfr_t sim_PIE1;
extern pic_sfr_t sim_INTCON;

extern unsigned char ADCON1;
extern unsigned char CMCON;
extern unsigned char PR2;
extern unsigned char TMR2;

/* Byte-wide register aliases */
#define PORTB       (sim_PORTB.byte)
#define TRISB       (sim_TRISB.byte)
#define PORTC       (sim_PORTC.byte)
#define TRISC       (sim_TRISC.byte)
#define PORTD       (sim_PORTD.byte)
#define TRISD       (sim_TRISD.byte)
#define PORTE       (sim_PORTE.byte)
#define TRISE       (sim_TRISE.byte)
#define OPTION_REG  (sim_OPTION_REG.byte)
#define T2CON       (sim_T2CON.byte)
#define PIR1        (sim_PIR1.byte)
#define PIE1        (sim_PIE1.byte)
#define INTCON      (sim_INTCON.byte)

/* PORTB & TRISB bits */
#define RB0         (sim_PORTB.bits.b0)
#define RB1         (sim_PORTB.bits.b1)
#define RB2         (sim_PORTB.bits.b2)
#define RB3         (sim_PORTB.bits.b3)
#define TRISB0      (sim_TRISB.bits.b0)
#define TRISB1      (sim_TRISB.bits.b1)
#define TRISB2      (sim_TRISB.bits.b2)
#define TRISB3      (sim_TRISB.bits.b3)

/* PORTC & TRISC bits */
#define RC1         (sim_PORTC.bits.b1)
#define RC2         (sim_PORTC.bits.b2)
#define TRISC1      (sim_TRISC.bits.b1)
#define TRISC2      (sim_TRISC.bits.b2)

/* PORTD & TRISD bits */
#define RD0         (sim_PORTD.bits.b0)
#define RD1         (sim_PORTD.bits.b1)
#define RD2         (sim_PORTD.bits.b2)
#define RD3         (sim_PORTD.bits.b3)
#define RD4         (sim_PORTD.bits.b4)
#define RD5         (sim_PORTD.bits.b5)
#define RD6         (sim_PORTD.bits.b6)
#define RD7         (sim_PORTD.bits.b7)

/* PORTE & TRISE bits */
#define RE0         (sim_PORTE.bits.b0)
#define RE1         (sim_PORTE.bits.b1)
#define RE2         (sim_PORTE.bits.b2)
#define TRISE0      (sim_TRISE.bits.b0)
#define TRISE1      (sim_TRISE.bits.b1)
#define TRISE2      (sim_TRISE.bits.b2)

/* OPTION_REG bits */
#define nRBPU       (sim_OPTION_REG.bits.b7)

/* Timer2 & Interrupt control bits */
#define T2CKPS0     (sim_T2CON.bits.b0)
#define T2CKPS1     (sim_T2CON.bits.b1)
#define TMR2ON      (sim_T2CON.bits.b2)
#define TMR2IF      (sim_PIR1.bits.b1)
#define TMR2IE      (sim_PIE1.bits.b1)
#define PEIE        (sim_INTCON.bits.b6)
#define GIE         (sim_INTCON.bits.b7)

/* XC8 built-in delay hooks */
void pic_sim_delay_us(unsigned long us);
void pic_sim_delay_ms(unsigned long ms);

#define __delay_us(x)   pic_sim_delay_us((unsigned long)(x))
#define __delay_ms(x)   pic_sim_delay_ms((unsigned long)(x))

#endif /* MOCK_XC_H */

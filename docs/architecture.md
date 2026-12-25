# Architecture & Design Notes

This document describes the layered embedded architecture, Finite State Machine (FSM), Timer2 timing derivation, safety interlock behavior, and host verification harness of the **PIC16F877A Microwave Oven Controller**.

---

## 1. Layered Firmware Architecture

The codebase separates PIC16F877A peripheral drivers from application UI and state management so drivers remain reusable and independently testable:

```text
+-------------------------------------------------------------------+
|  Application Layer (src/app/)                                     |
|  - main.c         : Configuration fuses, init_config, FSM loop    |
|  - oven_screens.c : Mode screens, validation, blinking, alerts    |
|  - isr.c          : Timer2 1.000 s countdown ISR                  |
+-------------------------------------------------------------------+
|  Peripheral Drivers (src/drivers/)                                |
|  - clcd.c         : Nibble-safe HD44780 16x4 4-bit CLCD driver    |
|  - matrix_keypad.c: 4x3 active-low scanner + 20 ms debounce       |
|  - timers.c       : Timer2 1:16 prescaler, PR2=249 controller     |
+-------------------------------------------------------------------+
|  Hardware / Simulation Boundary (<xc.h>)                          |
|  - Target Build   : Microchip XC8 PIC16F877A silicon SFRs         |
|  - Host Build     : tests/mocks/{xc.h,pic16f877a_sim.c}           |
+-------------------------------------------------------------------+
```

---

## 2. Finite State Machine (FSM)

Every operational mode is represented explicitly in `oven_state_t` (replacing error-prone ad-hoc boolean flags). Pre-heating and door-open handling are completely **non-blocking**, allowing continuous door-sensor monitoring and cancellation at every tick.

```mermaid
stateDiagram-v2
    [*] --> STATE_POWER_ON
    STATE_POWER_ON --> STATE_MENU: Boot animation done

    STATE_MENU --> STATE_MICRO_SET_TIME: Key 1 (900W banner)
    STATE_MENU --> STATE_GRILL_SET_TIME: Key 2
    STATE_MENU --> STATE_CONV_SET_TEMP: Key 3
    STATE_MENU --> STATE_COOKING: Key 4 (Quick Start 00:30, Door Closed)
    STATE_MENU --> STATE_DOOR_OPEN: Key 4 (Door Open)

    STATE_MICRO_SET_TIME --> STATE_COOKING: '#' (Time > 0, Door Closed)
    STATE_MICRO_SET_TIME --> STATE_DOOR_OPEN: '#' (Door Open)
    STATE_MICRO_SET_TIME --> STATE_MENU: '*' on 00:00

    STATE_GRILL_SET_TIME --> STATE_COOKING: '#' (Time > 0, Door Closed)
    STATE_GRILL_SET_TIME --> STATE_DOOR_OPEN: '#' (Door Open)
    STATE_GRILL_SET_TIME --> STATE_MENU: '*' on 00:00

    STATE_CONV_SET_TEMP --> STATE_CONV_PREHEAT: '#' (1-180 C, Door Closed)
    STATE_CONV_SET_TEMP --> STATE_DOOR_OPEN: '#' (Door Open)
    STATE_CONV_SET_TEMP --> STATE_MENU: '*' on 000

    STATE_CONV_PREHEAT --> STATE_CONV_SET_TIME: Preheat countdown == 0
    STATE_CONV_PREHEAT --> STATE_DOOR_OPEN: Door Opened
    STATE_CONV_PREHEAT --> STATE_STOP: Key 6 or '*' (Cancel)

    STATE_CONV_SET_TIME --> STATE_COOKING: '#' (Time > 0, Door Closed)
    STATE_CONV_SET_TIME --> STATE_DOOR_OPEN: '#' (Door Open)
    STATE_CONV_SET_TIME --> STATE_MENU: '*' on 00:00

    STATE_COOKING --> STATE_COOKING: Key 4 (+30s, capped 99:59)
    STATE_COOKING --> STATE_PAUSE: Key 5 (Pause)
    STATE_COOKING --> STATE_STOP: Key 6 (Stop)
    STATE_COOKING --> STATE_DOOR_OPEN: Door Opened (halts fan/timer)
    STATE_COOKING --> STATE_MENU: Time == 00:00 (3s TIME UP buzzer)

    STATE_PAUSE --> STATE_COOKING: Key 4 (Resume, Door Closed)
    STATE_PAUSE --> STATE_DOOR_OPEN: Key 4 (Door Open)
    STATE_PAUSE --> STATE_STOP: Key 6 (Stop)

    STATE_DOOR_OPEN --> STATE_PAUSE: Door Closed (from Cooking/Pause)
    STATE_DOOR_OPEN --> STATE_CONV_PREHEAT: Door Closed (resumes Preheat)
    STATE_DOOR_OPEN --> STATE_MENU: Door Closed (from Menu)

    STATE_STOP --> STATE_MENU: Fan OFF, Buzzer OFF, Timer2 OFF
```

---

## 3. Exact Timer2 1-Second Timebase Proof

The PIC16F877A runs on a `20 MHz` High-Speed (`HS`) crystal oscillator:

- Instruction clock: $F_{cy} = \frac{F_{osc}}{4} = \frac{20\text{ MHz}}{4} = 5\text{ MHz}$ ($T_{cy} = 0.2\ \mu\text{s}$)
- Timer2 prescaler `1:16` (`T2CKPS1 = 1`, `T2CKPS0 = 1`) and postscaler `1:1` (`TOUTPS3:0 = 0`):
  $$T_{\text{tick}} = 16 \times 0.2\ \mu\text{s} = 3.2\ \mu\text{s}$$
- Timer2 counts from `0` through `PR2` inclusive before resetting on the next tick, giving `PR2 + 1` ticks per interrupt. Setting `PR2 = 249` yields **250 ticks** (fixing the legacy `PR2 = 250` `+0.4%` drift bug):
  $$T_{\text{overflow}} = (249 + 1) \times 3.2\ \mu\text{s} = 800\ \mu\text{s} = 0.8\text{ ms exact}$$
- Counting `1250` Timer2 interrupts in `src/app/isr.c`:
  $$T_{\text{1s}} = 1250 \times 0.8\text{ ms} = 1000.0\text{ ms} = 1.0000\text{ s exact}$$

### Interrupt Safety & Atomicity

- Both `min` and `sec` are declared `volatile unsigned char` so XC8 `-O2` optimizations cannot cache them across loop iterations.
- All foreground reads and updates (`set_countdown_time()`, `read_countdown_time()`, `add_cooking_seconds()`, and `timer2_reset_ticks()`) briefly mask `TMR2IE` to prevent race conditions during read-modify-write operations.
- Starting or stopping Timer2 resets `TMR2`, `TMR2IF`, and `tmr2_tick_count` so every new cooking or pre-heating session starts on an exact 1-second boundary.

---

## 4. Safety Interlock Design

1. **Hardware Fuse Safety:** `LVP = OFF` releases `RB3/PGM` so it functions safely as a digital input (`DOOR`) rather than triggering Low-Voltage Programming mode.
2. **Fail-Safe Cooking Halt:** Opening the door while in `STATE_COOKING` immediately cuts `FAN = OFF`, pauses `Timer2`, activates `BUZZER = ON`, and transitions to `STATE_DOOR_OPEN`.
3. **No Silent Auto-Restart:** Closing the door after a cooking halt moves the oven to `STATE_PAUSE` rather than immediately re-energizing the fan/magnetron; the user must explicitly press `4` (Resume) or `6` (Stop).
4. **Pre-Entry Gatekeeping:** Attempting Quick Start (`4`), `#` (Enter Time/Temp), or `4` (Resume) while `DOOR == DOOR_OPEN` is intercepted before energizing any actuator.

---

## 5. Host Register-Level Verification Harness

Because physical PIC16F877A hardware and Microchip XC8 are not always available in CI environments, `tests/mocks/` supplies a lightweight bit-level PIC16F877A SFR simulator:

- **Unmodified Drivers Under Test:** `clcd.c`, `matrix_keypad.c`, `timers.c`, and `oven_screens.c` compile identically under both XC8 and host GCC (`-std=c99 -O2 -Wall -Wextra -Werror -Wpedantic`).
- **Virtual HD44780 16×4 LCD:** Decodes `PORTD[7:4]` nibbles on every `RE1` (`EN`) falling edge and populates a 4×16 DDRAM framebuffer.
- **Hardware Fault Detectors:** Automatically flags any LCD write performed while `ADCON1` leaves `PORTE` in analog mode (emulating the real PIC16F877A RMW bug) and any unmasked `PORTD` write that clobbers idle keypad rows (`RD0`–`RD3`).

# Changelog

All notable changes to this project are documented in this file.

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [2.0.0] - 2026-12-26

### Added
- **Modular repository structure** separating `include/`, `src/app/`, `src/drivers/`, `MicrowaveOven.X/`, `tests/`, and `docs/`.
- **Active door safety interlock (`RB3`)** halting `FAN` and `Timer2`, sounding `BUZZER`, and displaying `DOOR OPEN!!` whenever the door is opened during cooking, pre-heating, or start/resume attempts.
- **Full PIC16F877A configuration bits** (`FOSC = HS`, `WDTE = OFF`, `PWRTE = ON`, `BOREN = ON`, `LVP = OFF`, `CPD/WRT/CP = OFF`) in `src/app/main.c`.
- **Non-blocking Convection Pre-Heating state** (`STATE_CONV_PREHEAT`) supporting live door-open monitoring and user cancellation (`6` or `*`).
- **Valid MPLAB X IDE project** (`MicrowaveOven.X/nbproject/{project.xml,configurations.xml}`) and dual-purpose root `Makefile` (`make hex`, `make test`, `make sim`).
- **Bit-level host PIC16F877A hardware-register simulator & automated verification suite** (`tests/mocks/`, `tests/test_microwave.c`) with 9 test suites and an interactive CLI simulator (`tests/interactive_sim.c`).
- **GitHub Actions CI** (`.github/workflows/ci.yml`), issue/PR templates, and full documentation (`README.md`, `docs/architecture.md`, `docs/hardware-pinout.md`, `CONTRIBUTING.md`).

### Fixed
- **PORTE analog RMW bug on real PIC16F877A silicon (`main.c`):** Added `ADCON1 = 0x06` and `CMCON = 0x07` before `init_clcd()` so `RE1` (`EN`) and `RE2` (`RS`) operate in digital mode instead of clearing `RS` on every enable pulse.
- **`LVP = ON` default blocking `RB3` door sensor (`main.c`):** Disabled Low-Voltage Programming (`LVP = OFF`) so `RB3/PGM` works as a reliable digital input.
- **CLCD clobbering matrix keypad rows (`clcd.c`):** Masked `PORTD` writes (`(PORTD & 0x0F) | nibble`) and `TRISD` initialization (`TRISD &= 0x0F`) so `RD0`–`RD3` keypad rows are never overwritten.
- **Broken HD44780 4-bit startup sequence & excessive delays (`clcd.c`):** Implemented strict single-nibble 4-bit initialization (`0x30 × 3` → `0x20` → `0x28` → `0x0C` → `0x01` → `0x06`) and datasheet-accurate delays (`50 µs` normal, `2 ms` clear/home) instead of `4.1 ms` per character.
- **Timer2 `+0.4%` period drift & stale sub-second accumulator (`timers.c`, `isr.c`):** Fixed `PR2 = 250` (`251` ticks = `803.2 µs`) to `PR2 = 249` (`250` ticks = exact `800.0 µs`, `1250 × 0.8 ms = 1.0000 s`) and reset the sub-second tick counter on `timer2_start()`/`timer2_stop()`.
- **Missing `volatile` & ISR race conditions (`main.h`, `main.c`, `isr.c`):** Declared `volatile unsigned char sec, min` and added atomic `TMR2IE`-masked helpers (`set_countdown_time`, `read_countdown_time`, `add_cooking_seconds`).
- **Second Convection cycle skipping temperature & pre-heat (`main.c`):** Replaced persistent global `flag` with explicit FSM states (`STATE_CONV_SET_TEMP` → `STATE_CONV_PREHEAT` → `STATE_CONV_SET_TIME`).
- **Temperature `uint8_t` overflow & missing validation (`oven_screens.c`):** Widened temperature to `unsigned int`, validated range `1`–`180 °C`, and rejected invalid inputs with an error banner and buzzer alert.
- **Time entry edge cases (`oven_screens.c`, `main.c`):** Rejected `00:00` on `#` (preventing false `TIME UP` buzzes), normalized seconds `>= 60` into minutes (`00:90` → `01:30`), capped `+30 s` increments at `99:59`, fixed `#` fall-through display glitch, and added `*` back-to-menu escape.
- **Trapped in `PAUSE` state (`main.c`):** Enabled key `6` (Stop) directly from `STATE_PAUSE` and added a clear `PAUSED MM:SS` display.
- **Matrix keypad `-O2` settling hazard & bounce (`matrix_keypad.c`):** Replaced empty `for` delay loops with deterministic `__delay_us(50)`, restored all rows HIGH after scanning, and added `20 ms` software debounce.
- **Broken root `Makefile` & phantom `init_timer0()` (`Makefile`, `timers.h`):** Replaced broken MPLAB `nbproject/Makefile-impl.mk` include at root with a working standalone Makefile and removed the unimplemented `init_timer0()` prototype.

## [1.0.0] - 2024-01-01

### Added
- Initial flat-directory PIC16F877A Microwave Oven prototype with Micro, Grill, Convection, and Start modes, CLCD driver, 4×3 keypad driver, and Timer2 ISR.

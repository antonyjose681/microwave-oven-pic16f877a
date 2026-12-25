# Microwave Oven Controller — PIC16F877A Embedded Firmware

![MCU](https://img.shields.io/badge/MCU-PIC16F877A-blue)
![Compiler](https://img.shields.io/badge/Compiler-Microchip%20XC8-orange)
![Language](https://img.shields.io/badge/Language-Embedded%20C%20(C99)-informational)
![CI](https://github.com/antonyjose681/microwave-oven-pic16f877a/actions/workflows/ci.yml/badge.svg)
![License](https://img.shields.io/badge/License-MIT-green)

An embedded **Microwave Oven Controller** firmware engineered for the **Microchip PIC16F877A** microcontroller (`20 MHz` HS crystal) on the **PICGenios / PICSimLab** development board. It implements a deterministic Finite State Machine (FSM) supporting **Micro (900 W)**, **Grill**, **Convection (with Pre-Heating)**, and **Quick Start (+30 s)** cooking modes, driven by a **4×3 matrix keypad**, **16×4 HD44780 Character LCD**, exact **1.000 s Timer2 ISR timebase**, **RB3 door safety interlock**, fan/cooler actuator, and buzzer alerts.

Includes a **bit-level host PIC16F877A hardware-register simulator** that compiles and tests the unmodified C firmware drivers and FSM directly on Linux/macOS/WSL2 (and GitHub Actions CI), plus an **interactive terminal simulator** to operate the virtual microwave oven right from the command line.

---

## Features

- **Four Cooking Modes:**
  - **1. Micro (`900 W`):** Displays power banner, accepts `MM:SS` entry with automatic seconds normalization (`00:90` → `01:30`), and cooks with live countdown.
  - **2. Grill:** Direct `MM:SS` time entry and countdown control.
  - **3. Convection:** Validated 3-digit temperature entry (`1`–`180 °C`, 16-bit arithmetic eliminating `uint8_t` wrap-around), **non-blocking 60-second Pre-Heating** (cancellable anytime via `6` or `*`), followed by `MM:SS` cooking.
  - **4. Quick Start / `+30 s`:** One-key `00:30` immediate cook from the main menu, plus live `+30 s` increments during cooking (safely capped at `99:59`).
- **Active Door Safety Interlock (`RB3`):**
  - Blocks starting or resuming cooking if the door is open (`RB3` LOW).
  - Immediately cuts `FAN` (`RC2`), pauses `Timer2`, energizes `BUZZER` (`RC1`), and displays `DOOR OPEN!!` if opened during cooking or pre-heating.
  - Transitions safely to **PAUSED** upon closing the door during cooking (preventing unintended auto-restart) and seamlessly resumes pre-heating when closed.
- **Flicker-Free 16×4 CLCD & Responsive Keypad:**
  - Nibble-safe `PORTD` masking preserves keypad rows (`RD0`–`RD3`) during 4-bit CLCD transfers (`RD4`–`RD7`).
  - Proper `ADCON1 = 0x06` digital I/O configuration prevents PIC16F877A Read-Modify-Write corruption on `RE1` (`EN`) and `RE2` (`RS`).
  - `20 ms` software keypad debouncing with deterministic `__delay_us(50)` row settling and `*` clear / cancel-to-menu navigation.
- **Exact Timer2 1-Second Timebase:**
  - `PR2 = 249` (`250` ticks) with `1:16` prescaler at `20 MHz` produces an exact `800 µs` overflow (`1250 × 0.8 ms = 1.0000 s`, `0.00%` systematic drift) with atomic ISR-safe counter updates.
- **Host Register-Level Verification & Interactive CLI Simulator:**
  - Virtual PIC16F877A SFRs + HD44780 4-bit LCD decoder verify every mode, edge case, safety interlock, and hardware register under `-std=c99 -O2 -Wall -Wextra -Werror -Wpedantic`.

---

## Project Structure

```text
microwave-oven-pic16f877a/
├── include/
│   ├── config.h                   # 20 MHz clock, Timer2 math, oven limits & UI timings
│   ├── main.h                     # FSM states, pin mappings, atomic timer & screen prototypes
│   ├── clcd.h                     # 16x4 HD44780 4-bit CLCD driver API & DDRAM line macros
│   ├── matrix_keypad.h            # 4x3 Matrix Keypad API (STATE / LEVEL modes)
│   └── timers.h                   # Timer2 start / pause / resume / stop API
├── src/
│   ├── app/
│   │   ├── main.c                 # PIC16F877A pragma config bits, init_config, FSM dispatcher
│   │   ├── oven_screens.c         # Power-on, menu, set_time, set_temp, preheat, cook, pause, door
│   │   └── isr.c                  # Timer2 1-second countdown ISR (volatile sec/min)
│   └── drivers/
│       ├── clcd.c                 # Nibble-safe HD44780 4-bit driver (preserves RD0..RD3)
│       ├── matrix_keypad.c        # Active-low 4x3 keypad scanner with 20 ms debounce
│       └── timers.c               # Timer2 1:16 prescaler, PR2 = 249 exact timebase
├── MicrowaveOven.X/               # MPLAB X IDE project (PIC16F877A + XC8)
│   ├── Makefile
│   └── nbproject/
│       ├── project.xml
│       └── configurations.xml
├── tests/
│   ├── mocks/
│   │   ├── xc.h                   # Virtual PIC16F877A SFRs & bitfield mappings
│   │   ├── pic16f877a_sim.h       # Simulator inspection & stimulus API
│   │   └── pic16f877a_sim.c       # Bit-level HD44780 decoder, keypad, door & fault detectors
│   ├── test_microwave.c           # Automated firmware & hardware-register test suite
│   └── interactive_sim.c          # Interactive CLI simulator running the real C firmware
├── docs/
│   ├── architecture.md            # Layered design, Mermaid FSM diagram & timing proofs
│   └── hardware-pinout.md         # Complete PIC16F877A pinout, pragma & register reference
├── .github/
│   ├── workflows/ci.yml           # GitHub Actions CI (GCC strict build, tests & sim smoke test)
│   ├── ISSUE_TEMPLATE/
│   └── PULL_REQUEST_TEMPLATE.md
├── Makefile                       # XC8 HEX build (`make`), host tests (`make test`), CLI (`make sim`)
├── CHANGELOG.md                   # Complete firmware bug-fix & release history
├── CONTRIBUTING.md                # Embedded C guidelines & PR workflow
└── LICENSE                        # MIT License
```

---

## Hardware Pinout Summary

Compatible with the **PICGenios (PIC16F877A)** board and **PICSimLab** simulator. See [docs/hardware-pinout.md](docs/hardware-pinout.md) for register settings and electrical notes.

| Peripheral | PIC16F877A Pins | Interface / Mode |
| :--- | :--- | :--- |
| **16×4 CLCD** | `RD4`–`RD7` (Data), `RE2` (`RS`), `RE1` (`EN`) | 4-bit parallel (`RW` tied LOW, `ADCON1 = 0x06`) |
| **4×3 Matrix Keypad** | `RD3`–`RD0` (`ROW1`–`ROW4`), `RB0`–`RB2` (`COL1`–`COL3`) | Active-low scan with PORTB pull-ups (`nRBPU = 0`) |
| **Door Safety Sensor** | `RB3` (`DOOR`) | Active-low input (`LVP = OFF`, internal pull-up) |
| **Cooling Fan / Magnetron** | `RC2` (`FAN`) | Active-high digital output |
| **Alert Buzzer** | `RC1` (`BUZZER`) | Active-high digital output |
| **Countdown Timer** | Internal `Timer2` | `1:16` prescaler, `PR2 = 249` (`800 µs` IRQ × `1250` = `1.000 s`) |

---

## Keypad Controls

| Key | Main Menu | Set Time (`MM:SS`) | Set Temp (`°C`) | Pre-Heating | Cooking | Paused |
| :---: | :--- | :--- | :--- | :--- | :--- | :--- |
| **1** | Micro Mode (`900 W`) | Digit `1` | Digit `1` | — | — | — |
| **2** | Grill Mode | Digit `2` | Digit `2` | — | — | — |
| **3** | Convection Mode | Digit `3` | Digit `3` | — | — | — |
| **4** | Quick Start (`00:30`) | Digit `4` | Digit `4` | — | Add `+30 s` | Resume |
| **5** | — | Digit `5` | Digit `5` | — | Pause | — |
| **6** | — | Digit `6` | Digit `6` | Cancel to Menu | Stop to Menu | Stop to Menu |
| **7–9, 0** | — | Digits `7–9, 0` | Digits `7–9, 0` | — | — | — |
| **`*`** | — | Clear field / Back | Clear / Back | Cancel to Menu | — | — |
| **`#`** | — | Confirm & Start | Confirm & Pre-Heat | — | — | — |

---

## Building & Running

### Option 1: Host Automated Tests & Interactive CLI Simulator (No Hardware Required)

Requires **GCC** (or **Clang**) and **GNU Make** (Linux, macOS, or Windows WSL2):

```bash
# Compile firmware with strict ISO C99 warnings (-Wall -Wextra -Werror -Wpedantic)
# and run all 9 hardware-register & FSM verification suites
make test

# Build and launch the interactive terminal Microwave Oven simulator
make sim
./build/host/oven_sim
```

### Option 2: MPLAB X IDE (PIC16F877A Firmware)

1. Launch **MPLAB X IDE** (v5.40+ / v6.x) with the **Microchip XC8** compiler installed.
2. Go to **File → Open Project...** and open `MicrowaveOven.X`.
3. Verify target device **PIC16F877A** and toolchain **XC8** in *Project Properties*.
4. Click **Build Main Project** (`F11`) to generate the `.hex` image under `MicrowaveOven.X/dist/default/production/`.

### Option 3: Standalone XC8 Command-Line Build

Ensure `xc8-cc` is on your `PATH` (or override `XC8=/path/to/xc8-cc`):

```bash
# Build Intel HEX image (build/microwave_oven.hex)
make

# Show toolchain configuration
make info

# Remove all build artifacts
make clean
```

### Simulating in PICSimLab

1. Open **PICSimLab** and select **Board → PICGenios**, **Microcontroller → PIC16F877A**, Clock **20 MHz**.
2. Load `build/microwave_oven.hex` (or MPLAB X production `.hex`) via **File → Load Hex**.
3. Use the 4×3 keypad (`1`–`9`, `*`, `0`, `#`) to select modes and configure time/temperature.
4. Press **`RB3`** to simulate opening the microwave door — verify the cooler (`RC2`) halts, buzzer (`RC1`) alerts, and LCD shows `DOOR OPEN!!`.

---

## Sample 16×4 CLCD Screens

```text
+----------------+   +----------------+   +----------------+   +----------------+
|1. Micro        |   |SET TIME (MM:SS)|   | TIME = 00:30   |   |  DOOR OPEN!!   |
|2. Grill        |   |TIME- 01:30     |   |4. Start/+30s   |   | Close the Door |
|3. Convection   |   |Mode: Conv 180oC|   |5. Pause        |   | Cooking Halted |
|4. Start        |   |*:CLEAR  #:ENTER|   |6. Stop         |   |                |
+----------------+   +----------------+   +----------------+   +----------------+
    Main Menu           Time Entry            Cooking            Door Interlock
```

---

## Documentation

- [Architecture & FSM Design](docs/architecture.md) — Finite State Machine diagram, module responsibilities, Timer2 mathematical proof, and host verification architecture.
- [Hardware Pinout & Register Reference](docs/hardware-pinout.md) — PIC16F877A pin assignments, configuration fuses, `ADCON1`/`PORTD` sharing notes, and 16×4 DDRAM map.
- [Changelog](CHANGELOG.md) — Detailed list of firmware bug fixes and structural improvements.
- [Contributing Guide](CONTRIBUTING.md) — Coding standards, test instructions, and PR workflow.

---

## License

This project is open-source under the **MIT License** — see the [LICENSE](LICENSE) file for details.
